"""Read-only acceptance report for the POWER37 route and native 4K monitor capture."""
import argparse
from contextlib import redirect_stdout
import csv
from io import StringIO
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from Vectra import report_performance


# A count alone misses a repeated check replacing a skipped one. The five
# consecutive Nora_fit checks cover the empty board and each memory chip.
ROUTE = """
seed_M02 cold_running cold_timed reset_keeps_fault walk_away cold_clock_skip
disk_fault reopen_company restored_defect unplug cooler_off isolate_M02
reheated_M02 restored_prep repair_needs_retest Eli_pin Eli_shipped Nora_referral
Nora_accepted Nora_cart Nora_checkout Nora_stored Nora_empty_mat
Nora_fit Nora_fit Nora_fit Nora_fit Nora_fit Nora_joints Nora_pads Nora_prep
Nora_four_screws partial_lead_denied Nora_power Nora_stock Nora_pin_and_sliders
Nora_hairpin Nora_repeat_started Nora_paid_once Nora_same_board keyboard_draft_only
pin_reload remap_disconnect broken_seal_save two_joints picked_second first_still_bad
both_fixed rework_reload pads_refit zoom_paint spill_saved no_tape_over_spill
swab_spill refresh_compound missed_liner peel_tab
""".split()
CHECK = re.compile(r"LogTemp: Display: POWER37 (\w+) ok=1 t=\d+\.\d+ (.+)$")
SIZES = ("1920x1080", "3840x2160")


# State transitions shared by power10 and power11. A field stays unchanged
# until its next transition. Do not pin the machine clock or UE frame number.
TRANSITIONS = {
    "seed_M02": dict(view=3, job=0, fit=4, chips=2, prep=3, screws=4, riser=0, rig=1, serial=0, cash=461),
    "cold_running": dict(serial=1),
    "walk_away": dict(view=2, serial=2),
    "unplug": dict(view=1, rig=0),
    "cooler_off": dict(fit=2, prep=2, screws=0),
    "isolate_M02": dict(prep=0),
    "reheated_M02": dict(prep=1),
    "restored_prep": dict(prep=3),
    "repair_needs_retest": dict(view=3, fit=4, screws=4, rig=1),
    "Eli_pin": dict(serial=3),
    "Eli_shipped": dict(view=2, rig=0, cash=648),
    "Nora_referral": dict(view=0),
    "Nora_accepted": dict(job=1, fit=0, chips=0, prep=0, screws=0),
    "Nora_checkout": dict(cash=513),
    "Nora_stored": dict(view=2),
    "Nora_empty_mat": dict(view=1),
    "Nora_joints": dict(prep=1),
    "Nora_pads": dict(prep=2),
    "Nora_prep": dict(prep=3),
    "Nora_four_screws": dict(fit=4, screws=4),
    "partial_lead_denied": dict(riser=1),
    "Nora_power": dict(view=3, riser=0, rig=1, serial=4),
    "Nora_hairpin": dict(serial=5, cash=538),  # $25 once, unchanged after repeat and reload
    "Nora_repeat_started": dict(serial=6),
    "pin_reload": dict(view=2),
    "remap_disconnect": dict(view=1, rig=0),
    "broken_seal_save": dict(screws=0),
    "two_joints": dict(fit=2, prep=2),
    "picked_second": dict(prep=0),
    "first_still_bad": dict(prep=1),
    "rework_reload": dict(view=2),
    "pads_refit": dict(view=1, prep=2),
    "refresh_compound": dict(prep=3),
    "missed_liner": dict(fit=3),
    "peel_tab": dict(fit=2),
}


def expected_checks():
    state = {}
    fitted = 0
    for name in ROUTE:
        state.update(TRANSITIONS.get(name, {}))
        if name == "Nora_fit":
            state.update(fit=2 if fitted == 4 else 1, chips=fitted)
            fitted += 1
        yield name, " ".join(f"{key}={value}" for key, value in state.items())


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def single(text, pattern, label):
    matches = re.findall(pattern, text, re.MULTILINE)
    require(len(matches) == 1, f"expected one {label}, found {len(matches)}")
    return matches[0]


def launch_path(command, flag):
    # UE quotes a path only when Windows needs it (e.g. "Nivida game").
    # Match a whole argument and reject duplicate or unbalanced tokens.
    prefix = r"(?i)(?:^|\s)-" + re.escape(flag) + "="
    require(len(re.findall(prefix, command)) == 1, f"expected one -{flag} path")
    token = single(command, prefix + r'("[^"]+"|[^\s"]+)(?=\s|$)', flag)
    return Path(token.strip('"'))


def verify_route(log):
    checks = []
    for line in log.splitlines():
        if "POWER37 " not in line:
            continue
        if re.search(r"POWER37 (?:brush zoom=|swab=)", line) and "ok=" not in line:
            continue  # Brush telemetry is not a test result.
        match = CHECK.search(line)
        require(match, "failed or malformed POWER37 check")
        checks.append(match.groups())
    require([name for name, _ in checks] == ROUTE,
            f"expected the 57 ordered POWER37 checks, found {len(checks)} with a mismatch")
    for (_, fields), (name, expected) in zip(checks, expected_checks()):
        require(fields == expected, f"POWER37 {name} state mismatch, expected {expected}, got {fields}")


def verify_capture(profile, log, lines):
    # Recompute the entire report from the one raw capture with the launcher's
    # own reader. It uses unrounded frame times, even if mean displays 100.0.
    source = single(log, r"Capture Ended\. Writing CSV to file : (.+)$", "CSV capture")
    folder = profile / "Saved/Profiling/CSV"
    require(Path(source).parent == folder and re.fullmatch(r"Profile\(\d{8}_\d{6}\)\.csv", Path(source).name),
            "CSV is outside this run")
    require(folder.resolve() == folder and Path(source).resolve() == Path(source),
            "redirected CSV path")
    output = StringIO()
    with redirect_stdout(output):
        status = report_performance(profile, 3840, 2160, monitor=True)
    expected = output.getvalue().splitlines()
    require(status == 0, output.getvalue().strip() or "invalid timing capture")
    require(lines == expected and expected[-1] == f"Raw local capture: {Path(source)}",
            "performance summary disagrees with the recorded CSV")
    require(not any(line.endswith(" unavailable") for line in lines), "missing timing data")
    return lines[1] == "100 FPS average target met", lines[2:5]


def verify_markers(log, marker, stage):
    # Manual mat playback finishes inside a restore. Its ordered motion
    # evidence is validated separately by Workflow.verify_pointer46.
    passes = re.findall(r"VECTRA_(\w+)_PASS", log)
    if stage == "mat" and marker == "RESUME38" and "QA38 manual46 " in log:
        require(passes == ["MANUAL46", marker] and
                "LogTemp: Display: VECTRA_MANUAL46_PASS\n" in log and
                log.rindex("QA38 manual46 ") < log.index("VECTRA_MANUAL46_PASS"),
                "incomplete or out-of-order manual restore")
    else:
        require(passes == [marker], "wrong or repeated UE pass")


def verify(directory, filename, size, monitor=False, stage=None, live=False):
    require(re.fullmatch(r"[\w.-]+\.txt", filename), "expected a plain .txt filename")
    summary = directory / filename
    require(summary.resolve() == summary, "redirected summary path")
    text = summary.read_text(encoding="utf-8-sig").strip()
    kind, folder, marker = (("Monitorprofile", "Performance", "MONITOR") if monitor else
                            ("Craft", "CraftProfile", "POWER37"))
    if live:
        require(monitor, "live glass requires a monitor capture")
        kind = "Glassprofile"
    if stage:
        require(not monitor, "checkpoint must be a craft route")
        marker = "RESUME38"
    launch = f"{kind} | offscreen {size} | 100% render scale | preset 2"
    confirmed = f"UE confirmed {size}, initial primary 100%, secondary 100%."
    require(single(text, r"^.* \| offscreen .*$", "launch") == launch and
            single(text, r"^UE confirmed .*$", "resolution confirmation") == confirmed,
            f"expected {kind} at {size}, native preset 2")
    final = single(text, r"^(?:PASS|FAIL|ERROR)\b.*$", "launcher result")
    prefix = f"PASS - VECTRA {kind.lower()} test. See "
    require(final.startswith(prefix) and text.endswith(final), "missing terminal launcher pass")
    path = Path(final[len(prefix):])
    # Never follow a 'See' pointer outside this project's Saved directory.
    require(re.fullmatch(r"Run-[\w-]+", path.parent.name), "invalid run name")
    local = directory.parent / folder / path.parent.name / f"Vectra{kind}.log"
    require(path == local and local.resolve() == local, "unexpected UE log path")
    log = local.read_text(encoding="utf-8-sig").rstrip()
    command = single(log, r"^LogInit: Command Line: (.+)$", "UE command line")
    require(launch_path(command, "abslog") == local,
            "log destination does not match run")
    flags = ["-d3d12", "-RenderOffscreen", "-VectraPreset=2", "-VectraScale=3"]
    flags += ["-VectraMonitorTest", "-VectraGlassProfile"] if monitor else ["-VectraPower37"]
    if monitor:
        pilot = command.lower().split().count("-vectrawidgetpilot")
        require(pilot == int(live), "wrong Relay display path")
        if live:
            require(single(log, r"VECTRA_GLASS (.*)$", "live Relay display") == "960x540" and
                    log.count("LogCsvProfiler: Display: Capture Starting") == 1 and
                    log.index("LogCsvProfiler: Display: Capture Starting") <
                    log.index("VECTRA_GLASS ") < log.find("Capture Ended."),
                    "live Relay screen missing during capture")
        else:
            require("VECTRA_GLASS " not in log, "unexpected live display in projected test")
    if stage:
        flags.append(f"-VectraResume38={stage}")
        require(single(command, r"-VectraResume38=(\S+)", "restore flag") == stage and
                "-VectraRecord38" not in command and
                launch_path(command, "UserDir") == local.parent,
                "wrong restore profile")
    require(all(flag in command.split() for flag in flags), "wrong UE route or settings")
    require(single(log, r"Scene viewport resized to ([^,]+),", "UE viewport") == size,
            f"UE viewport is not {size}")
    require(single(log, r"REALISM_GRAPHICS (.*)$", "graphics preset") ==
            "preset=2 percent=100 limit=-1 shadow=2 reflections=2 indirect=2 showFPS=0",
            "UE did not apply the expected preset")
    for key in ("r.ScreenPercentage", "r.SecondaryScreenPercentage.GameViewport"):
        require(single(log, re.escape(key) + r' = "([^"]+)"', key) == "100", f"wrong {key}")
    require(single(log, r't\.MaxFPS = "([^"]+)"', "FPS limit") == "0", "FPS cap enabled")
    if monitor:
        require(single(log, r'r\.VSync = "([^"]+)"', "VSync") == "0", "VSync enabled")
        # Native acceptance must come from the stock route. Diagnostic
        # overrides can leave the same preset label and viewport in the log.
        expected = ("t.MaxFPS 0,r.VSync 0,r.ScreenPercentage,"
                    "r.SecondaryScreenPercentage.GameViewport,r.DFShadowScatterTileCulling")
        require(single(command, r'(?i)-ExecCmds="([^"]*)"', "launch commands") == expected
                and command.lower().count("-execcmds=") == 1
                and not re.search(r"(?i)-(csvexecCmds|csvGpuStats|UseFixedTimeStep|fps=|FixedSeed)", command)
                and "DIAGNOSTICS ONLY" not in text and "REALISM_OVERRIDE" not in log,
                "diagnostic or fixed-rate run cannot qualify")
        require(single(log, r'r\.DFShadowScatterTileCulling = "([^"]+)"', "shadow path") == "0",
                "required shadow safety setting changed")
    require("Identity: invalid or missing" not in log and "SkipPackage: /Game/" not in log,
            "missing production font or project package")
    require(not re.search(r"Fatal error|Ensure condition failed|: Error:|VECTRA_\w+_FAIL", log),
            "UE reported an error")
    verify_markers(log, marker, stage)
    require(f"LogTemp: Display: VECTRA_{marker}_PASS\n" in log and
            re.search(r"Log file closed, [^\n]+$", log), "wrong or incomplete UE run")
    before, after = log.split(f"LogTemp: Display: VECTRA_{marker}_PASS")
    require("POWER37 " not in after and "Capture Ended" not in after, "premature UE pass")
    tail = text.split(launch, 1)[1].strip().splitlines()
    if stage:
        require(confirmed in tail and "QA38 " not in after and
                single(before, r"QA38 restore (\w+) ok=1 ", "successful restore") == stage and
                "ok=0" not in before, "incomplete restore")
        return local, before
    checkpoints = re.findall(r"^Checkpoint run.*$", text, re.MULTILINE)
    if checkpoints:
        require(not monitor and checkpoints == [f"Checkpoint run {local.parent.name}"] and
                tail[0] == checkpoints[0], "mismatched or duplicate checkpoint run")
        tail = tail[1:]
    require(tail[0] == confirmed, "missing launch confirmation")
    if monitor:
        return verify_capture(local.parent, before, tail[1:-1])
    verify_route(before)
    return local


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="summary folder under Saved, e.g. Saved/Power37")
    parser.add_argument("--power", nargs=2, metavar=("FHD", "UHD"), default=("power10.txt", "power11.txt"))
    parser.add_argument("--perf", default="perf2.txt")
    parser.add_argument("--live", help="also require the in-world Relay widget profile")
    parser.add_argument("--strict-fps", action="store_true", help="return 1 if the 100 FPS average is missed")
    args = parser.parse_args(argv)
    print("Human sign-off: PENDING (hands-on playtest, visual and audio review)")
    current = args.directory
    try:
        directory = args.directory.resolve()
        require(len({name.casefold() for name in (*args.power, args.perf)}) == 3,
                "duplicate summary filenames")
        runs = set()
        for current, size in zip(args.power, SIZES):
            log = verify(directory, current, size)
            run = log.parent.name.casefold()
            require(run not in runs, "duplicate POWER37 run")
            runs.add(run)
            print(f"{current} | {size} POWER37 PASS 57/57 | {log.parent.name}")
        met = True
        profiles = [(args.perf, False)]
        if args.live is not None:
            profiles.append((args.live, True))
        for current, live in profiles:
            passed, details = verify(directory, current, SIZES[1], monitor=True, live=live)
            label = "live widget" if live else "projected reference"
            print(f"{current} | 3840x2160 monitor capture COMPLETE | native preset 2 | {label}")
            print(*details, sep="\n")
            met &= passed
    except (OSError, ValueError, RuntimeError, csv.Error) as error:
        print(f"Evidence INVALID | {current} | {error}", file=sys.stderr)
        return 2
    print("100 FPS average target", "MET" if met else "MISSED")
    return 1 if args.strict_fps and not met else 0


if __name__ == "__main__":
    sys.exit(main())
