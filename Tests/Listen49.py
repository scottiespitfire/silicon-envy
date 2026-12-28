"""Record isolated game output on the Unreal offline mixer, one process at a time."""
from pathlib import Path
import array
import math
import os
import subprocess
import sys
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import Vectra

ART = ROOT / "Saved/Listen49"
SCENES = {
    "air": ("-VectraAudio -ListenAir54", "VECTRA_LISTEN49_PASS", 34),
    "cast": ("-VectraAudio -ListenCast54", "VECTRA_LISTEN49_PASS", 25),
    "house": ("-VectraAudio -ListenHouse54", "VECTRA_LISTEN49_PASS", 39),
    "jules": ("-VectraStarterTest -VectraFounderTest -VectraNightDrive47 -JulesStudio52 -CastCheck54 -JulesReceipt53", "VECTRA_JULES52_PASS", 15.9),
    "sam": ("-VectraFounderTest -VectraStarterTest -VectraCraftRoute -VectraPower37 -VectraResume38=approval -VectraSam54",
            "QA39 sam_interrupt ok=1", 6.6),
    "room": ("-VectraAudio", "VECTRA_LISTEN49_PASS", 72),
    "street": ("-VectraAudio -ListenStreet", "VECTRA_LISTEN49_PASS", 143),
    "pickup": ("-VectraAudio -ListenPickup", "VECTRA_LISTEN49_PASS", 12),
    "courier": ("-VectraAudio -ListenCourier", "VECTRA_LISTEN49_PASS", 24),
    "board": ("-VectraWalkTest -VectraLocalBoardTest", "VECTRA_LOCAL_BOARD_PASS", 39.5),
    "drop": ("-VectraFounderTest -VectraStarterTest -VectraDrop", "VECTRA_DROP_PASS", 32),
    "yard": ("-VectraWalkTest -VectraOutdoor", "VECTRA_OUTDOOR_PASS", 56),
    "storm": ("-VectraWalkTest -VectraOutdoor -VectraRainRoute", "VECTRA_OUTDOOR_PASS", 56),
    "garage": ("-VectraFounderTest -VectraStarterTest -VectraCraftRoute -VectraPower37 -VectraResume38=approval",
               "QA39 return_to_front_door ok=1", 13),
}


def verify_levels(mix, name):
    # These windows follow the fixed 30 Hz scenes in Listening49.inl.
    def level(start, end):
        rate = mix.getframerate()
        mix.setpos(round(start * rate))
        samples = array.array("h", mix.readframes(round((end - start) * rate)))
        power = sum(x * x for x in samples) / len(samples)
        return 10 * math.log10(max(.01, power) / 32768**2)

    if name == "board":
        # The player closes the board during the request and changes tabs
        # during the thank-you. A "started" log cannot catch either cutoff.
        speech = [level(a,b) for a,b in ((4.7,5.8),(7.1,8.3),(14.1,15.4),(16.3,17.65))]
        if min(speech) < -55:
            raise ValueError(f"Interrupted neighbor request or payment {speech}")
    if name == "air":
        levels = [level(b, e) for b, e in ((.8,4.25),(5.5,9.5),(12,17),(20,25),(27.5,33))]
        if min(levels)<-61 or abs(levels[0]-levels[1])>8:
            raise ValueError(f"Quiet or unbalanced program {levels}")
    if name == "cast":
        levels=[level(b,e) for b,e in ((.55,3.5),(5.2,10.5),(12,14.5),(16.7,19.2),(20,23.2))]
        if min(levels)<-52 or max(levels)-min(levels)>8 or level(4.4,4.65)>-85:
            raise ValueError(f"Voice balance or gap failed {levels}")
    if name == "room":
        for cooler in range(3):
            t = cooler * 8
            idle = level(t + .92, t + 1.94)
            load = level(t + 3, t + 6.9)
            off = level(t + 7.48, t + 7.9)
            if idle < -82 or load < idle + 10 or off > -90:
                raise ValueError(f"Cooler {cooler} idle/load/off dBFS: {idle:.1f}/{load:.1f}/{off:.1f}")
        sofa, closed, opened = level(43.7, 46.8), level(47.5, 49.75), level(50.4, 53.2)
        if sofa < opened + 6 or opened < closed + 5:
            raise ValueError(f"TV sofa/closed/open dBFS: {sofa:.1f}/{closed:.1f}/{opened:.1f}")
    elif name == "pickup":
        if level(5.5, 6.11) > -90:
            raise ValueError("Sound continued through handoff pause")
        scan, payment = level(6.51, 6.69), level(6.84, 7.06)
        if min(scan, payment) < -64:
            raise ValueError(f"Missing handoff tone, scan/payment dBFS: {scan:.1f}/{payment:.1f}")


def record(engine, name):
    flags, success, duration = SCENES[name]
    run = Path(tempfile.mkdtemp(prefix=name + "-", dir=ART))
    print(run.name, flush=True)
    if name in ("garage","sam"):
        slot = run / "Saved/SaveGamesQA/Company1.sav"
        slot.parent.mkdir(parents=True)
        slot.write_bytes(Vectra.verified_stage("Run-wjt4w_vh", "approval"))
    log = run / "Game.log"
    cmd = [
        engine / "Binaries/Win64/UnrealEditor-Cmd.exe", Vectra.PROJECT, "-game",
        "-unattended", "-nosplash", "-NoP4", "-NoLiveCoding", "-NoCrashDialog",
        "-NoTrace", "-DDC=(InstalledEnginePak,Local)", "-NoZenAutoLaunch",
        f"-UserDir={run}", f"-LocalDataCachePath={ROOT / 'DerivedDataCache'}", f"-abslog={log}",
        *Vectra.SOLO_OPTIONS, "-Multiprocess", "-VectraPreset=1", "-VectraScale=3",
        "-d3d12", "-RenderOffscreen", "-windowed", "-ForceRes", "-ResX=1920", "-ResY=1080",
        "-NoScreenMessages", "-NoShaderWorker", "-NonRealtimeAudio", "-VectraListen49",
        "-UseFixedTimeStep", "-fps=30", "-ExecCmds=t.MaxFPS 30", "-forcelogflush", *flags.split(),
    ]
    if name == "board" and os.environ.get("VECTRA_AUDIO_TRACE") == "1":
        cmd.remove("-NoTrace")
        cmd.extend(["-trace=audio,audiomixer,frame,bookmark",f"-tracefile={run/'Audio.utrace'}"])
    if name in ("sam","jules"):
        cmd.remove("-VectraListen49")
    with (run / "console.log").open("wb") as output:
        result = subprocess.run(cmd, cwd=ROOT, env=Vectra.tool_environment(), timeout=280,
                                stdout=output, stderr=subprocess.STDOUT)
    report = log.read_text(encoding="utf-8-sig", errors="replace")
    for line in report.splitlines():
        if any(key in line for key in ("LISTEN49", "CAST54", "house=", "QA39 sam_", "JULES52", "neighborhood=", "Error:", "Fatal error", "Ensure condition")):
            print(line.split("LogTemp: ")[-1][:178])
    if result.returncode or success not in report or any(x in report for x in
        ("LogTemp: Error:", "Fatal error", "Ensure condition", "QA39 return_to_front_door ok=0")):
        raise ValueError("Failed gameplay check")
    if name == "street" and any(f"neighborhood={i} " not in report for i in range(8)):
        raise ValueError("Missed a neighborhood cue")
    if name in ("pickup", "courier", "drop") and report.count("LISTEN49 chime") != (2 if name == "drop" else 1):
        raise ValueError("Wrong number of delivery chimes")
    if name == "house" and report.count("ENV_AUDIO house=")<3:
        raise ValueError("Too few house cues")
    if name == "sam" and any("QA39 sam_"+key+" ok=1" not in report for key in ("customer","voice","reply","interrupt")):
        raise ValueError("Garage hiring check failed")
    if name == "jules" and not any(f"CAST54 follow={n} selected={n}" in report for n in (96,106)):
        raise ValueError("Related reply did not play")
    if name == "jules" and any("CAST54 line="+key+" audible=1" not in report for key in ("JMic","JClock","JLimits","JRemember","JLead")):
        raise ValueError("Missing spoken response")
    if name == "board" and any(report.count("CAST54 line="+k+" audible=1") != 1 for k in ("JuneAsk","JunePaid")):
        raise ValueError("Neighbor voice missing")
    wav = run / "Saved/BouncedWavFiles" / {"sam":"Sam54.wav","jules":"Jules54.wav"}.get(name,"Listen49.wav")
    with wave.open(str(wav), "rb") as mix:
        if (mix.getframerate(), mix.getnchannels(), mix.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Unexpected render format")
        if mix.getnframes() < (duration - .2) * 48000:
            raise ValueError("Truncated recording")
        peak = 0
        while chunk := mix.readframes(48000):
            data = array.array("h", chunk)
            peak = max(peak, max(data), -min(data))
        if not 8 < peak < 32767:
            raise ValueError(f"Silent or clipping mix, peak {peak}")
        verify_levels(mix, name)
    print("PASS", name, "peak", peak, flush=True)


if __name__ == "__main__":
    engine = Vectra.find_engine("5.9", None)
    if not engine or not Vectra.built_module_is_current(engine):
        raise SystemExit("Build the editor first.")
    ART.mkdir(exist_ok=True)
    failed = []
    for scene in sys.argv[1:] or SCENES:
        try:
            record(engine, scene)
        except (OSError, ValueError, wave.Error) as exc:
            print("FAIL", scene, exc, flush=True)
            failed.append(scene)
    if failed:
        raise SystemExit("Failed " + ", ".join(failed))
