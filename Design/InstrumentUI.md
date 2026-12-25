# Relay interface guide

> **0.8.0 replaces the ten-card example below** with one 24 GB card that scores 20,160 points and uses six of the $600 kit’s eight chips. Market shows $6,070 after testing and $6,105 after booking while cash stays at $5,400, then both reach $6,140 when Maya pays $740 at collection.

## Home computer | Apartment 0.7.0

Press **E** at the living room PC. The desktop opens on a mountain lake, with four labeled shortcuts, a taskbar and a clock. Click an icon or use its number from the desktop. In an app, use the taskbar or **Left / Right** to switch apps. **Home**, the Desktop button and the window's close control return to the wallpaper. **Esc** stands up.

| Desktop shortcut | What the player can do |
| --- | --- |
| **1** Mail | Open Maya's notification or select a message with **Up / Down** and **Enter**. **Backspace** returns to the inbox. Maya gives the price thresholds, Jon links to Circuit Supply and Ren explains deliveries. Reading mail is optional. |
| **2** Browser | In Circuit Supply, click **+ / −** or use **1–5** to add one part. **Shift** with a number fills that line. **Up / Down** selects a line without adding anything. **Backspace** removes one. **B** or **Place order** buys the complete $600 list. Reopening the store shows the paid receipt. |
| **3** Orders | Check delivery, assembly and test progress. After testing, compare projected proceeds with factory and prototype costs. Printing a label and booking pickup become available as the physical parcel moves. **N** on the paid receipt resets the pilot, including cash, mail, tests and inventory. |
| **4** Market | Follow the simulated private company estimate. The chart steps only when the valuation changes. Spendable cash stays visible in the header. The pickup countdown follows the player across apps. |

For a 24 GB order, buying the parts exchanges $600 of cash for $600 of inventory. The estimate stays at $6,000. A completed test adds half the projected $1,280 profit, bringing it to $6,640. Booking pickup raises the share to 75%, reaching $6,960. At collection cash and value both reach $7,280. The estimate represents a private business with no publicly traded shares.

## The decision at the bench

Northline buys ten boards. The home PC shows the money. The bedroom mat shows the next physical step. The test monitor explains the result. Each extra 8 GB costs $44 per factory card. Northline's last price increase is only $30, so choosing 32 GB over 24 GB costs $140 in profit across the ten cards.

| VX 90 | Chips | Score | Offer each | Factory cost each | Gross on ten | Net after kit |
| --- | --- | --- | --- | --- | --- | --- |
| 16 GB | 4 | 18,450 | $600 | $438 | $1,620 | $1,020 |
| 24 GB | 6 | 20,160 | $670 | $482 | $1,880 | $1,280 |
| 32 GB | 8 | 21,010 | $700 | $526 | $1,740 | $1,140 |

These are game balance values. One $600 shopping list supplies a reusable prototype. Each tested layout remembers its result for the session. **M** optionally pins a reference trace. The player can finish the order after a single test.

## Visual rules

- Use Relay's three diagonal strokes on the Desktop button. Use a graphite reading surface on both computers and Settings. Give individual email senders an accent color, initials, a time stamp and a readable preview. Use lighter product backgrounds so the parts stay visible.
- Pull the bright green, graphite, panel gray, divider and secondary type from WorkshopPalette.h. Reserve the brightest fill for the main action or selected item. Use dark text over it. Pair status colors with labels or symbols.
- Use the proportional face for instructions and the monospaced face for measurements. Keep values aligned and show units on the plot and in the trace list. The two computers share a 16 by 9 display rectangle framed by the physical bezel.
- Leave room for the object the player is handling. The next footprint, fitted chip count and selected design should all be visible without covering the board. Keep the permanent settings controls off the walking view.
- Keep the player's feet where they stopped. Move the camera between the card and the screen on the same bench. Return to the room with Escape. A second Escape on foot opens Settings. Reduce camera motion makes the transitions immediate.

## Shopping and handoff

Five packages hold twelve parts. One tray contains all eight memory chips. The player can hold **E** to unpack the carton, carry the organizer to the mat and fit individual chips there. Keep the same part names and counts in the browser, carton and organizer.

1. **At the mat** use **F** to connect the complete card, then **Space** to test. **E** while seated toggles layers. After the result, **Esc** stands up. Facing the mat, **R** returns to editing and **E** locks the design and lifts the single card.
2. **At the desk** press **E** at the open box to pack the sample. In Orders, click **Print label** or press **P**. Stand and press **E** at the box or printer to attach the label and pick up the parcel.
3. **At the front door** press **E** to stage the parcel. Return to Orders and choose **Schedule pickup** or **S**. Six seconds later the courier collects the sample. The manufacturer supplies all ten cards and the contract settles. The desktop then points to the receipt even if the player skipped Mail.

## Research applied

| Reference | Decision in Relay |
| --- | --- |
| [NVIDIA App statistics](https://www.nvidia.com/en-my/geforce/news/nvidia-app-global-dlss-overrides-rtx-40-series-smooth-motion/) | Keep seven compact readings visible while the player chooses which one to expand. Include frame rate, load and temperature alongside power, clocks, fan speed and memory. |
| [UL Solutions on 3DMark results](https://support.benchmarks.ul.com/support/solutions/articles/44002126271-benchmark-result-screen) | Leave the chart visible after completion. Selecting a row changes the main chart. Hovering over a finished run samples every measurement at the same time. |
| [IBM Carbon on time-series axes](https://www.carbondesignsystem.com/building-blocks/data-visualization/axes-and-labels) | Keep two-second tick spacing from the start. Preserve the same vertical scale per channel across all boards. Draw the pinned sample as a pale dashed line, with its own value and memory capacity. |

## Workload and review

The workload uses a two-second warm-up, eight seconds of simulated graphics activity, and two seconds at peak load. The player can watch the board power trend while standing. A still pointer cannot pause the live readouts. On a finished test, a cursor over a dip reveals changes in power, utilization, frame rate and memory demand. A pinned trace stops at the same timestamp as a live test.

The game generates repeatable curves from the selected board and elapsed time. It never queries the player's system to score a prototype. Temperature and fan speed lag the change in load. Texture demand near 7.5 seconds stresses the smaller card. The pilot uses authored scores and simplified 4 GB packages. Actual soldering, separate cable handling and a rendered 3D benchmark scene are outside this prototype.

See [the playtest](../Tests/WorkshopPlaytest.md) for the desk, assembly and shipment checks. Capture an in-room view as well as a seated view when changing the monitor or camera. Check at native 4K and 1080p, with no desktop scaling assumption.

## Proposed garage trial | Why is slot four idle?

This future [Cedar College trial](Progression.md) uses Scott's feedback on Data Center Tycoon. Let the player walk from a quote to a machine, investigate a bottleneck and decide whether the upgrade pays for itself. The apartment pilot ends before this trial.

1. **At home**, open Cedar's request for twelve 16 GB cards in Orders. Compare outsourced inspection with a $1,200 garage setup that saves $25 per card. Offer a free rack trial before either choice spends cash. Send two saved test profiles to the garage simulator. The original sample stays with the manufacturer.
2. **At the rack**, slide the exhaust hood into place by dragging it or pressing **E**. Load four simulated 24 GB cards. Show two labeled readings for the requested load. Power has 60 W spare at 1,440 of 1,500 W. Cooling is 40 W short at 1,440 of 1,400 W. Keep three slots active and mark the fourth with a pause symbol and **Cooling limit**. Use the same slot numbers on the physical rack and PC.
3. **Recover without a purchase.** At the rack, select Cedar's 16 GB profile. Four cards draw 1,360 W, leaving 40 W of cooling capacity. Slot four starts. During the 12-second test, read Cedar's repeat commitment or skip to the result. Save both observations for later cooling research.
4. **Back in Orders**, compare the lowest cash balance and closing cash for one or five batches. Four batches repay the setup. Let players revise the quote or leave without spending. Show exactly what the equipment changes on the next job.

**Acceptance check.** Run the trial once with mouse input and once with keyboard only, muted and in grayscale. Can the player identify cooling as the constraint, restore the fourth slot and explain why the garage pays off on the fifth batch? Returning to the PC midway should preserve the running test and quote. No purchase should occur during diagnosis.
