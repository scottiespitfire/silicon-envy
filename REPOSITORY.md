# Private development repository

Silicon Envy: GPU Tycoon. Proprietary project; no open-source license is granted. Keep this repository private unless the owner expressly approves wider access.

- Unreal Engine 5.9 (Windows), Git LFS for Unreal assets and large authoring files.
- Clone with Git LFS installed (`git lfs install`, then `git clone` and `git lfs pull`). Keep generated build files, local saves, caches, logs, credentials and playtest recordings outside Git.
- Audio: `Content/WorkshopAudio/Foley.pcm` and `Court.pcm` are documented CC0 effects in `Content/WorkshopAudio/Credits.txt`. The mixed room bank `Rooms.pcm`, MGW source assets, license, receipts, isolated `Hardware.pcm`, and integrated-game-only `Craft.pcm` and `Rewards.pcm` stay local. Restore required content from an authorized workstation and follow `Design/HardwareStaging.md` and `Design/AudioProduction.md`. This repository alone is not a complete distributable build.
- Keep third-party asset licenses and provenance in the game's asset registers. Verify permissions before sharing any new raw asset or adding collaborators. Do not add credentials, packaged builds or private audio to Git.
- Maintain one shared `main` branch. Coordinate one owner per file, preserve checkpoint history and run relevant regression tests before integrating. Never force-push to overwrite history.
