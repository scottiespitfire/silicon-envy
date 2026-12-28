"""Prepare a new local Win64 editor lab from the pinned NVIDIA archive.

python -I -B Tools/RTXLab.py --fresh R51 --controls --preflight
Repeat without --preflight to create RenderingLab/RTX-R51. Append --build
for the editor build. Existing labs and their saves are never updated.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys
import zipfile


GAME = Path(__file__).resolve().parents[1]
LABS = GAME.parent / "RenderingLab"
SDK = LABS / "RTXLab/DLSS-official.zip"
PIN = "774182b2abacb536db1e46b3b272919bf77bd4dd65d2c2c2a1142a5bdab41576"
PLUGINS = ("DLSS", "StreamlineCore", "StreamlineDLSSG", "StreamlineNGXCommon", "StreamlineReflex")
PLAY_PLUGINS = ("DLSS", "StreamlineNGXCommon")


def destination(label):
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{0,15}", label):
        raise ValueError("Use a short label such as R51a")
    target = LABS / ("RTX-" + label)
    if LABS.resolve(strict=True) != LABS or target.resolve() != target or target.exists():
        raise ValueError("Expected a new lab under RenderingLab. Choose an unused label.")
    return target


def descriptor(playable=False):
    desc = json.loads((GAME / "Vectra.uproject").read_text(encoding="utf-8-sig"))
    if desc["EngineAssociation"] != "5.9" or (GAME / "Plugins/DLSS").exists():
        raise ValueError("Expected the stock UE 5.9 project")
    for plugin in desc["Plugins"]:
        if plugin["Name"] in PLUGINS:
            raise ValueError("Review production plugins before syncing")
        if plugin["Name"] == "Reflex" and not playable:
            plugin["Enabled"] = False  # One Reflex provider in the lab.
    enabled = PLAY_PLUGINS if playable else PLUGINS
    desc["Plugins"].extend(dict(Name=name, Enabled=True, PlatformAllowList=["Win64"]) for name in enabled)
    desc["TargetPlatforms"] = ["Windows"]
    return json.dumps(desc, indent=4).encode()


def launcher():
    text = (GAME / "Tools/Vectra.py").read_text(encoding="utf-8")
    old = "-ExecCmds={settings},{NATIVE_SCALE}"
    anchor = '        if mode.startswith("graphics"):'
    if text.count(old) != 1 or text.count(anchor) != 1:
        raise ValueError("Review launcher changes")
    # No persistent changes to plugin settings. Read back the actual runtime
    # state. The normal project remains the reference for native and TSR.
    override = (',r.NGX.DLSS.DenoiserMode 0,r.Streamline.DLSSG.Enable 0,'
                'r.NGX.DLSS.Enable 1,r.NGX.DLSS.Enable,r.Streamline.DLSSG.Enable')
    text = text.replace(old, old + "{lab_override}")
    text = text.replace(anchor, f"        lab_override={override!r} if profiling else ''\n" + anchor)
    compile(text, "Tools/Vectra.py", "exec")
    return text.encode()


def project_files():
    # Render checks use -nosound. Never sync WorkshopAudio, Binaries, Saved,
    # local tools, test evidence, credentials, profiles or old plugin state.
    for name in ("DefaultEngine.ini", "DefaultGame.ini", "DefaultInput.ini"):
        yield Path("Config") / name
    yield Path("Content/Identity/Fonts/OFL.txt")
    # Included directly by BenchProps.inl and WorkshopMonitor.cpp.
    yield Path("Tools/Blender/BenchToolGeometry.inl")
    yield Path("Tools/Blender/FanGeometry.inl")
    for folder, suffixes in (
        ("Source", {".cs", ".cpp", ".inl", ".h", ".hpp", ".ush"}),
        ("Content", {".png", ".ttf", ".uasset", ".sev", ".ico"}),
    ):
        for path in (GAME / folder).rglob("*"):
            relative = path.relative_to(GAME)
            if folder == "Content" and relative.parts[1] not in ("Identity", "Founders", "Splash", "Vectra"):
                continue
            if path.suffix.lower() in suffixes and path.is_file():
                yield relative


def plugin_files(archive, plugins=PLUGINS):
    # Use the pinned runtime libraries and source. Never transplant UBT's
    # intermediate files, import libraries or precompiled editor modules.
    files = {}
    for info in archive.infolist():
        path = Path(info.filename)
        if info.is_dir() or len(path.parts) < 3 or path.parts[0] != "Plugins" or path.parts[1] not in plugins:
            continue
        if ".." in path.parts or path.is_absolute() or ":" in info.filename:
            raise ValueError("Unexpected archive path")
        if path.parts[2] == "Intermediate":
            continue
        if path.parts[2] == "Binaries" and path.parts[3:5] != ("ThirdParty", "Win64"):
            continue
        if path in files:
            raise ValueError("Duplicate plugin file")
        files[path] = info
    for name in plugins:
        base = Path("Plugins") / name
        desc = json.loads(archive.read(files[base / (name + ".uplugin")]).decode("utf-8-sig"))
        if desc["EngineVersion"] != "5.9.0" or not any(
                path.is_relative_to(base / "Source") and path.suffix == ".cpp" for path in files):
            raise ValueError(f"Check {name} source and engine match")
    for module, runtime in (("DLSS", "nvngx_dlss.dll"), ("StreamlineCore", "sl.interposer.dll")):
        if module in plugins and Path("Plugins") / module / "Binaries/ThirdParty/Win64" / runtime not in files:
            raise ValueError(f"Missing Win64 runtime {runtime}")
    return files


def sync(label, controls=False, preflight=False, *, playable=False):
    target = destination(label)
    # Never inject the profiling override in the interactive game. The menu owns
    # NGX and the existing engine plugin retains exclusive Reflex ownership.
    generated = {Path("Vectra.uproject"): descriptor(playable),
                 Path("Tools/Vectra.py"): (GAME / "Tools/Vectra.py").read_bytes() if playable else launcher()}
    if controls or playable:
        generated.update(runpy.run_path(str(GAME / "Tools/RTXOverlay.py"))["preflight"](playable=playable))
    sources = set(project_files()) - generated.keys()
    for relative in sources:
        path = GAME / relative
        if path.resolve(strict=True) != path or not path.is_file():
            raise ValueError(f"Refusing redirected source {relative}")
    if SDK.resolve(strict=True) != SDK:
        raise ValueError("Expected the original local archive")
    with SDK.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != PIN:
            raise ValueError("Review NVIDIA SDK revision")
        stream.seek(0)
        with zipfile.ZipFile(stream) as archive:
            plugins = plugin_files(archive, PLAY_PLUGINS if playable else PLUGINS)
            print(f"Pin OK. {len(plugins)} SDK files, {len(sources)} project files, "
                  f"{len(generated)-2} overlay edits. No audio banks. Destination {target}", flush=True)
            if preflight:
                return target
            target.mkdir(exist_ok=False)
            for relative in sorted(sources | generated.keys() | plugins.keys()):
                output = target / relative
                if output.resolve() != output:
                    raise ValueError(f"Refusing redirected destination {relative}")
                output.parent.mkdir(parents=True, exist_ok=True)
                with output.open("xb") as dst:
                    if relative in generated:
                        dst.write(generated[relative])
                    elif relative in plugins:
                        with archive.open(plugins[relative]) as src:
                            shutil.copyfileobj(src, dst)
                    else:
                        with (GAME / relative).open("rb") as src:
                            shutil.copyfileobj(src, dst)
    return target


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fresh", required=True, metavar="LABEL", help="Create a new RenderingLab/RTX-LABEL")
    parser.add_argument("--controls", action="store_true", help="Include the lab-only DLSS/DLAA menu")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--build", action="store_true", help="Build the new lab editor module")
    mode.add_argument("--preflight", action="store_true", help="Check inputs in memory without writing or building")
    args = parser.parse_args()
    try:
        lab = sync(args.fresh, args.controls, args.preflight)
    except (ValueError, OSError, KeyError, zipfile.BadZipFile) as error:
        parser.error(str(error))
    if args.build:
        sys.exit(subprocess.call([sys.executable, "-I", "-B", "Tools/Vectra.py", "build", "--workspace"], cwd=lab))
