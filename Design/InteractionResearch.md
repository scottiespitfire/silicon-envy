# From the monitor to the workbench

## Parts Counter 0.6.0 to 0.6.1

**Scott's feedback, paraphrased.** Keep the distinctive floor sounds, vary repeated steps and offer radio choices. Make emails sound natural. Show product pictures and quantities at the retailer, unpack pieces individually and clarify what follows a benchmark. Scott also reported a GPU crash at startup. Follow the [desktop regression checks](../Tests/WorkshopPlaytest.md) first. Record an interrupted launch separately from task completion.

**What the source shows at 5a20bc5.** The [play guide](../README.md) describes three stations plus Off and individual transfers by tapping or holding E. These features still need a listening and handling check. Two decisions can look successful even when the player is unsure.

- **Shopping.** [Maya's link](../Source/Vectra/DeskView.inl) lets players skip Jon's explanation. [Bay Parts](../Source/Vectra/StoreView.inl) explains the chip counts, but the fixed cart enforces eight. A correct checkout alone tells us little about why a 24 GB sample needs six.
- **Production.** The [test screen](../Source/Vectra/TestMonitor.inl) and [mat](../Source/Vectra/LabView.inl) point to the office, alongside optional comparison controls. [Returning to the desk](../Source/Vectra/FirstOrderScreen.cpp) automatically opens Orders once the organizer reaches the bench. Landing there reveals little about the player's intent.

### Proposed five-minute trial

Use five first-time players and two short scenes. Give no control hints. Record missed inputs separately from explanations.

1. Start at the inbox. "Get the parts for a 24 GB sample for Northline. Pause before spending money. What are you buying and how will you use it?" Let them finish checkout. Record the route and whether they distinguish eight purchased chips from six fitted.
2. Start at a completed, unpinned test. "Finish Northline's request as you see fit." Record the first action. Ask afterward, "What was required? What was optional?" Count a deliberate comparison separately from believing another test is required. Look for an unaided return and one approval for ten factory cards.

**Decision rule.** Keep each flow if at least four of five independently explain and complete it. For repeated quantity confusion, pair each capacity with its chip count in the store. For repeated uncertainty after testing, move the office instruction above the comparison controls. Investigate missed inputs separately. These are hypotheses for a small trial. No results yet.

## Earlier Workshop proposal

The controls and tray sequence below describe an earlier design. For current inputs, see the [play guide](../README.md).

**Recommendation for the next Workshop pass.** Let players handle the delivery and decide where it goes. Keep individual part fitting at the bench, where the player can see what each part does. Test how much handling adds value before repeating it across orders.

### What to change

The 0.3 workshop combined the customer order and supplier purchase in a letter. One press at the carton moved a tray to the shelf. The following recommendations informed [The Workstation](../README.md). The current prototype uses a fixed shelf slot and has no free placement preview. Backspace returns to the inbox. Esc backs out of shipment review or toggles Settings.

### Keep the room readable

Show one short action beside the focused object, such as **E · Open carton**. Use the carton lid, occupied shelf and visible tray to show progress. Keep a readable shelf label even when empty. Reserve the full control list for Help.

### Let the player use the PC

1. Approach the monitor and press **E**. Frame its bezel around a sharp, scalable interface. Show a cursor and visible keyboard focus. Suspend walking and mouse look.
2. Open Northline's message in **Mail**. Link directly to the matching kit in **Bay Parts Supply**. Keep the ten-board request visible while shopping. Show the $600 price and $5,400 remaining before purchase. Replace Buy with delivery status after one successful transaction.
3. Support click or arrows and Enter. Escape dismisses the frontmost dialog only. **Tab · Stand up** returns control at the desk. Reopen to the same app and selection with fresh cash and delivery status. A single input must never both close a window and activate something underneath.

Check rendered text body height on PC at 18 px or more at 1080p and 36 px at 4K. Aim for at least 4.5:1 contrast for important, standard-sized text against the actual background.

### Give the box a purpose

Open the carton, lift the fitted tray, then place it on a labeled shelf. Each action takes one tap. Carrying persists while walking. Preview the tray in a valid slot and snap on confirmation. A missed placement keeps it in hand. Let players inspect the contents before taking the tray to the bench.

Keep the existing four installation steps and undo. Offer one transfer for a repeat kit. The ten outsourced boards require no extra unpacking. Save precise rotation and nudging for equipment whose position changes the workspace.

## Evidence and limits

- Vidhi Shah's [Hardspace GDC session summary](https://gdcvault.com/play/1027036/Cutting-Apart-The-Diegetic-Interface) describes combining interface styles to preserve immersion and usability. Only the public abstract was reviewed.
- Microsoft's Xbox guidelines cover [text size](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101), [contrast](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102), [alternatives to prolonged holds and repeated presses](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107) and [predictable focus](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112).
- [Supermarket Simulator's August 2024 patch](https://store.steampowered.com/news/posts/?enddate=1725025716&feed=steam_community_announcements) fixed Escape closing computer apps and a menu opening behind another screen. In [PC Building Simulator](https://steamcommunity.com/app/621060/discussions/0/2449343701676325436/), players wanted persistent specifications and faster repeat shopping.
- [Supermarket Simulator players](https://steamcommunity.com/app/2670630/discussions/0/4289188948008470074/) described throwing boxes toward storage to save trips and proposed optional help for assigned shelves. [Satisfactory players](https://steamcommunity.com/app/526870/discussions/0/4691154959837732983/) described difficulty aligning objects in first person and praised locking and nudging previews.

These selected 2020 and 2024 discussions capture individual experiences on older builds. They cannot establish an ideal number of inputs.

## Three-minute fatigue retest

Use two resettable delivery scenes. Compare placing a loaded tray with shelving each component separately. Alternate which version comes first. Ask players to prepare the bench twice per version. Stop on request. Count deliberate presses separately from missed targets. After each run ask, "How tiring was that, from zero to ten?" Then ask, "Which steps would you keep?" If effort rises on the second run despite accurate inputs, offer grouped placement sooner.
