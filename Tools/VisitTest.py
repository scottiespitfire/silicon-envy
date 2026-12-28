"""Two rendered UE game processes. Disposable host only, no external listener."""
import argparse
import importlib.util
import secrets
import hmac
import struct
import socket
import subprocess
import tempfile
import time
from pathlib import Path

spec = importlib.util.spec_from_file_location("Vectra",Path(__file__).with_name("Vectra.py"))
v = importlib.util.module_from_spec(spec)
spec.loader.exec_module(v)
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--bench",action="store_true",
                    help="One local host and one guest, first memory chip through host recovery and readback")
parser.add_argument("--package",type=Path,help="Isolated Windows tree to test in place")
parser.add_argument("--impaired", action="store_true", help="Simulate WAN delay and loss on local game traffic only")
args=parser.parse_args()
if args.package:
    exe=args.package.resolve()/"Vectra/Binaries/Win64/Vectra.exe"
    if not exe.is_file() or not exe.is_relative_to(v.ROOT/"Saved"):
        parser.error("Use a verified local stage or extracted QA package in Saved")
    launch=[exe]
    cwd=exe.parent
else:
    base=v.find_engine(v.read(v.PROJECT)["EngineAssociation"],None)
    if not base or not v.built_module_is_current(base):
        raise SystemExit("Rebuild VectraEditor before testing")
    launch=[base/"Binaries/Win64/UnrealEditor-Cmd.exe",v.PROJECT,"-game"]
    cwd=v.ROOT
v.workspace_environment()
root = v.ROOT / "Saved/VisitTests"
root.mkdir(exist_ok=True)
run = Path(tempfile.mkdtemp(prefix="Run-",dir=root))
print(run,flush=True)
tickets = {role:secrets.token_hex(32) for role in ("Decline","Guest","Worker","Again","Observer","Survivor","RepeatGuest")}
restarts = ("Reload","Verify","Close","Loss")
canaries = {}
def preserve(role):
    other = run/role/"Saved/SaveGamesQA/Company3.sav"
    other.parent.mkdir(parents=True,exist_ok=True)
    data=saves[0].read_bytes()
    with other.open("xb") as f:
        f.write(data)
    canaries[other]=data
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
    probe.bind(("127.0.0.1",0))
    port = probe.getsockname()[1]
# Opaque datagrams, disposable loopback endpoints. No traffic leaves the test machine.
class LocalDelay:
    def __init__(self):
        import threading
        self.sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        self.sock.bind(("127.0.0.1",0))
        self.port=self.sock.getsockname()[1]
        self.stop=threading.Event()
        self.error=None
        self.count=[0,0]
        self.lost=[0,0]
        self.thread=threading.Thread(target=self.run,daemon=True)
        self.thread.start()

    def run(self):
        import select,heapq
        host=("127.0.0.1",port)
        guest=None
        queue=[]
        seq=0
        try:
            while not self.stop.is_set():
                now=time.monotonic()
                while queue and queue[0][0]<=now:
                    _,_,to,data=heapq.heappop(queue)
                    self.sock.sendto(data,to)
                timeout=max(0.,min(.025,queue[0][0]-now)) if queue else .025
                if not select.select([self.sock],[],[],timeout)[0]:continue
                try:
                    data,addr=self.sock.recvfrom(2048)
                except ConnectionResetError:
                    # A peer deliberately exits with datagrams still queued.
                    continue
                if addr[0]!="127.0.0.1": continue
                if guest is None and addr!=host:guest=addr
                if guest is None or addr not in (host,guest):continue
                way=int(addr==host)
                self.count[way]+=1
                seq+=1
                # Independently skip one in 50 each way. Jitter also reorders fragments.
                if self.count[way]%50==0:
                    self.lost[way]+=1
                    continue
                due=time.monotonic()+.030+.001*((seq*13)%21)
                heapq.heappush(queue,(due,seq,guest if way else host,data))
        except Exception as exc:
            self.error=exc
    def close(self):
        self.stop.set()
        self.thread.join(timeout=2)
        self.sock.close()
        if self.error:raise self.error
        assert not self.thread.is_alive()

delays=[]
processes = {}
def start(role):
    folder = run / ("Host" if role in restarts else role)
    folder.mkdir(exist_ok=True)
    if role=="RepeatHost":
        dest=folder/"Saved/SaveGamesQA/Company1.sav"
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(saves[0].read_bytes())
    cmd = [*launch,"-nosound",
           "-unattended","-nosplash","-NoP4","-NoLiveCoding","-NoCrashDialog",
           "-NoTrace","-DDC=(InstalledEnginePak,Local)","-NoZenAutoLaunch","-Multiprocess",
           "-d3d12","-RenderOffscreen","-windowed","-ForceRes","-ResX=1280","-ResY=720",
           "-NoScreenMessages","-NoShaderWorker","-forcelogflush","-VectraPreset=0","-VectraScale=1",
           "-ExecCmds=t.MaxFPS 40,r.VSync 0","-VectraVisitTest","-VisitIsolated",f"-Visit{role}",
           f"-UserDir={folder}",f"-LocalDataCachePath={v.ROOT/'DerivedDataCache'}",
           f"-abslog={run/(role+'.log')}",*v.SOLO_OPTIONS]
    if args.bench:cmd.append("-VisitBench")
    if role in ("RepeatHost","RepeatGuest"):cmd.append("-VisitRepeat")
    if role=="Worker":cmd.append("-FounderLook=2")
    if role=="Again":cmd.append("-FounderLook=3")
    env=v.tool_environment().copy()
    env.pop("ENVY_PRIVATE_VISIT",None)
    if role in ("Reload","Verify"):
        if role=="Verify":
            cmd.append("-VisitReload")
    else:
        destination=port
        if args.impaired and role not in ("Host","Close","Loss","RepeatHost"):
            delays.append(LocalDelay())
            destination=delays[-1].port
        cmd.append(f"-VisitPort={destination}")
        if role=="Host":
            grant=tickets["Guest"] if args.bench else ",".join(tickets[r] for r in ("Decline","Guest","Worker","Again"))
        elif role=="RepeatHost":
            cmd.append("-VisitHost")
            grant=tickets["RepeatGuest"]
        elif role in ("Close","Loss"):
            cmd.extend(["-VisitHost","-VisitWatch"])
            grant=tickets["Observer" if role=="Close" else "Survivor"]
        else:
            grant=tickets[role]
            if role!="Guest":
                cmd.append("-VisitGuest")
            if role in ("Observer","Survivor"):
                cmd.append("-VisitWatch")
                if role=="Survivor":
                    cmd.append("-VisitLoss")
        env["ENVY_PRIVATE_VISIT"]=grant
    processes[role]=subprocess.Popen(cmd,cwd=cwd,env=env,stdout=subprocess.DEVNULL,
                                     stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
    print(role,processes[role].pid,flush=True)

def report(role):
    path=run/(role+".log")
    return path.read_text("utf-8-sig",errors="replace") if path.exists() else ""

def wait(role,marker,limit=75):
    end=time.monotonic()+limit
    while time.monotonic()<end:
        log=report(role)
        for who,proc in processes.items():
            other=log if who==role else report(who)
            bad=[line for line in other.splitlines() if "CompanyVisit failed" in line or
                 "Fatal error:" in line or "Ensure condition failed" in line or "GPU Crashed" in line]
            if bad or proc.poll() not in (None,0):
                raise RuntimeError((who,bad[:2],proc.returncode))
        if marker in log:
            print(role,marker,flush=True)
            return
        if processes[role].poll() is not None:
            break
        time.sleep(.35)
    raise RuntimeError((role,marker,"missing or timed out"))

def expect_silence(key):
    # Idle request from an unrelated local socket. No state may be disclosed.
    request=struct.pack("<I4II3dIIB16sB",0x53452133,1,2,3,4,1,0.,0.,0.,0,0,16,bytes(16),1)
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as visitor:
        visitor.settimeout(.25)
        visitor.sendto(request+hmac.digest(key.encode(),request,"sha256"),("127.0.0.1",port))
        try:
            visitor.recv(4352)
        except socket.timeout:
            return
        raise AssertionError("uninvited response")

def check_bench():
    wait("Host","VISIT_LANDING_PASS")
    start("Guest")
    wait("Guest","VISIT_READY")
    wait("Host","VISIT_TRAY_LOCK_PASS")
    wait("Guest","VISIT_CHIP_EXIT_PASS")
    wait("Host","VISIT_BENCH_HANDOFF_PASS")
    for role,proc in processes.items():
        if proc.wait(timeout=30)!=0:
            raise RuntimeError((role,"failed shutdown"))
        contents=report(role)
        if any(value in contents for value in tickets.values()):
            raise RuntimeError("credential in log")
        if any(term in contents for term in ("Fatal error:","Ensure condition failed","GPU Crashed","LogTemp: Error:")):
            raise RuntimeError((role,"engine error"))
        if "VISIT_FOUNDER_READY" not in contents:
            raise RuntimeError((role,"partner missing"))
    host=report("Host")
    for marker in ("VISIT_JOIN ","VISIT_RELEASE ","VISIT_MAT_ACQUIRED","VISIT_BENCH_RELEASE chips=1",
                   "VISIT_FRAGMENT_TEST parts=","VISIT_PAINT_VIEW_PASS","VISIT_BENCH_PASS",
                   "VISIT_TOOL tool=1 ","VISIT_TOOL tool=2 detail=0 ","VISIT_TOOL tool=2 detail=1 ",
                   "VISIT_COMMIT action=3 ","VISIT_COMMIT action=4 "):
        if host.count(marker)!=1:
            raise RuntimeError((marker,host.count(marker),"expected once"))
    if "VISIT_OFFER" not in report("Guest") or any((run/"Guest").rglob("*.sav*")):
        raise RuntimeError("guest invitation or save isolation")
    saves=list((run/"Host").rglob("Company1.sav"))
    if len(saves)!=1 or saves[0].parent.name!="SaveGamesQA" or not saves[0].stat().st_size:
        raise RuntimeError("missing isolated host save")
    for role,frame in (("Host","HostBench.png"),("Guest","GuestBoard.png")):
        if v.png_resolution(run/role/"Saved"/frame)!=(1280,720):
            raise RuntimeError((role,"missing frame",frame))
    if args.impaired:
        if len(delays)!=1 or min(delays[0].lost)<=0:
            raise RuntimeError("missing bidirectional packet loss")
        print("PASS loopback 30-50 ms per leg, dropped guest/host",*delays[0].lost)
    print("PASS two local players, guest tray and first memory chip, host recovery, painted view, isolated save readback")

try:
    start("Host")
    wait("Host","VISIT_PRIVATE_OPEN")
    if args.bench:
        check_bench()
        raise SystemExit(0)
    expect_silence(secrets.token_hex(32))
    start("Decline")
    wait("Host","VISIT_INVITE_DECLINED")
    wait("Decline","VISIT_DECLINE_PASS")
    assert processes["Decline"].wait(timeout=30)==0
    assert "VISIT_READY" not in report("Decline") and "VISIT_JOIN " not in report("Host")
    expect_silence(tickets["Decline"])
    start("Guest")
    wait("Host","VISIT_TRAY_LOCK_PASS")
    wait("Guest","VISIT_CHIP_EXIT_PASS")
    wait("Host","VISIT_BENCH_PASS")
    expect_silence(tickets["Guest"])
    start("Worker")
    wait("Worker","VISIT_GUEST_PASS",limit=105)
    wait("Host","VISIT_HANDOFF_PASS")
    expect_silence(tickets["Worker"])
    start("Again")
    wait("Host","VISIT_BOOKED")
    wait("Again","VISIT_REJOIN_PASS")
    wait("Host","VISIT_HOST_PASS")
    for proc in processes.values():
        assert proc.wait(timeout=30)==0
    for name in ("Decline","Guest","Worker","Again"):
        assert "VISIT_OFFER" in report(name)
        assert not list((run/name).rglob("*.sav*")),name
    for folder,frame in (("Decline","Invite"),("Host","HostBench"),("Worker","VisitorPrinter")):
        assert v.png_resolution(run/folder/"Saved"/(frame+".png"))==(1280,720),frame
    saves=list((run/"Host").rglob("Company1.sav"))
    assert len(saves)==1 and saves[0].stat().st_size>0
    preserve("Host")
    for owner,guest,marker in (("Close","Observer","CLOSED_HOST"),("Loss","Survivor","LOST_HOST")):
        preserve(guest)
        start(owner)
        wait(owner,"VISIT_PRIVATE_OPEN")
        start(guest)
        wait(guest,"VISIT_READY")
        if owner=="Loss":
            proc=processes.pop(owner)
            proc.terminate()
            proc.wait(timeout=30)
        else:
            wait(owner,"VISIT_CLOSE_PASS")
            assert processes[owner].wait(timeout=30)==0
        wait(guest,"VISIT_"+marker+"_PASS")
        assert processes[guest].wait(timeout=30)==0
        assert list((run/guest).rglob("*.sav*"))==[run/guest/"Saved/SaveGamesQA/Company3.sav"]
    for name,style in (("Close",1),("Observer",0)):
        assert "VISIT_VISIBLE_PASS style="+str(style) in report(name),name
        assert v.png_resolution(run/("Host" if name=="Close" else name)/"Saved/Partner.png")==(1280,720),name
    for i in (1,2,3):
        assert f"VISIT_FOUNDER_READY look={i} joints=8" in report("Host")
    start("Reload")
    wait("Reload","VISIT_SOLO_RELOAD_PASS")
    assert processes["Reload"].wait(timeout=30)==0
    start("Verify")
    wait("Verify","VISIT_SOLO_VERIFY_PASS")
    assert processes["Verify"].wait(timeout=30)==0
    start("RepeatHost")
    wait("RepeatHost","VISIT_PRIVATE_OPEN")
    start("RepeatGuest")
    wait("RepeatGuest","VISIT_REPEAT_GUEST_PASS",limit=140)
    wait("RepeatHost","VISIT_REPEAT_HOST_PASS")
    for who in ("RepeatGuest","RepeatHost"):
        assert processes[who].wait(timeout=30)==0
    repeat=report("RepeatHost")
    assert not list((run/"RepeatGuest").rglob("*.sav*"))
    assert "VISIT_RISER_ONLY_PASS" in repeat and "VISIT_AUX_PASS" in repeat
    assert "VISIT_REPEAT_HOST_PASS cash=738 job=1" in repeat
    assert "VISIT_CAMERA_PASS" in report("RepeatGuest")
    for tool,count in [(1,1),(2,7),(3,1),(4,5),(5,1),(6,5),(7,2),(8,1),(10,2)]:
        assert repeat.count(f"VISIT_TOOL tool={tool} ")==count,(tool,count)
    for action,count in [(1,1),(3,1),(4,1),(5,2),(6,1),(7,1),(8,1),(9,1),(10,1),(20,1)]:
        assert repeat.count(f"VISIT_COMMIT action={action} ")==count,(action,count)
    print("PASS repeat 8 GB, independent riser and auxiliary, return and lift again, one second payment")
    for item,data in canaries.items():
        assert item.read_bytes()==data
    host=report("Host")
    assert "VISIT_BAD_INTENT_REJECTED" in host and "VISIT_TRAVEL frames=" in host
    for log in run.glob("*.log"):
        contents=log.read_text("utf-8-sig",errors="replace")
        assert not any(value in contents for value in tickets.values()),"credential in log"
        assert not any(term in contents for term in ("Fatal error:","Ensure condition failed","GPU Crashed","LogTemp: Error:")),log.name
    assert "VISIT_RENEW_PASS" in host
    assert host.count("VISIT_JOIN ")==3 and host.count("VISIT_RELEASE ")==3
    assert host.count("VISIT_FRAGMENT_TEST parts=")==3
    assert "VISIT_SHARED_ROOM_PASS" in host and "VISIT_GRANT_PASS" in host
    assert "VISIT_ROOM_ECHO_PASS" in report("Worker")
    assert "VISIT_APPLIANCES_PASS" in report("Guest")
    assert "VISIT_TOOL tool=4 detail=1 stage=2 chips=2 pads=1" in host
    assert "VISIT_TOOL tool=6 detail=2 stage=4 chips=2 pads=2 screws=1" in host
    assert "VISIT_MANUAL_PASS" in host and host.count("VISIT_MAT_ACQUIRED")==2
    for tool,count in [(1,1),(2,4),(3,1),(4,3),(5,1),(6,5),(7,1),(8,1),(10,2)]:
        assert host.count(f"VISIT_TOOL tool={tool} ")==count,(tool,count)
    assert report('Worker').count("VISIT_SCREW_ACK ")==5
    for person,shot in [('Guest','GuestBoard'),('Worker','GuestPad'),('Worker','GuestConnected'),('Worker','GuestLive')]:
        assert v.png_resolution(run/person/('Saved/'+shot+'.png'))==(1280,720),shot
    for action in (1,3,4,5,6,7,15,16,17):
        assert host.count(f"VISIT_COMMIT action={action} ")==1
    assert any(row.endswith("VISIT_DENIED action=1") for row in host.splitlines())
    assert all("LogTemp: Error:" not in report(name) for name in processes)
    if args.impaired:
        losses=[sum(d.lost[i] for d in delays) for i in (0,1)]
        assert len(delays)==7 and min(losses)>0
        print("PASS loopback 30-50 ms per leg, dropped guest/host",*losses)
    print("PASS private entry, host travel, shared order, guest losses and rejoin, host close and loss, payout, isolated saves and two solo restarts")
finally:
    for proc in processes.values():
        if proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=20)
    for delay in delays: delay.close()
