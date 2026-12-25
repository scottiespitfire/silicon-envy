"""Private offline Unreal regression for the apartment and bench mix.
Run with python -B Tools/CheckApartmentMix.py from VectraReal (NumPy required).
Builds and records in a fresh ignored Saved folder. No live module, saves or system audio.
"""

import argparse
from pathlib import Path
import shutil
import subprocess as sp
import sys
import tempfile
import wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BRANCH = ROOT/"Tests/ApartmentMixCheck.inl"
SOURCE = Path("Source/Vectra/WorkshopSoundCheck.cpp")
ANCHOR = '    if (FParse::Param(FCommandLine::Get(),TEXT("VectraRadioMix")))'
BANK = Path("Saved/AudioSource/Hardware.pcm")


def has_plants(project):
    # Stock 0.21.10 predates the spatial planter and desk API.
    header = (project/SOURCE.with_name("WorkshopAudio.h")).read_text(encoding="utf-8")
    hooks = ["PlayPlanter(" in header, "PlayDeskSettle(" in header]
    if any(hooks) and not all(hooks):
        raise RuntimeError("Incomplete spatial plant API in this snapshot.")
    return all(hooks)


def has_heat(project):
    return has_plants(project) and (project/SOURCE.with_name("BenchHeatAudio.h")).is_file()


def harness(project=ROOT):
    text = (project/SOURCE).read_text(encoding="utf-8")
    if text.count(ANCHOR) != 1 or "VectraApartmentReview" in text:
        raise RuntimeError("Review the non-shipping audio entry point before inserting the test.")
    code = BRANCH.read_text(encoding="utf-8").rstrip()
    if has_heat(project):
        anchor = '#include "VectraLab.h"'
        if text.count(anchor) != 1:
            raise RuntimeError("Review the sound check includes.")
        text = text.replace(anchor, anchor+'\n#include "BenchHeatAudio.h"')
    fixture = (f"#define VECTRA_REVIEW_PLANTS {int(has_plants(project))}\n"
               f"#define VECTRA_REVIEW_HEAT {int(has_heat(project))}\n{code}\n"
               "#undef VECTRA_REVIEW_HEAT\n#undef VECTRA_REVIEW_PLANTS\n")
    return text.replace(ANCHOR, fixture + ANCHOR)


def build(fallback):
    (ROOT/"Saved").mkdir(exist_ok=True)
    project = Path(tempfile.mkdtemp(prefix="AudioQA-", dir=ROOT/"Saved"))
    print("Isolated editor", project, flush=True)
    for folder in ("Source", "Config", "Content", "Build"):
        shutil.copytree(ROOT/folder, project/folder)
    for item in [Path("Vectra.uproject"), Path("Tools/Vectra.py"), Path("Tools/Blender/FanGeometry.inl")]:
        (project/item.parent).mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT/item, project/item)
    (project/"Saved").mkdir()
    if not fallback:
        (project/BANK.parent).mkdir(parents=True)
        shutil.copy2(ROOT/BANK, project/BANK)
    (project/SOURCE).write_text(harness(project), encoding="utf-8")
    sp.run([sys.executable, "-I", "-B", "Tools/Vectra.py", "build", "--workspace"],
           cwd=project, check=True, creationflags=sp.CREATE_NO_WINDOW)
    return project


def render(project, fallback):
    sys.path.insert(0, str(project/"Tools"))
    import Vectra as v
    base = v.find_engine("5.9", None)
    if not base or not v.built_module_is_current(base):
        raise RuntimeError("Build this isolated editor first.")
    profile = Path(tempfile.mkdtemp(prefix="Mix-", dir=project/"Saved"))
    log = profile/"run.log"
    print("Private review", profile, flush=True)
    cmd = [
        base/"Binaries/Win64/UnrealEditor-Cmd.exe", v.PROJECT, "-game", "-unattended",
        "-nosplash", "-NoP4", "-NoLiveCoding", "-NoCrashDialog", "-NoTrace",
        "-DDC=(InstalledEnginePak,Local)", "-NoZenAutoLaunch", f"-UserDir={profile}",
        f"-LocalDataCachePath={v.ROOT/'DerivedDataCache'}", f"-abslog={log}", *v.SOLO_OPTIONS,
        "-Multiprocess", "-VectraPreset=1", "-VectraScale=3", "-NonRealtimeAudio", "-VectraAudio",
        "-VectraApartmentReview", "-d3d12", "-RenderOffscreen", "-windowed", "-ForceRes",
        "-ResX=1280", "-ResY=720", "-NoShaderWorker", "-UseFixedTimeStep", "-fps=30",
        "-ExecCmds=t.MaxFPS 30",
    ]
    if fallback:
        cmd.append("-NoHardwareAudio")
    env = v.tool_environment()
    env.update(TEMP=str(profile), TMP=str(profile))
    with (profile/"console.txt").open("wb") as out:
        sp.run(cmd, env=env, stdout=out, stderr=sp.STDOUT, cwd=v.ROOT, timeout=180,
               creationflags=sp.CREATE_NO_WINDOW, check=True)
    report = log.read_text(encoding="utf-8", errors="replace")
    for fault in ("Ensure condition failed", "LogTemp: Error:", "Workshop audio bank missing",
                  "Rooms.pcm missing or corrupt", "Missing or invalid private hardware bank"):
        if fault in report:
            raise RuntimeError(f"{fault} in {log}")
    for marker in ["VECTRA_APARTMENT_REVIEW_PASS", "VECTRA_ROOM_TAKES 69"]:
        if marker not in report:
            raise RuntimeError(f"Missing {marker} in {log}")
    if ("Private hardware bank ready (39 takes, 48000 Hz)" in report) == fallback:
        raise RuntimeError(f"Unexpected hardware bank state in {log}")
    return profile/"Saved/BouncedWavFiles/ApartmentReview.wav"


# Windows in seconds, relative to the start of the recording. Include the
# driver's travel and delayed paste release. Guard space between adjacent cues.
WINDOWS = {
    "tin lift": (.435, .995), "tin return": (1.14, 1.64), "bowl": (1.84, 2.48),
    "apple": (2.84, 3.56), "juice": (3.76, 4.50), "can fill": (4.84, 6.81),
    "can down": (7.04, 7.52), "mug": (7.74, 9.85), "pan": (10.04, 12.51),
    "tank": (12.74, 14.84), "second apple": (15.04, 15.77), "second juice": (15.84, 16.66),
    **{f"seat {i+1}": (16.94+.7*i, 17.51+.7*i) for i in range(5)},
    "pad": (20.63, 20.83), "assisted paste release": (22.09, 22.33),
    "driver": (22.54, 23.20), "reverse": (23.34, 24.03), "pack": (24.14, 24.91),
    "print": (25.22, 26.82), "peel": (26.84, 27.52), "seal": (27.64, 28.61),
    "half print": (28.82, 30.42), "restored lift": (32.235, 32.795),
    "overlap": (33.00, 35.30),
}

TOOLS = ("tower", "mat", "drivers", "paste tube", "iron", "heat gun")
PLACEMENTS = ["bench install", "printer install"] + [
    f"{tool} {action}" for tool in TOOLS for action in ("place", "move")]
SPATIAL = {name: (37.40+.60*i, i % 2) for i, name in enumerate(PLACEMENTS)}
PLANTS = {"pot": (51.65, 0), "basil": (52.25, 1), "desk": (52.85, 0),
          "water right": (53.45, 1), "water left": (55.20, 0)}
EXTENDED = {
    "manual paste release": (36.79, 36.89),
    "bell high": (45.83, 46.03), "bell low": (46.13, 46.35),
    **{f"memory {i+1}": (48.14+.50*i, 48.60+.50*i) for i in range(4)},
    "remove fan": (50.24, 50.77), "remove cooler": (50.84, 51.37),
}


def rms_db(samples):
    return 10*np.log10(max(1.e-12, np.mean(samples**2)))


def read_pcm(path):
    with wave.open(str(path), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Expected 48 kHz stereo PCM16.")
        return np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2").reshape(-1, 2)/32768.


def similarity(a, b):
    # Align the two mono downmixes across mixer block boundaries. Reject
    # effectively identical repeats without demanding a particular pitch.
    x, y = a.mean(axis=1), b.mean(axis=1)
    size = len(x)+len(y)-1
    cross = np.fft.rfft(x, size)*np.conj(np.fft.rfft(y, size))
    energy = np.sqrt(np.sum(x*x)*np.sum(y*y))
    return np.max(np.abs(np.fft.irfft(cross, size)))/max(energy, 1.e-12)


def verify(samples, expected):
    if abs(len(samples)/48000 - expected) > .14:
        raise ValueError(f"Unexpected recording length, expected {expected:g} s.")
    peak = np.max(np.abs(samples))
    if peak >= 32767/32768:
        raise ValueError("Clipping risk.")
    def cut(start, stop):
        return samples[round(start*48000):round(stop*48000)]
    windows = WINDOWS.copy()
    spatial = {}
    quiet = [(.1, .35), (.88, 1.07), (2.57, 2.75), (6.88, 6.99),
             (30.51, 32.18), (35.68, 36.10)]
    if expected >= 52:
        windows.update(EXTENDED)
        spatial.update(SPATIAL)
        quiet.extend([(37.04, 37.30), (46.82, 48.08), (51.45, 51.56)])
    if expected >= 57:
        spatial.update(PLANTS)
        quiet.extend([(53.54, 53.79), (55.29, 55.54), (56.75, 57.22)])
    if expected >= 85:
        windows.update({"apple 3": (62.34, 63.), "apple 4": (63.09, 63.75),
                        "apple return": (63.84, 64.50), "can 2": (64.64, 66.61),
                        "can 3": (66.84, 68.81)})
        for name, start, step, span in (("toast", 69.10, 2., .72), ("water sip", 75.05, .90, .78),
                                        ("espresso", 77.85, 1.95, 1.68), ("shutter", 83.70, .50, .36)):
            for i in range(3):
                t = start+step*i
                windows[f"{name} {i+1}"] = t-.06, t+span
        quiet.extend([(62.09,62.29), (68.89,69.), (84.15,84.18), (85.17,85.42)])
    if expected >= 62:
        # Stop the heat gun at 1.2 seconds for 0.8 seconds. Real silence
        # during the pause and a complete cooldown rule out a hidden restart.
        spatial.update({"preheat": (57.65, 1), "resumed heat": (59.55, 1),
                        "reflow": (60.26, 1), "cooldown": (60.89, 1)})
        quiet.extend([(58.82, 59.30), (61.72, 62.04)])
    for name, (t, side) in spatial.items():
        windows[name] = (t+.62, t+1.08) if name.startswith("water ") else (t-.06, t+.47)
        contact = cut(*windows[name])
        if rms_db(contact[:, side]) < rms_db(contact[:, 1-side])+6:
            raise ValueError(f"{name} missing or on wrong side.")
    levels = {name: rms_db(cut(*pair)) for name, pair in windows.items()}
    for name, value in levels.items():
        if not -65 < value < -18:
            raise ValueError(f"{name} missing or unexpectedly loud ({value:.1f} dBFS)")
        if name not in spatial and min(rms_db(channel) for channel in cut(*windows[name]).T) < -68:
            raise ValueError(f"{name} missing on one channel.")
    if spatial:
        if expected >= 85:
            # Compare every pair including non-neighbours. A new level or
            # a few milliseconds of delay must not pass as a new performance.
            groups = [["apple", "second apple", "apple 3", "apple 4"],
                      ["water right", "water left"], ["can fill", "can 2", "can 3"]]
            groups += [[f"{name} {i}" for i in range(1, 4)]
                       for name in ("toast", "water sip", "espresso", "shutter")]
            for group in groups:
                volume = [levels[key] for key in group]
                if max(volume)-min(volume) > 5:
                    raise ValueError(f"Level jump across {group[0]} performances.")
                for i, name in enumerate(group):
                    for other in group[:i]:
                        pair = similarity(cut(*windows[name]), cut(*windows[other]))
                        if pair > .90:
                            raise ValueError(f"Repeating {name} and {other} ({pair:.3f}).")
        # Four consecutive memory chips should produce four gestures. Compare
        # downmixes after alignment so gain alone cannot disguise a duplicate.
        for i in range(1, 5):
            for j in range(i+1, 5):
                if similarity(cut(*windows[f"memory {i}"]), cut(*windows[f"memory {j}"])) > .995:
                    raise ValueError(f"Repeated memory contact {i} and {j}.")
        if expected >= 62:
            # Require a rise through the hot phase, then a complete tail.
            # A voice that is stopped instead of paused can otherwise leave
            # a valid early onset and silence in all the right places.
            if levels["reflow"] < max(levels["preheat"], levels["cooldown"])+1:
                raise ValueError("Heat gun lost the reflow envelope.")
            if rms_db(cut(61.12, 61.24)) < -63:
                raise ValueError("Heat gun ended before cooldown.")
        # The first strike decays through the second one's window.
        if abs(levels["bell low"]-levels["bell high"]) > 5:
            raise ValueError("Missing or unbalanced delivery bell strike.")
        # The second MGW syringe take still has a quiet tail here. Its RMS
        # alone is insufficient evidence of the separate manual release.
        if max(rms_db(cut(t, t+.012)) for t in np.arange(36.791, 36.869, .003)) < -55:
            raise ValueError("Missing manual paste release attack.")
        for tool in TOOLS:
            change = levels[f"{tool} move"] - levels[f"{tool} place"]
            if not -9 < change < -2:
                raise ValueError(f"{tool} relocation gain {change:+.1f} dB")
    # A single onset should not pass for a sustained stream, motor or overlap.
    for start, count in ((4.90, 8), (7.80, 9), (10.10, 10), (12.80, 9),
                         (25.30, 6), (28.90, 6), (33., 11)):
        for i in range(count):
            t = start+.2*i
            if rms_db(cut(t, t+.2)) < -65:
                raise ValueError(f"Dropout at {t:.2f} s")
    for name, t, repeat, span in (("apple", 2.90, 15.10, .46), ("juice", 3.80, 15.90, .63)):
        score = similarity(cut(t-.06, t+span+.06), cut(repeat-.06, repeat+span+.06))
        if score > .995:
            raise ValueError(f"Identical repeated {name} ({score:.4f})")
    # A hardware liner can still be playing when the pad lands. Require a
    # separate impact near 190 ms with a clear attack over both shoulders.
    hit = cut(20.65, 20.73)
    frame = int(np.argmax(np.max(np.abs(hit), axis=1)))
    t = 20.65 + frame/48000
    shoulders = max(rms_db(cut(t-.031, t-.014)), rms_db(cut(t+.014, t+.031)))
    if rms_db(cut(t-.005, t+.006)) < shoulders+4:
        raise ValueError("Missing distinct thermal pad impact.")
    for a, b in quiet:
        if max(rms_db(channel) for channel in cut(a, b).T) > -80:
            raise ValueError(f"Unexpected sound at {a:.2f} to {b:.2f} s")
    gain = levels["half print"] - levels["print"]
    if abs(gain + 6.02) > .6 or abs(levels["tin lift"] - levels["restored lift"]) > 2:
        raise ValueError("Effects gain or restore failed.")
    # A broad guard against the old sustained Tin hiss. A valid peak alone
    # cannot distinguish it from the new damped shelf contact.
    tin = cut(*WINDOWS["tin lift"])
    power = np.abs(np.fft.rfft(tin*np.hanning(len(tin))[:, None], axis=0))**2
    high = 100*power[np.fft.rfftfreq(len(tin), 1/48000) >= 5000].sum()/power.sum()
    if high >= 25:
        raise ValueError(f"Check tin hiss ({high:.1f}% of energy above 5 kHz).")
    print("Stereo RMS dBFS", {key: round(float(v), 1) for key, v in levels.items()})
    print(f"PASS | {len(levels)} windows | peak {20*np.log10(peak):.1f} dBFS | "
          f"half gain {gain:+.2f} dB | tin above 5 kHz {high:.2f}%")
    print("Manual checks remain for gameplay dispatch, master mute, animation timing and listening.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--wav", type=Path, help="Check a previous private capture, waveform only.")
    mode.add_argument("--fallback", action="store_true", help="Build without the hardware bank.")
    args = parser.parse_args()
    if args.wav:
        recording = args.wav
        with wave.open(str(recording), "rb") as wav:
            duration = wav.getnframes()/wav.getframerate()
        expected = min((36.3, 52., 57.4, 62.2, 85.5), key=lambda t: abs(duration-t))
        print(f"Archived waveform only ({expected:g} s). No current build or bank validation.")
    else:
        project = build(args.fallback)
        expected = 85.5 if has_heat(project) else 57.4 if has_plants(project) else 52.
        recording = render(project, args.fallback)
    print("Local only", recording)
    verify(read_pcm(recording), expected)
