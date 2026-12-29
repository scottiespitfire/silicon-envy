"""Turn an audited Unreal Windows stage into a single, offline-capable public playtest EXE."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
WIN = "Vectra/Binaries/Win64/"
PAK = "Vectra/Content/Paks/Vectra-Windows.pak"
FIXED = {WIN + "Vectra.exe", PAK, "NOTICES.txt", "Vectra/Content/Splash/Splash.png",
         "Engine/Config/StagedBuild_Vectra.ini", "Engine/Content/Renderer/TessellationTable.bin",
         "Engine/Content/Slate/Cursor/invisible.cur"}


def digest(path):
    with path.open("rb") as data:
        return hashlib.file_digest(data, "sha256").hexdigest()


# UE can cook with a missing constructor material and fall back to an engine
# font. Both change the GPU workload even when the game starts normally.
RENDER_ASSETS = {
    "Engine/Content/EngineMaterials/Widget3DPassThrough_Opaque.uasset",
    "Vectra/Content/Vectra/Art/M_Envy.uasset",
    "Vectra/Content/Identity/Logo03/SE-03-Horizontal.png",
    "Vectra/Content/Identity/Logo03/SE-03-Icon.png",
    *(f"Vectra/Content/Vectra/Art/T_Envy{atlas}.{part}"
      for atlas in ("Home", "Works") for part in ("uasset", "ubulk")),
    *(f"Vectra/Content/Identity/Fonts/SourceCodePro-{weight}.ttf"
      for weight in ("Medium", "SemiBold", "Bold")),
}


def verify_visuals(members):
    missing = RENDER_ASSETS.difference(members)
    if missing:
        raise ValueError("Missing visual assets in Windows stage: " + ", ".join(sorted(missing)))


def bundle(stage, crt, payload):
    # The signed-off contact bank can only be distributed inside the complete game pak.
    subprocess.run([sys.executable, "-I", "-B", ROOT / "Tools/StageHardware.py",
                    "audit", "--package", stage], check=True, cwd=ROOT)
    manifest = (stage / "Manifest_UFSFiles_Win64.txt").read_text(encoding="utf-8-sig")
    members = {s.split("\t")[0] for s in manifest.splitlines()}
    verify_visuals(members)
    for name in members:
        if re.search(r"(?i)(^|/)(Source|Saved|Private|AudioSource|\.git|Intermediate)/"
                     r"|\.(sav\w*|log|wav|mp3|flac|dmp|pdb|cpp|cs|py|key|pem|pfx|env|zip|bat|ps1)$", name):
            raise ValueError("Unexpected packaged content " + name)
    required = {"Engine/Content/EngineMaterials/UnlitText.uasset", WIN + "WorkshopAudio/Hardware.pcm",
                "Vectra/Content/JulesBehavior/GarageDuty54.uasset", "Vectra/Content/JulesBehavior/GarageDuty54.uexp",
                "Vectra/Content/Identity/Fonts/OFL.txt", "Vectra/Content/WorkshopAudio/Credits.txt"}
    if not required <= members:
        raise ValueError("Missing game assets " + str(required - members))
    files = {}
    for path in stage.rglob("*"):
        if not path.is_file():
            continue
        name = path.relative_to(stage).as_posix()
        if name in {"Vectra.exe", "Manifest_UFSFiles_Win64.txt", "Manifest_NonUFSFiles_Win64.txt"}:
            continue  # The outer EXE launches the actual game directly.
        runtime = (name.startswith(("Engine/Binaries/", "Engine/Plugins/", WIN)) and
                   (name.endswith(".dll") or ("Vulkan/" in name and name.endswith(".json"))))
        if path.resolve() != path or not (runtime or name in FIXED):
            raise ValueError("Unexpected loose file " + name)
        files[name] = path
    if FIXED - files.keys():
        raise ValueError("Missing runtime files " + str(FIXED - files.keys()))
    # App-local VS redistributables. No system installation or admin prompt.
    for name in ["concrt140", "msvcp140", "msvcp140_1", "msvcp140_2", "msvcp140_atomic_wait",
                 "msvcp140_codecvt_ids", "vcruntime140", "vcruntime140_1", "vcruntime140_threads"]:
        files[WIN + name + ".dll"] = crt / (name + ".dll")
    with ZipFile(payload, "x", compression=ZIP_DEFLATED, compresslevel=3) as archive:
        for name, path in sorted(files.items()):
            archive.write(path, name)
    print("Audited", len(members), "manifest entries and packaged", len(files), "runtime files", flush=True)


def build(stage, crt, output):
    if crt.name != "Microsoft.VC143.CRT" or crt.parent.name != "x64":
        raise ValueError("Specify the Visual Studio Redist x64/Microsoft.VC143.CRT directory")
    version = re.search(r"^ProjectVersion=(\d+\.\d+\.\d+)$",
                        (ROOT / "Config/DefaultGame.ini").read_text(), re.MULTILINE)[1]
    options = " ".join(runpy.run_path(str(ROOT / "Tools/Vectra.py"))["SOLO_OPTIONS"])
    if '"' in options or "\n" in options:
        raise ValueError("Unexpected launcher options")
    output.mkdir(exist_ok=True, parents=True)
    dest = output / "SiliconEnvy.exe"
    if dest.exists():
        raise FileExistsError("Choose a new release directory")
    with tempfile.TemporaryDirectory(dir=output, prefix="bundle-") as temp:
        work = Path(temp)
        payload = work / "Game.zip"
        bundle(stage, crt, payload)
        exe = work / dest.name
        template = (ROOT / "Tools/PlaytestLauncher.cs").read_text(encoding="utf8")
        source = work / "Launcher.cs"
        source.write_text(template.replace("@@VERSION@@", version).replace("@@SHA256@@", digest(payload))
                          .replace("@@OPTIONS@@", options), encoding="utf-8-sig")
        csc = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
        subprocess.run([csc, "/nologo", "/target:winexe", "/platform:x64", "/optimize+", "/debug-",
                        "/r:System.IO.Compression.dll", "/r:System.Web.Extensions.dll",
                        "/r:System.Windows.Forms.dll", "/r:System.Drawing.dll",
                        "/win32icon:" + str(ROOT / "Build/Windows/Application.ico"),
                        "/resource:" + str(ROOT / "Content/Identity/Logo03/SE-03-Horizontal.png") + ",Logo.png",
                        "/resource:" + str(payload) + ",Game.zip", "/out:" + str(exe), source], check=True)
        if exe.stat().st_size >= 2**31:
            raise ValueError("EXE exceeds the release asset limit")
        print("Running packaged startup, cache and update tests", flush=True)
        env = dict(os.environ, TEMP=str(work), TMP=str(work))
        result = subprocess.run([exe, "--self-test"], env=env, timeout=300)
        if result.returncode:
            error = work / "SE-Test-Error.log"
            if error.exists():
                print(error.read_text(encoding="utf-8-sig"))
            for log in work.glob("SE Test */Player/Test.log"):
                print(log.read_text(errors="replace")[-1400:])
            result.check_returncode()
        exe.rename(dest)
    print(version, dest.name, dest.stat().st_size, digest(dest), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path, help="Windows directory staged by Unreal AutomationTool")
    parser.add_argument("crt", type=Path, help="Visual Studio app-local x64 CRT directory")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.stage.resolve(), args.crt.resolve(), args.output.resolve())
