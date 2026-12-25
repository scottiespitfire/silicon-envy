"""Private Win64 hardware bank staging and pak inspection. Never build or publish."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Saved/AudioSource"
RELATIVE = "Binaries/Win64/WorkshopAudio/Hardware.pcm"
DESTINATION = ROOT / RELATIVE
MOUNT = "../../../Vectra/" + RELATIVE
SIZE = 822600
SHA = "587ae21f8b8468cfbbbd644a3ca038e6d26469dca37e513b50e5b39d8a5e4aa0"
LICENCE = "76cbf647daa94ca0ea2cfdc9dbdea14d262b7da630bf31c38d08eb95458b9d2d"


def verify(path):
    if path.resolve() != path or not path.is_file() or path.stat().st_size != SIZE:
        raise ValueError(f"Expected a regular {SIZE} byte bank at {path}")
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != SHA:
        raise ValueError(f"Unapproved hardware bank at {path}")
    return data


def approved():
    licence = SOURCE / "MGW-License-Agreement.pdf"
    if licence.resolve() != licence or hashlib.sha256(licence.read_bytes()).hexdigest() != LICENCE:
        raise ValueError("Restore the approved local MGW licence before staging")
    subprocess.run([sys.executable, "-I", "-B", "Tools/PrepareHardwareAudio.py", "--check"],
                   check=True, cwd=ROOT)
    return verify(SOURCE / "Hardware.pcm")


def prepare(data):
    if DESTINATION.resolve() != DESTINATION:
        raise ValueError("Refusing redirected private bank path")
    DESTINATION.parent.mkdir(parents=True, exist_ok=True)
    if not DESTINATION.exists():
        with tempfile.TemporaryDirectory(dir=DESTINATION.parent) as folder:
            staged = Path(folder) / "Hardware.pcm"
            staged.write_bytes(data)
            verify(staged)
            staged.rename(DESTINATION)
    verify(DESTINATION)


def private_names():
    with (ROOT / "Design/AudioAssets.csv").open(encoding="utf-8-sig", newline="") as registry:
        names = {row["filename"].lower() for row in csv.DictReader(registry) if row["id"].startswith("MGW-")}
    if len(names) != 109:
        raise ValueError("Review changed MGW source register before staging")
    return names | {"mgw-license-agreement.pdf", "pc building sfx.zip", "audiosource", "mgw",
                    "pc44khz16bit", "pc96khz24bit"}


def inspect(engine, package):
    # Use the launcher's local UE version check and process-only opt-outs.
    import runpy
    launcher = runpy.run_path(str(ROOT / "Tools/Vectra.py"))
    base = launcher["find_engine"]("5.9", engine)
    if not base:
        raise ValueError("Pass --engine PATH to the local UE_5.9 installation")
    exe = base / "Binaries/Win64/UnrealPak.exe"
    scratch = ROOT / "Saved/HardwareQA"
    if scratch.resolve() != scratch:
        raise ValueError("Refusing redirected scratch path")
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as folder:
        work = Path(folder)

        def pak(*args):
            command = [str(exe), *map(str, args), "-unattended", "-NoP4", "-NoSaveConfig",
                       "-stdout", "-NoLogTimes", f"-UserDir={work}", f"-abslog={work / 'Proof.log'}",
                       *launcher["SOLO_OPTIONS"]]
            result = subprocess.run(command, cwd=work, env=launcher["tool_environment"](),
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    text=True, errors="replace", timeout=120)
            if result.returncode:
                raise ValueError(f"UnrealPak exited {result.returncode}\n{result.stdout[-1200:]}")
            return result.stdout

        private = private_names()
        if package:
            if not package.is_dir():
                raise ValueError("Pass the complete staged Windows directory")
            paks = []
            for item in package.rglob("*"):
                if item.is_symlink() or item.resolve() != item:
                    raise ValueError(f"Redirected stage entry: {item}")
                if item.name.lower() in private or item.name.lower() == "hardware.pcm":
                    raise ValueError(f"Loose bank or private material in stage: {item}")
                if item.suffix.lower() == ".pak":
                    paks.append(item)
        else:
            # Simulate the UFS mount without copying anything into the project build tree.
            bank = work / "Hardware.pcm"
            bank.write_bytes(approved())
            response = work / "Files.txt"
            response.write_text(f'"{bank.as_posix()}" "{MOUNT}" -compress\n', encoding="utf-8")
            paks = [work / "Private.pak"]
            pak(paks[0], f"-Create={response}")

        matches = []
        for archive in paks:
            listing = pak(archive, "-List")
            mount = re.search(r'with mount point "([^"\r\n]+)"', listing)
            if not mount:
                raise ValueError(f"Cannot verify mount for {archive}: {listing[-700:]}")
            entries = re.findall(r'"([^"\r\n]+)"\s+offset:', listing)
            if not entries:
                raise ValueError(f"No readable pak entries: {archive}")
            for entry in entries:
                path = mount[1].strip().rstrip("/") + "/" + entry
                if private.intersection(path.lower().split("/")):
                    raise ValueError(f"Private or raw audio in archive: {path}")
                if path.lower().endswith("/hardware.pcm"):
                    if package and len(entries) == 1:
                        raise ValueError("The bank cannot ship in its own separate archive")
                    if path != MOUNT:
                        raise ValueError(f"Unexpected bank location: {path}")
                    matches.append(archive)
        if len(matches) != 1:
            raise ValueError(f"Expected one approved UFS bank, found {len(matches)}")
        output = work / "Recovered"
        pak(matches[0], "-Extract", output, "-Filter=*Hardware.pcm")
        extracted = list(output.rglob("Hardware.pcm"))
        if len(extracted) != 1:
            raise ValueError("Could not extract exactly one staged bank")
        verify(extracted[0])
        print(f"Verified {MOUNT}, {SIZE} bytes, SHA-256 {SHA}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("prepare", "check", "proof", "audit"))
    parser.add_argument("--engine", type=Path, default=os.getenv("UE_ROOT"))
    parser.add_argument("--package", type=Path)
    args = parser.parse_args()
    if bool(args.package) != (args.action == "audit"):
        parser.error("--package is required only for audit")
    if args.action in ("proof", "audit"):
        inspect(args.engine, args.package.resolve() if args.package else None)
    else:
        if args.action == "prepare":
            prepare(approved())
        verify(DESTINATION)
        print(f"Verified {RELATIVE}, {SIZE} bytes, SHA-256 {SHA}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(f"Hardware staging blocked: {error}")
