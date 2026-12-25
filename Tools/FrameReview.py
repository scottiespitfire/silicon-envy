"""Review one isolated UHD outdoor profile. --existing RUN only reads evidence."""
import argparse
import csv
import json
import math
import re
import statistics
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path


GAME = Path(__file__).resolve().parents[1]
OUT = GAME / "Saved/Overhaul/Frames"
FIELDS = ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime",
          "RHIThreadTime", "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB")


def stats(values):
    ordered = sorted(values)
    return {"average": round(statistics.fmean(ordered), 4),
            "p95": ordered[math.ceil(len(ordered)*.95)-1],
            "p99": ordered[math.ceil(len(ordered)*.99)-1],
            "max": ordered[-1]}


def frame_data(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.reader(stream)
        header = next(rows, [])
        indices = {key: header.index(key) for key in FIELDS if key in header}
        if not all(key in indices for key in FIELDS[:4]):
            raise ValueError("CSV missing timing columns")
        data = {key: [] for key in indices}
        for row in rows:
            if not row:
                continue
            if row[:len(header)] == header or row[0] == "[HasHeaderRowAtEnd]":
                break
            for key, index in indices.items():
                value = float(row[index])
                if not math.isfinite(value) or value < 0 or (key == "FrameTime" and value == 0):
                    raise ValueError(f"Invalid {key} at CSV row {rows.line_num}")
                data[key].append(value)
    frames = data["FrameTime"]
    duration = math.fsum(frames)
    if len(frames) < 100 or not 47800 <= duration <= 49000:
        raise ValueError(f"Unexpected route duration {duration} ms / {len(frames)} frames")
    slow = sorted(frames, reverse=True)[:math.ceil(len(frames)/100)]
    return {"frames": len(frames), "seconds": round(duration/1000, 5),
            "average_fps": round(1000*len(frames)/duration, 3),
            "one_percent_low_fps": round(1000/statistics.fmean(slow), 3),
            "slowest_one_percent_count": len(slow), "over_10_ms": sum(x > 10 for x in frames),
            "timing_ms": {k: stats(v) if max(v) else None for k, v in data.items() if k.endswith("Time")},
            "ue_memory_mb": {k: stats(v) if max(v) else None for k, v in data.items() if k.endswith("MB")}}


def capture_time(log, marker):
    times = re.findall(r"^\[([\d.:-]+)\].*?LogCsvProfiler: Display: " + marker, log, re.M)
    if len(times) != 1:
        raise ValueError(f"Expected one CSV {marker}")
    return datetime.strptime(times[0], "%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=timezone.utc)


def renderer(log, scale, preset):
    level,shadow,light=(4,1,3) if preset=='studio' else (2,2,2)
    sizes = re.findall(r"Scene viewport resized to (\d+x\d+), mode", log)
    settings = re.findall(r"REALISM_GRAPHICS (.*)", log)
    if not sizes or sizes[-1] != "3840x2160" or not settings or not all(
            row.startswith(f"preset={level} percent={scale} limit=-1 shadow={shadow} reflections={light} indirect={light} showFPS=0")
            for row in settings):
        raise ValueError("Viewport or preset mismatch")
    for name, target in (("r.ScreenPercentage", scale), ("r.SecondaryScreenPercentage.GameViewport", 100),
                         ("r.DynamicRes.OperationMode", 0), ("r.VSync", 0), ("t.MaxFPS", 0)):
        values = re.findall(re.escape(name) + r'\s*=\s*"([^"]*)"', log, re.I)
        if not values or any(float(x) != target for x in values):
            raise ValueError(f"Unconfirmed or conflicting {name}")
    # Loading a plugin, requesting DLSS or enumerating quality modes does not prove use.
    before, during = log.split("LogCsvProfiler: Display: Capture Starting", 1)
    during = during.split("LogCsvProfiler: Display: Capture Stop requested", 1)[0]
    events = re.findall(r"LogDLSSNGXRHI:\s+(Creating|Destroying)\s+NGX DLSS Feature\s+"
                        r"SrcRect=\[0x0->(\d+x\d+)\], DestRect=\[0x0->(\d+x\d+)\]", before)
    if re.search(r"(Creating|Destroying)\s+NGX DLSS Feature", during):
        raise ValueError("DLSS feature changed during capture")
    if re.search(r'r\.Streamline\.DLSSG\.Enable\s*=\s*"[1-9]', log):
        raise ValueError("Frame generation enabled")
    result = {"viewport": sizes[-1], "primary_percent": scale, "secondary_percent": 100,
              "source": None, "destination": sizes[-1], "method": "unknown"}
    if events and events[-1][0] == "Creating":
        _, src, dst = events[-1]
        if dst != sizes[-1]:
            raise ValueError("DLSS destination mismatch")
        result.update(method="DLSS", source=src, destination=dst, evidence="NGX feature rectangles")
    elif re.search(r'r\.NGX\.DLSS\.Enable\s*=\s*"1"', log):
        result.update(evidence="DLSS requested, no confirmed live feature")
    else:
        tsr = "RHIResources: Name: TSR.History.Color" in before
        result.update(method="native" if scale == 100 else "TSR inferred" if tsr else "scaled",
                      source=sizes[-1] if scale == 100 else None, tsr_history_seen=tsr)
    return result


def telemetry(lines, start, seconds):
    devices = {}
    for row in csv.reader(lines, skipinitialspace=True):
        if len(row) != 7:
            continue
        stamp, index, name, gpu, mem, used, total = row
        # nvidia-smi uses local wall time. UE's log is UTC.
        try:
            offset = datetime.strptime(stamp, "%Y/%m/%d %H:%M:%S.%f").timestamp()-start.timestamp()
        except ValueError:
            continue
        if not 0 <= offset < seconds:
            continue
        device = devices.setdefault(index, {"name": name, "samples": []})
        values = [int(x) if x.isdigit() else None for x in (gpu, mem, used, total)]
        device["samples"].append([round(offset, 3), *values])
    columns = ("seconds", "gpu_percent", "memory_controller_percent", "vram_used_mib", "vram_total_mib")
    for device in devices.values():
        device["summary"] = {}
        for key, series in zip(columns[1:], list(zip(*device["samples"]))[1:]):
            numeric = [x for x in series if x is not None]
            device["summary"][key] = stats(numeric) if numeric else None
    return {"scope": "whole device, CSV window only", "columns": columns, "devices": devices}


def review(run, result, lines=None):
    log_path = run / "VectraOutdoorprofile.log"
    result.update(run=str(run), log=str(log_path))
    log = log_path.read_text(encoding="utf-8-sig", errors="replace")
    if log.count("VECTRA_OUTDOOR_STEP") != 26 or "VECTRA_OUTDOOR_PASS" not in log or any(
            token in log for token in ("Ensure condition failed", "path failed", "REALISM_OVERRIDE ",
                                       "Missing graphics control", "Fatal error:", "LogEnhancedInput: Error:")):
        raise ValueError("Incomplete or failed outdoor route")
    files = list((run / "Saved/Profiling/CSV").glob("*.csv"))
    if len(files) != 1:
        raise ValueError(f"Expected one CSV, found {len(files)}")
    result["csv"] = str(files[0])
    start = capture_time(log, "Capture Starting")
    result["start_utc"] = start.isoformat()
    result["render"] = renderer(log, result["scale"],result["preset"])
    result.update(frame_data(files[0]))
    if lines is not None:
        result["nvidia_smi"] = telemetry(lines, start, result["seconds"])
        devices = result["nvidia_smi"]["devices"]
        if not devices:
            result["warnings"].append("No NVIDIA samples within the CSV window")
        for index, device in devices.items():
            if len(device["samples"]) < 45 or not all(device["summary"].values()):
                result["warnings"].append(f"Partial NVIDIA measurements for device {index}")


def launch(root, result):
    parent = root / "Saved/Performance"
    previous = set(parent.glob("Run-*"))
    command = [sys.executable, "-u", "-I", "-B", "Tools/Vectra.py", "outdoorprofile",
               "--workspace", "--no-build", "--preset", result["preset"], "--uhd", "--scale", str(result["scale"])]
    if result["rain"]:command.append("--rain")
    result["command"] = command
    with tempfile.TemporaryFile() as samples:
        try:
            monitor = subprocess.Popen(["nvidia-smi", "--loop-ms=750", "--format=csv,noheader,nounits",
                                        "--query-gpu=timestamp,index,name,utilization.gpu,utilization.memory,memory.used,memory.total"],
                                       stdout=samples, stderr=subprocess.STDOUT)
        except OSError as exc:
            monitor = None
            result["warnings"].append(str(exc))
        try:
            child = subprocess.run(command, cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   text=True, errors="replace")
        finally:
            if monitor:
                monitor.terminate()
                monitor.wait()
        samples.seek(0)
        lines = samples.read().decode(errors="replace").splitlines()
    print(child.stdout, end="")
    result["launcher_exit"] = child.returncode
    if child.returncode:
        result["errors"].append(child.stdout[-1200:] or f"Launcher exited {child.returncode}")
    fresh = set(parent.glob("Run-*")) - previous
    if len(fresh) != 1:
        raise ValueError(f"Expected one new run folder, found {len(fresh)}")
    run = fresh.pop()
    if not child.returncode and str(run) not in child.stdout:
        raise ValueError("New run folder does not match launcher output")
    review(run, result, lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=GAME)
    parser.add_argument("--scale", type=int, choices=(50, 67, 83, 100), default=100)
    parser.add_argument("--label", default="quality")
    parser.add_argument("--preset", choices=("quality","studio"),default="quality")
    parser.add_argument("--rain",action="store_true")
    parser.add_argument("--existing", type=Path, help="Parse Run-* offline and print JSON only")
    args = parser.parse_args()
    root = args.root.resolve()
    result = {"label": args.label, "root": str(root), "scale": args.scale, "preset": args.preset, "rain":args.rain,
              "route": "outdoorprofile", "offline": bool(args.existing), "errors": [], "warnings": []}
    try:
        if args.existing:
            review(args.existing.resolve(), result)
        else:
            launch(root, result)
    except (OSError, ValueError, IndexError, csv.Error, subprocess.SubprocessError) as exc:
        result["errors"].append(str(exc))
    result["ok"] = not result["errors"]
    if args.existing:
        print(json.dumps(result, indent=2))
    else:
        OUT.mkdir(parents=True, exist_ok=True)
        tag = re.sub(r"[^a-zA-Z0-9_-]", "_", args.label)[:64]
        out = OUT / f"{datetime.now(timezone.utc):%Y%m%dT%H%M%S%fZ}-{tag}-{args.scale}.json"
        out.write_text(json.dumps(result, indent=2)+"\n", encoding="utf-8")
        print("Frame review:", out)
        for message in result["errors"] + result["warnings"]:
            print(message)
    return int(not result["ok"])


if __name__ == "__main__":
    sys.exit(main())
