"""Short, offscreen local-workshop route with its own profile and no player slot."""
from pathlib import Path
import subprocess
import sys
import tempfile

PROJECT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT / "Tools"))
import Vectra

def run(preset):
    engine = Vectra.find_engine("5.9", None)
    if not engine or not Vectra.built_module_is_current(engine):
        raise SystemExit("Build the editor first.")
    parent = PROJECT / "Saved" / "Block48QA"
    parent.mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix="Board-",dir=parent))
    print(folder, flush=True)
    log = folder / "Board.log"
    command = [
        engine / "Binaries/Win64/UnrealEditor-Cmd.exe", Vectra.PROJECT, "-game", "-nosound",
        "-unattended", "-nosplash", "-NoP4", "-NoLiveCoding", "-NoCrashDialog",
        "-NoTrace", "-DDC=(InstalledEnginePak,Local)", "-NoZenAutoLaunch",
        f"-UserDir={folder}", f"-LocalDataCachePath={PROJECT / 'DerivedDataCache'}", f"-abslog={log}",
        *Vectra.SOLO_OPTIONS, "-Multiprocess", f"-VectraPreset={Vectra.PRESETS[preset]}", "-VectraScale=3",
        "-VectraWalkTest", "-VectraLocalBoardTest", "-d3d12", "-RenderOffscreen", "-windowed",
        "-ForceRes", "-ResX=1920", "-ResY=1080", "-NoScreenMessages", "-NoShaderWorker",
        Vectra.VIEWPORT_LOG, f"-ExecCmds=t.MaxFPS 45,{Vectra.NATIVE_SCALE}"]
    with (folder / "console.log").open("wb") as output:
        result = subprocess.run(command, cwd=PROJECT, env=Vectra.tool_environment(), timeout=135,
                                stdout=output, stderr=subprocess.STDOUT)
    report = log.read_text(encoding="utf-8-sig", errors="replace")
    for line in report.splitlines():
        if any(tag in line for tag in ("VECTRA_LOCAL_BOARD", "Error:", "Fatal error", "Ensure condition")):
            print(line)
    for shot in ("Door", "Lens", "Local", "Sleeve", "Exhibit", "Service", "Home", "Edition", "Review"):
        if not (folder / "Saved" / f"{shot}48.png").is_file():
            raise SystemExit("Missing in-game capture " + shot)
    for shot in ("Actions49", "Memory49", "Locked49", "Socket50", "Goals50", "Frontage50"):
        if not (folder / "Saved" / f"{shot}.png").is_file():
            raise SystemExit("Missing in-game capture " + shot)
    if "Set new viewmode:" in report:
        raise SystemExit("A board shortcut changed the rendering mode.")
    if result.returncode or "VECTRA_LOCAL_BOARD_PASS" not in report:
        raise SystemExit(1)

if __name__ == "__main__":
    run("performance" if "--low" in sys.argv else "quality")
