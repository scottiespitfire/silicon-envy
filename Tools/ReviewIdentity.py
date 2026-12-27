"""Read-only visual identity checks. Run with -I -B and see Design/UIFollowThrough.md."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import re
import struct
import sys
from zipfile import ZipFile, BadZipFile

ROOT = Path(__file__).resolve().parents[1]
IDENTITY = Path("Content/Identity")
FONTS = ["Fonts/SourceCodePro-" + weight + ".ttf" for weight in ("Medium", "SemiBold", "Bold")]
RUNTIME = FONTS + ["Fonts/OFL.txt", "Logo03/SE-03-Icon.png", "Logo03/SE-03-Horizontal.png"]
COLORS = {"Ink": "101719", "Lime": "C0F65B", "White": "FBF9F0", "Body": "F3F4EE",
          "Muted": "B1C0C0", "Panel": "182225", "Rule": "394748"}
SPLASH = Path("Content/Splash/Splash.png")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def source_check(archive):
    originals = ROOT / IDENTITY / "Logo03"
    with ZipFile(archive) as z:
        files = {n.replace("\\", "/")[3:]: n for n in z.namelist()
                 if n.replace("\\", "/").startswith("03/") and not n.endswith(("/", "\\"))}
        expected = {"SE-03-" + key + "." + ext for key in
                    ("Horizontal", "Stacked", "Icon", "White", "On-Light") for ext in ("png", "svg")}
        expected.update(f"SE-03-{size}.png" for size in (16, 24, 32, 48, 64, 128, 256, 512))
        expected.add("SE-03.ico")
        for name in sorted(expected):
            require(name in files, f"Approved kit missing {name}")
            require(z.read(files[name]) == (originals / name).read_bytes(), f"Changed artwork {name}")
    ico = (ROOT / "Build/Windows/Application.ico").read_bytes()
    require(ico == (originals / "SE-03.ico").read_bytes(), "Windows icon differs from Logo 03")
    require(struct.unpack_from("<HHH", ico) == (0, 1, 7), "Unexpected ICO header")
    for i, size in enumerate((16, 24, 32, 48, 64, 128, 256)):
        w, h, length, offset = struct.unpack_from("<BB6xII", ico, 6 + 16*i)
        require((w or 256) == (h or 256) == size and
                ico[offset:offset+length] == (originals / f"SE-03-{size}.png").read_bytes(),
                f"Incorrect ICO layer {size}")
    print(f"PASS  {len(expected)} Logo 03 assets match the kit, Windows icon matches all seven sizes")

    local = ROOT / "Design/LocalOnly/ArtInventory.csv"
    source = local if local.is_file() else ROOT / "Design/ArtInventory.csv"
    with source.open(encoding="utf-8-sig", newline="") as inventory:
        hashes = {row["Path"]: row["SHA256"] for row in csv.DictReader(inventory)}
    for path in [IDENTITY / r for r in RUNTIME[:4]] + [SPLASH]:
        require(sha256((ROOT / path).read_bytes()).hexdigest() == hashes.get(path.as_posix()),
                f"Check art inventory and bytes for {path}")
    ui = (ROOT / "Source/Vectra/StudioUI.h").read_text(encoding="utf-8")
    for key, value in COLORS.items():
        require(re.search(rf"\bStudio{key}\s*=\s*Swatch\(\s*0x{value}\s*\)", ui, re.I),
                f"Check Studio{key} against the approved palette")
    rules = (ROOT / "Source/Vectra/Vectra.Build.cs").read_text(encoding="utf-8")
    for asset in RUNTIME + [SPLASH.as_posix()]:
        require(asset in rules, f"Missing staging reference for {asset}")
    print("PASS  Three font weights, license and splash match inventory. Seven colors and staging references found")


def read_run(folder, version, log_name, marker, marks):
    text = (folder / log_name).read_text(encoding="utf-8-sig", errors="replace")
    versions = re.findall(r"Set ProjectVersion to ([\w.-]+)\. Version Checksum", text)
    label = f"{folder.name}/{log_name}"
    require(versions == [version], f"{label} requires one {version} launch, found {versions}")
    require(marker in text and not re.search(r"VECTRA_\w+_FAIL\b|Fatal error:", text),
            f"{label} lacks a clean {marker} result")
    seen = re.findall(r"Identity: (.*)", text)
    require(all("ready" in line for line in seen), f"{label} reports a resource warning")
    for expected in ["Source Code Pro Medium / SemiBold / Bold"] + marks:
        require(any(line.startswith(expected) and line.rstrip().endswith(" ready") for line in seen),
                f"{label} missing {expected}")


def package_check(run, version):
    require(run.is_relative_to((ROOT / "Saved").resolve()), "Choose an isolated package review inside Saved")
    for name in RUNTIME:
        path = IDENTITY / name
        require((run / "Project" / path).read_bytes() == (ROOT / path).read_bytes(),
                f"Different package input {name}")
    require((run / "Stage/Windows/Vectra" / SPLASH).read_bytes() == (ROOT / SPLASH).read_bytes(),
            "Staged splash differs from source")
    saves = sorted(run.glob("savepair-*"))
    starters = sorted(run.glob("starter-*"))
    require(len(saves) == len(starters) == 1, "Require one savepair and one starter in a single run")
    marks = ["SE-03-Icon.png 1024x1024", "SE-03-Horizontal.png 4544x904"]
    read_run(saves[0], version, "WRITE.log", "VECTRA_SAVEWRITE_PASS", marks)
    read_run(saves[0], version, "READ.log", "VECTRA_SAVEREAD_PASS", marks)
    read_run(starters[0], version, "Game.log", "VECTRA_STARTER_PASS", marks[:1])
    print(f"PASS  {version} package inputs, staged splash and identity load messages in three passing routes")
    for folder, name in [(saves[0], "NewGame"), (saves[0], "Continue"), (saves[0], "HomeHUD"),
                         (starters[0], "StarterHUD")]:
        with (folder / "Saved" / (name + ".png")).open("rb") as image:
            header = image.read(24)
        require(len(header) == 24 and header[:8] == b"\x89PNG\r\n\x1a\n" and header[12:16] == b"IHDR",
                f"Missing PNG header for {name}")
        print("      " + name + "   %dx%d" % struct.unpack_from(">II", header, 16))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--kit", type=Path, default=ROOT.parent / "UI-Research/Silicon-Envy-GPU-Logos.zip")
    parser.add_argument("--package", type=Path, help="Existing run folder from PackageApartment")
    parser.add_argument("--version", help="Required version for all logs in that run")
    args = parser.parse_args()
    if bool(args.package) != bool(args.version):
        parser.error("--package and --version must be supplied together")
    try:
        source_check(args.kit)
        if args.package:
            package_check(args.package.resolve(), args.version)
    except (OSError, BadZipFile, ValueError, struct.error) as exc:
        print(f"CHECK FAILED  {exc}", file=sys.stderr)
        return 1
    print("Manual review remains open for legibility, inputs, draft behavior and the Windows shell.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
