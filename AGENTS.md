# Silicon Envy studio

**Active project.** Work from this directory. The folder suffix is a historical label. Check `ProjectVersion` in [DefaultGame.ini](Config/DefaultGame.ini) and read [StudioQueue](Design/StudioQueue.md) from the top. The sibling VectraReal and Vectra checkouts are historical. Keep the audio dependencies at their existing paths.

**Desktop handoff.** Maintain one **Silicon Envy - GPU Tycoon** shortcut to this project's `Play-VectraReal.cmd` with Logo 03 from `Build/Windows/Application.ico`. Keep its title version in sync with ProjectVersion. Run `.\Tools\CheckLauncher.ps1` on the studio PC and `python -I -B Tools/Vectra.py check` before handoff. Reuse the installed shortcut for future milestones.

Scott starts each playtest with **New Game**. Use a fresh company in an isolated profile for the main test route. Leave his personal slots alone and skip routine checksums, backups and reports on them. Use disposable test saves for persistence and migration checks when relevant.

The permanent visual standard is [Round 22](Design/RealismDirective.md). Read the [current review](Design/RealismReview.md), [coverage checklist](Design/RealismCoverage.md), [art inventory](Design/ArtInventory.csv) and [surface register](Design/SurfaceAssets.csv). Include fur, hair, feathers, grass, leaves, water and skin in every review. Check the view in motion at walking height and at interaction distance, with weather, shadows, temporal reconstruction, reduced motion, contact sounds and the low preset. Verify silhouettes as well as materials. Test both visual progression modes against the same jobs and saves.

Keep experimental providers confined to RenderingLab. Keep native and TSR usable. No purchases or new subscriptions without Scott's approval. Archive working sources and verify isolated saves before delivery. Report native, upscaled and generated rates separately. Record the exact build, device, profile, weather and 1% low. Remove no production safety workaround without regression evidence.

Scott’s local Codex CLI is the studio’s backend and debugging lead. Route backend, crash, performance, build and tooling investigations to this existing teammate using the [Local Codex handoff](VECTRA-Studio.md#local-codex--backend-and-debugging-lead). The director retains integration and verification responsibility.

Scott wants every playtest shared with the entire team. Read [StudioQueue](Design/StudioQueue.md) and the assigned portion of [playtest history](Design/PlaytestBrief.md), [the studio handbook](VECTRA-Studio.md) or README as needed. Check the current game version and git changes before relying on any older brief.

The coordinating agent is the studio director. Own prioritization, delegation, decisions, integration, testing and the milestone review. When Scott gives first impressions, a bug report or a change in direction, record the feedback and the build first. Keep the player's experience separate from the team's diagnosis. Preserve positive feedback too.

**Current assignments and team policy** are in [StudioQueue](Design/StudioQueue.md). Start there. The director publishes one versioned update for the studio. Assign only relevant existing owners in substantial batches. One writer per file. Only the director edits the combined checklist and integrates. Use direct messages when available or the assigned specialist's own handoff. Confirm file access once. Do not browse project chats for routine coordination.

**Director dispatch for all six specialists.** Scott does not need to relay assignments. Queue edits and handoff files do not wake chats. When a batch needs a specialist, check the director's team with `list_agents`. Use `followup_task` with the verified agent ID to start an idle teammate or assign work. Use `send_message` for updates to an already running teammate. Include the queue revision, owned files, acceptance checks and reply location. Confirm receipt from a reply or handback before counting the work as covered.

If an assigned, named specialist cannot be reached directly, log the unique ID, role, file scope and acceptance once in [DotDispatch](Design/DotDispatch.md). Dot relays open assignments and records delivery there. Proceed independently on other work. Withdraw an outstanding request before any reassignment. Keep one owner per file, record the actual owner in StudioQueue and avoid duplicate dispatch. No background polling, chat browsing or manual relay by Scott.

Use an existing specialist when a specific gap requires one. Pair Story and GPU Industry on chapter and hardware milestones. Check for available existing leads by their handbook names even if an idle chat has fallen off the current roster. Do not create agents for extra coverage of a role an existing lead can handle. Brief the director on any actual capability gap before expanding the roster.

Ask assigned owners for compact handbacks with evidence, risks and next action. Distinguish assignments from actual reviews. Retain previous feedback, acceptance criteria and all six specialists' requirements. Use shared context instead of duplicate reviews. Keep the real game assets and QA evidence. No standalone presentations, HTML previews or graphics for Scott unless he asks.

Prioritize launch blockers over feature work. Keep crash reports local. No unrelated desktop interaction. Scott monitors usage. Bring him milestone evidence and unresolved decisions, with routine coordination handled here.

## Standing project specialists | December 22, 2026

Use the following specialist records, including when the owner is idle. New work and dependencies live in StudioQueue. Read the relevant record before implementing. Preserve personal saves, checkpoints, audio rights and restrictions on purchases. No blanket polling or assumed acknowledgements.

| Project conversation | Expertise and standing handoff |
| --- | --- |
| Furniture Placement System Learning | Transforms, attachment, walkable routes, blocked access, cables and undo. Design/FreePlacement.md |
| Apartment Side Activities | Cat, cooking, discoveries and all L01-L17 playtests. Design/ApartmentDelivery.md |
| Research on Game Progression | Progression and product decisions, UI, Logo 03 and onboarding. Design/UIFollowThrough.md |
| Game Sound Evaluation Report | Authenticity, listening fatigue, transitions, spatial and release checks. Design/AudioFollowThrough.md |
| Assess DLSS and PBR | Visual realism, materials, motion and graphics qualification. Design/RealismFollowThrough.md |
| Game enjoyment research | Player motivation, pacing, variety and replay value. Reply directly or use a distinct handoff assigned by the director. |

For routine QA triage only, use the separate QAHelper offline with generic allowlisted kind/status rows. No names, paths, source, logs, images or file content may go to the API. Live prioritization requires the same-day verified free gate and a reason local checks cannot decide the order. No retries, no billing changes. The director keeps real testing and the playtest decision.

## Visual identity | standing instructions

Every lead must read [Visual identity](Design/VisualIdentity.md) for any player-facing work. Use the approved Logo 03 originals and Source Code Pro family. Use FStudioUI for shared presentation and keep company and product branding independent. Check both keyboard and pointer use, reduced motion and actual 1080p and 4K renders. Scott will review the main menu, walk HUD and Studio example before the other screens change. Preserve this boundary across sessions.

## Studio audio | standing instructions

All departments read [Audio production](Design/AudioProduction.md) and consult the [asset register](Design/AudioAssets.csv) before requesting, generating, mixing or importing sound. Reuse the existing Sound and Narrative lead to allocate work and keep the register current. Keep the private MGW sources, licence and Saved folder out of all packaged assets. Only the digest-verified 39-take edit may be staged as part of the Win64 game under [Hardware staging](Design/HardwareStaging.md). Never share the isolated bank. Run Tools/PrepareHardwareAudio.py --check with NumPy before changing that bank. Select a gameplay event, check existing variations, then generate only the gaps.

Scott authorizes the available ElevenLabs Starter balance for game development. He wants to choose by ear. Use the [Round 24 preferences](Design/PlaytestBrief.md) for the next sound pass. RamB0 is the current ramen reference. Retain EL7 as an alternate and preserve the [listening workflow](Design/ApartmentAudio.md). Use the account balance shown before each new batch. Coordinate with Sound, check the actual balance and record every spend. No purchases or subscription changes without Scott's approval. Stable Audio stays in preview until commercial registration has been confirmed. Retain current radio scores until Scott reviews the station auditions. Target 30 unique minutes per station first, then 60 to 90 minutes. Review music, rights, accessibility, performance and any release blockers in every audio handoff.

## Local audio previews

From this project directory, run `python -I -B Tools/StableAudio.py check` to verify the local installation. Use `python -I -B Tools/StableAudio.py sfx --prompt "A single mechanical switch click" --seconds 2 --seed 324` for effects. Replace `sfx` with `draft` for Small Music or `music` for Medium with the large decoder. Omit the seed for a fresh take. These commands use the offline Windows CPU runtime in the sibling StableAudio folder, with no API credits or game dependency.

Each invocation prints the new 48 kHz stereo WAV path under `Saved/StableAudio`. Its adjacent `take.json` records the prompt, seed and model. Keep test renders out of packaged content. For commercial use, confirm [Stability AI registration](https://stability.ai/community-license) under the [model license](https://huggingface.co/stabilityai/stable-audio-3-optimized/blob/main/LICENSE.md) and preserve provenance for selected audio.
