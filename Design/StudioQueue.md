# 0.21.55 | Controls, save protection and garage systems | Windows solo

Review [controls](../Docs/Controls.md), disposable company reload, garage transitions and native graphics settings. Keep solo profiles isolated from older executables. Experimental graphics providers are excluded. Native 4K frame pacing remains under review.

# 0.21.54 | Performance, Immersion & Player Experience | Windows solo

- Improved character conversations and local broadcasts; material-specific rain and wet footsteps.
- Improved assembly, diagnostics, buyer referrals and benchmark progress feedback.
- Verified payment persistence, rotated placement and garage entry/return with scripted routes.
- Workbench lighting preserves the sampled die highlight; native 4K performance target remains open.

Use New Game or disposable profiles. Independent playtesting remains pending. Co-op and Android remain on hold. See [release notes](https://github.com/scottiespitfire/silicon-envy/releases/tag/v0.21.54) and [acceptance tests](Acceptance.md). Private studio records and audio sources remain local.

# 0.21.50 | Every Decision Matters | Windows solo

- Simpler startup, keybinds and progressive desktop apps; clearer order goals and customer ratings.
- Walk to the leased garage beside two restored apartment buildings, with improved character and hand contact.
- Repair, salvage, resale and reuse are distinct decisions; local diagnostics, persistent solder damage and clearer benchmark feedback.
- Expanded original in-game radio and TV, customer voices, updated spatial audio and immersion, and native rendering optimization.

Use New Game or a disposable profile for verification. Keep private audio sources, studio records and saves outside Git. Co-op and Android remain on hold. See [release notes](https://github.com/scottiespitfire/silicon-envy/releases/tag/v0.21.50) and [acceptance tests](Acceptance.md).

# 0.21.46 | Player Agency & Immersion | solo source checkpoint

This source update includes 0.21.40 through 0.21.46. The [standalone Windows playtest v0.21.46](https://github.com/scottiespitfire/silicon-envy/releases/tag/v0.21.46) is available. Co-op and Android development are on hold.

## Changes
- Manual stencil and chip heating, independent defects and repairs, optional assisted assembly.
- Clearer Relay certification and diagnostic help, persistent objectives and buyer requirements, purchase checklist and customer correspondence.
- Optional customer-image displays, garage expansion, equipment placement, research, hiring, production and returns.
- Corrected valuation and profit calculations, apartment interactions and room audio controls.

## Verification
The director reports the local UE 5.9 build passed 34 native suites, 35 Python tests, 57 gameplay checks at each of 1080p and 4K, 23 save/restore scenarios, manual damage/repair and audio checks. Native 4K Quality averaged 97.2 FPS with 61.0 FPS 1% low. Hands-on feedback and the 100 FPS target remain open. A separate Windows-only source checkout with the approved in-game audio banks passed the editor build and smoke, Win64 build/cook/stage, launcher startup/cache/update self-test, packaged starter delivery and audio checks. The packaged EXE is 512,695,808 bytes, SHA-256 0c2c8551c7e8f420c9a88f0dc1e9054de9764e655c506d9e23406e6a6e45dc52.

Use [Windows setup](../REPOSITORY.md), [architecture](Architecture.md) and [acceptance routes](Acceptance.md) for contributor work. Keep licensed media, personal saves and private playtest material local. Coordinate changes to shared state and saves; the separate co-op draft is not part of this milestone.

---

## Earlier public milestone record

# 0.21.39 | Engineering, Testing & Profit | solo gameplay verified December 27

This update includes the checkpoint and replay tools from 0.21.38. Solo UE 5.9. Co-op remains on hold. Scott approved public Windows playtests on GitHub. The 0.21.30 directory suffix is historical. The single Logo 03 desktop shortcut launches this source workspace. See [ownership](Architecture.md), [acceptance](Acceptance.md) and [open work](#open-work).

## Contributor handoff

Read [Windows setup](../REPOSITORY.md) before your first build. Work on the shared main branch. The 0.21.39 editor compiled and passed the smoke test in a separate workspace using only tracked files and local copies of the ten verified Git LFS objects. The public Windows launcher uses Tools/WindowsRelease.py with a clean licensed Win64 stage. Keep the game and launcher version in sync. Publish SiliconEnvy.exe under a matching vMAJOR.MINOR.PATCH release after verifying the packaged build. The launcher checks GitHub when opened, and players choose whether to download updates. Private audio banks ship only inside the integrated game pak. Keep raw media, saves and recorded tests out of the public repository.

The studio desktop shortcut and tooltip identify **Silicon Envy 0.21.39 - GPU Tycoon**. Confirm the same number in the main menu. The next performance investigation should compare native 4K Quality render thread and GPU times against the run below, holding settings constant. Agree on one owner for any shared file before edits.

## First session to check

Start with a new company. Build Eli's 4 GB card, test it and ship exactly once. Check the payout against the offer. Look at the installation photo, put it on the apartment wall, then reload and check that the print, cash and research agree with the saved company. Compare a second buyer in Foundry before ordering. Include the build number, what you tried, what you expected and what happened in feedback.

## Player route and ownership

- Player Research and Blender. Print solder, seat components, check peak joint heat, fit pads or apply compound first, lift a pad to correct it, finish the cooler and seat both leads where required. Tool registration, held and seated pad dimensions, rework feedback, heat bands, gap indicators, latch travel and stroke audio share the desk state. Ambiguous or occupied pad targets must never fill a neighbor. BenchTools.py and the baked BenchToolGeometry.inl carry the new pad, film and jaws. The older editable .blend remains intact.
- Player Experience, bench UI and Engineering. At Relay use D for instruments, 1╬ô├ç├┤4 for thermal estimates, bank patterns, extended stress and fan/voltage controls. Scans pause in settings and never certify the card or pay a bonus. Use a scored lap, H for history, C for channels and P to replay the comparison. Preserve measured faults across changes. A zero-bank card must stop safely.
- Story and Progression. Foundry quotes for budget, competitive, creator, home theater, enthusiast and resale builds. Check the preferred spec, review, reputation, repeat and referral limits against the shipped card. A buyer advantage increases quote room without crediting cash twice.
- Art Direction and Delivery Art. Customer photos use eight original Blender scenes, three cooling configurations and stripe masks. Fit the whole photo into the apartment frame. Verify the reduced single-fan card and wider triple layouts.
- Director. Integrate save schema 37, tests, assembly and reward hooks. P in a customer approval opens their installation. Foundry > Collection also opens the album with B. W hangs a photo and certificate after the art carton is unpacked. R spends a research point on a relevant branch. Persist a wall award across reload, even if the image resource is unavailable. Preserve personal photos. Use the existing ElevenLabs reward bank.

## Verification on December 27

- UE 5.9 Development Editor. Local evidence in Saved/Engineering39. Build 5 DLL SHA-256 starts with 0f99a879d69b. Both native Quality routes cleared all 57 ordered assertions including the frozen fault, repair, pin and one-time payout. Use verification.txt for the 18 sealed stages from Run-dkenlqg7, 22 independent fresh-process restores, both eight-frame TIM motion checks and the performance result. The recording predates the final wall crop correction. The final module replayed every checkpoint. Final full-route pair in final-dual.txt uses Run-217yy_6b and Run-srtxkjdd.
- At 1080p and 4K tested Eli's reply, setup photo, wall print, study and collection on reload, specialist selection, thermal and memory tests, curve and undervolt persistence, 600 stress ticks, and comparison. At 1080p the faulty-bank replay paused at sample 23, resumed and counted 120 failures on M02 only, preserving cash and the scored verdict. Model tests covered buyer wins, missed goals, pricing and repeat incentives. Hardware figures are game simulations.
- Two arrival paths, isolated company recovery, legacy data and album write/read passed. The save corruption test intentionally rejects 113 operations. Seven audio windows passed. Six existing ElevenLabs edits matched in Reward-mqdtfylp, half volume measured -6.03 dB and mute -120 dBFS. Verified all 48 customer image and mask files. 401 art registry entries, 21 MSVC suites and 31 Python tests passed. One desktop shortcut verified.
- Performance remains open. Native 3840x2160 Quality, scene Run-5h4i6545, 1,113 frames in 12.35 seconds. Average 90.1 FPS, 1% low 71.9. Median render thread 11.02 ms, GPU 10.57 ms. Strict mode exits 1 for the missed 100 FPS average. Offscreen tests and visual inspection do not certify physical mouse feel or listening. Keep co-op on hold.

## References

- [Game vision](../VECTRA-Player-Vision.md), [specialist requirements](SpecialistVisionMaster.md) and [player feedback](PlaytestBrief.md)
- [Code map](Architecture.md) and [verification commands](Acceptance.md)
- Earlier notes and private production records stay on the studio machine. Use Git history for previous public checkouts.

## Open work

1. Performance owner and director. Reproduce the 100 FPS goal with comparable native captures and investigate render thread and GPU times before changing quality. Preserve current safety settings.
2. Player Experience and independent reviewer. When Scott resumes testing, confirm the physical mouse, contact, legibility, sound, accessibility and the four-of-five newcomer goal in the prior acceptance criteria. Human approval remains pending.
3. Carry forward the [apartment list](ApartmentDelivery.md), [placement](FreePlacement.md), [UI and progression](UIFollowThrough.md), [realism](RealismFollowThrough.md) and [audio](AudioFollowThrough.md). Keep [co-op](Coop.md) on hold and RC racing deferred to the warehouse. The solo handoff covers source and contributor setup. Packaging stays on hold.
