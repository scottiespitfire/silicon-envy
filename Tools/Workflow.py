"""Run the solo route serially with --run, or verify existing local evidence."""
from contextlib import redirect_stdout
import argparse
import io
import wave
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Acceptance
from Acceptance import require, single, SIZES
import Vectra

ROOT = Vectra.ROOT
REPLAYS = [(name, name, SIZES[0]) for name in Vectra.STAGES38] + [
    (name+"4k", name, SIZES[1]) for name in ("mat", "tim", "approval", "offers", "tuned")
]
ENGINEERING39 = {
    "fault": ("sensor_only relay_help hold_probe resume_probe bad_bank", "BadBank"),
    "approval": ("reply history installation photo_only both_extras frame_study award_reloaded collection service first_path design_link patent capital_locked graduate qualifier hire garage aisle staff_desk home stock_quote delegated line_reload owner_release dispatch paid_once market pair_terms path_link cart_blocked style_saved cart_open save_escape refit stock_visible wage_quote assembly_live test_live style_reload return_claim return_pick return_inspect return_fixed", "EliReply EliSetup EliWall"),
    "offers": ("new_bids enthusiast declined contact", "Buyers"),
    "tuned": ("thermal memory fan_uv stress comparison restore_profile", "Thermal Memory FanCurve Stress"),
}


MANUAL46 = ("stationary cancelled half_sweep reverse_sweep tray_to_board tray_to_board tray_to_board "
            "undo_protected wand_parked undo_one_chip tray_to_board zoom_rotate miss first_manual first_released "
            "middle_manual middle_released last_green_held held_over_empty last_burn_held released_damage "
            "isolate_last rework_manual clean_rework").split()


def verify_pointer46(label, log):
    markers = re.findall(r"QA38 manual46 (\w+) ok=(\d+)\b", log)
    require(markers == [(key, "1") for key in MANUAL46] and log.count("VECTRA_MANUAL46_PASS") == 1,
            f"{label} incomplete manual bench route {markers}")


def stroke(log):
    rows = re.findall(r"QA38 input phase=(\d+) x=([\d.]+) y=([\d.]+) held=(\d) viewport=(\d) coverage=([\d.]+)$",
                      log, re.MULTILINE)
    require([int(r[0]) for r in rows] == [4, 0, 1, 2, 2, 2, 2, 2, 3, 0, 5], "incomplete zoom and drag")
    require([int(r[3]) for r in rows] == [0, 0] + [1]*6 + [0]*3 and
            all(r[4] == "1" for r in rows[3:8]) and rows[9][4] == "0", "wrong button state")
    y = [float(r[2]) for r in rows]
    cov = [float(r[5]) for r in rows]
    require(all(y[i] > y[i+1] for i in range(2, 7)) and y[9] > y[8] and
            cov[:3] == [0.]*3 and all(cov[i] < cov[i+1] for i in range(2, 8)) and
            cov[8] == cov[9] == cov[10] <= 1., "missing drag or painting after release")
    summary = single(log, r"QA38 stroke ok=1 initial=([\d.]+) final=([\d.]+) released=([\d.]+) zoom=1\.00$", "stroke")
    require(tuple(map(float, summary)) == (cov[3], cov[8], cov[9]), "stroke summary mismatch")
    return f"{cov[3]:.3%} to {cov[8]:.3%}, steady after release"


def recording(folder):
    text = (folder / "power10.txt").read_text(encoding="utf-8-sig")
    return single(text, r"^Checkpoint run (Run-[\w-]+)$", "recording")


def verify_engineering(label, name, log):
    actions, frames = ENGINEERING39[name]
    markers = re.findall(r"QA39 (\w+) ok=(\d+)\b", log)
    require(log.count("QA39 ") == len(markers) and markers == [(key, "1") for key in actions.split()],
            f"{label} unexpected actions {markers}")
    return frames


def replays(folder):
    source = recording(folder)
    seen = {source}
    for label, name, size in REPLAYS:
        summary = label + ".txt"
        path, log = Acceptance.verify(folder, summary, size, stage=name)
        require(path.parent.name not in seen, f"{label} reused a profile")
        seen.add(path.parent.name)
        saved = path.parent / "Saved"
        data = Vectra.verified_stage(source, name)
        digest = hashlib.sha256(data).hexdigest()
        text = (folder / summary).read_text(encoding="utf-8-sig")
        require(single(text, r"^Checkpoint source (.*)$", label) == f"{source} {name} {digest}",
                f"{label} wrong checkpoint source")
        slot = saved / "SaveGamesQA/Company1.sav"
        require(slot.resolve() == slot and slot.stat().st_size == len(data) and slot.read_bytes() == data,
                f"{label} different restored bytes")
        shot = saved / "Restored38.png"
        require(shot.resolve() == shot and Vectra.png_resolution(shot) == tuple(map(int, size.split("x"))),
                f"{label} missing restore capture")
        if name in ENGINEERING39:
            frames = verify_engineering(label, name, log)
            for tag in frames.split():
                frame = saved / (tag + "39.png")
                require(frame.resolve() == frame and Vectra.png_resolution(frame) == tuple(map(int, size.split("x"))),
                        f"{label} missing or incorrectly sized {tag}")
        if name=="mat":
            verify_pointer46(label,log)
        if name=="fault":
            for shot in ("Symptom46", "Advice46"):
                image=saved/(shot+".png")
                require(image.resolve()==image and Vectra.png_resolution(image)==tuple(map(int,size.split("x"))),
                        f"{label} missing or incorrectly sized {shot}")
        if name=="approval":
            for shot in ("PhotoOnly46","Service41","FirstPath45","Research42","Expansion43","Fixture43","Lease44","Garage44","Team44","Factory45","Revenue45","Valuation45","Path45","Setup45","Inventory45","Work45","Probe45","Return45"):
                image=saved/(shot+".png")
                require(image.resolve()==image and Vectra.png_resolution(image)==tuple(map(int,size.split("x"))),
                        f"{label} missing or incorrectly sized {shot}")
        if name == "power":
            require("QA41 exposed=1 confirm=1 cash=461 ok=1" in log and "QA41 replaced=1 cash=443" in log,
                    "no verified regulator quote and repair")
        if name == "tim":
            print(size, stroke(log), flush=True)
            motion = subprocess.run([sys.executable, "-I", "-B", str(ROOT / "Tools/MotionCheck.py"),
                                     str(saved), "--size", size])
            require(motion.returncode == 0, f"{label} motion requires review")
    print(f"{len(Vectra.STAGES38)} sealed checkpoints | {len(REPLAYS)} fresh Unreal restores PASS")


EXTRAS = {"arrival": ("movingday", "workfirst"), "saves": ("savewrite", "saveread"), "audio": ("audio",)}


def validate_rejections(log, profile):
    # CompanySaveCheck deliberately tries invalid slots, malformed saves and a
    # conflicting v3 archive. Allow only that exact fixture before its pass marker.
    before, marker, after = log.partition("VECTRA_SAVE_FILES_PASS")
    require(marker and ": Error:" not in after and
            not re.search(r"Fatal error|Ensure condition failed|VECTRA_\w+_FAIL", before),
            "missing or failed save fixture")
    errors = [s.split("LogTemp: Error: VectraSave: ")[-1] for s in before.splitlines() if ": Error:" in s]
    prefix = (profile / "Saved/SaveGamesQA").as_posix()
    expected = ["Invalid slot index -1", "Invalid slot index 3",
                f"ArchiveLegacy failed for '{prefix}/Company3.sav.v3'"]
    for item in expected:
        require(errors.count(item) == 1, f"unexpected save rejection count for {item}")
        errors.remove(item)
    require(len(errors) == 110 and all(any(s.startswith(f"Valid(Save) failed for '{prefix}/Company{i}.sav' (")
                for i in (2, 3)) for s in errors), "unexpected save rejection")


def check_mix(folder, text, archive):
    relative = Path("Saved/BouncedWavFiles/WorkshopMix.wav")
    source = ROOT / "Saved/AudioProfile" / relative
    local = folder / relative
    require(local.resolve() == local and source.resolve() == source, "redirected audio")
    if archive:
        local.parent.mkdir(parents=True, exist_ok=True)
        require(0 < source.stat().st_size < 9000000, "wrong audio length")
        with local.open("xb") as out:
            out.write(source.read_bytes())
    require(0 < local.stat().st_size < 9000000, "wrong archived audio length")
    buf = io.StringIO()
    with redirect_stdout(buf):
        # Pre-R1 archives did not capture a separate outdoor recording.
        steps = local.with_name("Footsteps40.wav")
        if archive or steps.exists() or "Wood steps: peak" in text:
            require(steps.resolve()==steps, "redirected footstep evidence")
            if archive:
                raw = source.with_name(steps.name)
                require(raw.resolve()==raw and 0<raw.stat().st_size<3100000, "invalid footstep capture")
                with steps.open("xb") as out:
                    out.write(raw.read_bytes())
            require(0<steps.stat().st_size<3100000, "wrong archived footsteps")
            Vectra.verify_steps40(folder)
        Vectra.verify_mix(folder)
    require(text.splitlines()[1:-1] == buf.getvalue().replace(str(local), str(source)).splitlines(),
            "audio readings differ from the recording")


def check_extras(folder, archive=False):
    saves = set()
    for check, modes in EXTRAS.items():
        text = (folder / f"check-{check}.txt").read_text(encoding="utf-8-sig").strip()
        passes = re.findall(r"^PASS - VECTRA (\w+) test\. See (.+)$", text, re.MULTILINE)
        require(tuple(mode for mode, path in passes) == modes and text.endswith(passes[-1][1])
                and not re.search(r"^(?:FAIL|ERROR)\b", text, re.MULTILINE), f"{check} incomplete")
        if check == "audio":
            check_mix(folder, text, archive)
        for mode, path in passes:
            source = Path(path)
            name = "Vectra" + mode.capitalize() + ".log"
            expected = ROOT / "Saved/Logs" / name
            if check == "arrival":
                require(re.fullmatch(r"Run-[\w-]+", source.parent.name), "invalid arrival profile")
                expected = ROOT / "Saved/ArrivalTests" / source.parent.name / name
            require(source == expected and source.resolve() == source, "unexpected log location")
            # Save tests and audio reuse log names. Keep this batch reproducible after later runs.
            copy = folder / name
            if check != "arrival":
                require(copy.resolve() == copy, "redirected archive")
                if archive:
                    with copy.open("xb") as out:
                        out.write(source.read_bytes())
                source = copy
            log = source.read_text(encoding="utf-8-sig").strip()
            marker = "VECTRA_" + mode.upper() + "_PASS"
            if check == "arrival":
                index = int(mode == "workfirst")
                marker = f"VECTRA_ARRIVAL_PASS workFirst={index}"
                require(f"VECTRA_FOUNDER_ROUTE_PASS quick={index}" in log, "missing founder route")
            if check == "saves":
                profile = Acceptance.launch_path(single(log, r"^LogInit: Command Line: (.+)$", "save launch"), "UserDir")
                require(profile.parent == ROOT / "Saved/SaveTests" and profile.name.startswith("Run-"),
                        "unrecognized save profile")
                saves.add(profile)
                if mode == "savewrite":
                    validate_rejections(log, profile)
                    log = "\n".join(s for s in log.splitlines() if ": Error:" not in s)
            require(log.count("LogTemp: Display: " + marker) == 1 and re.search(r"Log file closed, [^\n]+$", log)
                    and not re.search(r"Fatal error|Ensure condition failed|: Error:|VECTRA_\w+_FAIL", log),
                    f"{mode} UE evidence incomplete")
    require(len(saves) == 1, "save and reload profiles differ")
    print("Both arrival routes, isolated save/reload and audio PASS")


def run(folder):
    def launch(label, mode, *args):
        print(label, flush=True)
        env = os.environ.copy()
        env.pop("VECTRA_POWER37", None)
        env.pop("VECTRA_MANUAL46", None)
        if label in ("mat", "mat4k"):
            env["VECTRA_MANUAL46"] = "1"
        if label == "power11":
            env["VECTRA_POWER37"] = "1"
        target = folder / (label + ".txt")
        with target.open("xb") as out:
            proc = subprocess.run([sys.executable, "-I", "-B", "Tools/Vectra.py", mode,
                                   "--workspace", "--no-build", "--preset", "quality", *args],
                                  cwd=ROOT, env=env, stdout=out, stderr=subprocess.STDOUT)
        require(proc.returncode == 0, f"check {target}")
    launch("power10", "craft", "--record-stages", "--res", SIZES[0])
    source = recording(folder)
    for label, name, size in REPLAYS:
        launch(label, "craft", "--resume-stage", name, "--stage-run", source, "--res", size)
    launch("power11", "craft", "--uhd")
    launch("perf2", "monitorprofile", "--uhd")
    launch("live", "glassprofile", "--uhd")
    for mode in ("arrival", "saves", "audio"):
        launch("check-" + mode, mode)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("folder", nargs="?", type=Path)
    action.add_argument("--run", action="store_true", help="Use an already built, frozen workspace")
    parser.add_argument("--strict-fps", action="store_true")
    parser.add_argument("--legacy-projection", action="store_true", help="inspect pre-0.21.47 archives without a live widget result")
    args = parser.parse_args()
    if args.run and args.legacy_projection:
        parser.error("new runs require the live Relay screen")
    try:
        if args.run:
            folder = Path(tempfile.mkdtemp(prefix="Workflow-", dir=ROOT / "Saved")).resolve()
            print(folder, flush=True)
            run(folder)
        else:
            folder = args.folder.resolve()
        require(folder.parent == (ROOT / "Saved").resolve(), "expected local Saved/<batch>")
        if args.legacy_projection:
            require(not (folder / "live.txt").exists(), "cannot skip an existing live screen result")
            print("Legacy reference only | live widget performance unverified")
        live = [] if args.legacy_projection else ["--live", "live.txt"]
        result = Acceptance.main([str(folder), *live] + (["--strict-fps"] if args.strict_fps else []))
        if result == 2:
            return result
        replays(folder)
        check_extras(folder, archive=args.run)
        return result
    except (ValueError, RuntimeError, OSError, EOFError, wave.Error, AssertionError) as exc:
        print("Incomplete QA |", exc, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
