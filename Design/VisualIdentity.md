# Silicon Envy · Visual identity

**Official direction · 22 December 2026 · Identity 0.16.0**
Art owns the master artwork. Engineering owns shared controls. All six departments apply this guide. The approved artwork is permanent. The choice of which other screens to convert follows Scott’s review of the running first pass.

## Use the originals

Start with the five resources in the sibling UI-Research folder. Read Silicon-Envy-UI-Field-Guide.pdf for interaction principles. Silicon-Envy-Source-Code-Pro.pdf and Silicon-Envy-Six-Screens.png establish visual hierarchy. Silicon-Envy-Logo-Comparison.png records the alternatives. Only folder 03 of Silicon-Envy-GPU-Logos.zip supplies the master files. Logo directions 01 and 02 are retired.

- Use the horizontal mark on graphite at launch. Keep the GPU package, traces, custom italic wordmark and subtitle together at their native proportions. Allow clear space around the entire mark. Never retype the lettering, recolor it to a player finish or add bloom.
- Use the isolated processor when a full wordmark would be too small. Use the supplied multi-size ICO for Windows and the native-size PNGs for small icons. Use the stacked, white, on-light and SVG originals when preparing future storefront art. Check the output crop at final display size. No storefront is published by this change.
- The application owns the mark, splash, menu, settings and shell. A player owns the company, model names, finish and product label. Their card and shipments always show their chosen identity. VX 90 remains a technical platform. Round 21 adds one physical signature. Use the processor from Logo 03 on both fan hubs in the product preview, parts store and physical shroud. The emblem is a hardware detail. Keep the custom company name, model, stripe and shipping label independent.
- Project originals live in Content/Identity/Logo03. Build/Windows/Application.ico is the supplied ICO. Content/Splash/Splash.png is the project’s native startup image. A normal play launch allows this image. Automated captures and the lab suppress splash windows. The Unreal Editor host can retain its own taskbar icon. Verify the icon, splash, font staging and texture readback in a packaged Windows build separately.

## Shared rendering contract

| Role | Value | Application |
| --- | --- | --- |
| Graphite | #101719 | Base surface, label against lime |
| Electric lime | #C0F65B | Primary action, focus, selected state and confirmed gains |
| Off-white | #FBF9F0 | Primary labels and readings |
| Secondary | #F3F4EE | Navigation and supporting information |
| Quiet | #B1C0C0 | Timestamps and nonessential instructions |
| Elevated and divider | #182225 and #394748 | Group with space first. Use a thin rule only when useful. |

Use Source Code Pro Bold 700 for headings, SemiBold 600 for navigation, controls and technical labels, Medium 500 for quantities, cash and measured data. Use the engine’s Roboto text family for sentences and dialogue. All three original TTFs and their license are in Content/Identity/Fonts. Keep OFL.txt with them. The artwork has its own lettering. Maintain fixed-width numbers, right-aligned units, a clear difference between money spent and money earned, and a readable fallback if a face fails.

Use FStudioUI in Source/Vectra/StudioUI.h. Pass the current canvas, origin and layout scale once. Type and Body take a vertical midpoint, optional alignment and a width budget. Use Rect and Line for fine rules, Field for pixel-aligned focus outlines, Chip and Arrow for actions and Logo for official art. IdentityResources caches one composite font and two lazily decoded textures, then releases them before Unreal exits. Keep loads and allocations out of per-frame layout. Stage the Identity directory with the game. New screens adopt the helper. Avoid changing WorkshopPalette globals while earlier screens share them.

Use a 1600 × 900 reference area. Match pointer hitboxes to the visible controls at the final viewport size, including any side or top offset. Draw text at display resolution regardless of scene render scale. Use one clear primary action, regular gutters and at most three working columns. Reserve the circuit motif for a quiet edge. Use color with text, silhouette, underline or a check. Avoid dense borders, looping glows, decorative graphs and surprise motion. A focus change may settle over 130 ms. Reduced motion should snap directly to the destination. Never delay interaction for an animation.

## Six screen decisions

| Surface | First playable and next decision |
| --- | --- |
| Main menu | Live apartment and one 40% left rail at 16:9. New Game is primary for an empty profile. Continue names the latest company, task, slot and balance. Keep all three slots, backups, explicit replacement and quit confirmation. |
| Settings | Logo, title and stronger selected values in the current window. After review, migrate tab focus, explanation text and live output values together. Keep settings accessible before starting a company. |
| Walking | Preserve the player’s view. Keep cash, calendar, time and one truthful task top left. Show a centered dot and a contextual action only in reach. Actual game FPS is opt-in and distinct from product test FPS. Add a partner indicator only when a partner exists. |
| Shopping | Preserve the current checkout logic. Next, put needed, in cart, cash remaining and compatibility alongside each component. Teach the first assembly, then unlock shortcuts. |
| Product identity | The Studio editor previews an original GPU illustration and label. A draft changes both, Esc discards and saving applies the choice. After packing, the model and stripe stay fixed. Keep the company editable. |
| Benchmark | Preserve saved baselines. Next, compare score, watts, temperature, cost and margin on the test monitor. Show measured differences after completion and use text for pass, failure and missing data. Skip the animation in reduced motion. |

## Growth and feedback

A player should be able to name what changed, what it cost and what becomes possible next. Avoid interrupting assembly with modal rewards.

| Trigger | What to show | What to hear |
| --- | --- | --- |
| Company or product saved | New label and shroud, retained on return | One short confirmation on acceptance |
| Research completes | Name the capability, show the next prerequisite and point to the changed component | A distinct, restrained motif once |
| A test beats the pinned result | Old value, delta with units, new value and thermal cost | A brief rise only for a meaningful improvement |
| First launch or paid shipment | Buyer, real net gain, new balance and a visible product or room change when earned | Separate payment from shipping and receipt |
| First two-card business decision | Show cash required, lowest remaining balance, payment at pickup, profit and repeats forgone before signature. Cedar and Drift share one production slot. Disclose Jon’s advance and cost explicitly. | A preview stays quiet. A signature and a paid pickup must sound distinct. |
| Building or moving | Outline the candidate footprint. Hatch a blocked area and name the obstruction. Validate again on apply and undo. Keep the original bench, object positions and sound sources until valid. | A material contact only after placement |
| Staff and manufacturing | Show the task delegated, wages, throughput and capacity change on the floor. Pair finances with cash flow and actual liabilities. | Machinery at its real location and a quiet shift change |

The current menu and Studio cues are original procedural audio in StudioCues.h, indexed as SE-UI-01 and SE-UI-02 in AudioAssets.csv. Respect mute. Do not play on hover. The press and confirmation are 44 ms and 240 ms. Keep essential feedback visible with audio disabled. Follow AudioProduction.md for commissioning, rights and duplication checks.

## Six-lead review and acceptance

- **Art** approved the single lockup over the live apartment and separate cyan founder example. Increase the selected graphics text contrast.
- **Engineering** requires cached resources, scalable text, native-size checks and a packaged build review. The independent placement and undo prototype in Design/Prototype/BayPlacement.h checks obstructions again at commit. Keep it outside live room and save code until all transforms and routes agree.
- **Player Experience** prioritized a single live task, legible contextual actions and controls that do not depend on hover or sound. Check long strings at lower resolution.
- **Game Design** retained the name, card, stripe and shipping label as a single player choice. Protect packed designs and distinguish actual earnings from gross pickup payments.
- **Sound and Narrative** recommended short tactile actions, a two-note success response and specific instructions such as “Confirm pickup in Orders.” Avoid paying the player twice in the copy.
- **Quality** identified the Exit hit area over the version string and a vanishing field edge at fractional scale. The isolated save route checks clicks on the version number. Check the field outline at 1080p and 4K.

Before expanding, review fresh and returning profiles, slots, backup and cancel, keyboard and mouse focus, mute and reduced motion, long names, 720p, 1080p, 4K, ultrawide and lower scene scale. Review the apartment in real time. Offscreen QA uses isolated profiles. Preserve original screenshots under Saved/Review20 and keep licensed raw audio and personal saves out of source archives. Track outstanding coverage separately from passing checks.
