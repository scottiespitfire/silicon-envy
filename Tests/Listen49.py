"""Record isolated game output on the Unreal offline mixer, one process at a time."""
from pathlib import Path
import array
import math
import subprocess
import sys
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import Vectra

ART = ROOT / "Saved/Listen49"
SCENES = {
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
    if name == "garage":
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
    with (run / "console.log").open("wb") as output:
        result = subprocess.run(cmd, cwd=ROOT, env=Vectra.tool_environment(), timeout=280,
                                stdout=output, stderr=subprocess.STDOUT)
    report = log.read_text(encoding="utf-8-sig", errors="replace")
    for line in report.splitlines():
        if any(key in line for key in ("LISTEN49", "neighborhood=", "Error:", "Fatal error", "Ensure condition")):
            print(line.split("LogTemp: ")[-1][:178])
    if result.returncode or success not in report or any(x in report for x in
        ("LogTemp: Error:", "Fatal error", "Ensure condition", "QA39 return_to_front_door ok=0")):
        raise ValueError("Failed gameplay check")
    if name == "street" and any(f"neighborhood={i} " not in report for i in range(8)):
        raise ValueError("Missed a neighborhood cue")
    if name in ("pickup", "courier", "drop") and report.count("LISTEN49 chime") != (2 if name == "drop" else 1):
        raise ValueError("Wrong number of delivery chimes")
    wav = run / "Saved/BouncedWavFiles/Listen49.wav"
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
