# MGW contacts in a Win64 game

Use the licensed workstation. The private MGW Sound Design agreement permits editing recordings and incorporating them into commercial games. Attribution is optional. It forbids distributing sounds separately, including edited takes. Keep the purchased ZIP, source WAVs, licence, receipt and audition bank private. Never publish the intermediate bank, a bank-only pak, a proof directory or a source archive containing them. Pak storage integrates files into the game. It does not guarantee secrecy.

## Inputs and receipt

The [register](AudioAssets.csv) covers 109 source pairs. The approved build has 39 mono 48 kHz edits, 822,600 bytes, SHA-256 `587ae21f8b8468cfbbbd644a3ca038e6d26469dca37e513b50e5b39d8a5e4aa0`. The licence digest is pinned in the staging tool. Review any change to these pins with Sound before rebuilding.

Run from VectraReal with Python 3.10+ and NumPy. Restore missing private inputs using the [audio production procedure](AudioProduction.md). Do not regenerate the register. The editor keeps its audition path and fallback.

1. After cleaning build outputs, run `python -I -B Tools/StageHardware.py prepare`. It checks the licence, runs `PrepareHardwareAudio.py --check` against the 218 originals and compares the bank digest. It copies only the verified bytes into the ignored build directory. An unexpected existing file blocks preparation. Investigate it before retrying.
2. Run `python -I -B Tools/StageHardware.py check` before staging, including any incremental or skipped build. For actual Win64 Game targets the module rule checks size and SHA-256 and adds one UFS dependency at `$(ProjectDir)/Binaries/Win64/WorkshopAudio/Hardware.pcm`. It never stages the source tree. Project generation and editor builds do not require the bank.
3. Build and cook the Win64 game with pak enabled. Keep the bank in the ordinary game pak alongside other content. Never use loose staging, a separate audio chunk or a wildcard copy of Binaries or Saved. Check that the game receipt lists the exact path as UFS. Read it with Unreal file APIs relative to `FPaths::ProjectDir()`. Do not use an operating-system file handle for a virtual path.
4. Before distribution run `python -I -B Tools/StageHardware.py audit --package "PATH_TO_STAGED_WINDOWS_ROOT"` on the complete staged tree. Require exit zero. Reject any loose bank, source material, missing or duplicate pak entry, separate bank-only archive, unreadable index, wrong mount or byte mismatch. Review the stage manifests for other private files. The tool recognizes registered source names and inspects readable pak indexes. It cannot identify every renamed asset or inspect encrypted indexes and IoStore payloads. Hold release if the package cannot be verified.
5. Launch the actual staged game without the private audition folder and verify a hardware take plays at installation and removal. Check mute, variation and contact timing on headphones and speakers. Preserve a clean editor fallback test. Record the game build, receipt and listening results before sign-off.

## Private proof

`python -I -B Tools/StageHardware.py proof` uses the installed UE 5.9 UnrealPak and a temporary directory in Saved/HardwareQA. Supply `--engine PATH_TO_UE_5.9` if needed. It compresses the verified bank, checks the listed mount, extracts only Hardware.pcm, verifies the exact digest, and cleans up. This proof does not populate the build directory.

On 22 December 2026, UE 5.9.0 build 61469031 passed the private round trip at `../../../Vectra/Binaries/Win64/WorkshopAudio/Hardware.pcm`. Negative checks rejected a loose bank and a same-size wrong digest. The later Home Studio 0.20.2 R2 private Development build passed UAT staging and the pak audit. The executable confirmed all 39 edits at 48 kHz and a silent mute segment in the rendered stereo mix. [Round 28B](PlaytestBrief.md) records the build and scope. Hearing installation and removal in context on headphones and speakers, a clean-PC launch and release clearance remain separate checks. Keep all QA banks and mixes private.
