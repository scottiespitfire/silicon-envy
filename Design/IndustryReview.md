# Silicon Envy | From one customer to a computing company

## December 21, 2026 | Round 11 hardware and business review

**Recommendation.** Give the player ownership of the finished card, its cooling and the proof it works. Circuit Supply can provide the assembled board electronics and a fictional carrier for removable GPU and memory packages. Maya buys one engineering sample per order. Make that distinction visible on the supplier schematic and use the same names on the bench. All prices, hardware specifications and acceptance thresholds here are game design assumptions.

### The work at home

1. **Inspect and populate the carrier.** Match the orientation dot on each package to its socket, then close the retainer. The first job uses four 4 GB packages. Draw a visible socket lip so it is clear why they lift out. [Micron's graphics memory FAQ](https://www.micron.com/sales-support/sales/faqs) describes soldered graphics memory and GDDR6 ball grid array packages. Real card layouts also depend on board routing and controller support. The VX 90's interchangeable configurations are fictional.
2. **Leave production soldering to the board partner.** Reflow follows a controlled temperature profile. Hidden joints can warrant X-ray inspection. Rework may use directed hot gas, controlled preheating and alignment equipment, as [Texas Instruments explains in sections 6.6–6.11](https://www.ti.com/lit/an/snoa021c/snoa021c.pdf). Skip a handheld heat gun at the apartment bench. A later R&D job could ask the player to review an inspection image and decide whether to return a defective batch.
3. **Mount the cooler.** Show the factory-applied paste contacting the processor and pre-cut pads touching populated memory and power components. Give the player a liner to peel and an opportunity to spot a misaligned pad. Once seated, bring the screwdriver from its real resting place to four accessible fasteners and tighten opposite corners in sequence. One guided action can animate the pattern. Connect the fan lead before powering the rig. [EK's thermal interface diagram](https://www.ekwb.com/shop/EK-IM/EK-IM-3831109869413.pdf) and [mounting guide](https://www.ekwb.com/shop/EK-IM/EK-IM-3831109805268.pdf) illustrate GPU water-block examples. The four fasteners, pad layout and air cooler in our kit are model-specific design choices. Avoid universal torque values.
4. **Prove the buyer's use case.** Keep the short demo test for Maya. Open the test computer independently to inspect completed runs by order and configuration. A later test could check detected capacity, memory errors, fan speed and temperatures, then compare the worst and best repeat of a fixed scene. Give a specific remedy such as checking the fan connection, followed by a free retest. Preserve history but require a new pass after a material change. [OCCT](https://www.ocbase.com/personal-features) separates VRAM checks from 3D load tests. [UL's stress test](https://support.benchmarks.ul.com/support/solutions/articles/44002134931) compares repeated loops. A single short score cannot establish long-term reliability or production yield.

### Check the cash before promising the next job

Round 11 target terms, checked against `PartsCatalog.h`, `DesignSession.h`, `FirstOrder.h` and `CompanySimulation.h`. The $750 opening balance buys the first job with $238 left for contingencies. Each job buys exactly its required memory. Pickup settles the sample once. The delivery review should explain the result and unlock the next request without paying again.

| Maya's sample | Minimum score | Kit | Cash after buying | Payment | Contribution | Closing cash |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 16 GB | 18,000 | $512 | $238 | $660 | $148 | $898 |
| 24 GB | 20,000 | $556 | $342 | $740 | $184 | $1,082 |
| 32 GB | 21,000 | $600 | $482 | $770 | $170 | $1,252 |

For the last step, two extra chips cost $44 and add $30 in revenue. Maya needs the capacity, which explains why this order earns $14 less. Show the buyer's requirement next to the margin.

**Proposed follow-on work.** Cedar College needs two 16 GB cards. Their combined 680 W fits a 700 W **board-only** limit. Host draw and power supply losses are separate. Drift Animation needs two 32 GB cards. The $976 and $1,140 partner quotes respectively include $25 per card for final functional inspection. The partner retains responsibility for solder quality. Keep these quotes distinct from apartment retail kit prices.

The proposed $300 secondhand garage rack reuses the test host. Give it two labeled bays, clear airflow and one active test at a time. Visible test logs make the $25 saving per card credible. It takes **12 cards** to recover the rack cost before owner time, failed units, rent or electricity. From $1,252 the rack leaves $952. Cedar then needs $926, leaving just $26 until pickup. Drift needs $1,090, a $138 shortfall. Preview that constraint before buying. Completing Cedar first or continuing partner inspection keeps both paths playable.

**Future product decision.** Two existing 24 GB boards at 360 W each miss Cedar's proposed 700 W limit by 20 W. Compare a reduced-power profile at 345 W each with a new family at 330 W each. Both must pass the same sustained workload. If both qualify, an extra $35 contribution per card recovers a $220 pilot on the fourth pair. If the buyer needs more performance than the tuned board can sustain, show that reason before asking the player to fund R&D. Keep model names provisional.

The [campaign](StoryArc.md) and [progression plan](Progression.md) own future jobs. These recommendations distinguish proposed mechanics from the historical pilots below.

## Earlier pilot assumptions

**0.8.0 through 0.10.0** used one VX 90 sold directly to Maya Ortiz at Northline Retail from a $600 kit with eight 4 GB chips. At collection she paid $660 below 20,000 points, $740 from 20,000 through 20,999 and $770 from 21,000, with no factory charge or refund for spares.

**December 21, 2026 | Round 07A.** Northline is the playable pilot. The [campaign](StoryArc.md) proposes a garage after the apartment and commercial premises later. All game numbers are fictional.

## Northline | Apartment pilot, 0.7.0

Maya orders ten VX 90 cards from the player's business. Circuit Supply sells parts for one prototype. A manufacturing partner receives that sample and supplies ten matching cards to Northline. The player owns the design and the customer relationship.

The $92 board, $254 GPU, eight $22 chips, $46 heatsink and $32 shroud cost $600 once. Unpack memory as a tray and fit its chips individually. This fictional fixture lets one kit test three layouts. Production cards use factory soldering. Four, two or zero spare chips stay home after a 16, 24 or 32 GB shipment. They earn no resale credit.

One completed benchmark qualifies a design. Lifting the card locks the physical sample regardless of any pinned test. The player packs it, prints and attaches a label, stages the box at the door and schedules pickup. Collection triggers manufacturing cost and buyer payment once, compressing production and delivery into one event.

With 24 GB, the $5,400 left after checkout covers $4,820 in manufacturing costs with $580 to spare. Northline pays $6,700. Closing cash is $7,280 and net profit is $1,280. At 32 GB only $140 remains before payment. The last two chips cost $44 per production card for $30 extra revenue. The [private estimate](Progression.md) is informational. Players can spend only cash.

Source review covers PartsCatalog.h, StoreView.inl, DeskView.inl, DesignSession.h and CompanySimulation.h.

## What the founders actually did

Jensen Huang worked at [AMD and LSI Logic](https://blogs.nvidia.com/blog/author/jen-hsun-huang/page/2/) before founding NVIDIA with Chris Malachowsky and Curtis Priem on [April 5, 1993](https://www.nvidia.com/en-us/about-nvidia/corporate-timeline/). Their [diner discussions](https://blogs.nvidia.com/blog/nvidia-dennys-trillion/) concerned designing a PC graphics chip. Our fictional founder starts by finishing cards.

- [1995 NV1 and Sega](https://www.nvidia.com/content/timeline/time_95.html) preceded [1997 RIVA 128 and PC maker deals](https://www.nvidia.com/content/timeline/time_97.html). [Huang recalled in May 2023](https://blogs.nvidia.com/blog/huang-ntu-commencement/) how exiting a console contract threatened the company. Let players renegotiate a bad deal.
- [GeForce and workstation Quadro](https://www.nvidia.com/content/timeline/time_99.html) launched in 1999. [CUDA in 2006 and AlexNet in 2012](https://www.nvidia.com/en-us/about-nvidia/corporate-timeline/) widened the audience. Keep serving gamers while funding developer tools.
- [DGX-1, April 2016](https://nvidianews.nvidia.com/news/nvidia-launches-world-s-first-deep-learning-supercomputer) combined hardware and software. [Mellanox, April 2020](https://nvidianews.nvidia.com/news/nvidia-completes-acquisition-of-mellanox-creating-major-force-driving-next-gen-data-centers) added networking expertise.

## Kit's first card | Proposed

The standalone rules prototype gives this neighborhood job a $300 budget. It does not replace the apartment pilot's $6,000 opening balance. At home, seat the $180 supplier-built 8 GB, 140 W board with soldered GPU and memory. Check pre-applied pads, mount the cooler and connect the fan. Repeat the same race at a fixed meter position. Kit pays $265 for smooth, cool operation. The quiet cooler on its quiet preset earns $40 extra. Retuning requires a free retest.

| Cooler | Parts paid | Job budget before pickup | Kit pays on acceptance | Job balance after pickup | Contribution |
| --- | ---: | ---: | ---: | ---: | ---: |
| Standard | $200 | $100 | $265 | $365 | $65 |
| Quiet | $230 | $70 | $305 | $375 | $75 |

Excludes the optional deposit, owner labor, tax, rent and returns. A standard build can reserve another board for $80, leaving $20 today, $285 after pickup and $100 due next time.

**Price check.** NVIDIA's [May 19, 2025 US launch](https://www.nvidia.com/en-us/geforce/news/rtx-5060-out-now/) started at $299 for a complete [8 GB, 145 W card](https://www.nvidia.com/en-us/geforce/graphics-cards/50-series/rtx-5060-family/). Compare offers against three dated retail observations matched by region, tax basis, condition and cooling. Use the median. Validate parts separately with quantity-specific supplier quotes. Flag unverified costs.

## Garage | Proposed investment

An optional $1,200 garage setup lets players inspect batches themselves. The partner continues production and reduces the bill by $25 per card. That covers the setup after 48 cards before labor, rent or rework. A player who keeps outsourced inspection has more cash for a large order today. Compare [Cedar and Drift](Progression.md) before spending.

## Recurring review

Story defines the customer's need. Industry checks supply, sample versus production, acceptance, warranty owner, minimum cash and margin after rework. Who pays if the batch fails?

| Tier | Review before expanding |
| --- | --- |
| Apartment | Verify one sample, distinguish it from the production batch and preview the lowest cash balance. |
| Garage | Compare local inspection savings with setup costs, labor and cash needed for the next order. |
| Repeat customers | Track returns. Approve tests before delegating. Can margins cover wages? |
| Commercial premises | Budget rent and outsourced batches. Clarify board versus system power limits. |
| Board design | Test custom boards and cooling under load. Budget setup, failures and spares. |
| Chip design | Fund drivers and redesigns. Contract wafer fabrication, chip packaging and testing separately from board assembly. |
| Enterprise | Validate power, cooling, throughput and recovery with system partners. Price spares and service. Customers own the sites. |

**Production evidence.** [NVIDIA FY2026 filing](https://www.sec.gov/Archives/edgar/data/1045810/000104581026000021/nvda-20260125.htm) covers outsourced manufacturing and capacity risks. [Board partners](https://www.nvidia.com/en-us/support/warranty/) service their products. [ASUS](https://rog.asus.com/uk/articles/the-rog-matrix-geforce-rtx-5090-celebrates-30-years-of-gaming-innovation/) describes automated soldering. [MacroFab](https://www.macrofab.com/blog/schematics-to-reality-innovate-with-custom-pcbs-at-macrofab) offers single-board prototypes. GPU supply terms remain fictional. All sources checked December 21, 2026.

## Proposed follow-up

Let Maya acknowledge delivery and offer an introduction to Cedar. Carry forward the receipt, test results, spare chips and cash. Confirm who handles defects before offering repeat work.
