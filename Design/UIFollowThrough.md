# Silicon Envy | UI and visual identity review

## 23 December 2026 | Round 40 | UI and progression handoff

Scott requested a combined build. The director confirmed the six initial views, then Research and Pair contracts. All eight are in the shared game source and have been handed back. The director owns compilation, integration and isolated Unreal runs. Use a fresh company. See the [shared brief](PlaytestBrief.md) and [milestone register](Milestones-R26.md).

| Original goal | In 0.21.10 | Changes in this batch | Check in the combined build |
| --- | --- | --- | --- |
| Read the first action, A25–26 | Logo 03, Source Code Pro, in-world PC and task card | UI examples changed TitleView and StudioWalk. Location and company are separate. Prompts wrap and follow moved stations, held boxes and available actions. | New Game, Continue, 20 characters, remapped keys, room swap, combined delivery and FPS on at 1080p and 4K. |
| Understand the full cost, A05–06 | Equipment and parts were purchased separately. | UI sources changed StoreView. The kit, outstanding gear, remaining cash and paid receipt use separate calculations. Game Design also changed OrdersView to route unpaid setup to Workshop and explain boxed gear. | Enter from Orders and Mail. A fresh $750 company has $435 left after all $210 of equipment and Eli's $105 kit. Receipt must show current cash. |
| Learn from the test, A09 | City benchmark, history and a player-selected pin | Progression changed TestMonitor and TestHistory. Compare the same sample or the finished run. See score, heat, watts, parts and estimated net. A failed test has no payable offer. | Pin 24 GB and run 32 GB. Expect +850 points, +20 W, +$44 in parts and $14 less estimated profit. Check 16 GB against a larger order too. |
| See who came back, A10 and A12 | Product drafts, named first-sale response, referrals | UI coordinator changed MailView. The inbox tracks approved editions, buyer testing and the next draft across 4, 8, 16, 24 and 32 GB. Maya references the previous sold model and the improvement required. | Name the card, pack, save the next draft, reload and accept. Check the two original editions survive the family change. No duplicate payment or invented past pin. |
| See the next step, A13 | Three studies with before and after images | UI coordinator changed VisualStudy. Historical rewards show earned status. Current work, next job and the Enter destination follow the company independently of the selected study. | Preview reflections while working on 16 GB. 24 GB is next. Check the transition from the last shipment to pair contracts. |
| Compare real alternatives, A11 | Cedar, Drift, Jon, pickup and repeat contracts | Progression changed PairView. The two funding choices show net and cumulative fees for optional repeats only. Each signature still books a single pair. | With six repeats left, the direct route nets $1,284 and Jon's nets $984 after $300 in fees. Compare after one repeat and near the order cap. |

### Evidence and open work

**Corrected 0.21.11 module, 12:33 ET.** All 26 rebuild actions succeeded. Checked the eight dependency paths and linked text again. The isolated UI copy matched the new DLL (SHA-256 prefix 371542c3e2b7). The main plant and PC/sofa regressions passed after the startup correction. Save write, restart and read had already passed on the first link. The saved copper Neo draft reopened correctly, survived cancelling a second edit, applied once to the 24 GB request without checkout and retained the earlier seller.

**1080p founder route passed.** The interface clearly shows one signature at a time, the $50 fee and the net for the six optional repeats. The run checked quote cancellation, the single production slot, Drift payment, a blocked purchase at zero cash, Jon's financing and Nora's handoff to Northline. [Compare the two funding routes](../Saved/UIRound40/Referrals.png), [see the zero-cash quote](../Saved/UIRound40/PairAdvance.png) or [inspect the 16 GB draft](../Saved/UIRound40/StudioNext.png). This route uses the legacy $1,252 referral fixture for the finance comparison.

**4K fresh company passed.** [Walking HUD](../Saved/UIRound40/StarterHUD.png), [graphics research](../Saved/UIRound40/ResearchAfter.png), [Eli's brief](../Saved/UIRound40/StarterMail.png) and [the partial cart](../Saved/UIRound40/StarterStore.png). The screen shows $540 cash, $55 selected, $50 missing and $435 after all parts. The keyboard route exercises assembly and connections. The fixture advances packing, shipping and the buyer timers through the simulation. [Eli's framed sale](../Saved/UIRound40/StarterFirstSale.png) shows the 4 GB model and 8,400 points during the next 8 GB job. These are original unedited local captures in the project's ignored Saved folder.

**1080p Relay and shipping passed.** [The 24 GB result](../Saved/UIRound40/Result.png) received no offer on the 32 GB job. [The pinned comparison](../Saved/UIRound40/History.png) showed 21,010 versus 20,160 points, +20 W, +2.1 °C, +$44 parts and $14 less estimated profit. Cursor readings at 7.5 seconds are separate from the 12-second final samples. The skip route continued through packaging, label, scheduled pickup and receipt. The three private runs produced 49 screenshots in total. All were offscreen and muted.

**0.21.11 integration, 12:28 ET.** Unreal completed all 42 build actions. The UI coordinator verified all eight paths in the regenerated FirstOrderScreen.cpp dependency list and all eight identifying strings in both the new object and UnrealEditor-Vectra.dll. The director's actual build followed fixes for the stale rug references, missing reflow include and Spin name collision. This is the Windows editor game module. No standalone shipping package was tested in this pass.

**Isolated captures.** Reviewed NewGame, Continue, Slots and HomeHUD at 1600 × 900 under Saved/SaveTests/Run-swcw4gj7/Saved. Location and company are distinct and text fits the example slots. The compact HUD covered one action without overlapping the monitor. The save route uses the older Northline start for recovery. It cannot verify the new Eli start or 4K legibility. Game Design's corrected Workshop shortcut and the HUD's moved-room wording are present in source. The PC and sofa activity route passed at 1080p in Saved/Home1080/Run-10g4ef_e.

The coordinator reran FirstWorkshopTest, FounderModelTest, VisualResearchTest and PairOrdersTest with MSVC C++20. All passed, including 3,759 pair checks and 47 gamer plus 29 retail research handoffs. ReviewIdentity passed 19 assets, seven icon sizes and all three font weights. The checkout specialist exercised 257 simulated states including 113 paid and 12 zero balances. A temporary text sink ran the actual mail history, repeat request and research logic against 212 restored states, including 80 repeat requests and 60 simulated draft displays. These checks use simulation snapshots and synthetic inputs. They do not verify disk serialization of the pending draft, legibility, live audio or controller feel.

The [original progression study](../../Progression-Research/Silicon-Envy-Progression-Research.pdf) includes proposed investments. The current campaign pays $1,150 after five jobs and equipment before household spending. Preserve that live balance in future work. Private co-op, the garage inspection fixture, expanded research branches, employees and later sites are separate unfinished goals. The [UI comparison](../../UI-Research/Silicon-Envy-UI-Review.html) still shows the earlier 0.21.1 build. The new batch does not replace the approved logo or fonts. Studio-wide visual acceptance and a first-time player trial remain open.

**22 December 2026 · For the director and all six leads · A12, A25, A26**

Scott asked the UI and logo reviewer to work with the director through completion. He chose **Logo 03**, the top-down chip with three traces, the italic title lettering from B and Source Code Pro for controls and readings. Retain the live apartment and the player's independent company, product and finish. See [the visual standard](VisualIdentity.md), [current playtest](PlaytestBrief.md) and [acceptance register](Milestones-R26.md).

**Director request.** Keep Player Experience responsible for A25 and A26, Game Design for A12 and the current file owners for integration. Include this review in the next shared brief. Record which leads actually checked the integrated build, the evidence and the remaining exceptions. Keep the apartment first and preserve the solo game. Scott's comparison of menu, walking HUD and Studio is still open before a wider rollout. His preference for 03 applies to the artwork.

## Independent evidence · 22 December

Open [the offline comparison](../../UI-Research/Silicon-Envy-UI-Review.html) to switch among the earlier UI, 1080p and 4K. The nine images are original game captures. The earlier menu was 1600 × 900 and the other two earlier images were 1920 × 1080. Use Actual size to inspect lettering. Both new sizes use the same 0.21.1 Windows package. The comparison shows a test company and the **pre-pack** editor.

| Evidence | Result and limit |
| --- | --- |
| [Identity checker](../Tools/ReviewIdentity.py) | All 19 production files in 03 match the original kit. All seven ICO layers match. Font files, license, splash, seven colors and staging references checked. The 0.21.1 run passed. Giving that same run the 0.21.2 label correctly failed. Windows shortcut appearance still needs a visual check. |
| 1080p menu and HUD | Reused `Saved/WinReview28/bench211/savepair-qx1ttxhb/Saved` and its passing WRITE and READ logs. Both logo textures and all three font weights loaded. Also checked the first-job route under `starter-mt47bb6t`. Earlier comparisons are in `Saved/Review20/Before`. |
| New 4K menu and HUD | `Saved/UI-A25-jbfsayb9/menu3840` contains SAVEWRITE and SAVEREAD logs and captures from separate launches. Both passed. Check NewGame, Continue, HomeHUD, Slots, Pause and Exit under Saved. |
| New 1080p and 4K Studio | Both `studio1920` and `studio3840` under `Saved/UI-A25-jbfsayb9` completed FOUNDER. The route types Apex, uses Tab, types Nova, clicks Glacier, then confirms with Enter. It checks the draft before confirmation and the saved simulation afterward. The 4K image shows a complete focus border, six color swatches, the selected check, both product names and the Glacier stripe. |
| Working source 0.21.2 | Fresh, isolated builds of `FounderModelTest.cpp` and `FirstWorkshopTest.cpp` passed. An additional scratch probe ran the draft initialization, commit and acceptance statements from Desktop, BrandView and Mail against copies of the founder test states. It varied six finishes across the first four transitions, checked the fifth job lock and preserved prior model and seller data. This narrow test used memory shims and simulation snapshots. It did not run the live controls or pending-draft disk serialization. |

The new offscreen routes ran sequentially on RTX 5080, D3D12, preset 1, 100% scene scale, with isolated profiles and no audio. No performance, weather, movement, sound, wider realism or live-player acceptance is inferred. Two UI research reviewers checked the capture hierarchy and remaining screen code. They do not stand in for the six studio leads.

## Immediate product identity check

Scott reported that both model name and accent appeared blocked in the Cherry Hill 0.21.1 playtest. The 0.21.2 working source is changing concurrently. Check the packed card, the next draft and the final sale separately. Preserve every shipped model, stripe, label and seller. This review leaves live game code and personal profiles unchanged.

In the 0.21.1 package snapshot, `BrandView.inl` locks model focus and swatches once dispatch reaches Packed. The company field remains active. The player report does not identify the exact dispatch state. Treat a failure **before** packing as a separate defect. In the 0.21.2 source, `Desktop.inl` opens a next-job draft if another job exists, `BrandView.inl` edits that draft, `CompanySession.cpp` and `CompanySave.cpp` store it, and `MailView.inl` applies it after accepting the next order.

| State to exercise | Expected player result | Stop the rollout if |
| --- | --- | --- |
| Unpacked first card | Use Tab and a mouse click independently. Change model, cycle all six finishes, inspect card and label. Esc discards. Enter or Save Design retains the choice after reload. | Any input path is blocked or a cancelled change survives. |
| Packed with a successor | Label this as the **next** card. Company rename applies now. Save a different model and stripe, leave the PC, save, quit and resume. Reopen and cancel a second edit. | The packed seller, model, finish, test history or cash changes, or the first draft is lost. |
| Next offer in Mail | Accept once. Inspect the new card, physical stripe, model and label, then reload again. Repeat at the last starter to first retail transition, where the tier returns to zero. | Draft is applied twice, uses the wrong family or leaks into a second company slot. |
| No successor | Explain the final lock beside the model and stripe. Company rename remains available. Old receipts and labels retain the original seller. | The player can overwrite a sold card or gets a silent disabled control. |

Use isolated QA companies, including an older save with no pending draft. A failed save or stale revision must preserve the draft and display an accurate error. Test the 20-character limit, trailing spaces and low cash. A pass on the pre-pack route alone cannot close this report.

## Decisions for the shared review

| Accountable lead | Request and proof |
| --- | --- |
| Player Experience · A25 and A26 | The fresh and returning menus put Cherry Hill and Harbour Graphics in the same spot. Add small **LOCATION** and **YOUR COMPANY** labels in that space. Check a 20-character name. Keep the primary button and the live apartment. Try a second line on the longest tasks before shrinking text into the 231-unit budget in `StudioWalk.inl`. Preserve the compact HUD for short tasks. Check the optional GAME FPS display at 99, 100 and 247, independently of product FPS. |
| Game Design · A12 | Confirm the four identity states above, followed by a receipt and the change in spendable cash. For research, show the capability unlocked and where to use it. For a sale, separate the payment from the actual net gain. |
| Art | Retain the unmodified Logo 03 on the title, splash, application icon and fan hubs, while preserving the player's company on the card and box. Check edges and focus outlines at native size. In Build Mode use the selected furniture's real silhouette with a visible obstruction marker. Check the small chip on its own at 16 px before release. |
| Engineering | Reuse `FStudioUI` and cached resources. Verify hit targets at fractional scales, display resolution independent of the scene scale and the draft transition through save and reload. Keep placement cancel, undo and cable state consistent with the placement owner's work. |
| Sound and Narrative | Pair one accepted action with one cue. Avoid hover repeats or a success tone on cancel. Keep every state understandable on mute. Distinguish a saved company name from a pending model. Coordinate with [the audio handoff](AudioFollowThrough.md). |
| Quality | Compare both resolutions on one integrated build. Repeat with pointer, keyboard, mute, reduced motion, 720p, ultrawide and reduced scene scale. Check opening, continue, backup, cancel, reach prompts, final lock and the draft sequence. Capture build, input, scene scale and any issue on each failing frame. |

## After the first three screens

Keep the sequence in [A25](Milestones-R26.md). The following findings come from source inspection. They are proposals for the wider pass.

1. **Settings** — Keep Graphics' live output and focus styles. In `SettingsView.inl`, bring Preferences controls and measured values onto Source Code Pro. Keep explanatory sentences in the body font. Remove the redundant display resolution from Home Radio.
2. **Circuit Supply** — In `StoreView.inl`, bring cash after checkout down next to the payment action. Show missing parts, compatible quantities and any remaining workshop setup expense separately. Do not deduct an unpaid future expense twice. Adding to the cart must remain distinct from paying.
3. **Relay** — In `TestMonitor.inl` and `TestHistory.inl`, compare pinned and current score, watts, temperature, component cost and net result with units. Label the sampling point. Show missing data explicitly. Keep detailed history and skip reveal motion when requested.
4. **Placement and progression** — Use plain obstruction text such as “Chair needs room to pull out” alongside shape and color. Keep undo visible. Show what a new ability changed on the component or floor. Check that rewards leave assembly controls responsive and costs, inventory and payouts unchanged by presentation.

## Recheck on each integrated build

From the VectraReal root, run `python -I -B Tools/ReviewIdentity.py` for artwork, typography inventory, palette and staging references. Supply `--kit` for an alternate path to the original ZIP. To check an existing isolated package, add `--package Saved/WinReview28/bench211 --version 0.21.1`, changing **both** arguments for a later run. The check reads the packaged inputs, staged splash, runtime identity messages, route completion markers and image dimensions. It does not launch Unreal or inspect player profiles. It rejects a mismatched version.

Attach the evidence to the [active playtest brief](PlaytestBrief.md). For each lead record the build, observed result, evidence path and open action. The six responses to the original identity direction apply to that earlier round. This follow-up awaits a director response and the six current checks.
