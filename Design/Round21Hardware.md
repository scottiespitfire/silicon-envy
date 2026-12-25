# Round 21 | The first two gamer builds

**22 December 2026 · Proposal against Identity 0.16.0.** Give new companies two personal referrals before Northline. Keep existing companies on their original campaign, including unfinished orders.

## Prices and progression

Historical US launch prices set the scale. NVIDIA launched the [desktop GTX 1650](https://nvidianews.nvidia.com/news/nvidia-supercharges-record-80-gaming-laptop-models-with-turing-powered-gtx-16-series-gpus) at $149. AMD’s [4 GB RX 6400](https://www.amd.com/en/products/graphics/desktops/radeon/6000-series/amd-radeon-rx-6400.html) drew 53 W from the slot and [launched at $159](https://www.tomshardware.com/reviews/amd-radeon-rx-6400-review-budget-in-almost-every-way). Intel’s [8 GB A580](https://www.intel.com/content/www/us/en/products/sku/227961/intel-arc-a580-graphics/specifications.html) [started at $179](https://www.intel.com/content/www/us/en/newsroom/news/intel-arc-a580-graphics-available-worldwide.html). AMD’s [8 GB RX 7600](https://www.amd.com/en/newsroom/press-releases/2023-5-24-amd-introduces-amd-radeon-rx-7600-graphics-card-f.html) launched at $269. These are historical retail anchors. The following kit costs, scores and contracts are game balance assumptions.

| Customer and goal | Memory layout | Kit | Pickup | Net | Cash from $750 without groceries |
| --- | --- | ---: | ---: | ---: | ---: |
| Gamer with an older PC, no spare power lead | 4 GB, 2 × 2 GB | $105 | $149 | $44 | $794 |
| Friend racing at 1080p, smoother texture streaming | 8 GB, 4 × 2 GB | $135 | $199 | $64 | $858 |
| Maya’s existing three VX 90 jobs | 16 / 24 / 32 GB | $512 / $556 / $600 | $660 / $740 / $770 | $148 / $184 / $170 | $1,006 / $1,190 / $1,360 |

Use $15 PCB, $40 GPU, $12 cooler including thermal materials, $8 shroud and $15 per [16 Gb (2 GB) GDDR6 package](https://semiconductor.samsung.com/dram/gddr/gddr6/). Each order gets a matching board and memory controller. Show only its supported footprints. Keep the larger VX 90 family separate. Unlock the next build on delivery, credit the full offer once at pickup, and offer quick fit only after manual success. Keep Cedar and Drift gated by Maya’s final delivery.

Use one 1080p replay for both starters. Try a texture demand rising from 3 to 6 GB, 60 / 120 W board ratings and 8,400 / 11,200 points. Show the slowest section alongside board watts. The current `BenchmarkTelemetry.h` requests about 9.6 GB after warm-up, hiding the difference. Recalibrate score axes, heat and fan curves for these boards. Keep simulated readings separate from host FPS.

## Market check | December 22, 2026

The [US-facing GTX 1650 tracker](https://www.pcprice.watch/search/GTX1650/US/GPU) reports a global 90-day sold median of $95. The [RX 6600](https://www.pcprice.watch/search/RX6600/US/GPU) shows $227 and [Arc A580](https://gpusold.com/gpu/arc-a580) $178 for used examples. Sample size, generation, condition and performance vary. Memory alone cannot price a GPU. Eli pays a premium for a custom, tested, slot-powered build. Nora's offer sits between the two 8 GB used references. Treat procurement figures as fictional supplier terms. Revisit with current comparable new and refurbished cards before tuning the retail line.

## Protect cash and saves

Work backwards from Maya’s $512 kit. Before checkout reserve the kit plus any shortfall between the following reserve and the guaranteed pickup. After checkout reserve only the shortfall. Apply this in both shopping and history validation.

| Stage | Before checkout | After checkout | After pickup |
| --- | ---: | ---: | ---: |
| 4 GB | $404 | $299 | $448 |
| 8 GB | $448 | $313 | $512 |

**Regression test.** Spend the full $346 allowance. Reload during both deliveries. The lowest balance after the second checkout is $313. One $199 pickup leaves exactly $512. Confirm repeat clicks cannot pay again.

Version the disk format and snapshot separately. Decode disk v3–5 with the original snapshot 6 layout and preserve verified backups. Give fresh slots an explicit campaign and order ID. Keep starter names, finishes and receipts separate from the three VX 90 entries. `CompanySave.cpp` and `CompanySession.cpp` pack three screw counts and three preparation stages into 15 bits. Expanding `BoardCount` in place would overlap fields. Round-trip partial assemblies, scheduled pickups, groceries and live partner jobs under both campaigns.

Drive `PartsCatalog`, `DesignSession`, `FirstOrder` and `CompanySimulation` from the order ID, including opening cash, paid history and quote. Replace fixed 4 GB copy in BenchMotion, Store, Lab and Mail. Check Northline text in the HUD, Desktop, Orders, Relay and receipts. Keep partner references tied to the approved 16 and 32 GB designs.

## Make the work visible

1. Expose the mat guide beside the actual tray. Show a hand aligning each package over stencil-printed solder paste. Use a guided placement head and enclosed, controlled reflow cycle, then cooling and inspection. Hidden ball-grid joints require specialist rework after attachment. [TI assembly flow and rework, pp. 35 and 49](https://www.ti.com/lit/ug/spru811a/spru811a.pdf#page=35).
2. Peel pad films, follow the board’s [memory and voltage-regulator pad map](https://www.ekwb.com/shop/EK-IM/EK-IM-3831109869062.pdf), spread thermal paste on the exposed die, seat the cooler and [tighten opposite corners](https://www.ekwb.com/blog/ek-quantum-vector3-tuf-rtx-5070-ti-5080-water-block-guide/). Connect the fan lead.
3. With the [rig unpowered](https://www.asus.com/us/support/faq/1047391/), seat and secure the card. Connect auxiliary power only on the second starter, then display and power up. Verify detected memory before the [load test](https://www.amd.com/en/resources/support-articles/faqs/DH3-020.html). Show temperature, fan response and stalls.
4. For removal, power down and disconnect first. Clear the rig flag before saving. In `LabView.inl` intercept Undo before `Sim.UndoFit`. Reverse each captive screw with the driver, retain partial counts on reload and require a separate lift at zero. Renew thermal materials after separating the cooler. Preserve soldered parts unless the player requests rework.
