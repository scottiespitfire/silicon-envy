# Silicon Envy studio

**Active project.** Work from this directory. The folder suffix is a historical label. Check `ProjectVersion` in [DefaultGame.ini](Config/DefaultGame.ini) and read [StudioQueue](Design/StudioQueue.md) from the top. The sibling VectraReal and Vectra checkouts are historical. On the studio machine, Design/LocalOnly contains the complete playtest and handbook records. Keep those files local. Keep the audio dependencies at their existing paths.

**Desktop handoff.** Maintain one **Silicon Envy VERSION - GPU Tycoon** shortcut to this project's `Play-VectraReal.cmd` with Logo 03 from `Build/Windows/Application.ico`. For each handoff, sync the launcher title with ProjectVersion, then run `.\Tools\CheckLauncher.ps1 -Sync` to rename the existing shortcut and refresh its tooltip. Run `.\Tools\CheckLauncher.ps1` on the studio PC and `python -I -B Tools/Vectra.py check` before handoff. Reuse the installed shortcut for future milestones.

**Contributors.** [Windows setup](REPOSITORY.md) covers a fresh source checkout and the private audio boundary. This GitHub repository is public. Verify staged paths before publishing. Use the single shared main branch and never force-push.

Scott starts each playtest with **New Game**. Use a fresh company in an isolated profile for the main test route. Leave his personal slots alone and skip routine checksums, backups and reports on them. Use disposable test saves for persistence and migration checks when relevant.

The permanent visual standard is [Round 22](Design/RealismDirective.md). Read the [current review](Design/RealismReview.md), [coverage checklist](Design/RealismCoverage.md), local art inventory (generate with `python -I -B Tools/Materials/AuditArt.py`) and [surface register](Design/SurfaceAssets.csv). Include fur, hair, feathers, grass, leaves, water and skin in every review. Check the view in motion at walking height and at interaction distance, with weather, shadows, temporal reconstruction, reduced motion, contact sounds and the low preset. Verify silhouettes as well as materials. Test both visual progression modes against the same jobs and saves.

Keep experimental providers confined to RenderingLab. Keep native and TSR usable. No purchases or new subscriptions without Scott's approval. Archive working sources and verify isolated saves before delivery. Report native, upscaled and generated rates separately. Record the exact build, device, profile, weather and 1% low. Remove no production safety workaround without regression evidence.

Scott’s local Codex CLI is the studio’s backend and debugging lead. Route backend, crash, performance, build and tooling investigations to this existing teammate using the [Local Codex handoff](VECTRA-Studio.md#local-codex--backend-and-debugging-lead). The director retains integration and verification responsibility.

Scott wants every playtest shared with the entire team. Read [StudioQueue](Design/StudioQueue.md) and the assigned portion of [playtest history](Design/PlaytestBrief.md), [the studio handbook](VECTRA-Studio.md) or README as needed. Check the current game version and git changes before relying on any older brief.

The coordinating agent is the studio director. Own prioritization, delegation, decisions, integration, testing and the milestone review. When Scott gives first impressions, a bug report or a change in direction, record the feedback and the build first. Keep the player's experience separate from the team's diagnosis. Preserve positive feedback too.

**Current assignments and team policy** are in [StudioQueue](Design/StudioQueue.md). Start there. The director publishes one versioned update for the studio. Assign only relevant existing owners in substantial batches. One writer per file. Only the director edits the combined checklist and integrates. Use direct messages when available or the assigned specialist's own handoff. Confirm file access once. Do not browse project chats for routine coordination.

## Working agreements

- [Architecture](Design/Architecture.md) maps gameplay, tests and integration boundaries. [Acceptance](Design/Acceptance.md) gives the solo verification commands. The queue links the active backlog and prior evidence.
- For studio work, follow the local specialist instructions in Design/StudioStandards.md when available. Public contributors can use the work areas and acceptance criteria in the [current handoff](Design/StudioQueue.md).
- Local main is the integration branch. Record the base revision and assigned paths. Review changes before staging named files only. Only publish with explicit approval. Keep credentials, private banks and internal history out of the public tree. See [repository setup](REPOSITORY.md).
- Targeted tests support iteration. Keep full verification at the milestone boundary. Automated success, native performance and human feedback are separate decisions.
