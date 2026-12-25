"""Offline integration test. Two independent programs communicate over inherited
pipes through a deterministic test coordinator. No network, game profile or login.
The guest only sees a public job projection. Only the C++ host runs the simulation.
"""
from pathlib import Path
import subprocess
import sys
import tempfile
import threading

ACTIONS = ("ClaimDesk ClaimBench Release BuyEquipment AddLine Checkout Unpack TakeKit "
           "SetDown Fit Test Lift Pack Print TakeLabel Stick TakeParcel Stage Book Next").split()
KEYS = ("result session revision seat desk bench carrier job cash tools cart unpacked chips "
        "stage score kit dispatch delivered testing countdown invitation").split()


def require(condition, detail):
    if not condition:
        raise RuntimeError(detail)


def decode(line):
    fields = line.split()
    require(len(fields) == len(KEYS), f"bad view {line!r}")
    return {k: (v if k == "result" else float(v) if k == "countdown" else int(v))
            for k, v in zip(KEYS, fields)}


def guest():
    view = None
    sequence = 0
    last = None
    for line in sys.stdin:
        op, _, detail = line.strip().partition(" ")
        if op == "offer":
            # The test driver supplies the intended invitee, never a player ID.
            session, token = map(int, detail.split())
            print(f"join {session} {token}", flush=True)
        elif op == "update":
            view = decode(detail)
            print(f"seen {view['revision']} {view['cash']} {view['chips']} {view['carrier']}", flush=True)
        elif op == "drop":
            # Terminate the guest process with no Leave message.
            return
        elif op == "repeat":
            require(last, "nothing to repeat")
            print(last, flush=True)
        elif op in ACTIONS:
            require(view and view["seat"], "no active seat")
            sequence += 1
            last = (f"peer {view['seat']} {view['session']} {sequence} {view['revision']} "
                    f"{ACTIONS.index(op)} {int(detail or 0)}")
            print(last, flush=True)
        else:
            raise ValueError(op)


def exchange(child, line):
    child.stdin.write(line + "\n")
    child.stdin.flush()
    response = child.stdout.readline().strip()
    require(response, f"{child.pid} closed the pipe at {line}")
    return response


class Visit:
    def __init__(self, folder):
        self.root = Path(folder)
        self.children = []
        self.host = self.launch("owner", [str(Path(__file__).resolve().parents[1] /
                                              "Intermediate/Tests/WorkshopHost.exe")])
        self.peer = None
        self.seq = 0
        self.visits = 0
        self.command("view")

    def launch(self, name, program):
        cwd = self.root / name
        cwd.mkdir()
        child = subprocess.Popen(program, cwd=cwd, stdin=subprocess.PIPE,
                                 stdout=subprocess.PIPE, text=True, encoding="ascii",
                                 creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        self.children.append(child)
        return child

    def close(self):
        for child in self.children:
            if child.poll() is None:
                child.kill()
            child.wait(timeout=5)
            child.stdin.close()
            child.stdout.close()

    def command(self, line, expected="ok", publish=True):
        raw = exchange(self.host, line)
        state = decode(raw)
        require(state["result"] == expected, (line, expected, state))
        self.state = state
        if self.peer and state["seat"] and publish:
            # Refresh both views even when the request lost a contention race.
            ack = exchange(self.peer, "update " + raw.rsplit(" ", 1)[0] + " 0")
            require(ack == "seen {revision} {cash} {chips} {carrier}".format(**state), ack)
        return state

    def check(self, **fields):
        for key, val in fields.items():
            require(self.state[key] == val, (key, val, self.state))

    def owner(self, name, arg=0, expected="ok", publish=True):
        self.seq += 1
        line = "host 0 {session} {seq} {revision} {action} {arg}".format(
            **self.state, seq=self.seq, action=ACTIONS.index(name), arg=arg)
        self.command(line, expected, publish)
        return line

    def friend(self, name, expected="ok"):
        line = exchange(self.peer, name)
        require(line.startswith("peer "), "guest cannot submit host commands")
        self.command(line, expected)
        return line

    def arrive(self):
        self.visits += 1
        self.peer = self.launch(f"guest{self.visits}", [sys.executable, "-I", "-B",
                                                        str(Path(__file__).resolve()), "guest"])
        offered = self.command("invite")
        join = exchange(self.peer, "offer {session} {invitation}".format(**offered))
        require(join.startswith("join "), join)
        self.command(join)
        require(self.state["seat"] > 0, "no guest")
        return join

    def vanish(self):
        seat = self.state["seat"]
        self.peer.stdin.write("drop\n")
        self.peer.stdin.flush()
        require(self.peer.stdout.readline() == "" and self.peer.wait(timeout=5) == 0, "no EOF")
        self.peer = None
        self.command(f"drop {seat}")
        self.check(seat=0)
        return seat

    def tick(self, seconds):
        self.command(f"tick {seconds}")

    def contracts(self):
        v = self.command("invite")
        self.tick(120)
        self.command("join {session} {invitation}".format(**v), "expired")
        self.arrive()
        self.friend("ClaimDesk")
        self.friend("BuyEquipment 0", "denied")
        self.friend("Release")
        self.owner("ClaimDesk")
        for index in range(8):
            self.owner("BuyEquipment", index)
        self.check(cash=540, tools=8)
        self.owner("Release")
        for job, (chips, cost, paid, score) in enumerate([
                (2, 105, 584, 8400), (4, 135, 648, 11200), (4, 512, 796, 18450),
                (6, 556, 980, 20160), (8, 600, 1150, 21010)]):
            self.check(job=job)
            opening = self.state["cash"]
            self.friend("ClaimDesk")
            for part in range(5):
                self.friend(f"AddLine {part}")
            self.friend("Checkout", "denied")
            self.check(cart=cost, cash=opening)
            self.friend("Release")
            self.owner("ClaimDesk")
            checkout = self.owner("Checkout")
            self.command(checkout, "duplicate")
            self.check(cash=opening-cost)
            self.tick(14.5)
            self.friend("Unpack", "invalid")
            self.tick(.5)
            for _ in range(5):
                self.friend("Unpack")
            self.check(unpacked=chips+4)
            self.friend("TakeKit")
            self.owner("TakeKit", expected="busy")
            self.friend("SetDown")
            if job == 1:
                # Two inputs based on the same view. The host wins this race.
                self.owner("Release", publish=False)
                self.friend("ClaimBench", "stale")
                self.owner("ClaimBench")
                self.friend("ClaimBench", "busy")
                self.friend("ClaimDesk")
                self.check(desk=2, bench=1)
                for _ in range(chips+3):
                    self.owner("Fit")
                self.owner("Release")
                self.friend("Release")
                self.owner("ClaimDesk")
                self.friend("ClaimBench")
            else:
                self.friend("ClaimBench")
                self.check(desk=1, bench=2)
                self.friend("Fit")
                pending = self.friend("Fit")
                self.friend("repeat", "duplicate")
                self.check(chips=1)
                if job == 2:
                    old = self.vanish()
                    self.check(chips=1, bench=0, desk=1)
                    self.owner("Release")
                    self.owner("ClaimBench")
                    self.owner("Fit")
                    self.check(chips=2)
                    self.owner("Release")
                    self.owner("ClaimDesk")
                    self.arrive()
                    self.command(pending, "denied")
                    self.command(f"drop {old}", "denied")
                    self.friend("ClaimBench")
                for _ in range(chips-self.state["chips"]+2):
                    self.friend("Fit")
            self.check(stage=4, chips=chips)
            self.friend("Test")
            self.tick(11.75)
            self.friend("Lift", "invalid")
            self.tick(.25)
            self.check(score=score)
            self.friend("Lift")
            self.friend("Release")
            self.friend("Pack")
            self.owner("Print")
            label = self.friend("TakeLabel")
            self.check(carrier=2, dispatch=8)
            self.owner("Stick", expected="denied")
            seat = self.vanish()
            self.check(carrier=1, desk=1, dispatch=8)
            self.owner("Release")
            self.owner("Stick")
            self.owner("Stick", expected="denied")
            self.owner("TakeParcel")
            self.owner("Stage")
            self.owner("ClaimDesk")
            booking = self.owner("Book")
            self.command(booking, "duplicate")
            self.tick(4)
            self.arrive()
            self.command(label, "denied")
            self.command(f"drop {seat}", "denied")
            self.friend("Book", "denied")
            self.tick(5.75)
            self.check(countdown=.25, cash=opening-cost, carrier=0)
            self.tick(.25)
            self.check(cash=paid, dispatch=7)
            self.owner("Book", expected="invalid")
            self.tick(60)
            self.check(cash=paid, testing=1, delivered=0)
            self.owner("Next", expected="invalid")
            self.tick(60)
            self.check(cash=paid, delivered=1)
            print(f"Job {job+1}: {score} points, {opening-cost} before pickup, {paid} paid balance")
            if job < 4:
                self.owner("Next")
            self.owner("Release")
        self.vanish()
        self.command("solo")
        self.check(cash=1150, seat=0, desk=0, bench=0, carrier=0)
        require(all(not list(p.iterdir()) for p in self.root.iterdir()), "unexpected file in a process folder")
        self.host.stdin.write("quit\n")
        self.host.stdin.flush()
        require(self.host.wait(timeout=5) == 0, "host exit")
        print(f"PASS: offline workshop, {self.visits} guest processes, restored host snapshot")


if __name__ == "__main__":
    if sys.argv[1:] == ["guest"]:
        guest()
    else:
        with tempfile.TemporaryDirectory(prefix="visit-") as folder:
            visit = Visit(folder)
            watchdog = threading.Timer(45, visit.close)
            watchdog.start()
            try:
                visit.contracts()
            finally:
                watchdog.cancel()
                watchdog.join()
                visit.close()
