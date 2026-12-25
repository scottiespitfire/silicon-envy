# Silicon Envy | Apartment audio follow-through

## December 23, 2026 | Round 41 | Cherry Hill 0.21.12

Scott chose the first apple preview. A fresh world starts with the edited 450 ms cut of `R41Apple0.source` (`BiteFirst`). The other three follow in order before it returns. Other food and drinks leave the apple sequence alone. The earlier B bite remains available for older banks.

| Action | Takes | What to listen for |
| --- | ---: | --- |
| Apple | 4 | A clean snap followed by a short wet crunch. Check bite five against bite one. |
| Egg toast | 3 | One distinct bite for each mouthful. Ramen keeps its own sounds. |
| Water sip | 3 | Separate from the two coffee sips. |
| Espresso | 3 | The liquid changes while the motor and selected extraction timing stay consistent. |
| Fill the watering can | 3 | A hollow metal body under the tap, with gain set after mixing. |
| Water a plant | 2 | Water leaves the spout before it hits the soil. Check left and right after moving the pot. |
| Camera | 3 | One shutter per photo. Opening the album and cancelling should stay silent. |

The [asset register](AudioAssets.csv) has 219 entries. The room bank grew from 46 to 69 edits from 63 sources. Two batches of 32 candidates in total used 83.73 ElevenLabs credits. We kept 21 generated takes and added two soil contacts cut from Joseph SARDIN's recording. Keep the private originals, generation log and source hashes under Saved. The shipped bank has SHA-256 `7e1e4bd4a93d1c641c17d2f41ffca806f3f66349ebb71a029a540e3a17236946`. The purchased PC pack and radio scores are unchanged.

### Stereo acceptance

The [85.5 second review](../Tests/ApartmentMixCheck.inl) adds 17 windows to Round 40. The [analyzer](../Tools/CheckApartmentMix.py) compares each pair within an action and flags similarity over 0.90 or a level spread over 5 dB. It caught two espresso pours at 0.975. Giving each liquid layer a distinct random seed after the pump reduced the highest espresso similarity to 0.301 in the corrected PC mix.

| Private 48 kHz Unreal capture | Passed | Peak | Local evidence under Saved |
| --- | ---: | ---: | --- |
| Corrected kitchen, PC pack enabled | 77/77 | -16.5 dBFS | AudioQA-400hpns0/Saved/Mix-i8cmxhrj |
| 1:03 p.m. linked objects, PC pack disabled | 77/77 | -16.2 dBFS | AudioQA-ptnj7q99/Saved/Mix-kksfa_lj |

Both captures measured -6.03 dB at half gain. The director also reported both combined runs passing. These recordings exercise the sound functions directly. For listening in a new game, try five apples with a drink in between, make two breakfasts, change the grind, move a plant and take photos with the radio on. Check the timing against the hands and camera on headphones and speakers. A full hardware listening pass is still open.

## December 23, 2026 | Round 40 combined build

The [director's build plan](PlaytestBrief.md) groups the apartment changes after 0.21.10. Audio, Studio Sound and the director divided the implementation across sound generation, contact sounds and the gameplay controls. The director owns the shared Unreal build. Use an isolated New Game for acceptance.

| Area | Already in 0.21.10 | Changes in the shared source |
| --- | --- | --- |
| Radio and TV | Three 64-bar scores, Cecil News, captions shared with TV, physical knob and movable stand | Muting or turning down the receiver keeps time. Each music station remembers its place across retunes. Power off resets it. News waits 100 ms and leaves eight seconds between heard chimes. A missed forecast stays silent on unmute. |
| Kitchen and court | B apple and can trials, mug, meal interruption, basketball | Sip and bite order follows each serving. Water cannot consume the preferred first coffee take. A gentler simmer blends into its loop. Adjusted noodle, bag, dish and court contacts. |
| Workbench and printer | Separate tool moves, purchased PC recordings, print and peel | Both heat-gun starts now play one spatial 3.20 s cycle at the mat. Desk fan filtering follows the doorway in either room. A resumed printer uses current effects levels. |
| Apartment | Watering, standing and seating, room swap, smoke break | Spatial pot, basil, watering and desk contacts follow the committed object. The exhale uses the captured draw. F10 suspends delayed unpack timing. Toggling mute while paused preserves frozen voices until resume. |

**Checks run before the combined build**

- `Tests/RadioContinuityTest.cpp --long` passed 1,800 simulated seconds on each score. Peak samples were 0.0670, 0.0546 and 0.0365. No clipping or three consecutive quiet seconds. Mute, music bookmarks, news, title and power reset passed separately.
- `Tests/BenchHeatTest.cpp` passed both the recorded fan and synthesis paths. Each has 153,600 samples, with zero at both ends. The recorded version rose from −38.2 dBFS during preheat to −36.0 dBFS during reflow and fell to −44.1 dBFS in cooldown.
- `Tools/PrepareHardwareAudio.py --check` verified 109 source pairs and 39 edits. `Tools/PrepareRoomAudio.py --check` verified 46 edits from 42 sources. The generator now retains nine usage annotations during a rebuild. Both original banks stay unchanged. [Register](AudioAssets.csv) includes the DeskFan derivative. No new licenses or generation charges.

**Combined acceptance**

The shared 12:28 p.m. Eastern editor build succeeded. Its game module starts with SHA-256 `54cd15d09da0a075`. In a private copy, the only recompiled source was `WorkshopSoundCheck.cpp` with the test inserted. The tests used the other compiled objects from that link.

| 48 kHz stereo render | Result | Local evidence under Saved/AudioQA-syavu65w/Saved |
| --- | --- | --- |
| PC pack enabled | 60 of 60, peak −16.5 dBFS, half gain −6.03 dB | Mix-1har9ybe |
| PC pack disabled | 60 of 60, peak −16.2 dBFS, half gain −6.03 dB | Mix-wefijdnk |

Both recordings ran for 62.208 seconds. The watering sounds switched sides with about 20 dB of channel separation. The heat gun was silent during the middle of the pause and after its scheduled release. Moving tools was 5.2 to 5.7 dB quieter than installing them. Listening to the first recording, the basil has a short dry pluck, the desk a low thump and the heat gun a smooth rush of air. The apple still has a paper-like crackle. The director retained B for comparison.

Use `python -B Tools/CheckApartmentMix.py` in a separate build slot. The 62.2 s review covers 60 windows, including both paste routes, memory seats, removal, the two bell strikes, tool installation versus relocation, left and right plant contacts and a heat cycle paused for 0.8 s. The injected test runs only in an ignored project copy. It measures output from the sound functions. Gameplay dispatch needs the integrated routes below.

1. Turn the knob to zero and back during a phrase. Switch through News and TV, come back, then pause during a bite, watering or printing. Toggle M twice and resume. Listen for one continuation. Repeat with M left on and expect silence.
2. Swap rooms with a running desk. Walk through the doorway from each side. Move the printer and both pots. Apply, cancel, undo and reload. Check that the committed locations each have only one source and previews are silent.
3. Start heat from each lab control. Leave the bench, pause midway, then return. Listen for one continuous motor following the four visible phases. Check that the release ends with the cycle.

**Checks on the unmodified game module**

The director assigned five standard tests to the audio team. All five passed on an isolated copy of the 12:28 editor module with its original source files and a new profile per mode. The 12:33 link also succeeded for the TV and layout changes. The sound sources matched between those links. The measured captures below are from the earlier link. The local test logs, levels and stereo recordings are under `Saved/Radio40Check-cc0akfl5/Saved`.

| Unreal check | Evidence |
| --- | --- |
| Radio | Receiver relocation passed. A centered source measured 0.1 dB left to right. Left and right placements favored the requested side by 10.2 and 9.8 dB. Closing the patio door reduced the music by 14.4 dB. |
| Acoustics | Contacts, water fill, a bite and printer all passed pause checks. The desk fan favored the expected side by 14.3 to 14.7 dB. Printer feed and peel separated by 17.7 to 23.1 dB. The four pad impacts were spaced by 48 ms. |
| Bench fan | Load raised the level 14.2 dB from idle. Moving away reduced the loaded sound by 9.2 dB. The off reading was at the test floor. |
| Kitchen and court | All 24 events registered. The basketball dropped from −39.7 dBFS on the first bounce to −42.5 on the return and −47.3 as it settled. |
| Garden and notifications | Both channels carried water, leaves, four ratchet turns, press, confirmation and delivery. |
| Additional workshop mix | Passed all three music excerpts, footsteps, parts handling and fitting. Radio off produced zero samples above silence. The footsteps are distinct on hard and soft flooring. |

The private 60-window checker also rejected five intentionally damaged copies of each recording. These covered a repeated memory take, truncated cooldown, missing heat rise, pause leak and late motor restart. Those changes existed only in memory.

**Outstanding production work**

1. Record a crisp apple skin break with a short wet bite. The current B take has a papery edge. Keep the ceramic mug reference and compare the B can against a real metal can under a tap. The two soil impacts share almost the same waveform. Give the second pour a different splash while keeping contact at 598 ms.
2. Retain the PC recordings and radio scores. The radio arrangements cycle every 3:12 for Slow Current, about 2:17 for Night Drive and 3:12 for Cloud Garden. The 30-minute playback test repeats those arrangements. The target of 30 unique minutes per music station still needs approved tracks with documented rights. The audition files remain private. Cecil News uses keys and timed captions without a voice.
3. Check footsteps, food, simmer, the title-to-room level change and repeated actions at normal volume on headphones and speakers. Verify controller access, live play under load and the staged Windows build separately.

## Historical listening review

**22 December 2026 · Cherry Hill 0.21.1 playtest · 0.21.2 integration · Round 31B**

**Director coordination confirmed in the [Round 31B handoff](PlaytestBrief.md).** The director recorded the B apple and B can as trials with a separate C can comparison. Both B cues are now present in 0.21.2 source. Keep the bench contacts Scott praised, the purchased PC pack, the three current scores and the recorded listening choices. The older First Customers report is a list of starting observations. Later feedback takes priority. The director owns integration and the next playable cut. Room listening and pause transitions are open. Schedule news and captions on the shared TV clock.

**Next comparison.** Keep the B apple fixed. Use the [can-only change from B to C](Prototype/ApartmentCan31BtoC.patch) in an isolated listening build. The [B](Prototype/ApartmentFoley31.patch) and [C](Prototype/ApartmentFoley31C.patch) full variants are historical alternatives against A. Do not stack them. B loses the spray of noise but still suggests a wrapper. C has a softer mouth sound that can resemble a second sip. The C fill lets the faucet cut through the hollow glugs. Check whether a listener can identify the vessel without seeing it. Keep a real close apple bite and a metal can under a kitchen tap as the next recording targets if these still sound wrong. Keep the ceramic mug untouched. No new credits, contracts, subscriptions or assets.

**Private listening page on this workstation** — `C:/workspace/Silicon-Envy-Foley-Comparison.html`. Each row offers original-level and matched playback. Start at 50% on the page with Detail off. The page includes shelf, bowl, juice and mug references. There is no private PC-pack audio on the page.

## Evidence from this review

| Check | Result | What it establishes |
| --- | --- | --- |
| 0.21.2 with B in source | Fresh isolated build of the integrated kitchen passed 28/28 checks. Private bank loaded 39 takes and room bank loaded 46. The first 16.8 seconds of stereo PCM matched the B render sample for sample. | Confirms the trial reached the current kitchen. Live input, affected saves, mounted package and player approval are separate checks. Local evidence is in Saved/AudioQA-mwcvsht_/Saved/Mix-58wb5w1k and Saved/AudioAccept31/LatestCheck.txt. |
| Windows Development baseline | WinReview28 / bench211 stage logs show 39 hardware and 46 room takes. Prepared-source checks passed for both. | The earlier missing-bank issue is resolved on this private 0.21.1 stage. Require a fresh mounted test on the next cut. |
| Isolated UE 5.9 editor, Round 31 snapshot | Six existing offline checks passed for workshop, kitchen and court, garden and tools, acoustics, fan and radio. | Existing checks exercise specific routes. Neighborhood and home launches with sound disabled cannot establish audibility. |
| New 36.3 s recording | 28 windows passed on A, B and C with the private hardware bank, and on a separate fallback build of A. 48 kHz stereo PCM16. Full-bank peak −16.5 dBFS, fallback −16.2. Half-level printer −6.03 dB. Effects zero was silent, then lift returned. | No radio under individual contacts. The last overlap plays radio, printer, boil, bell and a step. Its peak is not proof that each layer remains intelligible. Effects zero does not test the M key. |
| Fridge and sink | Lift, return, bowl, two bites and two drinks all produced signal. Only 1.76% of windowed lift energy was above 5 kHz. At equal RMS the first apple changed from 30.46% above 5 kHz in A to 10.86% in B. | The lift lost the old sustained hiss. The original apple remained abrasive. Sound and the audio reviewer independently preferred B to A for the apple and can. C is a further trial by the reviewer. |
| Regression controls | Rejected a missing apple, a leak at zero, an unchanged half-level printer and a truncated capture. | Tests exercise the rendered signal. The repeat check covers audibility only. The paste check covers assisted release. |

Active source changed during review. The recorded base KitchenAudio.cpp SHA-256 begins C7C955F47357. Integrated B begins 1AEB2862E53C. The first isolated build encountered unfinished placement and save edits. A refreshed copy built after those edits landed. Never distribute isolated hardware sounds or private captures.

## One owner per item

All six leads reviewed the shared playtest and sent findings in this review. These are next checks, not claims of integration. Use the director's current file ownership for edits. Append a build, input, observed result, reviewer and evidence before closing each item in [the milestone register](Milestones-R26.md).

| Owner | What needs to change | Acceptance check |
| --- | --- | --- |
| Sound & Narrative · first pass | Round 31 replaces Tin with cloth and damped rim, adds a distinct return and bowl, and gives the apple and juice dedicated cues. Retain those routes. Compare B and C using the existing room sources. For a stronger bite use one skin crack, a soft wet compression and brief jaw movement. | Lift, return and feed once each. No sound from an empty slot, canceled action or out-of-range attempt. Apple and juice land at the mouth at 1.04 and 1.28 s or immediately with reduced motion. Repeat each twice. Verify juice against coffee. |
| Engineering · interruptions | In FirstOrderScreen and Kitchen, test F10 during a fill. Stopping a voice while the action clock freezes can leave the resumed stream silent. Pause or reconstruct only the remaining sound. Dispatch tin and bowl cues from successful state changes instead of prompt strings. | Interrupt fill, grinder, boil, carry, sip, bite, print, and part placement. Resume, cancel, mute, reload or leave. No duplicate debit, second attack, stranded loop or silent moving stream. |
| Game Design · deliveries | Coalesce equipment, parts and grocery arrivals in one update at a fixed door anchor. FirstOrderScreen still has separate bell paths. WorkshopEquipment now tracks AtDoor so an earlier carton can stay available. Replace Next % 5 stow sounds with material-specific lift, placement and return. | Order bench, wait, order printer before collecting. First box stays. Then skip a simultaneous pantry and equipment delivery. One bell at the door, one visible notice per category, no repeat on reload. A genuinely later delivery rings again. |
| Art · contact timing | Keep fill separate from watering soil. PlantPour starts at 440 ms, soil at 598 ms, but its 1.17 s buffer can finish about 168 ms before the last visible impact at nominal speed. Align nozzle and landing tails to the drop path. Capture breath amount once before decay for visible puff and audible release. Preserve silent inhale. | Check slow and rapid release, including a five-frame draw at 60 fps. Compare at 30 and 60 fps and reduced motion. Keep sound under the last falling drops, then silence. Adjust the garden test's 1.78–1.86 s silent window when extending the tail. |
| Engineering · A14 / 31B | Anchor chair casters, printer motor, peel, radio switch and music, desk and GPU fans, door and equipment contacts to their actual movable sources. Use committed transforms for live audio. The preview must not move or duplicate the live voice. | Turn, move a loaded bench into another room, cancel, commit, undo and reload. Verify old position quiet and new direction correct. Close the door and walk away in both directions. Follow the traveling chair, loose label and carton. |
| Player Experience · A27 | Preserve Effects, Environment, Interface, music, knob, Space preview, M and the controls' finer steps. Show a zero knob distinctly, identify the bell under Interface, preserve the playhead when only gain is zero and preview the processed wind. | Test each control at zero, half and full, M during overlap and after restoring a save. Check pointer, keyboard, controller, visible status and quiet-play alternatives. Keep text feedback for deliveries and benchmark results. |
| Game Design · test and payout | Keep independent checkout, booking, approval, collection, research and partner-ready sounds. Consider one restrained pass or below-target detail on benchmark completion after the RPM fall. Follow real reflow duration. | Complete two orders, including a failed target. Reopening results, loading or canceling stays silent. A clock skip never replays intermediate events or adds a second payout. |
| Quality · release | Run the six legacy checks plus the new test. Test private-bank and fallback paths, the mounted Windows Development package and a clean machine. Use the intended snapshot, hash and run ID explicitly. | Verify the 39-take edit and current Rooms, Foley and Court payloads. Check a real save and a new profile separately on isolated copies. Profile sustained voice count, frame time and dropouts with rain, fans, TV, radio and work active. No changes to Scott's saves or system gain. |

## A28 and A29 stay open until heard in play

Use original levels first. Then compare matched versions at a declared audition control of 50%. Keep that control separate from Windows and the game's own sliders. Start with headphones and repeat on small speakers. The nine rejected scenes each contain multiple layers. Keep the ones that work.

| Revisit | Isolate and compare |
| --- | --- |
| Thermal pads | Liner versus landing. Check manual pad, manual and assisted paste, four quick seats, reverse driver, heat, cable and latch. Preserve the approved PC handling. |
| Refrigerator | Gasket, hinge, shelf, tin, bowl, fruit and bottle. Run with one source at a time and then with TV and music. |
| Kitchen sink | Use the selected ceramic mug as a control against the can, pan and espresso tank. Check the visible first hit, last drops and vessel identity blind. |
| On the court | Separate hand, floor, rim, board, net, fence and catch. Test dribble decay, distance and interrupting the throw. |
| Wind and watering | Compare continuous interior wind to outdoors. Separate nozzle, soil and the hand lowering the can. |
| At the desk | Keep EL3 rolling back, Rocker 0 and approved GPU recording plus motor. Evaluate chair stops, keys, desk fan, paper feed, peel, seal, title level, quiet UI and alert fatigue. |
| Rain through glass | Preserve later positive feedback. Compare inside, open window, closed window, threshold and outside without doubling rain. |
| On the patio | Keep Slow Current left, right and wall direction. Test gate reversal, birds, steps across wood, rug, hard floor and yard. Check cadence, speed, stopping and repeated identical takes. |
| Stove and a break | Retain 0.18 grinder and extraction, 0.19 beans and bag, Sip 1 and RamB0. Keep EL7 archived. Test water before coffee and two bowls for shared variation counters. Listen through the wait, simmer, finish early, exhale and interruption. |

For [apartment activities](ApartmentDelivery.md), Sound & Narrative owns the changing TV stories, local news station, in-room music and neighborhood events. Keep them optional and distinguish the screen from the receiver. Test two rooms, a closed door, simultaneous broadcasts, skip and reload. Preserve current station music until Scott chooses alternatives. Target 30 distinct minutes per station before 60–90. Check provenance in [AudioAssets](AudioAssets.csv), [audition costs](AudioAuditions.csv) and [hardware staging](HardwareStaging.md). Keep Stable Audio preview-only pending registration confirmation.

## Repeatable private QA

Run from the VectraReal root with the project's Python, NumPy and Unreal installation. Both build commands create new ignored Saved/AudioQA-* projects, use their own profiles and leave the playable module untouched. Keep those folders private. The [runner](../Tools/CheckApartmentMix.py) inserts the [non-shipping check](../Tests/ApartmentMixCheck.inl) only in the copied project.

```powershell
python -B Tools/PrepareHardwareAudio.py --check
python -B Tools/PrepareRoomAudio.py --check
python -B Tools/CheckApartmentMix.py
python -B Tools/CheckApartmentMix.py --fallback
```

Use the runner's --wav option to recheck an existing private recording without rebuilding. For this review the local captures are under Saved/AudioAccept31/Saved in Mix-ssu56xwh (A), Mix-uno5i_34 (B) and Mix-i0iavjgl (C). Each includes run.log and Saved/BouncedWavFiles/ApartmentReview.wav. The fallback run is in Saved/AudioQA-23u66ggi/Saved/Mix-u8ur3rsn. The scripted calls bypass player input and room positioning. Never close an interaction from the waveform alone.

