# Silicon Envy | Playtest handoff

**After 0.21.3, for all leads and specialists** Scott will choose New Game each time. Verify the first session from an empty slot, including the first purchase and build. Skip routine checks of personal saves. Use isolated test companies for reloads.

## December 23, 2026 | Round 50 | Rail instruments

- Run `home --rail --res 1920x1080` and `home --rail --uhd`. R lifts either clamp. Check gate, shelf, other instrument, cancel, place, Z and the telescope at its new position after dark. Check the outdoor cups with reduced motion.
- E at either display reads the same weather. At the workshop glass, use the wheel or Page Up/Down to check partial travel. E still opens and closes fully. Check rain and winter on the receiver. Use `saves` for old records, invalid positions and a half-open window across restart.
- The clamps fit clear sections of the east railing. The workshop receiver stays on the sill. Wind speed is calibrated from the simulated yard breeze and gusts.

## December 23, 2026 | Round 49 | Balcony nights

- Check the first day PC calendar. Waiting for the telescope should land at 21:00 the same evening. Spot trails in the open sky, then look at the scope between the ashtray and the gate. Compare the Kite through the eyepiece with its photo. Guide lines and controls stay out of the shot.
- Test both `home --sky --res 1920x1080` and `home --sky --uhd`. Check motion, changing targets, aim, zoom, still mode, 23:00 cutoff, dawn release and ordinary camera. Use `album` with isolated companies to verify both displays across a restart and recovery of a damaged neighboring photo.
- The eyepiece uses original rendered fields. It shares event timing with the yard. The five targets have authored star fields. News and radio alerts are captions.

## December 23, 2026 | Round 48 | Cecil Weather

- From the sofa, tune to 04. Use the wheel or Page Up / Page Down to move through six hours and wrap to Now. Leave the channel and tune back for live conditions. Cherry Hill uses the apartment simulation. The surrounding map illustrates the approaching front.
- Compare the five-hour outlook with the PC clock panel on a fresh spring morning. Previewing never skips time. Advance five hours and return to the TV for the rain and its end time. Winter switches the band to snow.
- Run `home --radar --res 1920x1080` for stand and keyboard, `home --radar --uhd` for wall and wheel. Both include reduced motion, channel changes and the calendar. Physical weather equipment remains open under L13.

## December 23, 2026 | Round 47 | A name on local TV

On a new company, deliver Eli's 4 GB card. While the customer is testing, the news should have no mention of a sale. After approval check the next Cecil News time in Mail, then open Nora's request. Tune the TV to channel one or the radio to Cecil News. Compare the TV seller, model, stripe, memory and score with the first-sale print. Switching to weather must clear the card. Check returning buyers after payment, with Cedar named as buyer even on Jon's financing route.

## December 23, 2026 | Round 46 | Chip Lab

Quality checks the third channel at the sofa with the stand and wall mount. Verify episode skips, automatic progression, clear captions, steady framing with reduced motion, looking away and returning to Quick Five. Keep new apartment activity requests in ApartmentDelivery.

## December 23, 2026 | Round 45 | Breakfast skillet

With an empty stove, point at the egg dish and scroll or use -/+ to choose a recipe. Use E there and at the skillet. Check that an early press leaves the first side cooking, a late one burns it, and a plated serving retains its name and remaining bites. Verify an older company with coffee and photos. All breakfast recipes use house staples. No personal saves or player review required.

## December 23, 2026 | Round 44 | Photography

Internal development only. [StudioQueue](StudioQueue.md) owns the handback. [ApartmentDelivery](ApartmentDelivery.md) describes company albums and reversible wall art. Empty hands are still required.

## December 23, 2026 | Round 43 | Courtyard

This is an internal development pass. Keep the apartment milestone open. See [StudioQueue](StudioQueue.md) for the combined handoff and [ApartmentDelivery](ApartmentDelivery.md) for L08. Only unanswered named assignments go through Dot.

## December 23, 2026 | Round 42 | 0.21.13 verified in Unreal

Scott moved L06 RC racing, controller, upgrades, tracks and ghosts to a possible warehouse milestone. It is no longer an apartment gate. Preserve the rest of the original activity register. No new playtest. Read the [current shared handoff](StudioQueue.md) for assignments and acceptance. The director owns that file and integration.

## December 23, 2026 | Round 41 | An evening at home

0.21.11 is preserved. No new playtest. Scott asked Apartment to keep building the full reference, including a short, free game of chance. No stakes, purchasable chips, prizes or company cash. Same combined delivery for 0.21.12. Retain the full L01-L17, N01-N12 and D01-D17 lists and the unresolved specialist requests above the apartment baseline. Verification stays internal on disposable companies.

- Game Design owns the adopted cat's indoor behavior. Engineering covers safe placement around it. Placement review should include interrupted room swaps and bedding.
- Quality owns cooking and the first breakfast. Player Experience owns coffee choices. Audio should check timing with each grind, the flip and the existing meals.
- Apartment owns After Hours, photography and hobbies. Director owns shared camera, input, save, placement and QA hooks. Art and Graphics should inspect the live photo, fridge, morning meal and cat contact. UI should check discovery, access and no change to spending.
- Respect existing teams' files and preserve the verified source checkpoint. Record actual reviews separately from assignments.

### Round 41 integration | Cherry Hill 0.21.12

All six leads contributed. Game Design brought the named cat indoors. Engineering checked placement and save recovery. Quality and Player Experience covered egg toast and nine espresso profiles. Art corrected contact at the stove, plate and quilt. Sound reviewed kitchen timing, water sips and the camera. Apartment delivered the new hobbies, photography and an updated [activity register](ApartmentDelivery.md). Audio delivered 69 room takes with credits. The director integrated shared input, game state, audio and the Unreal checks. Placement, UI and Graphics retain the Round 40 sign-offs for their own work.

- On the PC press A or use the sofa with empty hands. H opens hobbies. T cycles all three shelves. High Wire allows five free calls with visible odds and no monetary reward. Only the original six cartridge records persist.
- Walk with empty hands and press F8. Use click or Enter, then F7 to review. P pins the selected photo. F6 explicitly exports a PNG. The magnet and album last for the session. Removing a photo requires confirmation.
- At the espresso machine try the wheel and brackets before brewing. At the stove try flipping egg toast after two seconds, burning a batch after six, then clearing the pan and making another. Adopt the tabby, let it settle on the quilt and approach it.
- The first automation runs pressed Escape instead of Home at Drift TV and opened Settings before greeting the cat. Correcting the routes gave real 1080p passes on the 12:57 module in Home1080/Run-fwa6ydy5 and NeighborhoodProfile/Run-q866ypur. LifeProfile/Run-7qfgod7k passed the morning route. Home1080/Run-94hzdmtc passed layout, planting and garnish. SaveTests/Run-1809194o passed V20 migration, V21 round-trip, corrupted field recovery and Studio restart. No personal files were used.
- The offline suite exercised 18 activities, 540 interrupted sessions, lens limits, cash isolation, coffee and toast. Audio reported 77 windows passing on the first Bank 2 mix, peak -16.5 dBFS. Two similar espresso attacks led to a seed adjustment limited to the liquid layer.

### Round 41 final build | 13:03 Eastern

- SaveTests/Run-7vtku6js passed a two-process check with a paused second side and profile 8. The resumed timer advanced and the paid Studio company still restored its draft. Home1080/Run-jrofddvv verified mouse and keyboard shutters, the session print, confirmed removal and a single matching 1280x720 PNG export in its disposable profile. Simultaneous delete and export cannot save the neighboring image.
- NeighborhoodProfile/Run-mwwn3rvh verified the adjusted paw pose at rest and after waking. Inspect TabbyRest and TabbyPet. Miso now leans into the stroke. A modeled stroking hand and further enrichment remain open. LifeProfile/Run-qtea_vp8 passed breakfast and coffee. StarterProfile/Run-y9a7np04 passed the combined delivery. The kitchen audio route passed. LifeProfile/Run-r0aulbdd passed chili and egg ramen, the seated meal, a grocery delivery during the TV quiz, the court and the seasonal route through winter.
- Scott's preferred first apple bite leads four apple takes. The seven activities include two plant pours and three each for can fill, toast, water sip, espresso and shutter. Both private 85.5-second mixes passed 77 checks with the same kitchen source and 69-take room bank. The hardware pack peaked at -16.5 dBFS and the hardware fallback at -16.2 dBFS. Peak aligned similarity between espresso pours fell from 0.974 to 0.298. These are mixer checks. Headphone feel, final package playback and native 4K speed still need separate qualification.

## December 23, 2026 | Round 40 | A larger apartment batch

**UI and progression, 0.21.10 to 0.21.11.** At Scott's request the director coordinated a combined build. The UI group handed back TitleView.inl, StudioWalk.inl, StoreView.inl, TestMonitor.inl, TestHistory.inl, MailView.inl, VisualStudy.inl and PairView.inl. All eight were confirmed in the corrected game module. The 1080p founder route, the 4K fresh company with keyboard tools and the Studio restart passed in isolated tests. See [UI follow-through](UIFollowThrough.md) for the original goals, captures, evidence and open work. These results are automated. No new player feedback.

Director confirms UI coordinator owns the six views above. Game Design owns OrdersView and HouseholdView. Apartment specialist owns AfterHours and Entertainment. Placement owns LayoutPresets. Graphics owns GPUHardware, YardWildlife, YardTree, WorkshopYard and TimberTop. Audio specialist owns WorkshopRadioDSP, WorkshopRadioAudio, KitchenAudio.cpp, EnvironmentalAudio.cpp and separate tests. Studio Sound owns WorkshopAudio. Art owns FirstOffice, Apartment and HouseplantShape. Engineering owns WorkshopMovement and PlantPlacement. Quality owns CompanySave and format tests. Director owns shared gameplay, integration and build. Keep specialist teams on the same combined build. No parallel Unreal launches during compilation.

Starting at 0.21.10. Scott asks why each change has been so small and wants more delivered between builds. No new gameplay observations. Combine independent room customization, household activities, interaction sound, placement and recovery in a single integration. Let players move both plants, including onto a movable desk. Retain watering, moisture, swap, printer, undo, save, and station access. Test together on fresh companies and keep the full backlog open pending evidence. No purchases, new accounts or personal saves.

### Round 40 integration | Cherry Hill 0.21.11

All six departments contributed directly. Engineering and Art built independent pot positions and supports. Quality covered V20, layout rollback and corruption, seller identity and undo. Player Experience connected desktop games, cabinet TV and accessible shortcuts. Game Design linked boxed equipment, receipts and the next offer. Sound and Narrative anchored placement, watering and harvesting. All five project specialists returned production changes. See the [placement](FreePlacement.md), [apartment](ApartmentDelivery.md), [UI](UIFollowThrough.md), [realism](RealismFollowThrough.md) and [sound](AudioFollowThrough.md) handbacks.

The combined editor link passed a 3840 x 2160 Quality starter run at 100% render scale in Saved/StarterProfile/Run-38oee2zs. Orders opened the empty Workshop without buying. Paid equipment remained boxed, the loaded stations changed rooms, and the label stayed with the printer. The riser now reads CONNECTING while moving. Eli paid once. Orders opened Mail and a second click could not silently accept Nora. Explicit acceptance kept $584 until checkout, followed by the 8 GB lead and test. This verifies behavior, not frame rate.

1080p Home runs in Saved/Home1080 verified desktop and sofa play, remapped controls and a closer caption view (Run-eiaycyef), plant placement, free rug edits, repeat preview without an extra undo, watering and basil (Run-bm93qgjx). The earlier isolated migration and reload pair used Saved/SaveTests/Run-swcw4gj7. Graphics restart, material views and neighborhood passed on the 12:33 link, along with the founder review by UI. Audio reported six clean routes and two 60-window comparisons on the 12:28 link. The final MSVC model run included interrupted throws. The inventory has 290 classified files. No new player review. Keep all incomplete goals on the milestone register.

## December 23, 2026 | Round 39 | Arrange the worktop

Continuing from 0.21.9 with no new playtest. Scott wants larger batches and all requested work before a playtest. A34/A35 first. Give the spare test PC, mat, driver set, paste, iron and heat gun individual bench placement from the delivery and later through Build. Preserve quick E install, cancel, undo, independent desk and bench swapping, save recovery, tools in close view, cables, monitor alignment, clearance and cash. Consult the five standing project specialists. Keep the rest of the register open. Use isolated companies, no personal saves or purchases.

### Round 39 integration | Cherry Hill 0.21.10

Engineering added bench-relative clearance for six groups and Art separated them from the trays, lamp and labels. The driver set can now move beside the keyboard. Player Experience added Arrange tools and caught the off-target grab, accidental rounding and lost edits on Tab. Game Design added purchase instructions and updated Pantry so new outdoor tins cannot be bought after adoption. Previously paid orders and existing tins stay intact. Unpacking one grocery delivery restores one apple and juice up to capacity. Sound and Narrative paired the six installation and relocation recordings from the existing CC0 bank. Quality added V19 offsets, V18 defaults and checks for invalid, boxed and stale edits. The director integrated the preview, cameras, saves, monitor, harness, sounds, both-side placement, interaction timing and test routes.

All five specialists replied. Placement wanted a fixed wall plug and shifted monitor after reload. The tested setup uses a 2 cm shift and 37 degrees because the compact top does not allow the proposed 10 cm shift. Graphics requested dark and light edges under the lamp. The footprint is projected on the screen. Progression asked for quick and custom setup in the same prompt. Sound requested quiet previews, one placement sound and a softer move. Activities asked for the two plants, can, cat food and a 56 cm patio route in a loaded apartment. Keep that combined route open.

**Interruptions.** Settings pauses faucet and cooking components, water and ratchet contacts, the printer and peel, including scheduled stops. Active tool animations use adjusted start times on resume. An unfinished held pointer gesture still cancels for a deliberate new grab. Keep real-time listening, sip interruptions and muted player routes open. The first native 4K run saw three screws instead of two at one fixed time during reverse. It continued to shipping and the next monitor, but failed that check. The replacement test requires each count from four to zero in order, no early fan removal, a real F10 pause with no screw motion and full release before the next stroke.

**Verified internally.** With UE 5.9, the revised starter route passed at 1920 x 1080 and 3840 x 2160 Quality with both scales at 100 percent. It exercised each purchase, a blocked mat, cancellation, off-centre grip, quarter centimetre steps, Tab protection, undo, left-side drivers, reload at 37 degrees, both ends of the mains, room exchange, the paused reverse, shipping and the next powered card. These were offscreen gameplay tests. Native 100 FPS is unqualified. Save write and read passed earlier in the round, including the V19 layout and recovery. The final standalone model run passed, including left and right clearance. Home at 1080p passed its main route with house painting, separate plants, Pantry and furniture. The simultaneous drop test checked partially depleted shelves, two pre-collection reloads, quick installation, exactly one snack pair restored and a post-collection reload with the correct ramen and balance. The neighborhood test adopted and renamed the cat, blocked a pre-adoption unpaid tin pack, removed it and verified that the ramen cart was ready. It did not charge that cart.

The acoustics check passed six spatial placement and move pairs, paired printer feed and peel, water and driver pause, and same-component tap and ramen playback. The kitchen probe waited 3.3 seconds mid-bite, resumed once and verified one portion spent. Separate motor and peel captures measured 17.7 to 23.1 dB separation. No new audio generation or credits used. The last rebuild extended test coverage only. Keep the apartment gate open for movable belongings, more surfaces, alignment of close-up pickup with chosen tool locations, character and foliage work, outstanding household activities, controls, listening, graphics and the standalone build. Friends follow apartment acceptance. No new player playtest requested.

## December 23, 2026 | Round 38 | Place the first purchases

Scott asked us to continue after 0.21.8. No new playtest. All six leads and five project specialists should use A34–A36, the previous handoff and FreePlacement.md. Make the boxed bench placeable before installation, and the printer individually movable on its desk. Keep E for quick placement. A preview must never take the parcel, lose the job, charge again, or move committed audio. Check the print, peel and shipping sequence, rotated parents, cancel, reload, overlap and audio. Leave the rest of the register open, apartment first and a friend next. Continue internal checks and hold Scott’s playtest.

### Round 38 integration | Cherry Hill 0.21.9

All six leads returned. Engineering separated installation from ownership. Art checked the printer, the open carton and the full feed path. Player Experience added direct install and move controls, then flagged conflicts with remapped Build keys. Game Design added context for quick installation and choosing a spot. Sound and Narrative used the existing Foley bank for two distinct installation sounds and moved feed and peel with the committed device. Quality added V18 printer placement, V17 migration and recovery checks. The director connected the purchase, preview, cancel, prompt, sound and shipping paths.

The five specialists replied in their project chats. Placement requested a saved printer offset on a rotated desk. We used a clear spot at (-18, 72) cm since (0, 40) overlaps the carton. Graphics requested the real case, a thin outline and a visible feed path. Progression recommended E for speed, B for choice and Esc to keep the box. Sound requested a quiet preview, soft cancel and one installation contact. Apartment Activities asked us to protect the chair, plants and label pickup. The window plants still have independent supports. A full watering trial with the new arrangement remains open.

**Evidence.** Model tests and the UE 5.9 editor rebuild passed. The 1080p first order covered both cancellations, a blocked printer, custom placement, undo, the exchanged 37-degree desk and bench, reload, paper pickup and shipping. The combined delivery route saved during bench preview, cancelled, reloaded with the carton in hand at the same balance, installed at 15 degrees and put the tools and printer in place. Save write and read passed, including V17 migration, stale writes and backup recovery. The rendered audio probe passed at 17.7 to 23.1 dB left/right separation for printer feed and peel. No new commercial audio or credits were needed.

**Follow-up.** A furnished desk test first failed its Tab transfer and return. The test released the simulated cursor to the system between actions. Keeping the pointer on the Move button and checking it before Tab passed twice at 1080p, including chair independence, fan operation, angled printer selection and the G and Right Shift remap tests. The original failure did not log the cursor position, so the precise cause remains unconfirmed.

**4K and shipping.** The first native Quality test delivered Eli's card but missed Nora's auxiliary connection. Its camera fixture turned the socket 50 ms after releasing the cable. Before the next run, the test allowed 190 ms after release and required a seated power lead before turning the card. The full route then passed at 3840 x 2160 with both scales at 100 percent, including checking the label transform, peeling from the output slot, one payment, 8 GB auxiliary power and returning to the monitor. No game connection rules changed. The result suggests timing sensitivity. The exact cause remains unconfirmed. The separate 1080p 24 GB order passed. Seven successful logs showed no device removal, fatal error or shadow queue overflow. These are offscreen Development Editor checks. The 100 FPS benchmark, packaged build and live multiplayer are separate work.

**Keep open.** Individual placement of the other six purchases, loose belongings and supports, full room approach and watering tests, hands-on audio review, other apartment activities and the private visit remain in the register. No player playtest requested. See [the milestone register](Milestones-R26.md).

## December 23, 2026 | Round 37 | Trading rooms

Scott is back. No new playtest or change in direction. Continue the larger internal batches from the verified 0.21.7 Deliveries checkpoint. All six leads and five specialists should use A34 and A35 with FreePlacement.md. Move the home PC into the bedroom and a loaded bench into the living room without losing interaction, progress, safe passage or the ability to undo and reload. Verify with isolated companies. Keep the existing controls and original layout working. Carry every remaining item in the register, including apartment activities and private co-op. Hold the player playtest.

### Round 37 integration | Cherry Hill 0.21.8

Engineering and Player Experience paired Build's X exchange, Tab transfer, undo and cancellation with one clearance check. Art routed plugs to the current room and added the loose end to overlength previews. Quality exercised V17 recovery on a partially padded board. Game Design updated Workshop, order instructions and walking prompts. Sound and Narrative moved printer feed and paper peel onto the effects bus at the last applied desk, and made the desk fan filter room-aware.

All five standing specialists replied. Placement suggested walking at a 120 cm offset to separate the 90 cm and 95 cm half-lengths with a 28 cm pawn radius. Progression asked for a single undo step and an explanation for conflicts. Graphics asked for 37° poses, equipment attachment and reload at native 4K. Sound requested steady sources through edits. Apartment Activities wanted watering to stay with the plant. The pots rest on independent supports, so a desk move must leave the fixed sill plant and its watering target together.

**Internal evidence.** The first 1080p straight exchange passed. A second 1080p run added rotation of both stations to 37°, a loose cable preview, reload, completing the same 4 GB GPU, lifting, returning and carrying it, using the printer, applying the label, walking back through the doorway, booking twice, receiving one $149 payment and starting Nora's card. The rotation and overreach fixtures use the placement model after the actual swap controls. Some positioning and elapsed time are automated. Unreal savewrite and saveread covered the angled pair, chair collision and backup recovery. Two acoustics runs passed. The second checked the actual stereo mix for the printer and paper in both directions with at least 20 dB separation and silent tails.

**Resolution and regressions.** Native 3840×2160 Quality confirmed 100% primary and secondary render scale for the full shipment, inverse swap, blocked transfer, second card and monitor. This was an offscreen functional run. It did not measure frame rate. Rerunning the normal desk route exposed a fixture error. That legacy home already owns its bench. Keep the no-bench rejection in starter and the desk transfer, stationary mouse, fan and cancel checks in home. The corrected desk and original order routes passed at 1080p. Engineering also found a broad desk selection cone reaching beyond the edge in a shared room. The final code compares bounded faces, with compiled model coverage for hit, miss and reverse rays.

The rebuilt 1080p room route passed from the empty equipment state to the second card, including a refused pre-purchase swap. The last targeting change was tested at 1080p after the 4K run. Shared-room edge selection has model coverage only. All 20 offline model checks reported passes. The V17 wire format is unchanged.

**Keep open.** A34 and A35 remain partial. Independent furniture and child positioning, routing cables around obstacles, deliberate plug handling, fan continuity while editing under load, live headphone checks, carrying a tray through an edited room and later properties still need work. Use the full register for other requests. No new player session yet.

## December 23, 2026 | Round 36 | Channel 18

Scott checked whether work stopped after 0.21.6. The previous batch finished at its verified source checkpoint. No new playtest. Continue in larger batches. For 0.21.7 deliver a playable original local TV quiz from L04 through the real TV on either support. Include seated controls, fair scoring and a finish, replay, hints, testing and interruptions for food and the front door. Keep the channel schedule, sofa remote, stand and radio working. Carry forward the apartment backlog and private co-op priority. All leads and specialists review this and intervening feedback.

### Round 36 integration | Cherry Hill 0.21.7

Scott wants every request from him and all five standing specialists in the game before his next playtest. Keep combining work across systems. This is an internal checkpoint. The [register](Milestones-R26.md) and [apartment tests](ApartmentDelivery.md) carry the remaining work. No new playtest or release approval.

All six leads contributed. Sound and Narrative wrote 27 local, household and hardware questions. Art built the physical TV show and pivoting chair. Game Design implemented scoring, dribbling, free throws and the company statement. Player Experience integrated the remote, alternate keys and pet name. Engineering built carryable chili ramen, the indoor visit, adoption, cold bottles and the sparkling drink. Quality covered the quiz, finances, V16 migration and backup recovery. The director integrated input, ledger, delivery interruptions, activity routes and the Unreal runs.

All five specialist chats replied directly. Apartment Side Activities requested interruption on the third answer. Game Sound Evaluation requested one soft UI tick on acceptance without a jingle. Research on Game Progression suggested a rotating tabby outtake. The end card has a cat graphic, with an animated outtake still open. Furniture Placement requested a 37-degree check of a loaded, active quiz set. The suite covers an attached set at 15 degrees and wall independence at 37. The exact combined case is open. Assess DLSS and PBR requested daylight checks of long prompts from both seats with the tray up. Dinner and both screen supports passed separately, with the full matrix open. Advice is distinct from hands-on verification.

- MSVC model suite passed including 405 quiz answers, five sales, household expenses, pair financing and 268 jobs across a rolling history. The separate host exercise uses offline guest processes. There is no live co-op claim.
- Isolated SaveTests Run-84vfqafv passed writing and reading across processes, including V15 migration, best streak, corrupt records, paid meals, naming and chili. The question and in-progress court session reset when leaving the company.
- Unreal 5.9 Home passed at 1080p (Run-30zdn4pi). Seats passed remapped controls and the swivel at 1080p (Run-q9kbajbw) and native 4K Quality (Run-xs2us8hp). The spin moves the upper seat and returns to the same caster pose. Custom rotated spin and motion-change checks remain.
- Life Run-y90yum2g passed chili, three bites, TV trivia through a parcel interruption, tray restore, moving dribble and the seasonal route. Run-y7z6wvr7 passed five free throws including a deliberate miss, 4/5, streak 2. Bank feedback has not been individually verified.
- Neighborhood Run-9tr4u_6k passed the gate, slider, blocked routes, offer cancellation, adoption, Studio rename, reset and the rightmost sparkling bottle. A stride check exposed a 10.25 cm frame at the planter. Limiting travel on the curved path fixed the discontinuity. The route seeds Guest trust for admission. There is no full apartment roaming, resting spot choice, toy collection or box behavior yet.
- Starter Run-lusxe5d4 passed the fresh 4 GB route with the turned bench. Order and Skip passed. A stale test rejected a valid choice of starting screw. Replaced it with two specific fasteners in chosen order and actual tool positions in reverse. Inspected cash statements at pickup. Legacy test fixtures retain their saved company name. Price history assumes the current catalog until an explicit price migration.
- Reviewed in-game captures of quiz, adoption, sparkling drink, chair, free throw results and cash flow. Logo 03 and font checks passed. Native 4K is a functional capture, not a performance measurement. Offscreen input runs use setup, staged positions, time advances and muted audio. Cap and sip cues reuse registered edits. No new paid calls. Stable Audio seed 36018 is a private unapproved purr only. Do not publish or package it. No original recordings, saves or caches in the checkpoint.

Remaining work includes whole-room furniture, attachments and cables, manual assembly refinements, research and product milestones, cooking, pet activities, additional channels, radio, RC racing and the remaining L, N and D tests. Keep close-up fur, hair, skin, feathers, water, trees, leaves and grass, motion artifacts, shadows, sound levels, native performance and packaged testing open. Keep private multiplayer ahead of the garage.

### Round 36 continued | Free office desk and second topping

This extension supersedes the V16 and quiz notes above. Engineering and Art moved the desk, task lights, PC, writing implements, fan, shipping assembly and connected flex together. The director integrated selection, physical targeting, shipping, camera and placement controls. B on a bare wall opens finishes. B on the worktop or M on Home desk moves it. Retain the three original presets as shortcuts. The independent chair keeps its own position. Placement accounts for the 56 cm walking body, both PC and printer approaches, carrier, sofa, stove, outlet and doorway. A 2.7 m reach check does not model cable snags around obstacles. Movement is still limited to the living room for the PC and the bedroom for the workbench. General attachment and room swaps remain open.

- Quality covered V17 migration from V16, bad records and backup recovery. The 26 new bytes store a custom flag, three doubles and an egg flag. Isolated write and read (Run-o06ugrwe) passed. Separate MSVC movement checks exercise the full turn, both approaches and restored presets. The director repeated the full Home route (Run-wbdpka4j) after separating the test's bare-wall selection from direct desk pickup.
- The desk passed 1080p (Run-aajzh9yx) including swivel on a turned base and mid-spin Reduced Motion. Native 4K Quality (Run-1dtz50ay) passed the blocked start, preview, undo, cancel, independent chair, fan and monitor on the desk at (-88, 0), yaw -10. The 4K run preceded the final outline and swivel test. The alternate Skip route shipped a tested card, including printer, label, parcel, pickup and statement at (-20, 0), yaw 2. The native 4K Quality Starter (Run-tpdxusre) passed the separate 4 GB first sale at the angled bench. No FPS inference.
- Art added four static tabby outtakes with captions. Checked the upside-down take in game. Home seating Run-c8bclkjy passed a loaded Channel 18 cabinet, answer retained through blocked preview, rollback and 37-degree placement in open space. Checked both TV mounts and remapped controls. The daylight and tray matrix and in-motion art review remain open.
- Game Design made the two physical egg halves optional, independent of chili, with Reduced Motion support. A side plate is stocked with each serving. Quality stores the combination on cooked and paid portions. The director integrated the meal route and chair sound position. The first test registered a cash expectation before the grocery purchase. The corrected route keeps the original price and order timing relative to the interruption. Life Run-f7mn2w9v passed egg lift, topping, three bites, the tray interruption, reload, grocery collection, the quiz, court and weather through winter. Inspected the two halves over the counter and in the bowl.

**Graphics checkpoint before combined delivery changes.** Same timed offscreen outdoor rain route on the RTX 5080, driver 621.47, Development Editor game, uncapped Quality, 3840 x 2160 output. Each completed 26 steps alone. Native Run-1dprsgn6 averaged 65.86 FPS, slowest 1% 51.16 FPS, 14.83 ms mean GPU, 3,187 of 3,188 frames over 10 ms. TSR 67% Run-1mc1y993 averaged 122.63 FPS, slowest 1% 91.72 FPS, 7.81 ms mean GPU, 199 of 5,936 frames over 10 ms. No DLSS or generated frames, no personal settings changes. A31 remains open. Offline CSV review measured frame times without hardware utilization or VRAM sampling.

**A36 combined deliveries.** The director found a second bell call for equipment alongside parts or groceries. The final module coalesces arrivals in one update, consumes the event even while muted and shows each category in a single compact notice. The dedicated Starter --drop run Run-xrl1y9_x verified the real first order, eight gear purchases, the parts kit and one pantry pack for $319 total. After a single time jump, four packages appeared with one arrival event. Reopened the same isolated company twice, verified the items could each be claimed once via the simulation, then verified a fresh grocery delivery triggered a second event. Reviewed the 1080p frame. This checks event dispatch and item state. The expanded input run Run-p5jc_9e8 then passed both reloads and aimed at the middle box first. It opened the kit, held E to unpack, took the groceries, carried and installed all seven workshop items and finally the printer, with the same balance. Other collection orders, acoustic listening, staggered arrivals in adjacent frames and pause/resume checks remain open. Reran the angled 4 GB starter (Run-nmu539ad), regular Order and chili-egg supper through winter (Run-3m5yns8u) on the combined delivery module at 1080p. All passed. Reviewed Eli's 4 GB first-sale print and the retail fixture's $1,082 statement. Other gameplay tests above ran on the indicated earlier revisions of this batch.

## December 23, 2026 | Round 35 | Living room and evening activities

Scott requests a larger batch of playable work between updates. No new playtest since 0.21.5. Continue from Round 34 and the earlier open issues. Move and rotate the loaded media cabinet with B. Carry the tabletop screen and audio source with it, keep a wall TV fixed, check obstruction, preview, undo and save. Give the player a place for the coffee on the reading tray and preserve the meal flow. Engineering owns movement, Game Design persistence, Sound and Narrative spatial audio, Art the physical attachments, Player Experience the editor and Quality the independent route checks. Director integrates controls, kitchen, screen, saves and testing. Keep the apartment first, then the private visit.

### Round 35 integration | Cherry Hill 0.21.6

All six departments delivered code or test changes. Each standing project specialist replied directly. Furniture Placement suggested the narrow-aisle boundary, Assess DLSS and PBR the larger move with a 37 degree turn, Game Progression the wood versus screen distinction, Game Sound Evaluation the fixed listener and Apartment Side Activities the single tray and interrupted meal.

- On foot, aim at the wood and press B to move the cabinet, or aim at the display and press B to switch its mount. Move with mouse or arrows, turn with wheel or Q/E, Shift for fine adjustment. Place, then Apply. Esc cancels and Z undoes a staged move. The receiver, books, plant and tabletop set follow the preview. Wall TV stays fixed. The radio source and walking footprint change on Apply. The room retains its dimensions.
- Set a drink or empty mug on the reading tray with E standing or click the tray while seated. A bowl reserves the same space. An occupied tray rejects a second item without taking it from the player. A mug away from the machine blocks brewing. Version 15 records the cabinet pose. Kitchen saves preserve a parked mug and a partially eaten manual serving with paid bites. Held items return to the kitchen on load.
- MSVC model tests passed, including 18 aisle round trips and the 5 degree pass / 6 degree rejection in a synthetic 63 cm aisle for a 56 cm player. Offline host and guest process checks passed. Live co-op remains open.
- The original native 4K Quality run (Run-9evlxz44) passed the movement checks yet a pendant obscured the camera. Visual review caught it. Lowered the lens to 233 cm under the diffuser and shifted the focus. Added an active-camera height and projected cabinet visibility assertion. These checks do not detect every possible visual obstruction.
- Balanced seat checks at 1920x1080 (Run-_54epo82) and 3840x2160 (Run-sh3aaozk) passed. Native 4K Quality (Run-ii633g58) passed after the fix. Checked CabinetMove and CabinetApplied visually. The test applies a 15 degree pose with the TV on top, changes the support, then previews and cancels a larger 37 degree move with the TV fixed. The latter is a transform check only. The chair can still mask part of the shelving from a low angle.
- Run-rb9ma9a0 passed Life --bowl. Espresso set-down and retrieval, one bite, pause, restore of the kitchen state, one $4 grocery purchase and collection, second E, blocked mug and resumption all passed. Run-y3rhaev3 passed Life --chili through winter. SaveTests/Run-hz6btw9w passed isolated write and read across processes with coffee, cabinet and company state. Personal slots were outside the profiles.
- Full 1080p Home (Run-bct7u9ov) and Walk passed before the preview-camera correction. Radio verified the moved receiver, retained playing wave and unchanged mixer thresholds. Largest position error was 0.0000041 cm against a 0.001 cm tolerance. Recorded left minus right +10.2 and -9.8 dB on opposite sides. Closing the slider reduced the patio level by 14.4 dB. Headphone judgement remains open.
- Run-qy__g9es passed the fresh 4 GB Starter route with the bench turned 37 degrees through the first sale and monitor return. These offscreen tests use scripted positions and some direct simulation setup, including the grocery order. No claim of manual play, performance qualification, full room freedom or online support.

## December 23, 2026 | Round 34 | Living room

Scott suggested an entertainment stand that the TV can be placed on, with a larger living room if needed. Continue the work. The starting point is 0.21.4. No new playtest. Try a real console inside the existing radio wall footprint, preserving clear routes to the front door, desk, lamp, kitchen and bedroom. Test the sightline on both cushions, sound and controls on the radio, and the ability to change the TV placement. Enlarge the room if the fit or play experience requires it. Continue all earlier handoffs.

### Round 34 integration | Cherry Hill 0.21.5

All six leads contributed in shifts. Art built the walnut cabinet. Engineering protected the route past it. Player Experience built the TV controls. Sound and Narrative refitted the receiver. Game Design added the sofa meal and remote check. Quality tested the walking geometry. The director integrated both supports, the camera, radio aiming, parcel clearance, saves and playback.

Each of the five project specialists replied directly. Furniture Placement recommended testing the existing aisle before enlarging the room. Apartment Side Activities separated the remote from eating. Research on Game Progression recommended a sofa preview, a toggle and undo. Game Sound Evaluation kept the physical radio independent. Assess DLSS and PBR recommended a gentle field-of-view change, manual release and a check for a bowl obscuring captions.

- Aim at the TV and use B. Tab or click changes the support. Z undoes, Esc cancels and Enter applies. Sitting down with the TV on follows its current channel. R cycles without taking a bite. Free look releases focus. Reduced Motion skips automatic framing. The mount is saved and the program is local to the current session.
- The first 4K capture showed the chair in front of captions. The revised tabletop post raises the center from 117 to 137 cm. Run-t9us27ov passed Home --seats in native 3840 x 2160 Quality. Checked SeatRest, TVStand, TVWall, LivingConsole and SofaRight. The left cushion was tested with the sofa at 37 degrees and chair at 16 degrees. The right cushion used their original poses. The route tests preview, undo, cancel, apply, both control methods, changing channels, looking away and returning to the aisle.
- Run-_ign4l07 passed Life --bowl at 1920 x 1080. SofaNews shows the first serving and captions together. Tuning preserved every portion. Check interrupted TV viewing on a real delivery in a future visit.
- VectraRadio.log passed the offline stereo test. The left and right differences were +10.2 and -9.8 dB. Closing the patio reduced the measured level by 14.4 dB. The TV is silent. Spoken programs, a handheld remote model and a headphone check remain open.
- TestModel.cmd passed including all 18 apartment trips. The 63 cm passage leaves 7 cm spare for a 56 cm player. The 21 cm behind the chair allows clearance for furniture only. The floor cabinet is fixed. The TV has two anchors. Keep free cabinet positioning, more room layouts, legacy seat refit in live play and the narrowest turn with a parcel open. No change to room size, private co-op status, NVIDIA lab or performance qualification.
- The Unreal 5.9 editor build, identity checks and isolated SaveTests Run-vljqheyw passed. The seat record check now includes the wall mount and rejects a stale write. No personal slots were used.
- Run-z1tckjb5 full Home and VectraWalk.log both passed at 1920 x 1080. The walkthrough used the retail fixture, carried the sample to the desk, staged the parcel at the door, booked pickup, tuned the four stations and off, then reached the next order. Staged and Radio showed the cabinet clear of the parcel and the receiver visible from the desk. This covers the normal shipping route.

## Round 33 | From 0.21.3 to 0.21.4

Scott wants all six leads and the five project specialists working together toward apartment completion. No new playtest feedback. Use the full Round 31B player feedback, Round 32 checks and open items below. Start fresh. Focus on better physical control of a new apartment and a first evening there. Engineering owns workstation reach and legal routes, Game Design owns a meal that can go to the sofa, Sound and Narrative owns TV variety, Art owns environmental detail, Player Experience owns onboarding and discoverability, Quality owns independent input and obstruction checks. Director owns the free furniture editor, integration, shared state, builds and tests. Keep I01 and all L01-L17 in view. Preserve the approved identity, sound choices and existing progress. Private co-op follows apartment completion.

### Round 33 handoff | Cherry Hill 0.21.4

The director contacted all five original project conversations. All five answered the Round 33 questions. Their feedback guided the checks below. The six leads worked in shifts on the shared project. Specialist recommendations and live tests are recorded separately.

| Original specialist | Lead work and checks | Remaining work |
| --- | --- | --- |
| Furniture Placement System Learning | Engineering added a 2 cm fallback when the 10 cm bedroom search fails. Its standalone comparison found 490 additional valid cases in 30,600. Quality checked 2,888 seat sweeps including blocked 54 and 54.23 cm gaps and a clear 60 cm gap. The director added sofa and chair positioning, rotation, collision, exit checks and the seated camera. | Desk still has three preset positions. Bench stays in the bedroom, seats in the living room. Check arbitrary room swaps and carried objects before expanding. |
| Apartment Side Activities | Game Design added a manual three-bite option. The director added a tray beside the lamp, a rotated seat view, and input routing. A time skip clears unattended hot water and preserves ready food. | Verify an actual door delivery mid-meal and the last packet together. Reload returns untouched food to the stove and ends a paid serving. Pizza, more recipes and indoor cat visits remain open. |
| Research on Game Progression | Player Experience separates paid, waiting, at-door and installed equipment in Workshop. Aim at a seat and use Build. The director added direct move, staging, Apply, undo and obstruction feedback. Quality caught an invalid quick roll and a remote key conflict. | Check discovery with a new player. Revisit card and sofa TV share one remappable key. No full furniture editor claim. |
| Assess DLSS and PBR | Art moved the foliage render origins closer to the geometry and resets wind history after large time skips. The director inspected the rotated room and active TV at native 4K. | Inspect leaves and cat motion for temporal trails in a moving capture, compare indoor contacts, continue graphics work within the separate provider lab. |
| Game Sound Evaluation Report | Game Design aligns the bowl contact with its resting surface. Game Sound requested one sound per bite. Sound and Narrative added four short captioned TV segments. The director moved the single screen above the radio and connected the seat remote. | TV remains silent. Check contact cues on headphones, mix and ducking with a spoken program, caption distance and repeated listening. No generation credits used here. |

### Offscreen development checks | 0.21.4

- UE 5.9 editor build and TestModel.cmd passed. The Windows icon, Logo 03, three font weights and splash passed ReviewIdentity.py. The tests used isolated profiles.
- Run-pwic83td, native 3840 x 2160 Quality, home --seats. Direct B selection, wall rejection, staged 37 degree sofa and undo, applied sofa, projected mouse and 16 degree fine-turn chair, seated local news, aisle return, all four channel-three features, unattended pot, ready bowl and blocked quick roll passed. The fixture supplies the sofa coordinates and the standing positions. The chair uses a projected pointer. The camera checks cover the two poses in this route.
- Run-_yak0mwq, 1920 x 1080 life --bowl. Sat with the bowl, stood mid-bite, set it by the lamp, retrieved it and finished two more bites. Duplicate and fourth bite rejected. One packet used. RamenPaused shows the bowl beside the books. Earlier Run-nhiz10c8 used a stove interruption.
- Run-jz8zlvfi, full Home at 1080p passed after the tray and lamp changes. SaveTests Run-anq0skyf passed write, read and Studio checks including v13 archive, v14 seat record, stale layout rejection and two-process product continuation. The 49-byte seat record contains both poses and the custom chair flag.
- Run-21zyso2b, native 4K Quality starter --turned-bench passed on the earlier build in this round before the side tray. The workstation and monitor worked at 37 degrees. This test positions the player for specific actions.
- Separate 48.4 s DX12 outdoor runs at 3840 x 2160 Quality, offscreen editor, no audio or screenshots. Native dry Run-qb1j7xpw averaged 73.3 FPS with a 58.6 FPS 1% low. Native peak rain Run-gmpmsd6w averaged 66.6 with a 52.3 low. Peak rain at 67% scale Run-t5rdl0w_ averaged 123.9 with a 95.1 low. Here the low is 1000 divided by mean time of the slowest 1% of frames. No device removal, fatal error or virtual shadow queue overflow in these logs. The 100 FPS native target remains open. Inspect GPU cost around the 44 s turn on the route before reducing foliage or rain quality.
- All L01-L17 remain open. Do not label this a packaged or online build. Continue apartment work before asking Scott to playtest.

## December 22, 2026 | Round 32 | Start from 0.21.2

Scott asks us to continue through the existing backlog, check in with the other project agents and bring forward any additional information. No new playtest after 0.21.2 yet. Keep the apartment first, then a private visit, then the garage. Use the full previous feedback below and the updated apartment, placement, realism, audio and UI handoffs. Keep personal companies, purchased sounds and prior checkpoints safe. Return lead findings, the scope of direct checks and remaining gaps. No online, performance, packaged or full-apartment signoff based on models.

### 0.21.3 | Round 32 decisions

Scott made the five original project conversations standing experts alongside the six leads. I sent the current handoff and a distinct question to each. All five replied in their project chats. These were reviews of the supplied status. The leads and director ran the project checks separately. Use AGENTS.md for the next consultation.

| Expert | What changed because of the review | Open check |
| --- | --- | --- |
| Furniture Placement System Learning | Test a loaded bay at (-62,459), yaw 37 degrees, use its monitor from (-100,344), then check reaches, cables and the exit. | The 10 cm route search can reject narrow valid routes. Exact cabinet jamb tests remain offline. The bench stays in the bedroom. |
| Assess DLSS and PBR | Check the rotated card, connectors and lighting at native 4K with a partial pad save and both power arrangements. | Check surface grain, ghosting and contacts on other hardware. Leave experimental graphics providers in the lab. |
| Research on Game Progression | Make Move contextual in B and preserve Apply and undo. Restart a company with an unsold model draft, then compare the newly accepted order against the sold one. | Have a new player find the draft and understand its effect without help. |
| Apartment Side Activities | One trust gain per separate encounter. Check cancelled gestures, rest, late visits, paid meals and repeat loads. | Voluntary passage through gate and slider, safe indoor resting places and optional adoption still need live work. |
| Game Sound Evaluation Report | Keep the active fan at its committed position during previews. Use a short news tune and only repeat forecast notes for changed conditions. Keep normal ambience under captions. | Rapid retunes, pause, a long listening session and packaged headphone tests. No spoken radio claim. |

All six leads contributed. Engineering put five tool and cable pickup locations on the mat, corrected the PH1 alignment and checked cable clearance. Game Design connected outdoor tabby trust and optional chili oil to the existing pantry. Art varied maple shapes and wind timing. The lower update budget is a source estimate. Player Experience added the two-process Studio draft test. Sound and Narrative added 34 clock-linked local reports and a fourth station with captions. Quality covered the cat route and 1,444 approach cases and flagged gate contact and axis drift. The director integrated the placement editor, collision, persistence, lighting and workstation interactions, revised the camera after inspecting the 4K capture and added the focused checks below.

### Offscreen development checks | 0.21.3

- **Workshop and identity.** Native 3840 x 2160 Quality passed the 37 degree setup with pointer (Run-r7e10b1i) and bench keys (Run-wjj05x_o). Use B, Workstation, M, then move, rotate, place and Apply. The native input pass nudged and rotated to 15 degrees, placed a draft and undid it. An additional fixture set and saved a 37 degree position after one pad, restored it and completed 4 GB and 8 GB work. The monitor opened there. The fixture positions the player for each action. Continuous traversal and cross-room relocation still need coverage. At 1080p the two-process Studio test (Run-8o_3fud8) retained the paid seller and product, reopened Neo in copper and applied that draft to the next accepted job. Save checks included v12 migration and v13 persistence. No personal files were used as test slots.
- **Apartment.** Life at 1080p passed for mild (Run-irthusmz) and chili (Run-nfw7q5c3). Check the red sachet beside cooked ramen, then compare ChiliPour and ChiliBowl. Both routes debit one packet. Neighborhood Run-6ernrh9d reached Guest outdoors, checked interruptions, a paid meal over sleep and a greeting plus feeding across two restores. A counted serving now retains its trust state even if the approach restarts. Adoption and serving a plate on the sofa are open.
- **Sound and art.** Walk captured RadioNews at 1080p. The music mix, benchmark fan and 24 kitchen and courtyard audio measurements passed in R32g. The music route measured 14.4 dB less level behind the closed patio door. This does not certify spoken content, listening fatigue or subjective quality. The approved icon, fonts, splash and color checks passed. No new paid generations or changes to the three station scores.
- **Final cable check.** Engineering used fixed mat guides and an arched crossover to clear the syringe and driver. Run-1p2f57aq passed on the final development build at native 4K Quality with the pointer and 37 degree bay. Reviewed StarterLeads30, StarterLeads60 and StarterLeads77 at -30, -60 and +77 degrees with +24 tilt on the last. The parked tools clear the connected leads in those views. The wider angle sweep is offline geometry evidence only. Keep arbitrary dragging and reverse crossings open.
- **Still open.** Test furniture and equipment separately across rooms, lighting and contact shadows, wildlife motion, weather surfaces, all L01-L17 requirements and the delivery of the remaining apartment work. Repeat native and scaled performance qualification separately. No new packaged release, online session or request for Scott to playtest this intermediate build.

## December 22, 2026 | Round 31B | Free placement in every property

**0.21.2 | Solo desktop development build.** Use the existing shortcut and a fresh empty slot for the new company flow. Older standalone packages are separate. This cut is available for focused review. All L01-L17 items remain open. Review results here cover successive offscreen development builds in this round.

- **Placement and deliveries.** Home passed moving the rug across rooms at 105 degrees, checking a blocked wall, undo and cancel (Home1080 Run-0flseccs, FreePlacement.png). B then M, Tab changes rooms. Desks and benches still use presets. The model now holds an arrived bench at the door when a later printer ships, with the bench collectible at second 16 and the printer due at 31. In Unreal, Starter followed cartons from purchase to installation and sale. Keep a manual staggered shipment check.
- **Workshop.** Starter passed with the pointer at 1080p (Run-1ttpke63) and the keyboard at 4K (Run-gsnccm_e). The current tool appears at its step. Driver and cable captures show the pickups. All four screws can start the sequence. A permanent layout and full cable handling remain open. Founder checked the card return, two deliveries and the next design draft (StudioNext.png). v12 save write, migration and reload passed in isolated slots.
- **Apartment.** The skip now commits the pantry and bowl after Neighborhood.Tick. L01 bond persistence awaits integration. A mug can follow the player to the sofa. Click or Space to sip. Plates remain open. Life and Neighborhood passed (Run-vttd0up2 and Run-0brnz8yn, SofaEspresso.png and Winter.png). The calendar uses 28 days per season. Snow has no buildup. Walk captured the inhale pose. The fingers still need refinement. Kitchen passed the 24 cue mix check. Listen in the room before approving the B takes.
- **Rendering and checks.** The Unreal 5.9 build and model suites passed. Smoke and Graphics restart checked the material slots, including late tools. No fatal error, GPU removal or VSM queue overflow match in the 13 selected run logs. Check cat trails and shadows in motion. No new FPS qualification, packaged release or online session. Local run summaries are under Saved/R31*.log. Use E for Starter, Walk, Kitchen and Saves, D for Founder, Graphics, Smoke and the 4K Starter, C for Life and Neighborhood, B for Home. Earlier failed attempts remain in the logs.

**Round 31B integration ownership.** The director accepts the placement and Tabby assistants' reports as model evidence. The 114 by 36 cm angled cabinet case can leave 54.23 cm for a 56 cm pawn, so direct intersection alone cannot prove access. Engineering must retain the 36 versus 37 degree boundary case when furniture groups enter Unreal. The Tabby assistant reports 1,250 isolated checks. Their 30-byte proposal stays outside v12. Settle the bowl and visiting cat together after time jumps. Do not turn the single paid food bit into a second debit. No adoption, RC track or extended cooking claim.

- **Art** checked fringe extent, thresholds and the ceiling for the rug camera and delivered revised cat movement, foliage, sink shadows and the hand pose. Review the real captures for trails and contact quality.
- **Engineering** supplied the five modeled pickups and cable motion, free choice of fasteners, card return and winter particles. Integration includes the reviewer changes for locally mapped timber, Evolution material slots and late tools. Keep native and TSR in the main project and experimental providers isolated.
- **Player Experience** supplied free rug controls, product draft editing, workshop progression guidance, seasons and plant prompts. Keep keyboard, pointer and the prior finish choices available.
- **Game Design** accepted the relayed sequence and the no-penalty approach. The ability to ignore every side activity remains a required check. A fresh purchase while editing Studio is still a separate interruption test.
- **Sound & Narrative** reviewed the four plans. Preserve hardware contacts, use the B apple and B can as a trial and schedule captions and news from a single clock shared with TV. The reviewer also suggests an independent C can comparison. Room listening and pause transitions remain open.
- **Quality** prioritized ownership after cancel and reload, reach, and sound-to-action consistency. QA and Game Design reviewed the supplied brief when their terminals were blocked. The director ran the integrated checks. This is not unanimous playtest approval.

**I01 coordination, accepted by the director.** [Apartment delivery](ApartmentDelivery.md) carries the [full list](ApartmentActivities.md). The apartment contributor owns that design page and isolated Tabby prototypes only. Placement covers offline access checks in [FreePlacementProbe.cpp](Prototype/FreePlacementProbe.cpp). The director owns source integration, shared schedules, verification and cuts. No edits to personal saves. Treat free placement, home deliveries, shared food props and stable object identities as common dependencies. A cat may occupy an empty discarded carton only. Keep live shipping cartons and the service path free.

| Accountable lead | Activities and first playable proof |
| --- | --- |
| Game Design | L01 trust that persists without chores, L02 season ramen and flip a sandwich, L07 grow basil for dinner, L08 keep a shooting record, L11 save a console score, L14 finish an optional tabletop round. |
| Player Experience | L03 carry and set down a customized coffee, L10 put a photograph on the fridge, L17 verify each discovery D01–D17, including a paper airplane in the desk fan. |
| Sound & Narrative | L04 follow a changing TV story across rooms, L05 tune into local news with the physical radio, L15 play and record music, L16 verify each neighborhood event N01–N12. |
| Engineering | L06 drive a recoverable RC course and replay its ghost, L09 buy, unbox and place a used lamp during a simultaneous shipment. |
| Art | L12 return to a stocked aquarium, L13 observe a forecast sky event. |
| Quality | Independently verify each ID against the individual tests in the register. Require build, input, observed outcome, evidence, reviewer and remaining gaps before closing. Replay after reload, moving the parent, interruption and skipping every hobby. |

The delivery page defines the remaining variations under each ID. A prototype pass proves no playable activity by itself. Keep I01 optional and do not gate company work on a hobby.

**Graphics follow-through for the director and all six leads.** Scott asked the graphics reviewer to work with the director through completion of [all eleven sections](RealismDirective.md). The [graphics handoff](RealismFollowThrough.md) contains the [worktops and Evolution fix](Prototype/FinishReview31.patch), [late tool fix](Prototype/FinishPickups31.patch) and [tool test](Prototype/FinishPickupTest31.patch) for integration. Independent checks reduced wrong starting tiers from 195 to zero. Graphics and restart passed at 1080p and 4K. Five late tools passed a separate two-mode check. Keep current production owners and the separate NVIDIA lab. Please record the integration decision and each lead's evidence in the round response.

**UI follow-through for the director and all six leads.** Scott asked the UI and logo reviewer to coordinate the approved visual direction through completion. See [UI checks, ownership and evidence](UIFollowThrough.md) for A12, A25 and A26. The [before, 1080p and 4K comparison](../../UI-Research/Silicon-Envy-UI-Review.html) is ready for Scott. Packaged 0.21.1 passed both Studio routes and the new 4K save pair. Please verify the 0.21.2 next-card draft through quit, reload and Mail acceptance using an isolated company. Record lead responses and remaining checks against the integrated build.

**Audio follow-through for the director and all six leads.** All six leads returned findings. The 0.21.2 source with B apple and B can passed the new 28-window Unreal check in isolation. The kitchen audio matched the B trial sample for sample. [Audio acceptance, owners and evidence](AudioFollowThrough.md) includes a can-only C comparison and A28 and A29 listening checks. Keep the bench contacts and Round 24 choices. Please check F10 mid-fill, simultaneous doorbells and sound location after placement, undo and reload in the next playable cut. Live listening remains open.

Scott supplied another agent’s research on individually placed objects, local attachment points and cable paths. That agent reported 712 buildable records and a standalone geometry test. Treat these as research observations only. Implement original systems in Silicon Envy. Do not read or change another game or its saves.

Free placement replaces fixed furniture stops over time. B opens an elevated orbit camera, with first-person placement as an option. Click to pick up or place. Mouse moves the object, wheel rotates it, Alt bypasses snapping, Shift fine-tunes, G toggles the grid, Z undoes, Esc cancels or exits. Preview the actual item and show green for valid placement. Explain the precise obstruction on failure. Never charge for moving items. Preserve working routes, chair clearance and reach to every activity. A valid fit may be diagonal or in a different room.

Give each furnishing a stable identity, transform, collision, surfaces, parent attachment, interaction anchors and cable route. Children follow the parent. Move a loaded bench with GPU progress, tools, task lighting and live equipment intact. Support shelves and stacking, wall height, rugs beneath furniture, a chair tucked under a desk, bed and sofa swaps between rooms, computers and accessories, lamps, plants, books, pictures, appliances, counters and reusable layout blueprints. The same rules apply to a garage, studio, factory and data center. Keep older room layouts as migration inputs.

Validate in Unreal with save/reload, cancel, movement, use, obstruction and collision tests. Final acceptance is two independent 30-minute decorating sessions from the same starting apartment, producing visibly different, fully functional homes.

## December 22, 2026 | Round 31 | Cherry Hill 0.21.1 playtest

**Placement follow-up for all six leads.** Scott wants to move individual items and furniture freely across the apartment. Read [Free furniture placement](FreePlacement.md) for the Data Center Tycoon findings and the cross-room workbench test. This is a design request, with in-game acceptance still open.

Scott liked the changes, seasonal lighting, Chip Lab, Cecil Pantry and bench sounds. Keep those strengths. Player observations for all six leads follow. Verify causes and preserve the working apartment, personal saves and the performance fallback.

- Buying equipment in Workshop feels too easy. Deliver boxes and let players place purchases. Show what comes after this workshop, even as a teaser. Clarify Cherry Hill versus Harbor or Harbour Graphics. Product Identity appears to block both accent and model editing.
- Allow setting the finished card back on the mat. Model the heat gun, syringe, PH1 driver, riser and power lead on the desk. Let players take and drag them directly instead of using crude side-panel icons. They want to start with any screw.
- Make wallpaper, desks and chair placement physical. Replace odd decimal watering prompts. Improve watering can fill, remove static from taking cat food and add missing apple and juice sounds. Recheck the full mix.
- Revisit Apartment Side Activities including item five and expanding cooking. Add depth to Chip Lab, varied news on TV and a news radio station. Add cigarette inhale motion. Lengthen seasons beyond seven days and verify winter snow.
- Improve foliage and trees, reduce cat trails and check missing contact shadows around sink, soap, watering can and espresso equipment. Review NVIDIA SDK coverage. Keep seasonal lighting.

Scott clarified that the full apartment activities note is a reference. Read [Apartment activities](ApartmentActivities.md) across all four sections. Preserve optional play and use shared physical systems for cooking and coffee, pet trust, gardening, basketball, TV and news radio, hobbies, secondhand deliveries, neighborhood events and small discoveries. No hobby gates company progress. The prior priority list also included RC racing. This is a design reference, not a list of features already implemented.

## December 22, 2026 | Round 30 | Apartment follow-through and private co-op prototype

Scott asked us to continue from Cherry Hill 0.21.0. No new personal playtest feedback or apartment signoff yet. Keep the apartment as the production priority, preserve the solo launcher, private saves and packaged 0.21.0. Improve remaining apartment checks in parallel with a separate private co-op experiment. Use two independent local processes for the first handoff and recovery checks, no public service, internet invitation or second-PC claim. No new purchases, accounts, reports or online settings. Local Codex remains paused. Read the Round 29 results below.

### R30 integration

0.21.1 is a solo apartment update. Keep Cherry Hill, the private 0.21.0 Windows folder and earlier source snapshots intact. Scott's running game held the editor DLL open, so the director used a separate build under Saved/R30Lab. The original game closed normally. Linking the normal project then succeeded, the desktop launcher reported a current module and the normal build completed the 3840 by 2160 Quality keyboard route. Every automated company used a separate test profile. No changes to the desktop shortcut or personal save files were requested or made by QA.

- All six leads contributed. Game Design and Quality reviewed the decisions and proposed failure cases from context when their existing sessions could not open a shell. The director ran the local tests. Player Experience clarified the second turn in Relay, its sampled low, texture budget and next available comparison. The 1080p screen review showed 68.5 simulated FPS at 7.75 seconds on the VX 90 fixture. This is an in-game measurement of the fictional card.
- Art closed the bare rectangular gap under the garden bench with the same grass budget. The director inspected the garden view. Sound and Narrative kept radio direction at the patio opening as the glass closes and routed sound behind the interior wall toward its doorway. The editor radio test kept a leftward bias of 9.3 and 10.0 dB with the patio open and closed. Level fell 14.4 dB. Headphone and speaker acceptance remain open.
- The director implemented free-order thermal pads with per-board undo, projection onto populated memory, keyboard targeting and save format 11. A partial board remembers exactly which pad to lift next. The new record adds twelve bytes. The v10 count fixture reconstructed the old order, archived the old file and reloaded a nonsequential placement. V6 through v9 migration tests also passed. Pointer and keyboard starter tests at 1080p and a keyboard test at 4K passed, including reopening the moved bench with one pad and lifting the last pad. The isolated monitor, save pair, radio and outdoor tests passed.
- Engineering extended the private admission and host workshop prototypes. The director connected the C++ simulation and guest processes through local pipes. Twelve C++ test suites and the seven-guest-process scenario passed. The host recovered a held label on all five jobs, replaced a guest during assembly, rejected stale and repeated requests and ended at $1,150 after one payment per order. See [the offline experiment](Coop.md) for limits. There is no multiplayer menu, service, network identity or two-PC proof.
- The 273-file source checkpoint Silicon-Envy-0.21.1-Bench.zip has SHA-256 88f78bb7441ca45fb8792be1178bd3f01faa4b99433068e3aeaa34e372d7b4ae. Every file matched on readback. All 142 game source, project and default config files matched both test projects. All 254 art inventory entries matched. A separate temporary MSVC test enumerated all 41,066 complete pad permutations for 2, 4, 6 and 8 chips. It passed 326,980 placement and undo steps. The enumeration exercised the data structure in memory. The separate Unreal routes exercised save files and actual controls. This checkpoint precedes the evidence notes.
- The earlier desktop session logged nine font atlas exhaustion events. On the same keyboard route the default 4K editor build logged two and the isolated two-page trial logged zero. The trial used a process-only Slate.MaxFontAtlasPagesBeforeFlush override during concurrent build work. It measures cache invalidation only. Retain production defaults pending alternating runs, peak memory and frame timing checks. The prior 4K performance figures belong to 0.21.0. The native target remains open.
- Windows Development 0.21.1 is in Saved/WinReview28/bench211/Stage/Windows. Game binary SHA-256 de4bfb95ada293eb2cf512a4996bda658635db713f3ddedcc9278a541e1db1d8. The standard installed engine could build the editor, but the game target hit a protected engine intermediate path. A temporary workspace copy of UE 5.9.0 build 61469031 handled the game build, cook and staging without changing permissions. Cook reported zero errors and one deprecated filesystem cache warning. All 1,239 content hashes matched. Both executables passed startup. The packaged radio matched the editor mix at the tested points. The audio check confirmed the 39-take 48 kHz private hardware bank. The packaged v6 through v10 save checks, two-process restore and 1080p pointer route through the first sale passed. Keep private recordings and the local package on the development machine.
- Sixteen isolated launch logs closed with the expected markers and no detected GPU crash, VSM marking overflow, failed assertion or gameplay error. Pipeline state creation waits appeared during standalone runs. Review those with the cache events before attributing stutter. No fresh 4K FPS claim, second computer, outside tester or online service in this pass.

## December 22, 2026 | Round 29 | Cherry Hill 0.21 playtest

Scott liked the last round and wants all six leads to finish 0.21 for his playtest. Move the setting to Cherry Hill near Elkton, Cecil County, Maryland. Preserve the apartment, named first sale, manual work, audio choices and personal saves. Local Codex paused. Build from verified Home Studio 0.20.2. Use the existing apartment checklist. Keep addresses fictional and buyer identities independent from the setting. Distinguish playable work, independent player acceptance and native performance. Private co-op follows the apartment.

### R29 playtest evidence

The offline Windows 0.21.0 candidate starts at Cherry Hill Flats near Elkton, Maryland. Scott's standard desktop shortcut opens the current editor game module. New Game selects the first empty slot. Slot 3 was empty before the session. The new game begins with $750, eight workshop purchases, a 4 GB job for Eli and an 8 GB follow-up for Nora. No online invitation or garage yet.

- Art added six varied hardwood silhouettes, gabled homes, porch details and black-eyed Susans. The director added the farm calendar and raised the local TV camera after Art identified the backstop obstruction. Walk-height and TV screenshots were reviewed. Close motion, temporal ghosting, fur, hair, feathers, grass, leaves, water and skin remain part of visual acceptance.
- Player Experience connected the new title, apartment mail routing, forecast, checkout balance and Workshop power guidance. The selected hardware, memory count, slot limit and ability unlock now appear together across Store and Workshop. The 1080p walkthrough covered shipping, booking, payment, reply and the next order.
- Sound and Narrative changed Ren's welcome and Drift TV, preserving the approved audio takes. The TV references Cherry Hill, Elkton, Fair Hill and Cecil County. Game weather uses Fahrenheit for display and Celsius for simulation. Chip telemetry stays in Celsius.
- Engineering corrected cooler and fan shroud placement and pad interception. A missed drop can be retried after reloading a partly padded board. The director captured the seller at packing for all five contracts. Save v10 adds 84 bytes to v9. A test record was 1,257 bytes. Existing files archive on migration. Unknown historical issuers stay empty. Distinct sellers survive a rename and reloading.
- Game Design and Quality reviewed from context after their existing terminal sessions failed. The director ran the verification locally. All eleven model suites passed. Both 1080p pointer and 4K keyboard starter routes passed. Final camera and save-test revisions were checked with Home and the two-process save route. Graphics restart, 26 outdoor checkpoints and Walk passed. The source inventory validated all 254 entries. All seven private player files remained unchanged.
- The 269-file source checkpoint Silicon-Envy-0.21.0-Cherry-Hill.zip has SHA-256 b833f4a58badd019dffb669278c9edb4ff5c88abee20f666b49836727b2c61ec. All 141 source and default configuration entries matched the isolated project. The checkpoint precedes these verification notes. The packaged Windows Development build is in Saved/WinReview28/cherry21/Stage/Windows. UE 5.9.0 build 61469031 cooked with zero errors and one deprecated filesystem cache warning. All 1,239 content comparisons matched. The executable, bootstrap, splash, hardware bank, audio including mute, starter route, two-process saves and v9 migration passed on this PC. No clean second PC or public release clearance is implied. Commercial source material stays private.

### R29 performance and handoff

Packaged Development 0.21.0 on the RTX 5080, offscreen DirectX 12, 3840 by 2160 Quality, one wet 26-checkpoint route per setting. Each measured window lasted 48.4 seconds. The same game executable produced both runs, SHA-256 b443a490173a68f36b52f604e6db78fc9223b8e1ac9bee4a508666b2b859ec27.

| Internal scale | Average FPS | 1% low FPS | GPU time | GPU use |
| --- | ---: | ---: | ---: | ---: |
| 100% native | 62.63 | 47.91 | 15.57 ms | 98.5% |
| 67% upscaled, TSR inferred | 117.62 | 85.46 | 8.14 ms | 98.3% |

The native 100 FPS goal remains open. No frame generation counted. Retain the player's settings. Performance logs are in the rain-5211ui3y and rain-pugb8alf subfolders of Saved/WinReview28/cherry21. All 17 reviewed launch logs show the expected version and clean process exit without a GPU crash, VSM marking overflow, failed assertion or game error. Keep final signoff separate from this developer playtest. Check on a second PC, observe new players, listen in headphones and on speakers and inspect outdoor motion under rain. The next multiplayer proof remains a private visit.

## December 22, 2026 | Round 28 | Complete the apartment from 0.20.1

Scott's instruction is to keep going and finish everything. His last review still stands. Finish the apartment before asking for a playtest, then prioritize a private friend. Preserve the current experience, personal saves and source checkpoint. Use [the existing checklist](Milestones-R26.md) and record evidence and gaps here. Reuse the team, avoid new presentations and keep the default launch offline. No new visual rollout beyond approved scope.

### Round 28B | Home Studio 0.20.2

Scott paused Local Codex and asked the studio to resume. No new gameplay feedback. The local verification log recorded a successful rebuild, isolated save round trip and 4K keyboard route. The director resumed with 1080p pointer testing. Keep 0.20.1 intact. Keep the current apartment solo and the first friend test private.

- Game Design verified the first seller and locked edition policy. Successful first packing records the issuer, buyer approval reveals the framed card and a later rename leaves that sale intact. Older packed saves do not invent an issuer. Do not extend this guarantee to all subsequent sales yet.
- Engineering tied wet soil to the individual pots and their saved watering times. The movable pot follows placement. Kitchen, desk, fan, layout and first seller are in save v9. The public migration path is v3 through v8. Internal v9 drafts prior to the seller field are disposable QA records only.
- Art reviewed captures at 1080p and 4K and caught the missing pins on the print. The director corrected the parent batch. Check the new print and an oblique view separately. Retain the warm apartment, physical fan marks and custom stripe.
- Player Experience checked shopping and Workshop at both resolutions. Updated cart hints, partner routing and test history. The director checked the 4K HUD. Remaps cover 24 actions, with conflict checks and a confirmed restart test. App and layout editor shortcuts remain fixed.
- Sound and Narrative recommended the existing approval cue, a silent framed print and no duplicate pickup cue after sleep. The director integrated these with a small note on first approval. Listening at matched levels remains open.
- Quality reviewed packaging from the previous run. R1 verified the older 0.20.1 basis with new rules only. The latest isolated Windows candidate must pass the same checks, including the new first-sale frame. Keep the engine copy and all intermediate audio private.
- Director integrated desk movement, rug rotation, floor finishes, first-sale print, card and parcel markings, order attribution and remap restart automation. The updated 4K keyboard route and 1080p order passed before the final print-pin correction. Eleven model suites passed. A controlled rainy native Quality comparison on the RTX 5080 measured 60.52 FPS with 43.32 low versus 58.94 with 43.24 low for HZB. One pair was insufficient to justify a change. Keep native 100 FPS and second-PC validation open.

### R28B verification | Windows Development

The 269-file Home Studio source archive has SHA-256 969ffc6b323d25ab55edd87fd16ed317bf7dcaf624359ebe573f1d14a0c66409. Its 141 source and default configuration files matched the isolated build. Keep this as the pre-verification-notes checkpoint. Preserve the separate 0.20.1 baseline. The 254 registered art files matched their inventory.

The director checked the Windows executable from Saved/WinReview28/r2/Stage/Windows on the development PC. UE 5.9.0 build 61469031 cooked 554 packages with zero errors and a local cache deprecation warning. All 1,239 files in the temporary content check matched. Game startup, mounted audio, mute and the pointer starter route passed in individual test profiles. The 17th 1080p capture shows the processor pins attached to the first-sale print. The two test slots were 1,173 bytes each. The seven personal files were unchanged. The controlled editor fallback without the purchased bank passed with a silent mute segment. The no-Reflex test passed both the initial process and fresh restart, including remapped keys, audio preferences and inactive Reflex. These checks simulate missing features on this machine. The temporary 28 GiB engine copy was removed after package verification. The installed engine and audited stage remain intact. Editor gameplay checks also passed for Home, Walk, Founder, Order, Skip and separate save and reload processes. The 4K keyboard check passed before the final pin-only correction. Test the visible splash and clean-PC startup separately. Matched listening and first-time player checks remain open.

Offscreen DX12 Quality, RTX 5080, no audio, 3840 × 2160, approximately 48.4 seconds and 26 outdoor checkpoints per run. No DLSS or generated frames. GPU utilization and memory are whole-device averages. The graphics settings were left alone.

| Run in Saved/WinReview28/r2 | Render scale | Mean FPS | 1% low | Mean GPU ms | GPU use | VRAM MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| dry-lpmt_pkf | Native | 68.08 | 51.16 | 14.21 | 98.4% | 6792 |
| rain-6i3hpt90 | Native | 62.14 | 48.31 | 15.63 | 98.6% | 6819 |
| rain-t1fxkbln | Native | 62.21 | 47.38 | 15.69 | 98.8% | 6593 |
| rain-7djytf1s | 67%, TSR inferred | 114.98 | 77.02 | 8.31 | 97.9% | 5708 |

Inspect the slider and patio views first. The native rainy route is about 6 ms above the 10 ms budget. Profile reflection and lighting passes separately before changing them. Keep Scott's settings and compare the same views for lost detail, popping and motion artifacts.

## December 22, 2026 | Round 27 | Apartment production from First Workshop 0.20.0

Scott approved the apartment as the pattern for later locations, followed by private play with a friend. He will playtest after apartment work is complete. Keep the six leads, add help only for actual gaps, skip extra presentations, conserve usage. Director checks API availability separately. No request for spending or a personal-profile run.

Local Codex's [handoff](BackendVerification-0.20.0.md) reports a working build, 11 model suites, fresh and migrated companies, manual assembly, corrected Render, Home twice, Life, Neighborhood, audio, outdoor and rain passed. The earlier Home interruption has no proven cause. Seven personal saves unchanged. 4K native Quality averaged 72.5 outside, 65.6 rain, 58.0 inside, 59.7 walking. TSR 67% cleared 100 average in the three measured scenes. Keep native optimization, packaged playback and player acceptance open. Preserve the safety settings and the verified 265-file archive.

Work from [R26B](Milestones-R26.md) and R25 feedback. Coordinate persistence, real workbench placement, apartment details, purchasing and controls before the friend milestone. The backend rerun closed the old Render test issue. No separate reports, spending, personal saves or visible launches during this pass.

### Director integration | 0.20.1 | apartment in progress

All six leads took Round 27 assignments. These are their contributions during the round. Final integration and verification belong to the director. Player review is pending.

- Game Design kept an unused Drift offer available through the pilot, with one entitlement and a later replacement. Recheck how first-time players understand the choice.
- Engineering separated six fridge slots, limited replenishment to available spaces and checked the moved bench, lighting and reach. Continue interruption tests across meals and equipment.
- Art improved ground cover, wet surfaces, animal motion and fridge placement. Inspect vegetation and wildlife in motion on the final lighting settings.
- Player Experience clarified buyer requirements and workshop costs. Enter and Backspace support individual bench operations and cancellation. Finish remapping and the wider input audit.
- Sound and Narrative updated pad, paste, water, boiling and basketball cues and the asset register. Keep live listening, level matching and packaged playback open.
- Quality added a partial-pad reopen regression and flagged empty fridge slots and paid cat food after reload. Corrected both cases and repeated the home checks.

The director integrated two safe loaded bench positions under B, preview, cancellation, equipment, task lighting and cameras. Version 8 saves include stencil completion, ordered pad progress, lead state, workbench location, fridge slots and paid bowl state. The television uses timed neighborhood stills and a three-hour outlook. A visual check caught an obstructed news camera after the channel assertions passed. Reframed it and checked news and weather at 1080p. Free furniture placement and full-motion programming remain open.

During this round the UE 5.9 editor build, 11 model suites, Starter with pointer at 1080p and keyboard at 1080p and 4K, Founder, Home, Life, Neighborhood, saves and six audio checks passed in isolation. Starter reopens Eli after the first pad, finishes the card and tests Nora's auxiliary lead. Checks ran across incremental builds. No personal profile was launched. The earlier offscreen DX12 rainy route on RTX 5080 at native 3840 x 2160 Quality averaged 66.3 FPS with a 50.8 FPS 1% low. Retain 100 FPS as an open target. See [the apartment checklist](Milestones-R26.md) for the remaining acceptance work before private two-player testing.

## December 22, 2026 | Round 26 | Planning review of First Workshop 0.20.0

Scott handed the 0.20.0 verification and Work Mode diagnosis to local Codex. While that runs, he wants all six leads to revisit our documents, the full player vision, and all prior feedback. Plan the next milestone, account for unfinished promises and neglected work, and flag any decisions that require Scott. Preserve what he liked. This is a planning review, with no new playtest sign-off.

Start with Round 25 and read back through the earlier rounds and studio references. Cross-check the live project, including current uncommitted work. Distinguish implemented features from tested behavior and player acceptance. Propose a next playable outcome, specific gaps and acceptance checks, dependencies and a later home for longer-term commitments. Do not compete with local Codex for builds, tests, game edits or performance captures.

### Scott's priority decision | Round 26B

"Finish the apartment, then prioritize playing with a friend." Close the apartment in solo first. The next playable goal is two friends in that apartment on separate PCs, by private invitation, sharing one host company. Preserve offline solo, the eventual four-person limit, public hosting, chat, career, garage and campus. Do not require a garage, a large research tree or public discovery to join a friend. Local Codex continues independent verification.

### Director record | R26 and R26B

All six acknowledged both briefs. Design proposed a reusable named card and flagged the optional-repeat conflict. Engineering prioritized durable progress and independent client state. Art requested doorway comparisons and a two-camera handoff. Player Experience requested keyboard equivalents, one objective and a recoverable invite. Sound and Narrative requested named feedback, one audible event and a separate mix per listener. Quality specified interrupted work, two-PC contention and offline reopening.

The six leads used the director's relayed briefs, prior work and project excerpts after the Windows sandbox blocked their individual file reads. The director inspected the working project, references and backend captures. This is a planning decision. Live player acceptance and the final backend verdict are still open. [Track the work by ID](Milestones-R26.md). Keep garage expansion, four-player public hosting, research depth and longer-term company growth visible after the first two milestones.

## December 22, 2026 | Round 25 | Scott's live playtest of Apartment Audio 0.19.0

Scott has finished the live check. Resume development. Retain the full Round 24 listening choices as references, with this live feedback taking priority.

- New companies should start from scratch. Buy the test bench, separate test computer, mat, screwdriver set, thermal paste, soldering iron, heat gun and printer. Make progression and the skill tree visible from a computer app. Send customer feedback by email about a minute after delivery. Ring the doorbell for a package.
- Keep the new reflow step and the hand connecting the card. Make the player apply solder material, control heat, drag thermal pads, dispense paste, pick up the screwdriver, turn screws and drag actual cables to sockets. Show all tools and the missing rear power cable. Preserve the improved keyboard and mouse.
- Use a dedicated watering can. Keep a mug in hand until E places it down. Remove the mug fill countdown and R requirement. A cup seemed to water both desk plants. The bookshelf attempt lacked animation and the mug returned to the machine still full. Make each target clear. Preserve the attractive water motion.
- Quieter steps. Add patio gate opening and closing. Reject the strained inhale. More natural, variable wind without the high washed-out sound. Preserve directional radio playback, door and window isolation, acceptable rain and the beans. Improve the grinder and provide a local radio volume knob. Keep the earlier request for relaxed meals and coffee.
- Improve ashtray, cigarette pack, blocky books, grass and trees. Keep the sky. Check PBR coverage. Make rain and outdoor wet spots visible. Replace confusing fridge objects with recognizable food and drinks the player can consume. Better TV programs.

## December 22, 2026 | Round 24 | Scott’s listening picks on Apartment Audio 0.19.0

Scott is checking the running game first. Hold the playable build, launchers, settings and game content steady. No new audio generation during the review. He thought the auditions were loud at 50%. Which volume control he used is unknown. He wants longer, natural moments for eating ramen and enjoying coffee. He considers even the selected material improvable.

| Scene | Preferred reference |
| --- | --- |
| A bowl of ramen | A · RamB0, superseding EL7 as the preference. Keep EL7 archived. |
| Chair on wood | C · EL3 rolling back |
| First sip | B · Sip 1 |
| Light switch | B · Rocker 0 on |
| Blind water test | C · Ceramic mug |
| Espresso | B · 0.18 earlier build |
| Beans and bag | B · 0.19 current game |
| Benchmark fans | A · 0.19 recording and motor |
| Slow Current | A · Left, right, wall |

Scott disliked all nine unselected scenes. Rework Thermal pads, Refrigerator, Kitchen sink, On the court, Wind and watering, At the desk, Rain through glass, On the patio, and Stove and a break. A combined scene does not establish which layer needs replacing. Preserve the mug as a reference while revisiting the sink. Compare the old espresso sequence independently of Sip 1 and the new beans. Revisit the patio separately from the approved direction for Slow Current. Check the unlevelled in-game mix before deciding on gain. Await Scott's live impressions before implementing changes.

### Round 24 review | no runtime changes

All six leads reviewed this brief. Sound and Narrative will isolate the 0.18 grinder and extraction. Quality will compare these with the same beans and first sip. The first ramen take in 0.19.0 is still EL7, followed by RamB0. The first coffee sip already uses Sip 1.

The selector levels clips independently. Relative to the matching raw offline Unreal excerpts, the 50% selector setting puts the mug at +13.2 dB RMS, 0.18 espresso at +13.3 dB and the benchmark fans at +25.7 dB. These measurements describe the review tool. Scott's actual playback level and the balance during play are still unknown. Preserve the game mix for comparison. Offer a quieter audition with an original-level option next time.

Engineering confirmed 1.82 seconds per drink and 2.22 seconds per bowl. Game Design and Player Experience recommend multiple relaxed sips and bites with a way to finish early. Art will match the mug tilt and noodle pull to the selected takes. Engineering should separate coffee timing from water, debit each serving once and verify interruption, saving and playback tests. Keep the pace flexible until Scott reports back.

## December 22, 2026 | Round 23 | Sound and realism after Surface and Light 0.18.0

Scott wants the visual work to continue alongside a complete sound overhaul. The independent listening review rated immersion 4/10. Keep MGW hardware (8) and radio (7), refine footsteps (6), benchmark fans (5), interface (4), coffee and basketball (3). Replace weak sink, cooking, eating, smoking and breath effects. Rebuild ambience and spatial positioning (2). Check the 43 generic switches, silent desk fan, missing rain bed, doors and furniture, pad timing and the editor-only MGW issue. The audit predates the final 0.18.0 changes. Verify current behavior first. The primary test is whether a listener can recognize an action, place and running machine without looking. Do not claim a packaged or headphone test from an offline mix. Aim for authentic recorded sources, believable placement and smooth shifts in the mix. No purchases, no additional subscriptions. Protect the purchased audio and original project, document sources and usage, preserve all progression and save slots. The director controls credits, packaging, builds and tests. Read Round 22 as well.

### Director follow-up and sign-off scope

Scott reconfirmed ElevenLabs and Stable Audio 3, authorized using the available plan credits, liked choosing sounds and picked the final ramen take. Keep EL7 first. He also asked whether the PC sound pack already covered a sound. The MGW manifest has three thermal paste handling takes and four packaging takes, with no dedicated thermal pad landing. Prefer recorded hardware when it exists and keep isolated paid material private.

All six leads acknowledged Round 23. Engineering delivered the environmental, radio and benchmark fan work. Sound and Narrative owned kitchen and court. Art revised the lower canopy and grass. Player Experience delivered settings and a restart check. Game Design differentiated actions and removed a duplicate checkout click. Quality added packaging and mixer tests. See the [director review](ApartmentAudio.md) for measured results and remaining risks. No final sound selection beyond the ramen preference was assumed.

## December 22, 2026 | Round 22 | First Customers 0.17.0 to comprehensive realism

Scott also explicitly requires fur, hair, feathers, grass, leaves, water, skin and comparable organic surface detail. Include these in all department reviews.

Scott has adopted a permanent whole-game graphics and physical interaction standard. Read [his complete directive](RealismDirective.md) before working. Include the full prior playtest below. Keep 0.17.0 playable and all saves intact. Use isolated experiments for plugins, obtain approval for purchases and report real measured results. Every department and specialist reviews both scope and evidence. Director owns integration, release decision, benchmarks and the register.

### Round 22 handoff

All six existing departments acknowledged this brief and contributed to 0.18.0. See [review, owners, captures and limitations](RealismReview.md). Engineering handled the advanced pages, kitchen and lawn. Art handled card and wildlife. Player Experience handled domestic finishes and prototype body assets. Sound and Narrative aligned impacts. Game Design implemented and tested the delivery studies. Quality extended inspection, legacy saves and profiling. Director integrated, verified, documented and preserved. The local Codex attempt stopped during client startup. It did not issue an independent sign-off.

## December 22, 2026 | Round 21 | Identity 0.16.0 apartment playtest

Scott likes the overall direction, materials, shadows, better footsteps, desk fan, working cabinets, improved sink and TV time sync. Preserve these. Music on the intro still seems quiet at maximum. Review all audio, especially sink water, beans, ramen cooking, boiling ambience, eating and cigarette inhale and exhale. FPS is variable. DLSS is missing from settings. Verify installed capabilities and practical graphics options.

Shrink the FPS counter substantially, H shortcut and help, top-left task and other oversized prompts. The three glowing rings are unclear. Prefer the actual computer catching the eye when needed. The chair blocks the plants left of the desk. Make it movable and verify watering. Allow sitting on the couch. Fridge goods, TV content, keypad legends, mouse, squirrel ghosting and abrupt disappearance, leaves, grass and sky/cloud depth need work.

Use the Logo 03 processor on the GPU fan hubs. Harbour Graphics is provisional. Keep naming available. First customers should be everyday gamers. Start at 4 GB, unlock 8 GB next, then larger capacities. Research realistic prices. Preserve progress in existing companies. Bring components onto the work mat, make the guide discoverable, shrink the assembly menu, teach manual placement and consider later quick fit. Consult hardware expertise on realistic physical soldering, heat, pads, paste and manual test-rig hookup with visible hands. A secured cooler currently comes straight off with Undo. Require reversing the screws before lifting it.

All six leads acknowledge the full brief and report a finding, action or constraint. The director coordinates staged changes and runs Unreal checks. Preserve the previous checkpoint, personal saves and isolated playback. Keep the larger UI rollout under review.

### Department record | 0.17.0

- Game Design and Economy introduced the two gamer requests, retuned the parts list, costs, buyer mail and retail handoff. The maximum pantry spend leaves the next order fund intact.
- Player Experience reduced HUD, FPS, keyboard help and prompt sizes. An envelope appears on the real monitor while customer mail is unread. Original three rings remain unconfirmed.
- Art placed the processor on both fan hubs. Added keyboard legends, reshaped the mouse and dressed the fridge. Keep the player's company identity independent.
- Engineering moved the chair and restored access to the left plant. Both pots share a watering clock. Added sofa seating, continuous squirrel motion with prior poses and a moving ESD grip. Inspect temporal artifacts in motion.
- Sound and Narrative raised intro music by 12 dB, revised tap, beans, simmer, eating and breath layers and kept the footsteps. Check intro against perceived volume on Scott's playback device.
- Quality covered the new company model, simulated manual pointer placement, screw reversal, shipment regressions and home interactions. Keep tests isolated from player slots.

Director's call. A controlled reflow head handles surface mounting. Follow it with separate pads and paste. Keep quick fit locked for Eli. The two starter jobs use separate connector rules. Lay out loose starter parts on the mat and guide the next pick. The retail bench keeps its indexed tray. Revisit TV content, tree and ground cover, layered skies, residual squirrel trails and frame times separately. Unreal TSR is active at reduced scale. NVIDIA Reflex is separate. A Preview 2 DLSS beta is unqualified for our installed engine.

### First Customers | Verification record

The 4K graphics and restart tests passed, including the compact FPS counter, TSR labeling and Reflex mode changes in a temporary profile. The five-job model tests passed with and without household shopping at different points. The UE 5.9 development build passed the 1080p starter and founder runs. In the starter route the pointer places all five pieces. H opens the guide during reflow. Undo reverses the driver while leaving the shroud seated. The 4 GB build scores 8,400 and the handoff uses a separate QA save. Shipping time and the second assembly are accelerated to test the 8 GB interlock before and after connecting auxiliary power. The home route, both retail order routes, resume, workshop mix and apartment mix passed during integration. Home and retail tests predate the last starter-only layout change. Re-run full regression before release.

Outdoor DX12 development editor, offscreen 3840 x 2160 Quality, sound and screenshots disabled. Each route includes the patio, lower court and return to the apartment for 48.4 seconds of captured frames. CSV traces live under Saved/Performance in the run folders below.

| Run | Render scale | Mean FPS | p95 frame time | p99 | Frames over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Run-zjheey_u | 100% | 70.1 | 17.43 ms | 18.69 ms | 367 / 3,390 |
| Run-e3q8d49d | 83% | 92.1 | 13.71 ms | 15.00 ms | 2 / 4,457 |
| Run-xr541rng | 67% | 108.6 | 19.84 ms | 22.96 ms | 491 / 5,258 |
| Run-louzkh7k | 67% | 127.8 | 9.79 ms | 10.71 ms | 0 / 6,186 |

The two 67% runs disagree on pacing. Capture interactive GPU timings and clock data before assigning a cause. Native median GPU time is 13.89 ms against a 10 ms target. Prioritize the return through the patio gate and bedroom slider. No player settings changed. Keep TV, vegetation, sky, animal trails and original ring investigation open.

## December 22, 2026 | Round 20 | Founders 0.15.0 to Visual Identity

Scott's studio-wide directive. All six existing leads must review this update. Use ../UI-Research alongside VectraReal, especially the UI Field Guide, Source Code Pro PDF, Six Screens PNG, Logo Comparison PNG and GPU Logos ZIP folder 03. Visual review sheets are under Saved/Review20/Refs. Logo 03 is official. Preserve the processor, traces, custom italic lettering and lime accents. Keep Silicon Envy branding separate from company names, product finishes and logos players control. Use official artwork for title, splash/loading, settings, desktop and application icons, future marketing and Steam.

Use Source Code Pro Bold for headlines, SemiBold for buttons, navigation and technical labels, Medium for numbers, finance and specifications, plus a readable body face for long copy. Use graphite #101719, accent #C0F65B, off-white #FBF9F0, secondary #F3F4EE. Clear spacing and alignment, subtle circuit details, one prominent action, restrained motion, obvious keyboard and mouse states and minimal obstruction. Avoid excess outlines, generic dashboards or excessive neon. Respect reduced motion and accessible contrast.

Start with the functional main menu over the live apartment. Show the HUD and management examples and reusable components. Preserve saves, all access paths and gameplay. Review the real game with Scott before expanding across settings, shopping, product design, Relay results, placement, research, finance, staff, manufacturing and progression. Make achievements tangible with comparisons, unlock previews, launch feedback, financial milestones, physical upgrades and audio. Continue the company, buyer and modular building work in parallel where practical.

Art owns identity, assets and style. Engineering owns scalable, efficient components. Player Experience leads readability, feedback and navigation. Game Design leads progression clarity and the business choice. Sound and Narrative owns restrained feedback and writing. Quality checks resolution, controls, consistency and alignment. Give the director your assessment and remaining risks. Deliver before and after captures and a running menu for review. Keep the previous checkpoint intact.

### Director response | Identity 0.16.0

All six leads acknowledged and reviewed the new brief. Art imported Logo 03 and prepared the splash and Windows icon. Engineering loaded the three font weights and the two runtime marks. Player Experience connected the walk HUD to the order state. Design updated the Studio preview and label. Sound supplied press and confirmation cues. Quality extended the save and graphics playback routes. Art and Quality also reviewed captures. Their follow-ups cover graphics selection contrast, the editor focus ring and the exit target. See [the permanent guide](VisualIdentity.md) before the wider rollout. The Founders source checkpoint is retained.

## December 22, 2026 | Round 19 | Home 0.14.0 to Product Identity and First Business Decision

Scott approved the six-lead progression review. Start product identity and the first business choice. Engineering begins modular building in parallel. Preserve Home, solo play, three Maya deliveries, inventory, decor and the earlier source checkpoints. Use the 19-page Progression-Research report and Upgrade Lab reviewed by all departments. The research assumed $1,252 after Maya. Home allows any remaining balance down to zero, so show actual cash, protect low-cash founders and avoid duplicate settlement. Give the card a lasting name, visual accent and report. After the third delivery, introduce Cedar and Drift with one production slot. Stage the movable bay independently so an untested room edit cannot strand a save.

### Studio-wide audio notice from Scott

All six leads must acknowledge this brief and review existing audio against it. Local Stable Audio 3 is operational with Small SFX, Small Music drafts and Medium HQ. Offline 48 kHz stereo WAV and take.json with seed and prompt go under Saved/StableAudio. Confirm commercial registration before production use. ElevenLabs Starter has an owner-reported 30,000 credits monthly. Existing credits authorized for game SFX, ambience, notifications, performances and music. Coordinate through Sound to prevent duplicate generations. No extra credits or plan changes without Scott's approval. The purchased MGW Sound Design PC Building SFX.zip is in Downloads. Scott reports commercial game permission for 109 sounds. Secure private sources and licence evidence. Consider Sonniss, Voltz Supreme Analog Ambience and CC0 Freesound where appropriate. Maintain a central register of rights, attribution, edits and usage. Keep raw assets out of shared builds.

Sound and Narrative leads selection, experiments, mix, audition and identity. Engineering owns integration, spatialization, dynamic feedback and performance. Game Design handles meaningful progression cues. Art synchronizes visible and audible events. Player Experience covers settings, accessibility and fatigue. Quality checks transitions, repetition, latency, clipping and performance. Review what to preserve, replace and add across variable GPU fans, handling, tools, surfaces, weather, interiors, kitchen, UI, milestones, research, sales, launches and distance. Vary repeated events. Curate Slow Current (lo-fi jazz coffeehouse), Night Drive (synthwave and retro electronic) and Cloud Garden (ambient piano). Aim for 30 unique minutes per station, eventually 60 to 90. Explore adaptive music and submit short auditions for Scott before final direction. No automatic radio replacement.

### Studio response | Founders 0.15.0

All six existing department leads acknowledged the Round 19 notice and reviewed audio within their roles. Their findings, owners, credit limits, station choices and next checks are in [Audio production](AudioProduction.md). The [asset register](AudioAssets.csv) includes source rights, edits, usage and provenance. Reuse this team for later rounds.

| Department | Contribution and finding |
| --- | --- |
| Game Design and Economy | Priced Cedar and Drift, disclosed Jon's fee, tested 3,759 quote cases and 268 transactions across history rollovers. A pending grocery purchase now survives repeated partner jobs. |
| Unreal Engineering | Tested two bench positions, 21 shared attachment points, 24 routes and 101 loaded moves in the standalone modular model. Live relocation waits for camera, pawn collision, carry, lighting and save checks in the apartment. |
| Art Direction | Added a six-color shroud finish to the bench and carry visuals. Matched harness audio to first contact. Keep the VX 90 hardware mark as the platform identifier. |
| Player Experience | Added quote comparisons, layout suitability, cash after signing, production status, signed receipt and pickup confirmation. The low-cash path remains explicit. |
| Sound and Narrative | Reviewed all 109 MGW sources. Integrated 39 edits across 13 gestures for the local editor and built a single spatial fan driven by live RPM. Keep the old stations for now. |
| Quality Assurance | Added founder playback, simulated low cash, duplicate settlement checks and reviewed bank peaks and transitions. Director added real disk verification and a separate RPM mixer test. |

**Integration.** Studio is available from the first desktop. Model and finish freeze on packing. The final review from Maya opens an independent two-card partner choice in Orders. One minute of active production is followed by manual pickup confirmation. A cash-poor founder can still sign. Earlier hands-on shipments stay intact. Version 5 keeps verified .v3 and .v4 archives when migrating. Never modify Scott's live save directory during QA.

**Evidence.** The Windows editor build, nine local launcher tests and eight native test programs passed. Offscreen founder coverage includes 1080p and 3840 x 2160, company and model preview, buyer selection, $0 recovery, repeated payment attempts and the active bench. Separate save tests migrate both prior disk layouts and reload a Drift contract partway through production, then after payment. The regular order route covered buying, assembly and shipping. A mixer run with the private bank and a forced fallback run passed. The fan test measured -69.5 dBFS idle, -54.1 under load, -64.1 at distance and -110.3 after shutdown. These are offline levels. No new 4K performance result is claimed.

**Review points.** Try naming the first card before packing it, then compare Cedar's repeat work with Drift's one-off payout. Check that the choice between cash, margin and continuity is clear. Compare station A and B in the private 90-second reel. No new radio score is selected for release, no cloud credits were spent and Stable Audio registration remains unconfirmed. The MGW license was found separately in Downloads and copied to private source storage.

## December 22, 2026 | Round 18 | Workbench 0.13.0 follow-up

Scott wants the NVIDIA SDK work started before his next playtest, better music and sound effects, wind interacting with foliage, and waterable plants. Plants should begin to wither after three days without water and die after six. He wants to order household goods including coffee, ramen, plants, cat food and cigarettes. Preserve the successful order loop and native 4K performance, including a path for other GPUs. Review with all six existing leads. Keep the 0.13.0 source checkpoint and live player profiles intact.

### Studio response | Home 0.14.0

The six existing leads worked from the same feedback. Their checks covered their assigned changes. The director integrated the combined build and ran Unreal in private QA profiles.

- **Engineering** checked the engine's installed NVIDIA options and reviewed disk recovery. **Player Experience** added the eighth Graphics row and Harbour Pantry. The director enabled Unreal's bundled Reflex plugin and wired low-latency control, marker state, provider checks and preference persistence. Off is the default. The 3840 x 2160 menu test exercised Off, On, On + Boost, Off and On on the RTX 5080, then verified On in a new process. The offscreen run reported no usable latency measurement. [NVIDIA lists the 5.9 DLSS package for Preview 2 only](https://developer.nvidia.com/rtx/dlss). The installed engine is final 5.9.0. Keep TSR and leave DLSS, frame generation and Ray Reconstruction out until the plugin matches.
- **Game Design** implemented a finite pantry, separate 15-second orders, a hardware reserve, cash history and elapsed-time plant health. The director connected the kitchen, cat bowl, patio, goods bag and plant to those rules. There is one live pot. Extras are replacement stock. An older company gets a watered plant at upgrade, even late in a campaign. The new disk format stores inventory and the plant clock. Engineering added a verified V3 archive before upgrade and covered recovery from the backup. The two-process save test passed.
- **Art** added four weather-driven wind profiles to 14 batches of leaves and grass. The roots and the separate shadow geometry stay still. Reduce Motion resets the wind transforms. **Sound and Narrative** wrote three 64-bar arrangements and revised contacts, screw turns, delivery, watering and wind sounds. The director matched exposed window, patio and outdoor rustle to the gust timing. Stereo 48 kHz workshop and garden bounces passed. Standalone checks ran all 192 bars with 24 retunes and 12 off transitions. Listen for timbre and volume while playing, especially during rain.
- **Quality** extended the apartment tests for the bill, reservation, timing, full hands, collection, plant aging and replacement, plus consumption during meals. Life passed at 1080p Studio, including repeated inputs and free tap water. Kitchen preparation stays temporary. Closing the company before drinking or eating preserves the portion. The director moved the grocery bag clear of a shelf upright after the first screenshot check.
- The final 1080p Studio Home run confirmed the $43 mixed order, $556 protected for GPU parts after the first sale, 15-second wait, blocked pickup with a full mug, single unpack, watering, wilting, death and replacement. The visual check now shows the bag standing clear of the shelf. The 1080p Studio neighborhood run covered the fridge, carrying the tin outside, the bowl, feeding and departure. Smoke and nine launcher checks passed. With the provider marked unavailable using the graphics test's --no-reflex option, the 1080p menu and restart kept the provider off. This simulates unavailable hardware on an RTX PC.
- **Playtest focus**. Use the kitchen tap and carry the full orange mug with R. Check that the plant is easy to find on each of the three surfaces. Try the new records near an open window. Compare On and Off for responsiveness on the same graphics preset. Watch the outdoor route for stability and note any shadow or leaf shimmer.

#### Home performance | December 22

RTX 5080, driver 621.47. Offscreen DX12 development editor at 3840 x 2160, 100% primary and secondary, uncapped with dynamic resolution, audio, screenshots and Reflex off. All three 48.4-second captures completed 26 peak-rain checkpoints with wet ground. No shadow queue overflow or device removal was detected. The original live crash remains open.

| Preset | Run | Mean FPS | Over 10 ms | Over 16.67 ms | Frame p99 | GPU median |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Studio | Run-_ogruufo | 121.0 | 526 / 5,857 (9.0%) | 0 | 11.23 ms | 7.83 ms |
| Quality | Run-z4eg7lqt | 63.0 | 3,051 / 3,052 (100.0% rounded) | 829 | 20.60 ms | 15.12 ms |
| Studio | Run-tb88chtl | 122.0 | 467 / 5,903 (7.9%) | 28 | 15.09 ms | 7.56 ms |

Studio met the average target with more missed 10 ms frames than the earlier 0.13.0 run (1.4%). In the first Studio run, 473 of 526 misses came after the first 24 seconds. The longest spikes in the repeat arrived around 14 to 16 seconds of capture. The runs do not isolate a cause. Compare repeated captures at matched load and isolate gust animation before changing scene quality. Quality is still GPU limited and well short of 100 FPS. Recheck foreground input and presentation with real audio and the player profile.

## December 22, 2026 | Round 17 | Scott played Courtyard 0.12.2

Scott found performance steady and the apartment beautiful. Preserve the lighting, neighboring houses, screwdriver interaction, improved ramen, working Build key, render scale and apparently accurate FPS counter. With everything high during rain he saw about 62 FPS. The test bench table showed lighting glitches. No new outdoor crash was reported. Keep the previous incident open.

- Refine the UI and low resolution FPS text. Give the title a general Settings entry with Graphics inside. Plan integrated friend invitations and public hosting for optional co-op.
- Improve the trees, grass and choppy animal motion, especially the bird. Deepen the sink and match the espresso machine height with a rectangular removable side tank. Check the Ninja reference. A mug of water seems to block cupboard use and an open door appears to force taking the beans. Make each cupboard freely operable.
- The desktop games feel unfinished and boring. Make requests clearer about parts and teach shopping by highlighting what the first builds need. Consider earning bulk add later.
- Look into realistic GPU and memory bonding, thermal pads and paste before the cooler, then physical rig hookup. Consider an 8 GB entry product and check the historical premise with Story and GPU Industry. Animate printed label feed. Try doubling courier pickup to ten seconds and doubling delivery.
- Consider an interactive wall TV with news. Expand B into hands-on roller painting and movable furniture including desk and rug. Retire the redundant bedroom sample controls as their replacements arrive.

Director owns integration and tests. Keep saves and earlier releases intact. Read this brief, the handbook and README before work. Report evidence, constraints and unresolved points.

## December 22, 2026 | Round 17 response | Workbench 0.13.0

The active build remains VectraReal on main, based on 1772087. Use the existing desktop shortcut. The director worked in isolated QA profiles and left player slots, display preferences, the classic game and the previous source archives alone. The Studio preset is the recommendation for Scott's machine. Balanced remains the first-launch default.

### Review and ownership

All six existing leads responded to the round 17 feedback. Story and GPU Industry reviewed the entry hardware together. Each review covered that lead's work, with integration and runtime verification by the director. The separate local CLI has no confirmed assignment receipt this round.

- Game Design added component counts to Maya's brief and a guided first two jobs. The highlighted line fills that part, with bulk add on the third job. Power Path has mirrored routes, a gold target and one-step undo. Cloud Courier rewards three consecutive catches with an optional Rush. Playtest both games for enjoyment.
- Engineering smoothed bird, squirrel and cat motion. Its table investigation found a wood mapping boundary at 80 cm. The director separated the top from this threshold and moved ruler marks off the raised seam. Check the moving view on Scott's display. Engineering also wrote the [co-op plan](Coop.md) and prototype. Invitations, public matchmaking, identity and multiplayer are not connected.
- Art deepened the sink, brought the rectangular removable reservoir to lid height and regrouped grass around roots, paths and fences with the same blade count. The mature tree canopy and animal meshes still need work. The director separated the ingredients from the cupboard targets. Each panel can close over its contents, even with water in the mug.
- Player Experience added title Settings, a sharper FPS counter, a silent two-channel TV in place of bedroom samples, and desk rug movement in 15 cm steps with saved coordinates. The director connected footfalls and corrected the dark-on-dark captions. Aim at the blank section beside the bedroom window for the first roller. The desk and large furnishings are still fixed.
- Sound and Narrative built a 1.3 second printer feed and synchronized sound. The director gated peeling on readiness. Reduced motion and restored printed labels are immediately ready. Listen on a real output device to judge the sound.
- Quality extended pickup to ten seconds and customer transit to two minutes, preserving legacy deadlines. The inbound parts delivery still lasts fifteen seconds. Quality identified reflow completion tied to drawing the bench. The director moved completion before autosave and added a walk-away and reload check.
- Story and GPU Industry proposed [a separate 8 GB prologue](StoryArc.md). Maya still starts at 16 GB. The director added simulated solder reflow after placement on the prepared board, followed by VRAM pads, GPU paste and animated rig connections. Completed prep saves per layout. Reopening before cooling finishes requires restarting the short cycle. Rework and cooling times are simplified for play.

### Measured performance in rain

One run per preset from the 0.13.0 candidate, before the final decor and ruler edits. UE 5.9 DX12 Development Editor offscreen, 3840 x 2160, 100% primary and secondary, dynamic resolution off, uncapped, no sound or screenshots. Same route and peak rain and dampness at every one of 26 checkpoints. Logs and CSV remain in Saved/Performance. This does not establish minimum FPS, the cost attributable to rain alone, or stability in an extended desktop session.

| Preset | Run | Mean FPS | Frames over 10 ms | Frame p99 | GPU median | Game median |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Quality | Run-j5bcfln6 | 65.6 | 3,173 of 3,174 | 19.40 ms | 14.76 ms | 1.35 ms |
| Studio | Run-ypi_1u1e | 126.8 | 86 of 6,138 | 10.13 ms | 7.52 ms | 1.15 ms |

Studio retained native resolution with lower-cost Lumen passes and medium shadows. Scott's 62 FPS on high with rain is consistent with the Quality result. The 100 FPS target on Quality remains open. The earlier outdoor crash has not been explained.

### Integration checks

The director rebuilt the UE 5.9 editor module and checked it with the workspace launcher. Eight Python checks and five standalone MSVC suites passed, including 336 baskets, 1,200 puzzle boards and local co-op admission. During development the 4K Settings and restart, kitchen and daily life, 1080p first-order walk, scripted order, offline audio and three-contract resume passed. The last resume run (Run-2t9w0u3y) reopened a cooled 32 GB board ready for pads. The final roller and TV revision passed Home at 1920 x 1080, Savewrite and Saveread in Run-3dzrey7f, and smoke. The home route used the F assist, cancelled a partial coat and completed another. Check manual mouse strokes and visual quality in the next live playtest. HomeBits round-tripped accent and rug coordinates. The rug was independently checked across processes. Local source checkpoint is Silicon-Envy-0.13.0-Workbench.zip under Preserved. The source tree includes earlier uncommitted Courtyard work.

### Local Codex handoff for the next performance pass

Work in VectraReal only, Workbench 0.13.0. Read this brief, AGENTS.md, VECTRA-Studio.md and README.md. Keep player data and local captures private. Reproduce with `python Tools\Vectra.py outdoorprofile --rain --uhd --preset quality --workspace --no-build`, then Studio. Use the project's build command if stale. Compare dry and wet, repeated after warmup. Confirm 26 checkpoints, native resolution and identical camera path. Identify the dominant GPU passes before changing anything. Evaluate the unused metallic texture work on nonmetal surfaces in Loft.ush only if the base pass is significant. Preserve the current shader and preset for comparison. Compare bench, thin edges, shadows, foliage and reflections in motion. Report mean, fraction over 10 ms, p99, GPU pass timings, any new warning and visual regressions. Aim for 100 FPS at native 4K Quality without frame generation or hidden resolution changes. No driver, telemetry, sandbox or machine changes.

## December 22, 2026 | Round 16 response | Courtyard 0.12.2

The director built and tested the Realism working tree based on 1772087. Local source snapshot in Preserved is Silicon-Envy-0.12.2-Studio.zip. The existing shortcut opens Realism. The default remains Balanced and no player preferences or company saves were changed. Direct PowerShell, C++ and Unreal builds worked again in this session.

### Native 4K outdoor results

All four runs used the 26 checkpoint route in UE 5.9 DX12 Development Editor offscreen at 3840 × 2160. Both scales stayed at 100%. Dynamic resolution, frame limiting, VSync, sound and screenshots were off. Each timing capture spans about 48.4 seconds. Evidence stays local in Saved/Performance.

| Preset | Run | Mean FPS | Frames over 10 ms | p99 frame time |
| --- | --- | ---: | ---: | ---: |
| Studio | Run-w1pcv8fw | 134.8 | 13 of 6,526 | 9.62 ms |
| Studio repeat | Run-x_6p0vqz | 137.9 | 21 of 6,672 | 9.51 ms |
| Quality | Run-ay49gayb | 72.6 | 3,513 of 3,515 | 18.43 ms |
| Quality with screen-space reflections | Run-iyqw5wyd | 74.0 | 3,582 of 3,584 | 16.78 ms |

Studio retains Lumen lighting and reflections, reduces their sampling cost and uses medium shadows. Quality keeps the original detail. Switching only reflections had little effect. Studio met the 10 ms target for 99.74% of frames across two captures. This is not a guaranteed minimum. The live outdoor exit remains unexplained. Check fine cooler fins, contact shadows, window edges and wet reflections in motion on the desktop.

### Department review and verification

- Engineering reviewed isolated reflection testing, persisted preset IDs and the new lighting settings. The director implemented Studio, adjusted the lighting budget, integrated the changes and ran the builds.
- Player Experience updated Graphics with mouse and keyboard choices, resolution and frame budget. Graphics and restart tests passed at 1080p and 4K, including the final 4K run Run-bqeuu6g8.
- Art reworked branches and leaf attachment. The Blender specialist revised the procedural robin's pose, feet, feathers and beak within the existing instance count. The director reviewed courtyard and railing captures. Wildlife still needs detail work.
- Sound and Narrative guarded radio startup and teardown. The separate 4K Studio outdoor run with the offline mixer passed three round trips. Listening through a physical device remains open.
- Quality checked the first Studio profile and patio saves, then flagged conflicting render scales. All eight launcher checks passed including a mid-run drop to 83%. Four standalone C++ suites and the Unreal smoke check passed.
- Game Design requested a shipment check across a restart. The director added isolated save coverage. In Run-ul9cvztg the patio slider and cart persisted across processes and the gate started closed. Run-zarc9jzb restored a packed 16 GB order with the patio open, paid $660 once ($238 to $898), then verified the 24 GB build and 32 GB unlock. Both tests used native 4K Studio.

All six leads also reviewed the [visual progression proposal](Progression.md#proposed-feature--visual-progression). It remains a design proposal. Make the starting apartment inviting in both modes. Tie new customer opportunities to the demonstrated capability, with equal rewards and scores. Keep the player's settings through research and reload. If reflections are off, show the benefit in a product demo. Keep rain and radio continuous through comparisons.

### Local Codex handoff | Live exit still open

Local Codex previously diagnosed the Windows tooling problem. Review of this game build by the separate CLI is pending. For a recurrence on 0.12.2, compare the last local player log and crash timestamp against the apartment, slider, patio, gate, court and return markers. Check for a renderer fault, process exit or orderly shutdown before proposing a change. The offscreen routes passed. Preserve player saves, Windows settings and original logs. Keep logs and dumps local. Success requires identifying a reproducible trigger or exit reason and checking the same route in a visible session after any fix.

## December 22, 2026 | Round 16 | Courtyard 0.12.1, last verified commit 1772087

Scott wants everyone back on the game. Keep Realism, the apartment, and the physical first order intact. Address outdoor stability and the sustained rendering cost. Native 4K Quality completed at 70.2 FPS with 3,395 of 3,396 frames over 10 ms. The 100 FPS goal still stands. The original live outdoor exit remains unexplained. No changes to system settings or player saves. The managed shell fails at startup. The director coordinates integration and is the sole owner of builds and tests. Keep automated runs isolated and label unverified changes.

### December 22, 2026 | Design feedback for all six leads

Scott liked the idea of watching the world improve as his company invents graphics technology, with an optional full-fidelity experience from day one. Last verified build at feedback was Courtyard 0.12.1 (1772087). The working project reports 0.12.2.

The director recorded [both modes and a proposed apartment comparison](Progression.md#proposed-feature--visual-progression). Keep the current stability and performance work first. This is a design note only. Review by Game Design, Engineering, Art, Player Experience, Sound and Narrative, and Quality is pending.

## December 22, 2026 | Round 15 follow-up | Native 4K Quality verification

Scott set the PowerShell opt-out and requested a new native 4K Quality outdoor measurement. Windows System Information shows POWERSHELL_TELEMETRY_OPTOUT set to 1 for the user. The managed shell hit a packaged PowerShell startup error before it could run the launcher. Keep this separate from a game exit and do not reuse the previous partial timing run.

Benchmark-4K-Quality.cmd checks the inherited value and calls outdoorprofile with --workspace --uhd --preset quality --scale 100 --no-build. It keeps the command output in a new Quality4K report under Saved/Logs.

### Round 15 result | Local 10:52 a.m. Quality run

The director verified the complete local retry in Saved/Logs/Quality4K-26017-6740.txt. The launcher reported a pass for the outdoor test and a miss for the 100 FPS target. Unreal 5.9.0 confirmed 3840 × 2160 at 100% primary and secondary scale, preset 2. This was Development Editor DX12 offscreen without audio or screenshots. The associated capture is Saved/Performance/Run-77upz20q/Saved/Profiling/CSV/Profile(20261222_105158).csv. Earlier interrupted runs remain excluded.

The 48.40 second capture contained 3,396 frames at 70.2 FPS. Of these, 3,395 exceeded 10 ms and 198 exceeded 16.67 ms. Frame time was 14.23 ms median, 16.77 ms p95, 17.41 ms p99 and 19.05 ms maximum. Median game thread, render thread and GPU times were 1.45, 14.24 and 13.88 ms. The average needs to drop from 14.25 ms to 10 ms. Engineering and Quality reviewed the timing summary. Start with rendering cost. Compare the same build and route at native 4K Balanced, then isolate reflections on Quality before changing defaults. The original live exit and the source of the earlier telemetry request remain unconfirmed.

## December 22, 2026 | Round 15 | Local QA on 0.12.1 f077dad

Scott wants the telemetry interruption resolved and is flexible about the method if safe. Keep all original quality goals and the earlier crash open. Prioritize a development-only solution that avoids transmitting diagnostics. The solo game, company saves, account and Windows settings should be unchanged. The director handles all testing and edits. Keep logs on this PC. No retry of rejected operations under unchanged conditions.

### Round 15 response | Local development tests

All six leads reviewed the brief. Engineering and Player Experience recommended separating builds from checks. Quality called for verifying the environment in a new process. Art, Game Design and Sound and Narrative identified the courtyard sightline, return to the apartment and audio transitions as review points. The director changed the launcher and ran the tests. The game module and player save were unchanged.

The launcher requests opt-outs at child startup for PowerShell, .NET, the Visual Studio developer shell and OpenTelemetry. Automated checks accept `--no-build` to stop if the module is stale. Six Python launcher checks passed, including a new PowerShell process, mocked build and play boundaries, and the stale-module case. The standalone C++ suites passed, including 60 simulated round trips.

**Rendered checks.** Both stages of the 1920 × 1080 graphics test completed. The second process read back the custom preset, 100% scale, 100 FPS limit and visible FPS display. Balanced at native 3840 × 2160 with the offline mixer passed 26 checks, including three trips through the gate and back to the bedroom. The title returned to the slot picker. The captured court shows a clear hoop silhouette against the sky. These were offscreen checks with separate test profiles. No new evidence of the reported desktop crash. Physical audio playback remains unverified.

**Interrupted run.** Automatic approval review stopped the separate native 4K Quality timing test after 12 checks over an unverified Microsoft telemetry request. Exclude it from FPS results. It ran without a build. The game log does not identify a sender or payload. The parent PowerShell 7.7 process loaded Microsoft.ApplicationInsights without a startup opt-out. PowerShell is one possible source. A project launcher cannot set a startup flag for its own parent. Leave network protections in place and avoid repeating the rejected run under the same conditions.

## December 22, 2026 | Round 14 | Courtyard 0.12.0 at 4ae1d99

Scott wants development to continue on Realism. Keep the apartment, the improved indoor style, graphics controls and native Balanced baseline. The outdoor exit remains unexplained. Focus this pass on stability, performance and convincing outdoor scenery and wildlife. Preserve the current desktop launcher and existing saves. Keep the 100 FPS goal and report evidence separately from projections.

Read the Round 13 findings below. The director owns build, privacy, validation and integration. The interrupted Quality timing run stays excluded. Use local files in VectraReal, no external uploads or network access. Only the director runs builds or engine checks. Verify geometry budgets and keep the player's routes intact.

### Round 14 response | Courtyard 0.12.1

All six leads read the updated brief. Art added five neighboring rooflines, balcony detail, clerestory and fence fittings using existing finishes. The Blender specialist rebuilt branches and leaf shapes and reviewed tabby clearance. Blade count increased from 4,064 to 5,104 while blade triangles dropped from 61,248 to 54,016. Engineering replaced 184 cable pieces with a two-lead mesh, skips settled transforms, and hides 9,984 covered contact triangles after GPU seating. Sound and Narrative added rate-limited radio recovery for stopped components. Player Experience identified misleading gate boundaries and the need for pre-load graphics controls. Quality examined crash reporting and analytics. Game Design correlated 163 of the 196 slow frames in the previous Balanced order CSV with the workbench and its approach. The order route compares configurations on a 24 GB order. It differs from the first-time 16 GB walk.

The director rebuilt rim, net and ball seams, adjusted material scale and wetting, corrected the tabby's feeding transition and added a backward step. The old lane already cleared the planter. Added Graphics on the title screen, a local interrupted-session notice, requested versus effective graphics indicators and zone logs that distinguish the gate and slider. No company was loaded or modified for these checks.

**Evidence.** The final UE 5.9 Development Editor module compiled and linked. Standalone MSVC tests passed 60 round trips at 24 through 240 simulated FPS across three lanes at two speeds. They exercise the actual pawn sweep, gate, slider, held ball and two obstacle cases. Tabby route and feed alignment checks passed at 4,561 points. Existing company, purchasing, game and garage model tests passed. Two launcher tests cover privacy arguments and synthetic log detection. A geometric check covered all 5,280 rim and seam triangles and all 96 net spans. The model test runner now fails for negative process exit codes as well as positive ones.

**Open checks.** A preliminary build passed the smoke and initial 1080p graphics pass. The graphics restart was interrupted by automatic approval review due to an external Visual Studio telemetry request of unknown payload. The parallel outdoor run and remaining capture queue were stopped. Local option checks cannot prove network isolation. Do not repeat those runs under the same conditions. No rendered sign-off on the final module, no new FPS result, and no confirmed cause of the original exit. Keep diagnostics local. Once telemetry is resolved, verify title controls and save choice, door and gate crossings, wet court, net, cable placement, undo, cat feeding, stereo device behavior and full order frame times.

## December 22, 2026 | Round 13 | Realism R1 c104fa2

Scott reports the game closed when he moved outdoors. He much prefers Realism and has chosen it as the main version going forward. Update the trees, surrounding environment, animals and other remaining simple assets. Optimize heavily. Add graphics settings for players on different displays and target at least 100 FPS at 4K.

The director owns the crash investigation, launch, integrated tests and timing. Keep the two prior versions preserved. Work only in VectraReal. Keep outdoor routes and the apartment playable, check realistic materials and shadow costs. Report native 3840 × 2160 separately from upscaled output and simulated benchmark scores. No changes to user saves or system settings. No unverified crash fix claims.

### Round 13 response | Courtyard 0.12.0

The active development line is now main in VectraReal. The existing desktop launcher follows it. Play-Classic.cmd in Vectra preserves the old entry point. The older repositories have local snapshots of First contracts and Realism R1. Realism R1 company saves remain in place.

All six leads received the same feedback. Engineering wrote the outdoor route with collision and position checks. Art replaced the tree canopy and distant forms, added planting and removed redundant shadow casters. Player Experience built the Graphics page. The Blender specialist revised the robin, squirrel and tabby and reduced pose updates. Game Design distinguished measured game FPS from the test bench simulation. Sound and Narrative flagged testing without the mixer. Quality identified a preference write that failed across restarts. The director integrated the renderer, persistent settings and launcher, then ran the combined tests. Review recommendations are separate from final runtime verification.

**Crash investigation.** The live session ended without an Unreal fatal message or a new GPU dump. The exact cause is open. No crash or virtual shadow queue overflow appeared on the completed routes below. The launcher now flushes the local RealismPlayer log in Saved/Logs. Zone transitions record in-game location, door state, preset and render scale. Keep diagnostic logs and dumps local.

**Checks.** At native 3840 x 2160, both the Quality walk and the Balanced walk with a non-real-time audio mixer passed 26 checks each, including three outdoor round trips each. The feeding and wildlife route passed. Graphics controls and a separate restart passed at 1920 x 1080 and 3840 x 2160. The restart test loaded a custom preset, 100% scale, 100 FPS limit and visible FPS display. Human play with a real audio device and desktop presentation remains a separate check.

**Performance.** RTX 5080, DX12, Development Editor game mode offscreen, native 3840 x 2160, no frame cap, audio or screenshots. CSV files stay under Saved/Performance. The route tests use isolated profiles. The 100 FPS goal gives each frame 10 ms.

| Route | Seconds | Frames | Average FPS | 99th percentile frame time | Frames over 10 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Realism R1 first order | 80.65 | 4,341 | 53.8 | 21.85 ms | 4,337 |
| Courtyard Balanced first order | 80.65 | 10,127 | 125.6 | 10.23 ms | 196 |
| Courtyard Balanced outdoors | 48.40 | 9,266 | 191.4 | 7.34 ms | 1 |

Balanced changes lighting, reflections, shadows and antialiasing, so the gain includes a quality tradeoff. Both routes clear the average target. The slow tail on the order route needs work. Use the 9.80 ms 99th percentile GPU time and 20.63 ms worst game-thread spike as starting points. No minimum FPS guarantee. The additional Quality profiling session was interrupted by an automatic approval review of external telemetry. Discard its partial CSV. Keep the completed Quality functional walk separate. Review telemetry handling before any further profiling.

## December 22, 2026 | Round 12 | Realism experiment from First contracts 0.11.0, 0a9b94d

Scott asked us to save the current version first, then make another version with hyper-realistic graphics and models. Preserve 0.11.0 in Vectra and work only in the separate VectraReal copy. Give Scott comparable playable scenes, the same controls and contracts, separate local saves, and honest evidence of realism and limits. Priorities are lighting and materials, close-range hardware and apartment models, plus a credible character direction. Preserve the tiled shadow workaround, native scale, and the earlier gameplay improvements. Only the director runs UE, edits shared files, or commits. No purchases or changes to the player's existing setup.

**Round 12 response record.** All six leads received this brief. Game Design selected matched office, assembly and apartment views for comparison. Player Experience called for a distinct launcher, title and save location. Sound and Narrative recommended everyday traces of use and warm daylight. Quality checked the shadow workaround and identified the limits of a single profile. These were direction and risk reviews. None of those four leads independently signed off on the final executable.

Art rebuilt the apartment furnishings, fixtures and curtains and reviewed the intermediate UE captures. Engineering rebuilt the VX 90, revised the tree, reviewed the card and brought the tray impellers and fins into line with it. Blender produced and clearance-tested a 29,924-triangle original fan. The director integrated its switch and rotor, built the lighting and surface pipeline, revised the leaf silhouettes and curtain clearance after review, and ran the combined build. The available character templates lack a fitted wardrobe. No new avatar or co-op implementation is claimed.

**Preservation.** The original stays at 0a9b94d in Vectra. Its verified source ZIP includes material binaries and the prior founder artwork, excludes local companies and engine build products, and has SHA-256 e9db4aa584fab4213dbcbbdf8aafbeb0e887cc8dba60ad7b22d2e3b0acc92784. VectraReal uses an independent repository, module build, game title and player profile. Keep changes separate until Scott chooses a direction.

**Director verification, R1.** Windows x64 Development built in UE 5.9.0. Model tests, smoke, 4K render, full walk (56 views), save write and reload, and apartment life passed on the final build. The 4K home and decor check also passed before the last tray, curtain and vegetation revision. The walk covers the first contract and follow-up, including the fan on and coast-down, with both render scales at 100%. The office, kitchen, chair and GPU were inspected in captured frames. No repeat of the prior VSM queue message or device loss appeared in these runs. This does not resolve the earlier intermittent crash.

The offscreen DX12 order profile captured 4,341 frames over 80.65 seconds at 3840 × 2160 with no audio. That averages 53.8 FPS, with 18.74 ms median, 20.81 ms p95 and a 77.62 ms worst frame. The median GPU time was 18.35 ms. This measures the order route in the development build, not a live fullscreen session or a complete exterior tour. Validate real play comfort and profile the high-cost light passes before expanding this look to more scenes.

## December 21, 2026 | Round 11 | At home 0.10.0 f861c1d, brief 9238308

**Scott's new company.** The apartment style is growing on him. The water looks good. Use a rectangular side reservoir visibly feeding the espresso machine. Seat the floating beans lower and improve pouring sounds, ramen assets and sound overall. Desktop icons have improved. Investigate Market artifacts, refine the basic fonts and shrink the oversized email presentation. Open Drift TV and the games directly from the desktop. Have a UI expert polish the square top-left HUD and interaction prompts.

**Building a company.** Begin with much less than $6,000. Teach parts and quantities using a schematic or tooltips, retain Add missing parts. Start with one 16 GB or 8 GB card. Lock 24 and 32 GB behind meaningful progression, a matching order and an unlock path. Placing the kit on the mat should leave the player standing until they choose to assemble. Preserve the dispatched display, label design and pickup. Slow outbound transit and send a buyer response about whether the sample met the requirements.

**Living in the apartment.** Keep the working lights, rug controls, squirrel and fridge-to-cat routine. B should open a decorating menu with wall, ceiling, cabinet options and moving items. Improve rain and lighting. Days and weather pass too quickly and stars visibly step. Check that the burning tip travels toward the filter.

**Scott's second note, same build.** The bench feels too shallow. The loose tools suggest jobs that never happen. Put the screwdrivers to work, check credible methods for memory attachment with GPU expertise, add testing depth, and allow independent access to previous results on the test PC. Group the growing catalog by PCB, GPU, memory and cooling with a clear requirement and progress indicator for the current job. Consider later product families such as VX 100 without assuming final names. Begin character models for up to four customizable founders for optional co-op. Game Design and Story should map what comes after these orders with hardware and art input.

**Round 11 direction.** First contracts, with real follow-on jobs. Preserve physical work and private offline play. Six returning lead roles review the same notes, one owner per file. Only the director runs UE, commits or edits shared files. Use fresh isolated test profiles. No changes to personal saves or online services.

### Round 11 team review | First contracts 0.11.0

All six returning leads reviewed both notes. The director integrated the contract, delivery props, Mail, buyer response, station access, screwdriver, Relay history, telemetry inspection and save behavior.

- **Game Design** implemented the three contracts, module counts and cash flow. The model covers all 336 possible carts. After the third order, propose competing quotes and a choice of customer.
- **Art Direction** checked the [hardware assumptions](IndustryReview.md) and delivered the B preview with eight controls. The captured walnut finish matches the applied view. The top of the units is partly cropped in the preview. Revisit composition when room-scale placement is available.
- **Engineering** slowed day and weather progression, smoothed celestial motion and moved the burning tip toward the filter. The team rendered four original Blender founders and verified separate editable collections. Next steps are game topology, rigging and an in-engine scale check.
- **Player Experience** reviewed the 4K desktop, inbox, store, cart and Market. The store explains four 4 GB modules on the first card. Feedback on inconsistent wording led to a shared term for removable modules. The store highlights one category and explains the selected item while keeping the full first kit visible.
- **Sound and Narrative** improved the espresso and ramen props and procedural audio, then caught a fold obscuring lettering in the 4K capture. New foil-conforming strokes fixed the N. [Story](StoryArc.md) and [Progression](Progression.md) propose Cedar College and Drift Animation as the first customer choice.
- **Quality** revised playback and added an isolated resume path. A cached result could cause an unsecured refit to reopen as secured. Restore now respects partial counts and the test PC, Orders and on-foot prompts send the player back to the screws. Both partial-count checks passed.

**Director verification.** The Windows x64 model covers all three orders, 336 baskets, 60-second outbound tracking and the worst sampled frame rate in the city flight. The UE 5.9 Development Editor ran offscreen. Native 4K checks included the first walk and buyer reply, 24 GB keyboard and 32 GB pointer sales, the full simulated benchmark, save write/read, apartment, kitchen, weather, cat and test monitor. Also checked the home and test monitor routes at 1080p and the extended resume route at 1600 by 900. Visual review caught the Test history button overlapping temperature and a hidden lowest-FPS button. Both were repositioned and verified by simulated clicks and fresh captures at 1080p and 4K. The extended route uses real Mail, title and Continue input with accelerated repeat setup. Audio checks cover the offline stereo mix and isolated events. These tests used separate profiles. They do not measure packaged performance, a person's impression of the audio or player comprehension. Old pre-contract saves remain in their original location. New saves are under Saved/SaveGames/Contracts.

**Direction for the next review.** Ask whether players know why the framerate falls in the second turn. The fictional socketed board, pre-applied paste and four fasteners are specific to this teaching kit. Buyer rejection, more production steps, garage expansion, free furnishing placement and online play remain future work. Do not infer commercial sound clearance or multiplayer readiness from these tests.

## December 21, 2026 | Audio sourcing review | At home 0.10.0 f861c1d

**Scott's note.** Scott connected his free ElevenLabs account for sound effects and music. He likes the potential, welcomes its use where helpful and wants good alternative sources. Earlier priorities include natural footsteps, clearer radio stations and convincing court and apartment sounds.

**Review scope.** All six returning leads review this update. The director checks availability, permitted uses and alternatives. No purchases, plan changes or game audio replacements in this review. Keep local playback, document where recordings came from, and separate preview rights from release rights.

**Decision.** Keep the game offline. The connected ElevenLabs workspace lists effects and music. A private espresso-grinder prompt returned an estimate of 400 credits for four takes. No generation ran. Keep free-tier output out of commercial production. An upgrade does not retroactively clear earlier effects. Eleven Music has separate plan terms and lists no Free downloads. Check the specific license again before adopting any asset. See [publishing guidance](https://elevenlabs.io/docs/help-center/legal/can-i-publish-the-content-i-generate-on-the-platform) and [music terms](https://elevenlabs.io/music-terms).

**Reviews received from all six leads**

- Sound and Narrative identified the synthetic grinder pulses. Compare them at matched volume with [ToddBradley's bean pour and electric grinder](https://freesound.org/people/ToddBradley/sounds/32913/), marked CC0. Art Direction would split out the bean pour and match the visible stream from 0.41 to 1.0 seconds.
- Player Experience and Quality prioritize walking and stopping on wood, rug and concrete. Separate repeated takes from incorrect timing before buying sounds. With the radio back on, each station should be recognizable in five seconds and leave the courier audible.
- Engineering confirmed the radio currently synthesizes stereo music at 48 kHz. Preload any recorded loop outside the render callback and check seamless playback, tuning, mute and distance fading. Game Design suggested a two-note booking cue distinct from payment while keeping the countdown visible.

**Shortlist for listening.** [Sonniss GameAudioGDC](https://sonniss.com/gameaudiogdc/) for additional recorded effects, [Synthwave Music Volume I](https://ad-sounds.itch.io/synthwave-music-pack) for Night Drive and [Soft Rooms](https://sheetwise.itch.io/soft-rooms-bgm-loops) for slower interludes. Official license pages checked December 21. These are candidates only. No new files imported, auditioned or shipped. Record source, license and edits alongside any accepted take. Keep commercial packs inside the game and respect their redistribution limits.

## December 21, 2026 | Round 10 | Living apartment 0.9.0 a402fe3 to 0.10.0

**Scott's latest playtest.** Drinking coffee works. Replace the kettle with an original automatic espresso machine inspired by a side-tank home barista. Take beans from an overhead cupboard, load them, detach the water tank, fill it at the sink with water physics, return it and brew brown espresso. The existing pour looks like clear water. Keep the ramen water, pick up a cupboard packet, open it and drop the noodles in. Add a refrigerator. Dusk, the Harbor City calendar and the time skip all worked well. Put a physical clock and calendar in the room, switch lights and lamps individually and let the player sleep until morning. Begin room customization with rugs, paint, wallpaper and movable layout elements, with broader freedom over time.

**Computer and outside.** Keep the incoming timeline. Show an equivalent tracking timeline for the outgoing shipment. Give the low-resolution desktop icons distinct appealing colors and improve the illustrations of all retail parts, especially the dual fan shroud. Expand Browser into multiple destinations including a fictional video site and original playable computer games. Switch the inhale to left click, exhale on release and visually shorten the cigarette with use. Improve basketball sounds and keep the basket counter. A stray cat or dog should visit the lot occasionally and could be fed from a bowl. Scott likes the progress. Start fresh for tests and do not spend time on preserving old save compatibility.

**Director constraints.** New Game in isolated profiles. Leave existing personal data alone. Preserve the sale, day controls and 4K stability. The director owns builds, launcher, shared files and integration. Each lead reviews this whole brief and owns the files explicitly assigned. Send succinct integration notes to the director. No independent Unreal launches, no new agents.


### Round 10 delivery record

All six returning leads reviewed the December 21 brief. Their contributions are recorded below. The game is still a solo first sale in an apartment.

| Lead | Work and review |
| --- | --- |
| Engineering | Installed five lighting controls, an analog clock and a wall calendar, shared the time skip with the bed and built the finish samples. Reviewed lit and dark 4K views. |
| Game Design | Built Drift TV and Pocket Arcade. The shorts are original local animations. A puzzle or short flight can fill the time between order events. Leaving the page pauses entertainment. |
| Art Direction | Drew four colored app identities and five part illustrations. After a 4K review, reworked the memory chip lettering and increased description contrast. |
| Player Experience | Integrated the three Browser sites and the delivery trail with label, booking and receipt. Reviewed label, booking and in-transit captures at 4K. |
| Sound and Narrative | Built the automatic espresso machine and cupboards, packet and pot sequence and separate contact sounds. Reviewed renders, darkened the stream, removed a duplicate water surface, delayed garnish and auditioned recorded bounces. |
| Quality | Added tests for room choices, switches, sleep, browser games, coffee, pantry, birds and left-button use. Verified control coordinates and capture lists before integration. |
| Director | Connected the systems, isolated items held in the player's hands, added the under-counter fridge, scheduled tabby visits, bowl and feeding, integrated the recorded court impact, implemented shortening and left-button input and stored the room choices per slot. Reviewed the combined build. |

**Scope.** Each company remembers paint, accent wall, rug, one framed print position and its light switches. The picture has two mounting points. Free furniture placement is future work. Kitchen actions animate the items directly and use fixed paths with simulated flow. The tank lasts four shots. The cupboard replenishes ingredients. The cat visits briefly in dry weather or after food is left. The fridge is for cat food, with decorative shelves. The browser content is local, with no external accounts or streaming. The three shorts are silent. Food, cat visits, court score and arcade progress reset at the title.

**Integrated checks, December 21.** Unreal ran the apartment route offscreen at 1920 x 1080 and 3840 x 2160. On both runs, the company collected $740 while Drift TV was open, bringing the balance to $6,140. Overnight delivery left that balance unchanged. The 4K walk and order routes exercised both ways to book the carrier. The receipt showed a delivered 24 GB card, $600 in parts and $140 earned. The kitchen route exercised the side tank, espresso and ramen. The sound check covered 24 cues. Standalone tests solved 1,200 Power Path boards and checked Cloud Courier at seven frame rates.

**For Scott's next playtest.** Start a new company in an empty slot. Try the kitchen without a walkthrough, book a pickup and open another site, then check Orders when the payment comes in. Listen to a bounce and a rim hit outside. Check whether the room samples, food tin and court bowl are easy to find. Desktop performance, interaction feel and the final speaker mix still need a human playthrough.

**Round 09 update, Dec 21** · Scott suggests [Sheikh Shovon’s GPU fleet analytics concept](https://dribbble.com/shots/27849318-AI-Fleet-Performance-GPU-Analytics-Platform) for UI elements. Use the dark, technical visual hierarchy, near-black olive panels, lime data series, fine grids and detailed readouts for the Market and test telemetry. Keep game art and layouts original. Preserve the physical label, apartment and clear shipment tracking.

**Round 09 UI direction, Dec 21** · Scott supplied a landscape wallpaper desktop with centered app icons, low taskbar and search and a Google suggestion. Favor his revised obsidian/lime theme over cyan. Shared sRGB values are canvas #0B0D0E, panel #16191C, divider #282D32, active #76B900, hover #8CE000, type #F2F4F7, secondary #8E96A0, warning #FFB300 and fault #FF3B30. Keep a fine dot, contextual interaction and small cash/date/solo status on foot. Design for at most three columns, fixed-width live readings and 1080p to 4K. Eventual goal is 3D widgets with optional co-op cursor badges. Never imply a teammate or stock listing exists. The director will give Scott an accurate overview to paste into Google.

**Round 09 design review request, Dec 21** · Scott supplied Google’s full recommendations and wants independent vetting before adoption. Advice only. Verify against the actual project, engine source and playtests. Compare physical dispatch, screen hierarchy, monitor rendering, input, co-op and usability tests. Preserve the distinction between a visible cue and a rule change.

## December 21, 2026 | Round 09 | First sale 0.8.0 a08ac2c to 0.9.0

**Scott's playtest.** The computer looks all right. Preserve order status, successful delivery, bench, shipping label preview, printer and smoke break. Make Market look and behave more like a real stock chart. Pick the printed label off the printer with a sound and put it on the box by hand. The box at the door seemed never to have been received. Add optional coffee with realistic water physics, stove ramen, hold right mouse to raise the cigarette and inhale, release to exhale smoke. Add a gate from the patio, basketball with physics, birds and squirrels with sometimes observable tree and bench routines. Begin a spring-first calendar, days, seasons, day and night lighting, moon, stars, rain and heat. Keep improving animations and lighting. His screenshot shows a yellow title-screen "[VSM] Non-Nanite Marking Job Queue overflow. Performance may be affected" warning.

**Director diagnosis and constraints.** The live 0.8 log confirms overflow on frame five. Address the cause, never hide diagnostics. Preserve the earlier 4K shadow workaround. Slot 1 has a staged 24 GB parcel with pickup not booked. Keep the slot intact and load-compatible, offer collection at the door as well as Orders, signal the outstanding step and show receipt. All 0.8 positives stay. The apartment and solo loop must work unchanged without side activities. Keep new gameplay optional and physically grounded. No changing user save files. Tests use isolated profiles. One editor per file, director owns build and shared integration. Report evidence and limits.

### Round 09 decisions and review

All six leads read the first playtest, the updated visual direction and the subsequent 16,496-byte Google recommendation. The dashboard animation uses its blues mainly in the backdrop. Our app chrome follows Scott's revised obsidian theme. Use lime for live data and enabled actions, amber plus wording for a missing booking, and dark lettering on filled lime. A personal landscape and four real apps keep the computer appropriate for an apartment.

Five leads prioritized the CEO computer as a design problem. Engineering picked the test monitor as the first world-space technical trial. We pursued both in separate scopes.

| Lead | Review and work |
| --- | --- |
| Player Experience | Two panes distinguish incoming and outbound shipments. Orders and the desktop explain an unbooked pickup. Market traces private value at real simulation events, with ranges and a hover readout. The clock opens a calendar. |
| Game Design | One customer receives one card. The existing states remain authoritative. A second client with a power constraint could justify a smaller board. Added the gated yard, playable court and [five human tasks](../Tests/FirstSaleUsability.md). |
| Engineering | The computer artwork contributed to the VSM overflow. Split it from the casting hardware. Updated test telemetry and built an opt-in noninteractive world-space display backed by the same simulation. |
| Art Direction | Verified daytime and night captures and distinguished monitor brightness from outdoor lighting. Added the sky, seasonal foliage, wildlife and a soft exhaled plume. |
| Sound and Narrative | Corrected the buyer and sequence in the proposed flow. Built the kitchen, fluid motion, paper peel, court impacts and offline audio check. Keep physical handoffs comprehensible while muted. |
| Quality | Rejected the impossible untested packing test. Added two courier paths, label and receipt checks, isolated staged-save recovery, calendar, gate, shot, kitchen and weather checks. |
| Director | Integrated the dated clock, interactive steps, save-compatible dispatch, handoff sounds, breath controls, minimal HUD, visual swatches and launcher checks. Verified the original slot and backup by hash before and after using a copy. |

**Advice we did not adopt.** Seven visible steps could be a summary, never a second source of state. A bench result unlocks lifting the sample. Pack it before printing. Peeling, applying, lifting, staging and booking stay distinct. Collection pays once. Delivery confirmation follows 16 seconds later. No new intercom, flashing floor, invented serial state, automatic thermal certification, fabricated public trades or dummy controls. The current keyboard and mouse route remains authoritative. A full station migration, replicated player identity and shared input still require separate work.

### Verified in the 0.9.0 development build

- The Windows editor build and model tests passed. The model exercised 144 baskets and all three card sizes. Two offscreen 4K order runs exercised a $740 sale and a $770 sale, including a change of design with a comparison score retained. The walkthrough captured 51 views including the label in hand, staged parcel, receipt, updated Market and exhale.
- On an isolated copy of the original 0.8 slot, standing by the door and booking a pickup paid $740 exactly once, bringing cash from $5,400 to $6,140. Repeating the action did not restart collection. The receipt showed delivery 16 seconds after the six-second pickup. Reloading retained the result. Original save and backup hashes stayed unchanged.
- The final native 4K apartment run exercised kettle, tap, pot, closed and open gate, ball pickup, one made shot, day skip and hour advance. The 15 captures include rain, moon, a squirrel on the bench, heat and winter. The audio check found all 13 cues with diminishing bounce levels. Perceived quality still needs a listening pass.
- Both isolated save boots passed at 4K including the three slots and backup recovery. The rebuilt 4K title showed no marking overflow in the log through frame 390 with screen messages and virtual shadows enabled. The previous device removal still needs observation in ordinary desktop play.
- The passive bench widget passed at 1080p and 4K. It remains opt-in after a short paired [performance check](UnrealReview.md). The desktop shortcut points to Play-Vectra.cmd. All rendered checks this round used offscreen DX12.
- Open questions for the next playtest include clear pickup cues on the actual display, whether the new kitchen and court feel physical, and whether the first sale creates enough reason to choose a smaller GPU. The [uncoached playtest](../Tests/FirstSaleUsability.md) is a plan. No participant results have been collected.

## December 21, 2026 | Round 08 | Apartment 0.7.0 c21cace → 0.8.0

**Scott's playtest.** Preserve the apartment style, balcony and cigarette break, working sash, unboxing, city fly-through, pinning and physical packing and printing. Remove numbers before app names, move the liked notification to the top. Mail looks clunky. Maya's offer has no clear action and sending a sample to a manufacturer instead of the buyer makes no sense. Jon's message and shopping are unclear. Buying up to each limit feels broken. The visible processing and delivery timeline disappeared too quickly and the desktop now gives Esc/E instructions. Show a real label onscreen. Clarify that eight chips cover 16, 24 and 32 GB. Add Exit Game under Escape and a start menu with New Game and at least three save files.

**Director's decision for all six leads.** A first sale is one physical VX 90 shipped directly to Maya Ortiz, Northline Retail, demo PC. No production run, factory, or unexplained second charge. One $600 parts purchase includes eight 4 GB chips, use 4/6/8, unused chips stay in tray with no cash refund. Pay $660 below 20,000 points, $740 at 20,000 and $770 at 21,000 on collection. Starting $6,000, final $6,060 / $6,140 / $6,170. Give inbound parts 15 seconds with a persistent tracking history. Click through from Maya or Jon, a useful list, no shopping guesswork and no keyboard tutorial in PC content. Keep optional shortcuts working. No silent overwrites. Three independent local saves. Esc stands at stations and opens settings on foot. Regression automation uses isolated data. Keep the 4K workaround.

**Prior context.** Scott's Google suggestions prompted a review of future hand poses, stability and station ownership. Solo apartment first, optional co-op and garage later. No station teleports. Keep this round on the above feedback.

### 08 response record

The six returning department leads received this brief and replied. The opening now uses the live apartment behind a three-slot title menu. Continue restores company state on foot in the living room. New Game confirms before replacing a save. Exit Game is available on the title and in Settings. The comparison pin never determines which physical card ships.

| Lead | Implemented and reviewed |
| --- | --- |
| Game Design | Repriced a single direct sale and extended inbound delivery. Verified 144 baskets, three layouts and single settlement. Updated bench and test results to use actual tray count and one parts debit. Marked previous economy notes as historical. |
| Engineering | Added three versioned, checked saves and backup recovery. Tested damaged data and state restoration. Flagged stale writers, invisible failure and a trapped exit during review. |
| Art Director | Designed the tracking history, chip counts, price breakdown, barcode and label. Checked the 4K timeline and address from preview to receipt. The barcode is illustrative. |
| Player Experience | Removed desktop prefixes, moved notifications and added the shopping list helper. Reviewed native 4K shopping views. Identified overlap between browser and shipping actions. |
| Sound and Narrative | Rewrote Maya's request around the city workload and Jon's tray explanation. Implemented the split inbox and message actions. Checked the rendered messages and unread state. |
| Quality | Extended walking, order and pointer routes with 15-second tracking, clickable mail, preview, retired replay and no duplicate payment. Independently verified 46 walkthrough captures. Requested a reload during physical dispatch. |

**Director integration.** Added title, exit, failure and replacement confirmations, pause, autosave and room reconstruction. Added an exclusive write handle with expected-record checks and guarded overlapping app actions. The isolated 4K saves route ran in two Unreal processes. It restored a basket, a paid 24 GB card, a partial delivery and then a packed GPU. It preserved an external change when the simulated stale session exited to the title. The live saves folder was not used. Esc still stands up at a station and opens settings on foot.

**Limits.** The 32 GB card earns most in this first job. A power-constrained follow-up is proposed. Position, active UI, ongoing gestures and breaks reset on load. The build uses the existing tiled shadow workaround. The 4K walkthrough still logs a startup virtual shadow map warning. Offscreen tests do not establish desktop focus, sound, perceived clarity or stability on a live launch.

## Historical studio review | 0.7.0 Apartment

The new game starts in a furnished apartment. The garage is the first planned upgrade. Launch from the existing desktop shortcut. The current pilot ends with Northline's payment. The company resets at exit.

Scott's observations appear below. All six standing leads received rounds 07 through 07E and returned evidence. No new hires. The [four-game review](ReferenceReview.md) records the playtest criteria and next job proposal.

| Lead | Work completed | What they checked |
| --- | --- | --- |
| Game Design | Five inbound packages, chip inventory, separate pin and physical dispatch, collection and private valuation | Passed the standalone suites and reconciled the $5,400 available, $6,960 estimated and $7,280 settled figures in the 24 GB run. |
| Engineering | Moving tray, prototype, return carton, printed shipping label, sealed parcel and hand clearance | Reviewed the four 4K shipment states. Flagged the cabinet edge, which the director added to the clearance calculation. |
| Art Director | Living room, kitchenette, rug, swivel chair, surfaces, wall trim, radio shelf, work area, working sash, balcony door and exterior | Reviewed the new room and break views in 4K, including two lighting faults fixed after the first pass. |
| Player Experience | Desktop, mail, browser, purchase history, valuation, guidance and memory marker | Found the opaque desktop fade. Verified the corrected wallpaper, socket M04, 12 to 24 GB readout and cleared marker in new captures. |
| Sound and Narrative | 48 footfall variations, revised music, radio switching, carton, printer and tape | Compared takes, checked station transitions and listened to the 39.04 s, 48 kHz stereo Unreal mix. Station off was silent. The pitch and level in the player's own room remain subjective. |
| Quality | Expanded walk and order scripts and solo handoff test | Found a 4K image write postponing the double tap. Moved the tap and check ahead of the screenshot. Confirmed all 40 4K walkthrough views and a clean exit. |

The director integrated the controls, furniture, carry and shipping state, walking and balcony collision, radio attenuation, break, monitor graphics and telemetry. The founder has not yet reviewed 0.7.0. Headless and offscreen checks cannot confirm desktop focus, perceived movement, live listening comfort, motion artifacts or a packaged release. The existing GPU workaround remains in place. The carried props have no hand animations yet. The garage contract, automation, public listing, save slots and co-op are proposals.

## December 21, 2026 | Round 07E

Scott wants to combine the best of all four references, including their interfaces, menus, graphics, lighting and player reception. Judge these as one game. Every lead should review their piece of the final integration and send evidence plus one limitation. Steam shows positive reception for the three released simulators. GPU Factory is listed as coming soon with no user reviews as of this review. It informs our visual direction only. See [the design review](ReferenceReview.md).

## December 21, 2026 | Round 07D

Scott supplied PC Building Simulator and PC Store Together as two additional positive references. Keep the physicality of getting a customer job, using the bench and computer, and earning room to grow. Later, different players can divide stock, testing and dispatch while a solo player can still run the business. All four references inform the direction. The product is our own GPU company, with original geometry, UI, customers and economy. Do not add generic PC repair, retail checkout or mandatory multiplayer to the apartment pilot.

## December 21, 2026 | Round 07C

Scott likes the UI shown on the GPU Factory – Design Your Ultimate Chip Steam page (app 5793390). Reference its legible central hardware view, meaningful color, compact live telemetry and immediate visual response to customization. Preserve first-person physical work and restrained desktop apps. Make the connection between a part, its socket and its effect on the test easier to see. Use original assets, artwork and layout. Steam store reference material stays out of the project and release.

## December 21, 2026 | Round 07B

Scott wants every existing department actively involved in changes and review, including footsteps, music, UI, PC and assets. His Subagents panel did not reflect the activity shown in the director's live roster. Record the actual work and evidence by lead and keep implementation, review and integrated tests distinct.

Scott supplied Data Center Tycoon as a positive reference. The local Steam manifest confirms app 5458740, build 27475435. The earlier feedback highlights moving between buildings, hands-on ordering and upgrades, cooling and power management, research and meaningful downtime. Use these as reference points for original design. Stay on the apartment opening and garage progression. Compare to the player's experience and public material. Keep the installation untouched.

## December 21, 2026 | Round 07

**07A location correction from Scott while the team was working.** Make the starting space feel like a person's apartment. The garage is the next location. This supersedes the earlier lease-first test assumption and garage-opening plan. Use a modest apartment living room, personal desk, home electronics work area, opening window and believable outdoor break space. A garage move is future progression. Preserve the existing circulation and controls where possible. Avoid commercial signage, separate office floor numbers, a factory you own or claims the garage is playable. All six leads should apply this revision.

**Build at intake** was 0.6.1 at c2d1e0e. Target a single coherent 0.7.0 update. Keep the tiled shadow workaround. Scott reached the desktop and bench and submitted the order on the new build.

### Scott's observations

- The footsteps still sound bad. Radio works, but could live somewhere more natural. Station two sounds like overlapping tracks. Improve the clarity and quality of the music.
- Preserve familiar email, the visual parts store and the broadly successful bench UI. Review the bench and mail closely. The computer currently feels like clicking a big green button repeatedly. Make the objective, incentive and choices clear.
- Open the computer onto a believable original desktop with an email icon, a browser and a better-named parts retailer. Add a way to watch company stock value change in real time as the company grows.
- Handle the eight memory chips as one tray coming out of the carton, retaining individual chip fitting. A tested GPU should stay in the world. Let the player pick it up, pack it, print a shipping label, stage it by the door and schedule collection.
- Remove the 02 sign. The garage was the intended beginning at intake. Round 07A supersedes this. If using this workshop, allow its lab windows to open and the player to step outside for a break, including an optional cigarette. Inspect the paper, chair, rug, every asset category, lights and air effects. Compare the experience with strong games. Use the same six existing leads, director coordinating.

### Shared implementation decisions

The apartment is the playable opening. Ship the sole tested sample to the contract manufacturer. The manufacturer supplies ten matching units to Northline after collection. The desk cannot remove a physical card. On the PC, use a desktop with Mail, Browser (Circuit Supply), Orders and Market. Report the company as private, with a live simulated valuation and no public ticker yet. Keep price and order economics honest. No new agents. Each lead reports evidence and limitations.

## December 21, 2026 | Round 06B

**Build under review** is Parts Counter 0.6.0, commit 5a20bc5. The working patch targets 0.6.1. The desktop crash is the priority. Follow the current repository state and README. Earlier briefs describe earlier milestones.

### What Scott reported

- Keep the physical movement, optional fit shortcut and ability to place individual memory chips. Preserve immersion. Escape leaves a station. Walk back instead of teleporting. Target native 4K with clear, modern UI.
- Footsteps still sound unconvincing. Improve surface changes, unpacking and seating sounds. Add ambient music, distinct stations and a radio the player can operate in the room.
- Make email feel like correspondence. Reduce the white space problem and add visual accents. Let players shop for illustrated components, see what quantities they need, place an order and take each component out of the carton.
- After the benchmark, the player could not tell whether one GPU was finished or what to do next. Pinning should be optional. Explain who keeps the prototype and who supplies the ten retail cards. Preserve tested designs.
- At 17:44:07 the new desktop run reported GPU device removal. Treat that separately from the earlier playtest notes. Do not count a failed launch as a player failing a task.
- Every department must see every feedback round and contribute work or cross-review. The director coordinates, integrates, resolves tradeoffs and returns one milestone review. Scott owns milestone feedback.

### Working decisions and evidence

1. The NVIDIA dump and UE log point to a GPU memory read fault with ShadowObjectCullPS active. The 0.6.1 workaround uses tiled culling. A 1600 x 900 offscreen run and one timed 3840 x 2160 borderless session with isolated caches passed. The first normal-cache diagnostic launch stalled before rendering. Keep ordinary shortcut reliability open. The cause remains unproven.
2. The current workshop is a leased pilot. Buy 12 pieces once for $600. The 16, 24 and 32 GB options fit four, six or eight chips from the same set. Test one prototype, walk to the PC and approve ten contract-built units. The 24 GB case should pay $1,280 net and leave $7,280. The garage opening, persistent campaign, automation and optional co-op are future work.
3. Use the latest captures and tests as evidence. Distinguish source review, model tests, simulated input, actual listening and first-person play. Both older shipping scripts pin a score. Validate the unpinned route separately. Preserve progress and player agency when improving guidance.

### Department responses to 06B

All thirteen original roles and ten contributing specialists reviewed the same dated brief in this round. Review scope varied by assignment. Independent runtime evidence is listed separately.

| Responsible lead | Contributing reviewers | Decision and verification |
| --- | --- | --- |
| Game Design | Inventory, Story and Progression, GPU Industry | Keep the $600 order in this patch. Six installed chips yield $1,280 net. Provide information about the next buyer before introducing flexible chip purchases. |
| Unreal Engineering | Unreal specialist, crash reviewer, workshop engineer | Keep native 4K and use tiled shadow culling. Protect the moving component against rapid taps. Normal-cache startup remains open. |
| Art Director | Technical Art, Hardware Art, Blender, radio and delivery artists | Verified yard and radio shadow comparisons and corrected stand population. Before asset replacement, reconcile the 12 cm shroud with the 11.11 cm bay and check the view over the tray. |
| Player Experience | Player Research, storefront and bench UI | Selection without adding, consistent net profit, one-sample guidance and quantities. Test whether four of five first-time players can explain and approve a shipment unaided. No human sample yet. |
| Sound and Narrative | Sound design and music | Verified the earlier stereo bounce and isolated the dropped sound on rapid taps. Story now distinguishes an existing price sheet from the buyer's later request. Check mute, radio attenuation and reduced-motion sound in live play. |
| Quality | Independent QA | Added checks for unpinned shipment, quick double tap, selection, retained chips, stand and repeat payout. Keep normal startup and the 16 GB physical stand as separate open checks. |

### Director verification

The 0.6.1 build and model tests passed, including 144 possible carts. Offscreen at 3840 x 2160 and 100% scale, the walk route tested the revised basket selection, rapid second tap, radio, unpinned approval, $7,280 balance, six installed chips and two spares. The other two routes verified the 24 and 32 GB pinned cases. Rendering, smoke and offline stereo checks passed. Technical Art compared the previous and new yard and desk views without a visible loss of shadows in those stills. The timed desktop check tested the renderer workaround before the final changes to the cart and spare parts. No ordinary shortcut stability claim follows from these checks.

### Staffing decision after this review

Scott requested fewer agents and better assignment by expertise. The next round goes to six existing leads as described in the [handbook](../VECTRA-Studio.md). The director manages one owner per issue and records any unresolved cross-team risk. Existing specialists can return when a concrete task needs their expertise. The additional reviewers listed above are the history of this round.
