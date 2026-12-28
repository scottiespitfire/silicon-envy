"""Private Win64 Development package QA. Never stages the source workspace."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
REVIEW = ROOT / "Saved/WinReview28"
ARCHIVE = ROOT.parent / "Preserved/Silicon-Envy-0.20.1-Apartment-Workshop.zip"
DIGEST = "668d92f48e53ef85266fdcbd34147c55b6dedecd347aee5adee2d45a0e7e77f6"
LIVE_RULES = ("Config/DefaultGame.ini", "Source/Vectra/Vectra.Build.cs")
LAUNCH = runpy.run_path(str(ROOT / "Tools/Vectra.py"))
BANK = runpy.run_path(str(ROOT / "Tools/StageHardware.py"))
IDENTITY = ("Fonts/OFL.txt", "Fonts/SourceCodePro-Medium.ttf", "Fonts/SourceCodePro-SemiBold.ttf",
            "Fonts/SourceCodePro-Bold.ttf", "Logo03/SE-03-Icon.png", "Logo03/SE-03-Horizontal.png")
EXTRA = [BANK["RELATIVE"], *(f"Content/Founders/Cast{i}.sev" for i in range(4)), "Content/Founders/Sam50.sev", *("Content/Identity/" + name for name in IDENTITY),
         *("Content/WorkshopAudio/" + name for name in ("Court.pcm", "Rooms.pcm", "Foley.pcm", "Credits.txt"))]


def check_path(path):
    if path.resolve() != path:
        raise ValueError(f"Refusing redirected path: {path}")
    return path


def prepare(game, archive_file, digest):
    check_path(game)
    if game.exists():
        raise ValueError("Select a fresh review name")
    data = BANK["verify"](ROOT / BANK["RELATIVE"])
    if hashlib.sha256(archive_file.read_bytes()).hexdigest() != digest.lower():
        raise ValueError("The verified workshop snapshot has changed")
    game.mkdir(parents=True)
    with zipfile.ZipFile(archive_file) as archive:
        if archive_file == ARCHIVE and len(archive.infolist()) != 265:
            raise ValueError("Wrong snapshot size")
        for entry in archive.infolist():
            name = entry.filename.removeprefix("VectraReal/")
            if entry.is_dir() or (name not in ("Vectra.uproject", "Tools/Blender/FanGeometry.inl",
                    "Build/Windows/Application.ico", "Content/Splash/Splash.png", *EXTRA[1:]) and
                    not name.startswith(("Source/", "Config/Default", "Content/Vectra/Art/"))):
                continue
            dst = check_path(game / name)
            if not dst.is_relative_to(game):
                raise ValueError(name)
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(archive.read(entry))
    for name in LIVE_RULES:
        shutil.copyfile(check_path(ROOT / name), game / name)
    bank = game / BANK["RELATIVE"]
    bank.parent.mkdir(parents=True, exist_ok=True)
    bank.write_bytes(data)
    BANK["verify"](bank)
    print("Isolated snapshot with current packaging rules:", archive_file.name, digest, game, flush=True)


def content_check(game, engine, run, solo):
    """Prove the UFS payload, not the UAT receipt, executable or runtime mount."""
    cooked = game / "Saved/Cooked/Windows"
    files = {item.relative_to(cooked).as_posix(): check_path(item) for item in cooked.rglob("*")
             if item.suffix.lower() in {".uasset", ".uexp", ".ufont", ".ubulk", ".umap", ".ushaderbytecode"}
             and "Metadata" not in item.parts}
    required = ["Engine/Content/Maps/Entry.umap",
                "Engine/Content/EngineDebugMaterials/M_SimpleUnlitTranslucent.uasset",
                "Engine/Content/EngineMaterials/Widget3DPassThrough_Opaque.uasset",
                "Engine/Content/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.uasset",
                "Vectra/Content/Vectra/Art/M_Envy.uasset",
                "Vectra/Content/Vectra/Art/T_EnvyHome.ubulk", "Vectra/Content/Vectra/Art/T_EnvyWorks.ubulk",
                *[f"Vectra/Content/ShaderArchive-{name}-PCD3D_SM{sm}-PCD3D_SM{sm}.ushaderbytecode"
                  for sm in (5, 6) for name in ("Global", "Vectra")]]
    if set(required) - files.keys():
        raise ValueError(f"Missing cooked files: {set(required) - files.keys()}")
    files.update({"Vectra/" + name: check_path(game / name) for name in EXTRA})
    for name, path in files.items():
        if not path.stat().st_size:
            raise ValueError(f"Empty asset: {name}")
    if not (game / "Content/Splash/Splash.png").read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
        raise ValueError("Invalid NonUFS splash")
    with tempfile.TemporaryDirectory(prefix="Content-", dir=game.parent) as temp:
        work = Path(temp)
        response = work / "Files.txt"
        package = work / "QA"
        package.mkdir()
        pak = package / "Workshop.pak"
        response.write_text("".join(f'"{src.as_posix()}" "../../../{path}"\n' for path, src in files.items()),
                            encoding="utf-8")
        restored = work / "Restored"
        for action, options in (("Create", [f"-Create={response}"]), ("Test", ["-Extract", restored])):
            run([engine / "Binaries/Win64/UnrealPak.exe", pak, *options, f"-UserDir={work}",
                 f"-abslog={game.parent / ('Content' + action + '.log')}", "-NoSaveConfig", *solo])
        recovered = {p.relative_to(restored).as_posix(): p for p in restored.rglob("*") if p.is_file()}
        if recovered.keys() != files.keys():
            raise ValueError("Extracted file list differs from the requested payload")
        for name, src in files.items():
            if hashlib.sha256(src.read_bytes()).digest() != hashlib.sha256(recovered[name].read_bytes()).digest():
                raise ValueError(f"Recovered bytes differ: {name}")
        run([sys.executable, "-I", "-B", ROOT / "Tools/StageHardware.py", "audit", "--package", package])
    print(f"Content-only QA recovered {len(files)} matching SHA-256s. Temporary pak removed. No executable tested.")


def game_receipt(game):
    receipt = LAUNCH["read"](check_path(game / "Binaries/Win64/Vectra.target"))
    if (receipt["TargetName"], receipt["TargetType"], receipt["Platform"], receipt["Configuration"]) != (
            "Vectra", "Game", "Win64", "Development"):
        raise ValueError("Need the Development Win64 game receipt")
    dependencies = [(item["Path"].replace("\\", "/"), item["Type"]) for item in receipt["RuntimeDependencies"]]
    for resource in [BANK["RELATIVE"], *("Content/Identity/" + item for item in IDENTITY), "Content/Splash/Splash.png"]:
        kind = "NonUFS" if resource.endswith("Splash.png") else "UFS"
        if dependencies.count(("$(ProjectDir)/" + resource, kind)) != 1:
            raise ValueError(f"Wrong or missing {kind} receipt entry: {resource}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("step", choices=["prepare", "build", "editor", "game", "cook", "assets",
                                         "stage", "audit", "smoke", "audio", "starter", "saves"])
    parser.add_argument("--bench-keys", action="store_true", help="Use the keyboard-only starter bench fixture")
    parser.add_argument("--run", default="r1")
    parser.add_argument("--snapshot", help="Verified later ZIP filename under Preserved, for prepare only")
    parser.add_argument("--sha256")
    args = parser.parse_args()
    if not re.fullmatch("[a-zA-Z][a-zA-Z0-9_-]{0,18}", args.run):
        parser.error("Use a short review name")
    folder = check_path(REVIEW / args.run)
    game = check_path(folder / "Project")
    if args.step == "prepare":
        if args.snapshot or args.sha256:
            if not (args.snapshot and args.sha256 and Path(args.snapshot).name == args.snapshot
                    and args.snapshot.lower().endswith(".zip") and re.fullmatch("[0-9a-fA-F]{64}", args.sha256)):
                parser.error("Provide a preserved ZIP filename and its verified SHA-256")
            prepare(game, check_path(ARCHIVE.parent / args.snapshot), args.sha256)
        else:
            prepare(game, ARCHIVE, DIGEST)
        return
    project = check_path(game / "Vectra.uproject")
    if not project.is_file():
        parser.error("Run prepare first")
    BANK["verify"](game / BANK["RELATIVE"])
    override = os.getenv("UE_ROOT")
    engine = LAUNCH["find_engine"]("5.9", override)
    if not engine or (override and engine.resolve() != (Path(override) / "Engine").resolve()):
        parser.error("UE 5.9 is missing at the requested location. Refusing fallback to another installation.")
    if LAUNCH["read"](engine / "Build/Build.version")["Changelist"] != 61469031:
        parser.error("This private package review requires engine build 61469031")
    env = LAUNCH["tool_environment"]()
    for key, subfolder in {"TEMP": "tmp", "TMP": "tmp", "DOTNET_CLI_HOME": "net", "UBA_ROOT": "uba",
                           "uebp_LogFolder": "uatlog", "uebp_FinalLogFolder": "uatlog",
                           "uebp_EngineSavedFolder": "uat"}.items():
        local = check_path(folder / subfolder)
        local.mkdir(exist_ok=True)
        env[key] = str(local)
    xml = folder / "DefaultUE59.bin"
    xml.write_bytes(bytes([2]) + bytes(11))
    def run(command, cwd=game, timeout=None):
        subprocess.run(list(map(str, command)), cwd=cwd, env=env, check=True, timeout=timeout,
                       creationflags=subprocess.CREATE_NO_WINDOW, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    for mode, target in (("editor", "VectraEditor"), ("game", "Vectra")):
        if args.step in (mode, "build"):
            run([engine / "Build/BatchFiles/Build.bat", target, "Win64", "Development",
                 f"-Project={project}", "-WaitMutex", "-NoHotReloadFromIDE", "-NoUBA",
                 "-MaxParallelActions=6", f"-XmlConfigCache={xml}", f"-Log={folder / (target + '.log')}"])
    solo = ["-unattended", "-nosplash", "-NoP4", "-NoLiveCoding", "-NoCrashDialog", "-NoTrace",
            "-NoZenAutoLaunch", "-DDC=(InstalledEnginePak,Local)", f"-LocalDataCachePath={folder / 'ddc'}",
            *LAUNCH["SOLO_OPTIONS"]]
    stage = folder / "Stage"
    if args.step == "cook":
        run([engine / "Binaries/Win64/UnrealEditor-Cmd.exe", project, "-run=Cook", "-TargetPlatform=Windows",
             "-unversioned", "-nullrhi", "-nosound", "-stdout", "-UTF8Output", "-NoSaveConfig",
             f"-UserDir={game}", f"-abslog={folder / 'Cook.log'}", *solo])
    if args.step == "assets":
        content_check(game, engine, run, solo)
    if args.step in ("stage", "audit", "smoke", "audio", "starter", "saves"):
        game_receipt(game)
    if args.step == "stage":
        if not (game / "Saved/Cooked/Windows/Vectra").is_dir():
            raise ValueError("Cook the game first")
        run([engine / "Build/BatchFiles/RunUAT.bat", "BuildCookRun", f"-project={project}",
             "-nocompileuat", "-nocompileeditor", "-NoP4", "-NoAutoSDK", "-platform=Win64", "-clientconfig=Development",
             "-skipbuild", "-skipcook", "-stage", "-pak", "-skipiostore", "-nodebuginfo", "-unattended",
             "-utf8output", f"-stagingdirectory={stage}"])
    if args.step in ("audit", "stage", "smoke", "audio", "starter", "saves"):
        staged = check_path(stage / "Windows")
        run([sys.executable, "-I", "-B", ROOT / "Tools/StageHardware.py", "audit", "--package", staged])
        exe = check_path(staged / "Vectra/Binaries/Win64/Vectra.exe")
        if not exe.is_file() or not (staged / "Vectra.exe").is_file():
            raise ValueError("Missing game executable or bootstrap")
        splash = Path("Content/Splash/Splash.png")
        if (staged / "Vectra" / splash).read_bytes() != (game / splash).read_bytes():
            raise ValueError("Staged splash differs from source")
        print("Game receipt, splash, executable and hardware pak audit passed.")
    if args.step == "saves":
        # Two independent processes exercise disk migration, slot recovery,
        # stale writer and payment checks without touching the player's files.
        user = Path(tempfile.mkdtemp(prefix="savepair-", dir=folder))
        print("Isolated save pair:", user, flush=True)
        for phase in ("WRITE", "READ"):
            log = user / f"{phase}.log"
            command = [exe, *solo, f"-UserDir={user}", f"-abslog={log}", "-Multiprocess",
                       "-nosound", "-d3d12", "-RenderOffscreen", "-windowed", "-ForceRes", "-NoShaderWorker",
                       "-ResX=1920", "-ResY=1080", "-VectraSaveTest", "-VectraRetailFixture"]
            if phase == "WRITE":
                command.append("-VectraSaveWrite")
            run(command, cwd=exe.parent, timeout=220)
            report = log.read_text(encoding="utf-8-sig", errors="replace")
            marker = f"VECTRA_SAVE{phase}_PASS"
            required = [marker]
            if phase == "WRITE":
                required += ["VECTRA_SELLER_SAVE_PASS", "VECTRA_SAVE_FILES_PASS"]
                # Historical review folders predate ordered pads. Require the
                # extra fixture only for packages that contain this check.
                checks = game / "Source/Vectra/CompanySaveCheck.cpp"
                if "VECTRA_PAD_SAVE_PASS" in checks.read_text(encoding="utf-8-sig"):
                    required.append("VECTRA_PAD_SAVE_PASS")
            if any(tag not in report for tag in required) or any(tag in report for tag in
                    ("Ensure condition failed", "Fatal error:", "LogTemp: Error:", "LogEOSShared: FEOSSDKManager::Initialize",
                     "LogStudioTelemetry: Started", "LogAnalytics: Created an analytics provider")):
                raise ValueError(f"Inspect {log} for a failed save check")
            print(marker, flush=True)
    if args.step in ("smoke", "audio", "starter"):
        user = Path(tempfile.mkdtemp(prefix=args.step + "-", dir=folder))
        log = user / "Game.log"
        print("Isolated game profile:", user, flush=True)
        command = [exe, *solo, f"-UserDir={user}", f"-abslog={log}", "-Multiprocess"]
        if args.step == "smoke":
            command.extend(["-nosound", "-nullrhi", "-VectraSmoke"])
        else:
            command.extend(["-d3d12", "-RenderOffscreen", "-windowed", "-ForceRes", "-NoShaderWorker"])
            if args.step == "audio":
                command.extend(["-ResX=1280", "-ResY=720", "-VectraAudio", "-NonRealtimeAudio",
                                "-UseFixedTimeStep", "-fps=30", "-ExecCmds=t.MaxFPS 30"])
            else:
                command.extend(["-ResX=1920", "-ResY=1080", "-nosound", "-VectraFounderTest", "-VectraStarterTest"])
                if args.bench_keys:
                    command.append("-VectraBenchKeys")
        run(command, cwd=exe.parent, timeout=480)
        report = log.read_text(encoding="utf-8-sig", errors="replace")
        for issue in ("Ensure condition failed", "Fatal error:", "LogRuntimeTelemetry: Recording",
                      "LogStudioTelemetry: Started", "LogEOSShared: FEOSSDKManager::Initialize",
                      "LogModelContextProtocol: Registered", "LogAnalytics: Created an analytics provider",
                      "Missing or invalid private hardware bank", "Workshop audio bank missing", "LogTemp: Error:"):
            if issue in report:
                raise ValueError(f"Game log reports {issue}")
        marker = f"VECTRA_{args.step.upper()}_PASS"
        if marker not in report:
            raise ValueError(f"Missing {marker}")
        if args.step == "audio":
            if "Private hardware bank ready (39 takes, 48000 Hz)" not in report:
                raise ValueError("Could not confirm private UFS bank")
            LAUNCH["verify_mix"](user)
        if args.step == "starter":
            if "Identity: Source Code Pro Medium / SemiBold / Bold ready" not in report or "Identity: SE-03-" not in report:
                raise ValueError("Cannot confirm font and logo loading")
            for shot in ("StarterHUD", "StarterBench", "StarterRig", "StarterFirstSale") + (("CompanyPath", "StarterPads") if args.bench_keys else ()):
                if LAUNCH["png_resolution"](user / "Saved" / (shot + ".png")) != (1920, 1080):
                    raise ValueError(f"Missing or invalid {shot}")
        print(marker)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        if isinstance(error, subprocess.CalledProcessError) and error.stdout:
            print(error.stdout[-1600:].decode("utf-8", errors="replace"), file=sys.stderr)
        sys.exit(f"Package review stopped: {error}")
