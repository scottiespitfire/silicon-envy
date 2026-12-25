# Cherry Hill after work

**Round 42 change.** Per Scott, L06 RC racing moves to consideration at the warehouse. Sixteen groups remain in the apartment scope. Keep the original L06 requirements for that future property. See [StudioQueue](StudioQueue.md) for assignments.

## December 23, 2026 | Round 44 | Company album

F7 opens the active company album. P toggles the selected photo on the fridge, F on the three living room frames. Each display can show a different image. Deleting a photo needs two presses and leaves exports alone. V23 supersedes the session-only photo behavior in the historical notes below.

## December 23, 2026 | Round 41 | Hobbies and photography

Scott asked to integrate the rest of his original apartment vision and explore a gambling-style activity. The director combined these changes in 0.21.12. The activity register below distinguishes the current build from the original targets. All seventeen groups still have open work.

- **High Wire.** Open After Hours with A at the desk or G from an empty-handed sofa. H selects hobbies. Choose the first card, then W or S for higher or lower and A or D for one to three free score chips. Space flips the card and advances after the result. Five calls use one shuffled deck, with aces high. The screen shows the exact number of higher, equal and lower cards still in play. A tie returns the stake. Fifteen starting chips cover all five maximum losses. A new game requires a separate action. There are no purchases, cash prizes, business effects or persistent chip balances.
- **Tide Pool.** Space opens the tools. Pick fish, plant or move kelp, stone, wood or coral, set lights, sand and filter flow and undo up to twelve moves. Choose Watch to hide the grid. Aim with A or D, feed with S and change the lamp with W.
- **Pocket Studio.** Play with 1 through 8, or select a note with A or D and press Space. W switches piano, bass and bells. S plays or stops the 16-step tape. Play along while it loops. Pause and restart to clear the tape.
- **Fan Flight, Bin Shot and House of Cards.** Fold and fly a glider over the desk fan into a carton, throw for distance past the chair, or balance pairs and bridges into a three-storey tower. An interruption cancels an uncommitted throw. A shot already in flight resumes.
- **Photography.** On foot with empty hands, F8 opens the viewfinder. Mouse wheel or Up/Down zooms, Left/Right focuses, minus and plus change exposure, and G toggles the grid. Left-click takes a picture. F7 toggles the eight-shot album. Browse with Left/Right. P pins or removes the current shot on the fridge, F6 explicitly saves a PNG under Saved/Photos, and two Delete taps remove only the session copy. Esc leaves photography. Export to keep a copy outside a session.
- **Verification.** The seven current MSVC suites for the console, album, cards, tank, paper, tower and legacy entertainment passed in isolation. They include 540 interruption and resume cycles, 1,024 card deals, five exits in mid-reveal, 5,760 aquarium frames, 24 note sounds and full-album limits. No six-score archive changes. Separate director assignments cover the cat, coffee and breakfast.

### 0.21.12 in Unreal

The first automated route left the desk before opening the hobbies. The corrected 12:57 Eastern build passed on isolated companies. These are automated checks and visual reviews. Scott has not playtested this version.

- **Games and camera.** Home1080/Run-fwa6ydy5 passed both After Hours and Home. The PC and sofa shared the original games, the remapped sofa controls worked, and the hobby shelf showed all six new activities. In AfterHoursHighWire the king of hearts left 44 lower cards, three ties and four higher cards. The 15 score chips appeared separately from the unchanged $750 company balance. AfterHoursAlbum showed an upright photo of the desk and court with no HUD. AfterHoursFridge showed that same print under the orange paw magnet. The Unreal route covered opening the hand and taking and pinning a photo. Full hands and interrupted reveals ran in C++ tests. The route did not exercise disk export.
- **Indoor tabby.** NeighborhoodProfile/Run-q866ypur passed. TabbyRest showed the sleeping cat on the bed with a gentle wake prompt. TabbyPet showed the same cat awake, rubbing the player's hand.
- **Kitchen.** LifeProfile/Run-7qfgod7k passed Breakfast and Life. CoffeeDials showed the fine grind, bold strength and four-second pour. ToastBurn, ToastFlip and ToastReady showed the burner off after burning a slice, the next slice mid-flip above a hot ring, then a plated breakfast with a carry prompt.

## December 23, 2026 | Round 40 | Apartment scope and evidence

Scott reaffirmed the [entire apartment reference](ApartmentActivities.md), including the neighborhood and small discoveries. He wants these included together before another playtest. His attachment matches all four sections of the reference. No new player observations were supplied. This is an implementation check against 0.21.10 and the shared Round 40 source. The [director's handoff](PlaytestBrief.md) records the integrated build. All seventeen groups remain open for at least one requested part.

### Play the new activities

Open **After Hours** on the computer with **A**. On the sofa, first set down food or drink on the tray and press **G**. The prompt switches to **J**, **K** or **Tab** when a sofa control already uses that key. Click a game or use the arrows and Enter. **T** swaps between cartridges and table games. Use WASD or arrows and Space, or the onscreen controls. **P** pauses. **R** deals or restarts when paused or finished. **B** returns to the shelf. Backing out suspends unfinished games during the current session. Only six cartridge high scores go into the company save. A fresh game starts clean.

| Cartridges | First thing to try | Table games | First thing to try |
| --- | --- | --- | --- |
| Turbo County | Accelerate, drift past a car and release for a boost. | Nine Darts | Aim and release in the green. Try for triple 20. |
| Deep Descent | Dive straight down and return to the surface with a gem. | Six Ball | Trim the aim with W/S and release a charged break. |
| Pocket Kingdoms | Claim land adjoining blue and block Red's next move. | Chess | Play White against the computer. Select a piece to see legal moves. |
| Neon Outlaw | Jump twice to collect a star and shoot the rooftop patrol. | Dominoes | Pick a tile, choose an end with W/S and play against the computer. |
| Bass Lake | Cast toward ripples, hook when the float dips and ease line tension. | Golf Solitaire | Play one rank up or down. Ace connects to King. S draws. |
| Orbital Defense | Charge a shot and defend the shield through six waves. | Lighthouse Jigsaw | Swap pieces, leave for a delivery and resume the picture. |

On the PC, open **Drift TV** and press **L**. Up/Down, the channel cards or keys 1–4 select four original captioned 24-second loops. They follow the world clock. Switching back with **L** preserves the separate short-film player.

On the sofa, **Shift + R** enters Drift TV. Press **R** again to advance through the four shows to standby. Normal **R** from standby still cycles news, weather, Chip Lab, Quick Five and off. The [physical panel](../Source/Vectra/AfterHoursPanel.inl) shares the screen's mounting point. Reduced Motion samples stills. Cooking and quiz controls retain their existing assignments.

| Channel | Program | What to watch for |
| --- | --- | --- |
| 8 | Box Office | A tabby finds a new office and a company car. |
| 10 | Reef Window | A silver school turns under the surface while butterflyfish cross the reef. |
| 12 | County Line Finish | A touring car race ends in a photo finish and a slow-motion replay. |
| 15 | Midnight Market | A desk fan clears the paperwork. The paperweight costs extra in the fictional ad. |

### Evidence

Three contributors implemented separate pairs of games, table activities and three shorts. Apartment integrated the picker, input, rendering, session state, high-score interface, shared tests and shopping short. The director integrated the desktop and sofa entry points, escape handling, save wiring and automated route. Quality owns the archive format. No paid assets, new dependencies or personal saves were needed.

- **Standalone pass.** MSVC C++20 with warnings as errors. [AfterHoursTest.cpp](../Tests/AfterHoursTest.cpp) covers all 12 games, 360 simulated close and resume cycles, 240 Hz taps, pause, restart, isolation, invalid records and 5,760 captioned frames. The older Entertainment suite passed for short films, Power Path and Cloud Courier.
- **Additional checks.** The nine focused AfterHours suites cover race stages, three dive reefs, a five-fish catch, 512 territory matches, six orbital waves, rooftop action, darts and pool, 197,281 four-ply chess positions, 128 domino games, full solitaire and puzzle solutions, plus bounds and captions for three of the shorts. These are software tests. No player approval is implied.
- **First Unreal pass, 1920 x 1080.** The director's [After Hours route](../Source/Vectra/AfterHoursPlayback.inl) reported VECTRA_AFTERHOURS_PASS and VECTRA_HOME_PASS in Saved/Home1080/Run-10g4ef_e/VectraHome.log. Apartment reviewed six captures. They show the computer shelf and race, the same race available to resume on the sofa with a best of 177, a dive carrying a gem, the table selector and the captioned reef on the PC. The automated route opened a table game and returned to walking. The separate isolated archive run reported VECTRA_ARCADE_SAVE_PASS for all six scores, bounds, concurrent write rejection and recovery.
- **Second Unreal pass, 0.21.11, 1920 x 1080.** Saved/Home1080/Run-ilv6uasv/VectraHome.log reported VECTRA_AFTERHOURS_PASS and VECTRA_HOME_PASS. The expanded route entered the four living-room channels from the sofa, advanced to standby, stood up and switched channels on the computer. The AfterHoursLiving.png capture shows Reef Window on the cabinet TV with its title and both caption lines. The image is bright and the captions are small from the default seat. The separate plant route in Run-mi8834ag reported VECTRA_PLANTS_PASS.
- **Still open.** Verify Drift TV on the wall mount and at 4K, and check the alternate bindings and Reduced Motion. Leave mid-quiz, return to the same answer, eat a bite, answer the door and resume a suspended game. These steps still need joint evidence. The automated runs establish no player sign-off.

### Apartment audit

The next table supersedes the starting evidence recorded in Round 31B. The detailed test cases and owners in the original register still apply.

| ID | Observed in the project | Still needed for Scott's reference |
| --- | --- | --- |
| L01 | Free greeting, sniff, pet, adoption, renaming and a new rest and wake routine indoors. | Add toys, scratching post, carton exploration, sofa, sill and safe computer naps. Move with the company. |
| L02 | Ramen with egg, chili or basil and a shared tray. Egg toast, grilled cheese, butter pancakes and bacon and eggs with timed turns, burn recovery, plate pickup, individual bites and reload. | Cold sandwiches, steak, grilling, pouring, pizza and Chinese delivery. |
| L03 | Three grind settings and three strengths change extraction. Load beans, refill the tank, brew, carry, sip and share the tray. | Roast selection, milk, latte art, more drinks, collectible mugs and cooling. |
| L04 | Local news, weather, six channel-three episodes including cooling and frame pacing, Quick Five and four Drift TV shorts. Stand and wall mount, episode controls and reduced motion. Cecil News on TV and radio captions covers accepted products and paid partner pairs. Mail shows airtimes. Channel 04 shows local radar with six selectable forecast hours. | Add scheduled episodes and future property and hiring coverage. |
| L05 | Three music stations, local captions, tuning, volume and sound that follows the cabinet | Personalities, live interruptions and ads, physical knobs, requests, cassette recording, vinyl and turntable. |
| L06 | Deferred to warehouse consideration | A working RC car, camera, ramps, editable courses, ghosts, parts and cat interaction. |
| L07 | Separate watering and plant care. Round 40 adds pot placement, basil harvest and regrowth. | Seeds, cuttings, repotting, hanging pots, grow lights, other crops, seasons and pollinators. |
| L08 | Free play, dribbling, bank shots, free throws, threes, Around the World, trick shots, three ball finishes, evening light and a physical streak board with the saved best. | HORSE against a neighbor and later a friend. |
| L09 | SecondSpin has one daily listing rotating between three used lamps. One physical purchase per company can be boxed, moved and switched. | Other furniture, consoles, collectibles, cameras, instruments, decor and mystery boxes. |
| L10 | Eight shots saved per company, separate fridge and living room wall selections, manual controls, PNG export and restoration of original art. | Move framed pictures into future properties. Physical printing must stay independent of shipping. |
| L11 | All six named solo games, computer and sofa access, save fields for six best scores | Physical console and controller pickup, inserting and collecting cartridges, power control and local multiplayer. |
| L12 | Tide Pool lets players stock an aquarium, arrange four decorations on a 9 by 3 bed, change the substrate, flow and lighting, then feed the school. | A purchasable tank that can be moved and lit in the room, with physical glass and water effects. |
| L13 | Calendar, changing sky, seasons, open window, PC hourly outlook and TV forecast with rain and snow timing. Five telescope views, weekly meteor nights, captions and prints. Player-positioned rail telescope and working weather station with workshop receiver. Quarter-stop sash. | Both clamps start installed on the balcony. The workshop receiver is fixed. |
| L14 | Nine Darts, Six Ball, Chess, Dominoes, Golf Solitaire, Lighthouse Jigsaw, Fan Flight, Bin Shot, House of Cards and High Wire run on screen. | Move the equipment into the apartment, keep unfinished puzzles on the table and throw physical paper in the room. |
| L15 | Pocket Studio offers piano, bass and bell sounds, a 16-step recording loop and live playing. | Physical instruments, persistent recordings, amp controls, rhythm lessons and a late-night neighbor response. |
| L16 | Wildlife, weather and headlines provide a setting | All 12 event interactions N01–N12 below remain open. A headline alone cannot complete an event. |
| L17 | Sparkling juice, chair spin, screen-based paper throws and card stacking, and a fridge magnet for photos. | Verify sound from the next room. Complete the physical interactions and remaining discoveries listed below. |

## Round 31B | Original targets and historical evidence

**December 22, 2026 · Round 31B · I01 delivery plan for the studio director**

Scott asked the Apartment Side Activities contributor to work with the director to deliver the [full reference](ApartmentActivities.md). The director moved I01 to **Planned** in the [milestone register](Milestones-R26.md) and assigned the leads below in the [Round 31B handoff](PlaytestBrief.md). Quality verifies all IDs independently. Assignment does not establish a review. The director owns integration, shared schedules and builds. This contributor owns this page and the isolated Tabby prototype. Preserve [free placement](FreePlacement.md).

**What the player should remember.** I got the radio working, made a grilled cheese and ate half of it on the sofa. The doorbell rang. When I came back, that stray from the court was curled up in my empty pizza box. I took a picture and put it on the fridge. When I moved out, I took the picture with me.

The apartment works from a new company, alone, without a sale. Leave at any moment. No forced needs, productivity rewards, lost trust, daily streaks, forced sleep or business gates. Household purchases respect the existing cash reserve. Preserve work, deliveries and player choices through interruptions. Bring keepsakes and pets to later properties. Playtest each activity individually as it lands.

## First playable evening

1. **Start with the sofa.** Place a side table beside a relocated sofa. Brew the existing espresso. Sit with the mug, sip once, set it down, stand for a delivery, save and reload. Finish the same drink. Repeat with a plate. The original seat path rejected occupied hands. Retest the shared tray with both food and drink.
2. **Give the room a voice.** Keep the three music choices. Tune to local news, switch on the TV and hear one consistent weather story. A forecast leads to a real shower. Watch a different Chip Lab demonstration later. Leave the room, close the door and return. Check captions and muted play.
3. **Give the evening a surprise.** Leave an empty box by the window. Let a familiar cat approach through an open gate and slider. Take a seat. The cat chooses a safe sleeping spot. Move the box, block the route, close the door, then reload. One cat stays grounded and no held parcel, food or tool is lost.
4. **Give the player something to do with the box.** Use another empty carton and a book to make an RC jump. Save a lap, move the furniture and try again. The new route gets its own record. Keep the first route for a rematch. The cat can watch from safety.

Every scene above is a target. 0.21.1 is the last documented solo test at handoff. 0.21.2 was the changing source tree on inspection. “Partial” means some ingredients exist in source. “Open” means the requested loop needs evidence. Neither indicates player acceptance.

## Original activity register and acceptance checks

Use these IDs in I01 and the playtest handoff. Preserve the full reference under each ID, including the smaller features grouped below. The first test describes a playable increment. Keep the row open for its remaining scope.

| ID · activity | Accountable lead | Starting evidence | First player test and remaining scope |
| --- | --- | --- | --- |
| L01 · Tabby | Game Design | Partial · A18, A21, A24. Bowl, pantry, visitor | Earn trust without a meter. Pet, hear purring, see cheek rubs, invite in, adopt and name. Find the cat in a box after reload. Also cover toys, bed, scratching post, safe warm PC case, windowsill, sofa and relocation. See the trust checks below. |
| L02 · Cooking | Game Design | Partial · A17–18. Ramen, apples, juice | Choose egg, vegetables and seasoning for ramen. Flip a sandwich, burn one side, plate it and take bites on the couch. Add eggs and bacon, steak, pancakes, cold sandwiches, pourable drinks, patio burgers, pizza and Chinese delivery. A pizza box becomes a prop after the last slice. |
| L03 · Coffee | Player Experience | Partial · A17. Beans, reservoir and espresso | Vary roast, grind and extraction to change the pour and strength. Steam milk, try latte art, make cappuccino, Americano and iced coffee. Carry, sip, cool, put down and display chosen mugs wherever they fit. |
| L04 · TV | Sound & Narrative | Partial · A20. Local news, forecast and Chip Lab | Follow a scheduled local story from the sofa into another room. News 2, weather/radar 4, tech 6, comedy 8, nature 10, sports 12, late shopping 15, playable trivia 18. Add real company milestones to tech coverage and deepen Chip Lab with distinct demonstrations. |
| L05 · Radio and records | Sound & Narrative | Partial · G17. Three music stations and volume | Add separate local news, voices, weather and fictional ads. Tune and adjust volume on the set. Request a track on the PC, record a labeled mixtape, find it after reload, play it and a purchased record. Preserve existing music choices and use cleared material. |
| L06 · RC racing | Engineering | Deferred to warehouse · placement dependency | Unbox, drive inside and outside, switch between hand controller view and onboard camera. Build ramps, lay checkpoints, race a saved ghost, change body, tires and motor. Recover a stuck car. Reposition the ramp and verify the old lap stays tied to the old course. |
| L07 · Gardening | Game Design | Partial · A16. Individual watering | Root a cutting, sow seeds, repot, hang baskets, place lights and harvest basil for dinner. Include peppers, tomatoes and strawberries, sun and season response, bees, butterflies and hummingbirds. No new obligation for skipped days. Review current plant death separately before changing existing saves. |
| L08 · Basketball | Game Design | Partial · A21. Assisted shots, rebounds and session baskets | Dribble on the move, bank a shot and keep a best mark through reload. Add free throws, threes, Around the World, trick shots, HORSE with a neighbor and later a friend, varied balls and night lighting. Keep free shoot available. |
| L09 · SecondSpin | Engineering | Partial · use the delivery and placement systems | Browse rotating used furniture, vintage electronics, rare consoles, posters, collectibles, cameras, instruments, curious decor and mystery boxes. Buy one ugly lamp. Unbox and place it once despite a simultaneous hardware delivery and reload. |
| L10 · Photography | Player Experience | Open · framed print exists | Adjust focus, zoom and exposure. Photograph a storm, wildlife, the cat, snow, sunset, growing business and first room. Print, frame, pin to fridge, add to an album and recover after a move. A photo print must never claim a shipment label. |
| L11 · Console | Game Design | Open · PC games are separate | Seat a cartridge, power on, play with a controller on the couch and keep scores after swapping. Original games include Turbo County, Deep Descent, Pocket Kingdoms, Neon Outlaw, Bass Lake and Orbital Defense. Collect carts and add local two-player play while keeping every title solo. |
| L12 · Aquarium | Art | Open | Place a tank, arrange substrate, rocks, driftwood and plants. Add different fish, tune lights and filtration, watch schooling from the couch. Move the stand and check contents, glass, reflections, refraction and caustics at night. |
| L13 · Stargazing | Art | Partial · A23. Sky and weather. R49 adds optics, meteor nights and photography. R50 adds rail placement, weather instruments and storm watching through an adjustable sash. | Set up a telescope and weather station. Identify moon, fictional planets and constellations. Hear about a meteor shower, find and photograph it. Follow a storm indoors through a partly open sash. Keep events available again. |
| L14 · Tabletop and throws | Game Design | Open | Leave a puzzle unfinished, relocate its table and resume. Add physics darts, solo chess against the computer, solitaire, dominoes, miniature pool, paper planes, and longest wastebasket throw with a paper ball. |
| L15 · Music | Sound & Narrative | Open | Display a secondhand electric guitar, bass or keyboard. Play notes, learn an original song, adjust the amp, record and replay a performance alongside the radio. A late-night knock is a joke with no penalty. |
| L16 · Neighbors and seasons | Sound & Narrative | Partial · weather, wildlife and headlines | Trigger a story in the world, walk away and come back without a forced task. Cover all twelve incidents below. |
| L17 · Small discoveries | Player Experience | Open · existing props are starting points | Reproduce each of the seventeen details below through ordinary interaction. No tutorial checklist or achievements required to see them. |

## Neighborhood and discovery checks

Each bracketed ID stays open until its own result is recorded. The lead on L16 or L17 owns the corresponding group. Quality checks that skipping each event is harmless.

| Group | What to trigger and verify |
| --- | --- |
| L16 · people | [N01] Greet a new neighbor and keep a small gift. [N02] Shop a yard sale. [N03] Answer a basketball challenge. [N04] Return a misdelivered parcel without touching the company shipment. |
| L16 · outdoors | [N05] Track a squirrel to a hidden, replaceable trinket. [N06] Befriend a crow and find a gift. [N07] Leave footprints in first snow and build a snowman. [N08] Hear a meteor alert and see the actual event. |
| L16 · special nights | [N09] Use a flashlight through a storm outage. [N10] See the surrounding block lose power together. A lighting event cannot erase a test or order. [N11] Decorate and hand out Halloween candy. [N12] Hang lights, decorate a tree and open Christmas parcels. |
| L17 · air and water | [D01] Draw on a fogged window. [D02] Watch condensation form on a cold drink. [D03] Open a fizzy drink. [D04] Fog the mirror with the shower. [D05] Move the fan by the blinds and hear them rattle. [D06] See dust in morning light. |
| L17 · play | [D07] Fly a paper airplane into the desk fan's airflow. [D08] Spin the chair. [D09] Flip a coin. [D10] Skip pebbles through puddles. [D11] Stack a house of cards. |
| L17 · home | [D12] Play with the cat and a laser dot. [D13] Find the cat in an empty pizza box. [D14] Feed birds on the patio. [D15] Attach photos with fridge magnets. [D16] Hear TV from another room. [D17] Discover handwritten notes in used books. |

## L01 · Tabby integration for the director

**State and short playtests.** [TabbyBond.h](Prototype/TabbyBond.h) is an isolated C++20 model. The following are proposed interactions, with behavioral cues in place of a visible trust meter. The existing 38-second outdoor path sets the minimum separation of trust gains. A new visit is also required. Preserve affection animations between gains. No daily reset, consecutive-day rule, food requirement or loss over time.

| State | Test in an isolated company | Expected response and next saved state |
| --- | --- | --- |
| 0 Shy | Stand back on a dry visit. Quietly greet the settled cat with empty hands, or let a previously paid meal finish during a real visit. | A slow blink. Save Familiar. Repeat on the same visit or reload immediately. Stay Familiar. |
| 1 Familiar | On a separate visit, offer an empty hand and let the cat come close for a sniff. A second paid meal can substitute. | It approaches instead of backing off. Save Friendly. Holding a tin, aiming through glass or interrupting the sniff grants no contact. |
| 2 Friendly | Wait for a lean-in. Pet once in reach while the cat is still and not eating. Repeat without feeding. | A cheek rub and purr. Save Guest. Feeding alone cannot cross this step. Sleep a week. Still Guest. |
| 3 Guest | Leave a discarded, empty carton inside. Open only the gate, then also open the slider. Close the slider as the cat reaches the patio. Reopen, let it cross and explicitly offer a home. Cancel once. | Wait when blocked, resume along a clear path, investigate the box. Cancel keeps Guest. Confirm inside while close for Adopted. A blank name defaults to Tabby. |
| 4 Adopted | Rename to Pixel, reload twice, remove the box and move the sofa. Switch companies. Later, move to the garage. | One named cat in the right company, no second adoption, a safe resting place and no duplicated tin. Other companies keep their own pets. Garage verification waits for that location. |

**Save proposal.** At inspection the active file version was 12, distinct from the company simulation format. Coordinate the next free file version with the director. Append these fields to the workshop record in order, outside the financial simulation. The proposal adds 30 bytes, independent of compiler padding.

| Field | Wire data | Validation |
| --- | --- | --- |
| Trust | 1 unsigned byte | 0 through 4 as listed. Shy has the entire default record. |
| LastAdvance | 8-byte double | World elapsed seconds on the last earned trust change. Default -1 only for Shy. Otherwise finite, nonnegative and no later than company time. |
| Name | 21 bytes | Zero until adopted. Then 1–20 ASCII letters, digits, internal spaces, hyphens or apostrophes, including at least one letter. NUL terminator and zero tail. This prototype alphabet is a proposal. Never borrow the company or product field. |

Keep the paid bowl bit separately. Old files get a default Shy record, including companies with food in the bowl. Do not infer the age of a relationship from purchases. Reject malformed new records before replacing live state. Retain the prior backup. Save no path, animation frame, focus target or actor pointer. Reset the transient visitor on company change. Adopted cats need one safe home anchor on reload. A guest can return on the normal route.

1. **Feeding.** In [Neighborhood.cpp](../Source/Vectra/Neighborhood.cpp) keep the existing one-tin debit on successful fill. Emit MealFinished only on the paid full-to-empty edge for a present visitor that actually finished eating. Never award on hover, fill, pose updates, reset, a deferred rain visit or sleep over the whole visit. Keep Visit.Begin stable when late food rewinds the animation. A quiet greeting and hand sniff allow the same progress entirely for free.
2. **Interaction.** In [FirstOrderScreen.cpp](../Source/Vectra/FirstOrderScreen.cpp) distinguish the cat from the bowl. Resolve the remapped use action against the actual current target. Check sight, settled pose, free hands, distance and consent again when contact completes. Preserve automatic courier settlement. The time-skip path currently calls SaveProgress before Neighborhood.Tick. Commit the resolved bowl and bond together before the final save so a reload cannot replay the meal.
3. **Persistence.** Update [CompanySave.h](../Source/Vectra/CompanySave.h), [CompanySave.cpp](../Source/Vectra/CompanySave.cpp), [CompanySession.cpp](../Source/Vectra/CompanySession.cpp) and [CompanySaveCheck.cpp](../Source/Vectra/CompanySaveCheck.cpp) together for archive sizes, equality, reset, restore, capture, legacy migration, truncation and backup recovery. Check paid bowl plus partial card plus an unrelated delivery in each isolated slot.
4. **Physical route.** The [outdoor path](../Source/Vectra/StrayVisit.h) ends at the bowl and returns. NextStop only chooses a destination. Production needs actual path and collision checks at gate and slider, plus reachable furniture anchors from placement. Keep the service path clear. An empty but reserved shipping carton is forbidden. Revalidate the target on each crossing, move, undo or door closure. A blocked cat waits, with no teleport or second actor. Keep the current motion-history reset and check fur trails in motion.
5. **Unreal review.** Extend [NeighborhoodPlayback.cpp](../Source/Vectra/NeighborhoodPlayback.cpp) for the table above, interruption, late feeding, rain deferral, box removal, save migration and company switch. Recheck reduced motion, static on tin pickup, purr positioning, muted cues and collision at walking height with [Audio](AudioFollowThrough.md), [UI](UIFollowThrough.md) and Quality.

### L01 evidence · isolated model only

December 22, 2026. Apartment Side Activities contributor, MSVC x64 C++20, warnings treated as errors. [TabbyBondTest.cpp](Prototype/TabbyBondTest.cpp) passed **1,250 assertions**, including all 128 contact flag combinations, 128 route combinations, unavailable or reserved boxes, optional adoption, cancellation, renaming, repeat contacts, invalid and truncated records, simulated legacy defaults and separate in-memory slots. Two new [company simulations](../Source/Vectra/CompanySimulation.h) ended with identical snapshots except for the two voluntarily consumed tins. Neither charged extra cash. Model SHA-256 prefix 389D0E7EF1EEB17E, test BD1CF1B2B28DEEDD.

From a Visual Studio x64 prompt in VectraReal, create Intermediate\\TabbyTests if needed. Compile and run the isolated model with the commands below.

```bat
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /Fo"Intermediate\TabbyTests\TabbyBondTest.obj" /Fe"Intermediate\TabbyTests\TabbyBondTest.exe" Design\Prototype\TabbyBondTest.cpp
Intermediate\TabbyTests\TabbyBondTest.exe
```

The Round 31B harness modeled record bytes in memory. It did not test a production archive, user save, in-game navigation, rendered animation, audio, multiplayer or packaged build. The current game uses the production Tabby implementation and archive. See L01 above for its remaining scope.

## Evidence and handoff

For each activity record **ID, owner, build, action, observed result, evidence path, reviewer, Scott's response and open work** in the [playtest handoff](PlaytestBrief.md). Keep design, isolated model, integrated build, verified play and player acceptance distinct. Require real play for closure. A test of one variation does not close the group.

- Test on a fresh isolated company and a migrated copy. Interrupt a purchase, move, contact and delivery. Reload twice. Compare cash, pantry, possessions, company jobs and pending deliveries. Ignoring every activity must leave a complete solo route.
- Recheck after moving a parent, rotating an object, canceling, undoing and blocking an approach. Use stable identities and live attachment points. Keep children together and clear the exit. A printed label, work carton or borrowed tool cannot become a toy.
- Repeat with sound muted, reduced motion, keyboard and pointer, in both visual modes. Check real 1080p and 4K views at interaction and walking distance, low preset, wet and dry, including fur, hair, feathers, skin, leaves, grass and water. Use the studio's normal performance, rights, sound and packaging reviews.
- For F09 later, replay with a guest joining or leaving during use. Host keeps one item, payment, cat and score. One player can always continue offline. This pass makes no network claim.
