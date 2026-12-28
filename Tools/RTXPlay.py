"""Local solo RTX beta. The normal game never discovers these plugins or saves.

Run prepare once with the local SDK, then check before using Play-RTX.cmd.
Tests use new profiles. Rain runs use real audio and the uncapped editor game.
"""
import argparse
import json
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile

GAME = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(GAME / "Tools"))
import RTXLab

LABEL = "Play51"
LAB = RTXLab.LABS / ("RTX-" + LABEL)
PROFILE = LAB / "Saved/RTXPlayer"
# preset, render percentage. Balanced refers to Unreal lighting, not a DLSS scale.
ROUTES = {"dlaa": (2, 100), "dlss": (2, 67), "balanced": (1, 100)}
QUALITY_CONTROLS = {
    "r.Lumen.ScreenProbeGather.TracingOctahedronResolution": 5,
    "r.Lumen.ScreenProbeGather.DownsampleFactor": 32,
    "r.Lumen.Reflections.DownsampleFactor": 2,
    "r.VolumetricFog.GridSizeZ": 72,
    "r.Shadow.Virtual.SMRT.RayCountDirectional": 3,
    "r.Shadow.Virtual.SMRT.RayCountLocal": 2,
    "r.Shadow.Virtual.SMRT.SamplesPerRayDirectional": 2,
    "r.Shadow.Virtual.SMRT.SamplesPerRayLocal": 2,
}


def prepare():
    """Create the opt-in copy once. Never replace existing labs or profiles."""
    RTXLab.sync(LABEL, playable=True)
    return run_tool("build")


def run_tool(mode, *options):
    return subprocess.call([sys.executable, "-I", "-B", "Tools/Vectra.py", mode, "--workspace", *options],
                           cwd=LAB)


def check():
    if LAB.resolve() != LAB or not (LAB / "Vectra.uproject").is_file():
        raise ValueError("RTX play copy unavailable. Use the ordinary launcher or prepare the private RTX build.")
    project = json.loads((LAB / "Vectra.uproject").read_bytes())
    enabled = {p["Name"] for p in project["Plugins"] if p.get("Enabled")}
    if (enabled.intersection(RTXLab.PLUGINS) != set(RTXLab.PLAY_PLUGINS)
            or "Reflex" not in enabled or project["EngineAssociation"] != "5.9"):
        raise ValueError("Unexpected NVIDIA plugin selection")
    for item in ("Plugins/DLSS/Binaries/ThirdParty/Win64/nvngx_dlss.dll",
                 "Plugins/DLSS/Binaries/Win64/UnrealEditor-DLSS.dll",
                 "Plugins/StreamlineNGXCommon/Binaries/Win64/UnrealEditor-StreamlineNGXCommon.dll"):
        if not (LAB / item).is_file():
            raise ValueError(f"Missing RTX component {item}")
    v = runpy.run_path(str(LAB / "Tools/Vectra.py"))
    engine = v["find_engine"]("5.9", None)
    if not engine or not v["built_module_is_current"](engine):
        raise ValueError("RTX editor build is missing or out of date. The normal launcher is independent.")
    print("Silicon Envy | RTX beta | separate company saves | DLAA at native resolution on first launch",
          flush=True)
    return v, engine


def game_args(v, engine, profile, test=None):
    if profile.resolve() != profile or not profile.is_relative_to(LAB / "Saved"):
        raise ValueError("Expected isolated RTX profile")
    if (test is None) != (profile == PROFILE):
        raise ValueError("Use a fresh profile for verification")
    exe = "UnrealEditor-Cmd.exe" if test else "UnrealEditor.exe"
    args = [engine / "Binaries/Win64" / exe, LAB / "Vectra.uproject", *v["SOLO_OPTIONS"],
            "-game", "-NoLiveCoding", "-NoP4", "-d3d12", "-NoZenAutoLaunch", "-NoTrace",
            "-NoShaderWorker", "-unattended", "-DDC=(InstalledEnginePak,Local)", v["VIEWPORT_LOG"],
            f"-UserDir={profile}", f"-LocalDataCachePath={LAB / 'DerivedDataCache'}",
            f"-abslog={profile / 'RTX.log'}"]
    commands = v["NATIVE_SCALE"]
    if not test:
        args += [v["game_resolution"](False), "-forcelogflush"]
        if v["interrupted_play"](profile / "RTX.log"):
            args.append("-VectraPreviousExit")
    else:
        args += ["-NoCrashDialog", "-NoScreenMessages", "-nosplash", "-RenderOffscreen",
                 "-ForceRes", "-windowed", "-ResX=3840", "-ResY=2160", "-Multiprocess"]
        if test in ("title", "fallback"):
            args += ["-RTXPlayTitleQA"]
            if test == "fallback":
                args += ["-RTXForceFallback"]
        elif test in ROUTES:
            preset, scale = ROUTES[test]
            args += ["-VectraWalkTest", "-VectraOutdoor", "-VectraRainRoute", "-VectraProfile",
                     f"-VectraPreset={preset}", "-RTXPlayTest", "-VectraScale=" + ("3" if scale == 100 else "1")]
            commands = "t.MaxFPS 0,r.VSync 0,r.DynamicRes.OperationMode," + commands
            if preset == 2:
                commands += "," + ",".join(QUALITY_CONTROLS)  # Read back only.
        else:
            raise ValueError("Unknown test")
    return args + [f"-ExecCmds={commands}"]


def play(v, engine):
    args = game_args(v, engine, PROFILE)
    PROFILE.mkdir(parents=True, exist_ok=True)
    v["workspace_environment"]()
    return subprocess.call(args, cwd=LAB, env=v["tool_environment"]())


def verify_log(report, mode):
    """Validate actual feature creation and source/destination sizes, not the menu label."""
    for problem in ("Workshop audio bank missing", "Rooms.pcm missing", "Invalid or oversized audio page",
                    "Fatal error", "Assertion failed", "GPU Crashed",
                    "LogDLSS: Error:", "LogDLSSNGXRHI: Error:", "Ensure condition failed"):
        if problem in report:
            raise ValueError(problem)
    features = re.findall(r"Creating\s+NGX DLSS Feature\s+SrcRect=\[0x0->(\d+)x(\d+)\], "
                          r"DestRect=\[0x0->(\d+)x(\d+)\].*?NGXPerfQuality=(\w+).*?DenoiseMode=Off", report)
    required = ["FAudioMixerWasapi initialized:", "Starting AudioMixerPlatformInterface::RunInternal()",
                "VECTRA_AIRWAVES ", "VECTRA_ROOM_TAKES ", "Log file closed"]
    if mode in ("title", "fallback"):
        required += ["VECTRA_PLAY_STARTED", f"RTX_PLAY_TITLE temporal={0 if mode == 'fallback' else 3} scale=100 title=1"]
    if mode == "fallback":
        required += ["RTX_PLAY_FALLBACK", "RTX_LAB temporal=0 scale=100 available=0 enabled=0"]
        if re.search(r"Creating\s+NGX DLSS Feature", report):
            raise ValueError("Fallback still created an NGX feature")
    else:
        preset, scale = ROUTES[mode] if mode in ROUTES else (2, 100)
        required += [f"RTX_LAB temporal=3 scale={scale} available=1 enabled=1"]
        if not features or len(features) != len(re.findall(r"Creating\s+NGX DLSS Feature", report)):
            raise ValueError("Missing NGX feature creation")
        expected = {(3840, 2160)} if scale == 100 else {(2573, 1448), (2573, 1447)}
        for w, h, x, y, quality in features:
            if ((x, y) != ("3840", "2160") or quality != ("DLAA" if scale == 100 else "MaxQuality")
                    or (int(w), int(h)) not in expected):
                raise ValueError(f"Unexpected NGX dimensions or quality {features}")
    if mode in ROUTES:
        if report.count("VECTRA_OUTDOOR_STEP") != 26:
            raise ValueError("Incomplete rain route")
        rain = re.findall(r"VECTRA_ROUTE_RAIN ([\d.]+) damp=([\d.]+)", report)
        if len(rain) != 26 or any(not .99 <= float(n) <= 1 for pair in rain for n in pair):
            raise ValueError("Expected peak rain across the whole route")
        required += ["VECTRA_ROUTE_RADIO 1", "VECTRA_OUTDOOR_PASS",
                     f"REALISM_GRAPHICS preset={preset} percent={scale} limit=0 "
                     f"shadow={preset} reflections={preset} indirect={preset} showFPS=0"]
        controls = {"r.ScreenPercentage": scale, "r.SecondaryScreenPercentage.GameViewport": 100,
                    "r.DynamicRes.OperationMode": 0, "r.VSync": 0, "t.MaxFPS": 0}
        if preset == 2:
            controls.update(QUALITY_CONTROLS)
        for key, value in controls.items():
            actual = re.findall(rf'{re.escape(key)}\s*=\s*"([^"]*)"', report, re.I)
            if not actual or any(float(x) != value for x in actual):
                raise ValueError(f"Unexpected {key} {actual}")
    for item in required:
        if item not in report:
            raise ValueError(f"Missing {item}")
    return features


def verify_menu():
    """Require the actual render path to agree with the choices clicked by gameplay QA."""
    logs = LAB / "Saved/Logs"
    main = (logs / "VectraGraphics.log").read_text(encoding="utf-8-sig", errors="replace")
    restart = (logs / "VectraGraphicsrestart.log").read_text(encoding="utf-8-sig", errors="replace")
    index = 0
    for token in ("RTX_LAB temporal=3 scale=67 available=1 enabled=1", "NGXPerfQuality=MaxQuality(",
                  "RTX_LAB temporal=3 scale=100 available=1 enabled=1", "NGXPerfQuality=DLAA(",
                  "RTX_LAB temporal=2 scale=100 available=1 enabled=0", "VECTRA_GRAPHICS_PASS"):
        index = main.find(token, index)
        if index < 0:
            raise ValueError(f"Missing RTX menu transition {token}")
    if ("RTX_LAB temporal=2 scale=100 available=1 enabled=0" not in restart
            or "VECTRA_GRAPHICSRESTART_PASS" not in restart):
        raise ValueError("TSR restore after switching off NVIDIA modes failed")


def verify(v, engine, mode):
    parent = LAB / "Saved/RTXChecks"
    parent.mkdir(parents=True, exist_ok=True)
    profile = Path(tempfile.mkdtemp(prefix=mode + "-", dir=parent))
    print(f"{mode} | {profile}", flush=True)
    args = game_args(v, engine, profile, mode)
    v["workspace_environment"]()
    with (profile / "console.txt").open("wb") as out:
        subprocess.run(args, cwd=LAB, env=v["tool_environment"](), check=True, stdout=out,
                       stderr=subprocess.STDOUT, timeout=240)
    report = (profile / "RTX.log").read_text(encoding="utf-8-sig", errors="replace")
    print(mode, verify_log(report, mode))
    if mode in ROUTES:
        import FrameReview
        csv, = (profile / "Saved/Profiling/CSV").glob("*.csv")
        print(json.dumps(FrameReview.frame_data(csv)))
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("play", "prepare", "check", "graphics", "saves", "title",
                                         "fallback", *ROUTES))
    mode = parser.parse_args().mode
    if mode == "prepare":
        return prepare()
    v, engine = check()
    if mode == "check":
        return 0
    import StudioLocal
    with StudioLocal.workload():
        if mode == "play":
            return play(v, engine)
        if mode == "graphics":
            status = run_tool("graphics", "--no-build", "--res", "1920x1080")
            if not status:
                verify_menu()
            return status
        if mode == "saves":
            return run_tool("saves", "--no-build")
        return verify(v, engine, mode)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
        print(f"RTX beta | {error}", file=sys.stderr)
        sys.exit(1)
