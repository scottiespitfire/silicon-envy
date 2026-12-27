"""Check eight TIM captures without creating any output files.

python -I -B Tools/MotionCheck.py <capture-dir> [--size 3840x2160]
0 = movement detected, 1 = unusable sequence, 2 = inspect a possible jump.
This samples screen changes. It cannot measure frame pacing or judge tool contact.
"""
import argparse
from importlib.util import find_spec
from pathlib import Path
from statistics import median
import subprocess
import sys


def require_pillow(script):
    """The studio's system Python may not have Pillow in isolated mode."""
    if find_spec("PIL") is not None:
        return
    runtime = Path.home() / ".cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe"
    if runtime.is_file() and runtime.resolve() != Path(sys.executable).resolve():
        raise SystemExit(subprocess.call([str(runtime), "-I", "-B", str(script), *sys.argv[1:]]))
    raise SystemExit("Motion38 FAIL  Pillow is required. Run with the studio Python runtime.")


def frame(path, expected):
    from PIL import Image, ImageStat

    try:
        with Image.open(path, formats=("PNG",)) as source:
            w, h = source.size
            if expected and expected != (w, h):
                raise ValueError(f"got {w}x{h}, expected {expected[0]}x{expected[1]}")
            if w < 640 or h < 360 or w * h > 7680 * 4320 or source.n_frames != 1:
                raise ValueError(f"unsupported capture {w}x{h}, expected one frame, 640x360 to 8K")
            # The loaded chip sits left of screen center, the syringe crosses
            # center. Exclude the side panel, progress rail and bottom controls.
            box = (w*21//100, h*25//100, w*66//100, h*70//100)
            # Ignore alpha. Unreal can leave the framebuffer alpha plane empty.
            sample = source.crop(box).convert("RGB").resize((320, 180), Image.Resampling.BOX)
            if max(ImageStat.Stat(sample).stddev) < 4:
                raise ValueError("blank or featureless TIM area")
            return (w, h), sample
    except (OSError, ValueError, Image.DecompressionBombError) as error:
        raise ValueError(f"{path.name}: {error}") from error


def difference(before, after):
    from PIL import ImageChops

    # Use the largest RGB-channel change per pixel. Reject low-amplitude
    # temporal noise before measuring area and mean excess intensity.
    r, g, b = ImageChops.difference(before, after).split()
    hist = ImageChops.lighter(r, ImageChops.lighter(g, b)).histogram()
    total = sum(hist)
    area = sum(hist[13:]) / total
    energy = sum((i - 12) * hist[i] for i in range(13, 256)) / total
    return area, energy


def analyze(directory, expected=None):
    seen = {}
    previous = None
    steps = []
    regions = {"contact": (65, 66, 166, 123), "barrel": (112, 20, 210, 64)}
    counts = dict.fromkeys(regions, 0)
    for i in range(8):
        expected, sample = frame(Path(directory) / f"Motion38_{i}.png", expected)
        pixels = sample.tobytes()
        if pixels in seen:
            raise ValueError(f"frozen TIM area, frames {seen[pixels]} and {i} are identical")
        seen[pixels] = i
        if previous is not None:
            area, energy = difference(previous, sample)
            if area < .00025 or energy < .009:
                raise ValueError(f"frozen or negligible TIM motion {i-1}->{i} ({100*area:.3f}% changed)")
            steps.append((area, energy))
            for name, bounds in regions.items():
                local, strength = difference(previous.crop(bounds), sample.crop(bounds))
                if local > .002 and strength > .02:
                    counts[name] += 1
        previous = sample

    for name, count in counts.items():
        if count < 3:
            raise ValueError(f"insufficient local motion in {name} region ({count}/7)")
    # A single sharp change merits visual inspection. It could be a natural
    # fast stroke, a tool swap or a hitch. Do not call it a confirmed defect.
    typical = median(energy for _, energy in steps)
    jumps = [f"{i}->{i+1}" for i, (area, energy) in enumerate(steps)
             if area > .30 or energy > max(.25, 4 * typical)]
    rates = " ".join(f"{area*100:.2f}" for area, _ in steps)
    label = "REVIEW jumps " + ", ".join(jumps) if jumps else "PASS"
    return (2 if jumps else 0), (f"Motion38 {label}  {expected[0]}x{expected[1]}  "
                                 f"8 distinct TIM frames  changed % [{rates}]")


def size_arg(value):
    try:
        w, h = map(int, value.lower().split("x"))
        if w > 0 and h > 0:
            return w, h
    except ValueError:
        pass
    raise argparse.ArgumentTypeError("use WIDTHxHEIGHT")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--size", type=size_arg, help="require these pixel dimensions for all eight frames")
    args = parser.parse_args()
    require_pillow(__file__)
    try:
        status, message = analyze(args.directory, args.size)
    except ValueError as error:
        status, message = 1, f"Motion38 FAIL  {error}"
    print(message)
    return status


if __name__ == "__main__":
    raise SystemExit(main())
