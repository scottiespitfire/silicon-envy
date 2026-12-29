# Building Silicon Envy on Windows

The current development build is **0.21.55**. The game runs from the Unreal Editor module. The repository is public. The project is proprietary and does not grant an open-source license. Keep licensed media, keys, local profiles and build outputs out of Git.

## First checkout

Install Git with Git LFS, 64-bit Python 3.12 or newer on PATH, Unreal Engine 5.9, and Visual Studio 2022 or Build Tools with MSVC v143 x64, Game development with C++ and a Windows SDK. We tested UE 5.9.0 with MSVC 14.44 and SDK 10.0.26100.0. Use a short writable folder outside any existing checkout.

```powershell
git lfs install
git clone https://github.com/scottiespitfire/silicon-envy.git
Set-Location silicon-envy
git lfs pull
git lfs fsck
python -I -B Tools/Vectra.py build --workspace
python -I -B Tools/Vectra.py check
python -I -B Tools/Vectra.py smoke --workspace --no-build
```

Look for `Editor module: ready` and `PASS - VECTRA smoke test`. The smoke test runs without a graphics window. Launch the actual game with `.\Play-VectraReal.cmd` and confirm **0.21.55** at the bottom of the main menu. Use **New Game**. The project and module are named Vectra. No sibling folders or personal saves are needed to start.

For an optional desktop shortcut run `.\Tools\CheckLauncher.ps1 -Sync` from PowerShell. Run it without `-Sync` for a read-only check. It refuses to redirect a link belonging to another checkout. Use the same checkout for future versions.

## Working together

1. Start from `main`. Run `git status --short`, then `git pull --ff-only` and `git lfs pull` with a clean working tree. On divergence, stop and reconcile with the other contributor. Never force-push.
2. Read the [studio handoff](Design/StudioQueue.md) and [code map](Design/Architecture.md). Agree on file ownership before editing shared includes, save data or binary assets. The director maintains the combined queue. Co-op is on hold.
3. Run `.\Tools\WorkflowModels.cmd` for the C++ model tests and the [relevant Unreal checks](Design/Acceptance.md). Include reproduction steps, changed paths, validation and known gaps with your changes. Keep generated evidence local.
4. Stage only the intended files. Review `git diff --cached --stat` and `git diff --cached --check`. Commit and fetch again before sharing changes. With write access, push to the shared main branch only after coordination. Without it, share a patch with the director.

## Which sounds are included?

`Content/WorkshopAudio/Foley.pcm` and `Court.pcm` are the CC0 effects described in [Credits.txt](Content/WorkshopAudio/Credits.txt). The editor uses fallback sounds when the private hardware, room, craft, reward, airwaves and cast banks are absent. The 0.21.39 build and smoke were checked with only tracked files and the ten LFS assets; 0.21.46 also passed an isolated Windows release build, using the approved game-only audio banks. The standalone EXE is available on the [v0.21.55 release page](https://github.com/scottiespitfire/silicon-envy/releases/tag/v0.21.55). Full studio audio QA and packaging require the licensed workstation.

Leave `Rooms.pcm`, `Hardware.pcm`, `Craft.pcm`, `Rewards.pcm`, `Airwaves*.pcm`, `Cast*.pcm`, MGW sources, license documents, purchase receipts and raw auditions off GitHub. Do not bypass the Windows Game packaging check. See [hardware staging](Design/HardwareStaging.md) and [audio production](Design/AudioProduction.md).
