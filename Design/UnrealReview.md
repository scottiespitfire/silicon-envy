# Unreal Engine 5.9 review

## First sale 0.8.0 to 0.9.0 | December 21, 2026

**Title warning.** The live 0.8.0 log reported a non-Nanite virtual shadow map marking queue overflow on frame 5. UE 5.9.0 CL 61469031 sets a 64-thread group in `InstanceCullingLoadBalancer.h:23`. In `VirtualShadowMapBuildPerPageDrawCommands.usf:90–103, 228–400`, instances share 128 job slots across views and mip levels. Eligible rectangles larger than eight pages take a slot. On overflow a thread marks pages directly. This can cost time. A larger physical page pool cannot resize this shader queue. The earlier distance field workaround stays in place.

**Isolation.** Four separate 0.8.0 title runs used the same DX12 offscreen viewport at 3840 × 2160, 100% scale on both axes, a 90 FPS cap and four seconds of game time. Each had a fresh profile, no audio, diagnostics visible, virtual shadow maps on and `r.DFShadowScatterTileCulling=0`. The two monitor runs changed only `CastShadow` on the original monitor component in memory and queried it before the first frame.

| Probe in Saved | First logged marking overflow |
| --- | --- |
| VSM-Area-71a3rm8u | Frame 5 |
| VSM-Receiver-wlct9jnv, local receiver masks enabled | Frame 4 |
| VSM-Monitor-9da4n0ky, monitor casting off | None through frame 280 |
| VSM-MonitorOn-cpdn33cr, monitor casting on | Frame 4 |

The largest individual footprints belonged to courtyard meshes. That ranking measures summed area per instance. It cannot identify which thread group exceeded its job count. The monitor comparison isolated a contributor without changing the yard. UE's `ProceduralMeshComponent.cpp:331–367, 865–874` submits one mesh per visible section with shared component bounds. The old desktop added 17 wallpaper and icon sections to eight hardware sections, repeating shadow work for the same screen.

**0.9.0 change.** In `WorkshopMonitor.cpp` only the desktop artwork now uses a separate component with casting off. The glass, housing, peripherals and cables still cast shadows. Lighting, floor, shadow quality and project settings are unchanged. The rebuilt title ran six seconds in a fresh profile (VSM-09-hkplh7ey). The log confirms 3840 x 2160, both scale factors at 100%, virtual shadow maps on, and no marking overflow through frame 390 with screen messages enabled. The 4K walkthrough, two order variants, apartment route, separate save and reload boots, monitor comparisons and staged parcel test also logged no overflow. The offscreen runs do not settle the earlier device removal or guarantee a clean visible desktop session. Check the desktop during approach and the chair, keyboard and screen shadows after a turn.

### First world-space display trial

The UE 5.9 build includes UMG as a private module. The `glass` test enables `-VectraWidgetPilot`, a passive `UWidgetComponent` backed by a custom Slate leaf. The default on-foot renderer still projects triangles onto the glass. Both consume `FBenchFace` and `ReadBenchmark`. The pilot draws in a 320 by 180 logical area at 4.5 render pixels per local unit for a measured 1440 by 810 target. It skips empty handoffs and disables collision, shadow casting and hit tests. During a run, redraws are requested at data changes and capped at 15 Hz. A final readout uses a zero delay. Focused keyboard and pointer controls still use Canvas. The screen has no focus or duplicate input handlers.

**Engine verification.** In the installed UE 5.9 source, `WidgetComponent.h` marks `RequestRedraw` deprecated in favor of `RequestRenderUpdate`. The renderer computes target size from the component's draw size and effective pixel density. Set and verify both using the [widget component API](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/UMG/UWidgetComponent). A viewport DPI curve cannot add detail to an existing texture. `TextureRenderTarget2D.cpp` defaults automatic mip generation to false. The game uses fixed exposure. A fixed brightness multiplier, disabling mips or setting one global DPI curve cannot establish legibility by themselves.

**Monitor measurements, 0.9.0.** A paired check used the same 24 GB test in offscreen DX12 at 3840 x 2160, both render scales at 100%, with sound and screenshots off. These are Development Editor captures on one computer. Each mode ran only once. Values below are milliseconds.

| On-foot display | Frames | Seconds | Median frame | p95 frame | Worst frame | Median GPU | p95 GPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Existing display | 735 | 12.36 | 16.80 | 17.99 | 65.32 | 16.27 | 17.22 |
| Passive widget | 755 | 12.34 | 16.50 | 17.60 | 22.73 | 15.91 | 16.84 |

The small difference is inconclusive. Both p95 readings exceed a 16.67 ms frame budget. Reproduce the outlier in repeated runs before attributing it to a renderer. Retain the opt-in flag. Run the paired check with the Python launcher using monitorprofile and glassprofile with --workspace --uhd.

**Next decision.** An interactive pilot would need one tested hit path, camera-transition gating, release on focus loss, single Escape handling and pointer checks on a packaged build. Future co-op needs explicit replicated ownership, validation and station locks. Local HUD and server-only GameMode data cannot implement that by themselves. Keep older studies below as historical evidence only.

## Apartment 0.7.0 | December 21, 2026

The 18:41 native 3840 x 2160 walk profile used the UE 5.9 Development Editor in offscreen DX12 game mode. Both scale factors were 100%, with screenshots, VSync and audio off. The 83.01 s CSV interval includes shopping, delivery, a shortened test, dispatch and payment. The subsequent balcony trip ran outside the measured window. The script passed. Treat these figures as one local run, unsuitable for a minimum specification or a shipping performance promise.

| Metric | Median | 95th percentile | 99th percentile | Maximum |
| --- | --- | --- | --- | --- |
| Frame | 13.68 ms | 16.10 ms | 17.10 ms | 26.31 ms |
| Game thread | 1.55 ms | 2.08 ms | 2.36 ms | 23.26 ms |
| Render thread | 13.69 ms | 16.09 ms | 17.08 ms | 18.59 ms |
| GPU | 13.22 ms | 15.54 ms | 16.36 ms | 17.92 ms |

Of 6,016 frames, 148 took longer than 16.67 ms. Mean throughput was 72.5 frames per second. Inspect the slow frames at 30.29 s, 59.11 s and 60.19 s before prioritizing CPU changes. The current scene normally spends most of its frame budget on rendering.

**Open risk.** The 4K walk profile logged one non-Nanite virtual shadow map marking queue overflow warning at frame 8. The same warning appeared in an older profile. The installed shader handles excess work through an alternate path. The engine warns of possible performance impact. No new device removal appeared during these tests. This diagnostic does not identify the cause of the earlier distance-field crash. Keep the existing workaround. Profile the large exterior meshes and small shadow casters separately before changing quality settings. Recheck the lamp, terrace and moving sash, especially on a visible desktop with sound.

## Parts Counter 0.6.0 GPU incident · December 21, 2026

**Observed.** During native 3840 × 2160 borderless startup on an RTX 5080 with driver 621.47, DirectX 12 reported `DXGI_ERROR_DEVICE_HUNG` at frame 72. The graphics queue was culling mesh distance fields for a light at frame 69. Aftermath reported a GPU read page fault and one active pixel shader, `ShadowObjectCullPS`. Local memory use was 4,492 MB against a 15,209 MB budget. The log could not identify the invalid resource or establish the underlying cause.

**Engineering review.** In the installed renderer's `DistanceFieldShadowing.cpp`, line 549 binds that shader. The guard at line 680 controls both scatter calls at lines 713 and 747. Setting `r.DFShadowScatterTileCulling=0` in the project's `[SystemSettings]` selects the directional tiled compute path at lines 821–831. Both mesh and heightfield scatter calls are skipped. Distance field shadows, Lumen and virtual shadow maps stay enabled. The shared compute culling stage can still appear in diagnostics.

**Acceptance checks.** Confirm the live console value is zero. Test three fresh starts through the desktop shortcut, each past the original failure point. Walk to the bench and back, inspecting the office and yard for missing shadows or flicker. Compare warm 4K frame times with the earlier route. Record offscreen and visible results separately. A repeat device fault reopens the investigation, even if the same shader is absent. This review verifies the code path only.

**Director verification.** The first desktop diagnostic stopped producing log output during SDK detection and the harness timed out before any game frames. A visible retry used the same 3840 x 2160 borderless viewport and 90 FPS cap with isolated project caches, unattended mode and a timed exit. Unreal confirmed the setting was zero at runtime, rendered for 22 seconds and exited cleanly. The final 0.6.1 walk, order, alternate order and render checks verified the live value at native 4K offscreen. The original desktop shortcut still requires observation with normal caches, user preferences and audio.

**Single-run comparison.** The previous 4K walk measured 4,944 frames in 63.04 s with 15.21 ms p95 frame time and 31 frames above 16.67 ms. The 0.6.1 walk measured 4,901 frames in 63.05 s with 15.52 ms p95 and 59 frames above 16.67 ms. Maximum frame time rose from 27.35 ms to 36.35 ms, near unpacking. Investigate the outlier in repeated runs before attributing it to a particular change. Both DX12 runs were offscreen in the Development Editor without sound or screenshots.

## First Delivery 0.3.0 · Historical review

## 1. Isolate the office shadow

**Observed.** The broad office point light at (-196, -18, 171) in `WorkshopRooms.cpp` now uses a 4 cm source radius. Comparing `Saved/FirstDeliveryComparison/Chair.png` (12 cm) with `Saved/WalkProfile/Saved/Chair.png` (4 cm), the chair casts a narrower, cleaner shadow on the cream wall and a sharper armrest shadow on the floor. A little texture remains along the wall shadow's edge. Keep 4 cm for the next playtest. These frames were captured 0.25 seconds after the turn and cannot establish stability in motion.

**Leading hypothesis.** The smaller source reduced the area where sampling noise is visible. The desk lamp in `FirstOffice.cpp` already had its own 4 cm radius. The walk log reports virtual shadow maps and eight local shadow rays. [Epic's shadow guidance](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine) identifies limited sampling as a source of noise along soft edges. Temporal settling after the abrupt turn is another possibility.

**Proposed A/B test.** Keep the shipping configuration unchanged during diagnosis.

1. Match the `WorkshopPlayback.cpp` chair pose at 28.33 seconds. Use office-relative eye (-165, -32, 165), yaw -44 degrees and pitch -35 degrees. Hold this view for three seconds at 1600 x 900 and 45 fps in a separate diagnostic run.
2. Compare A at the original 12 cm with B at the current 4 cm. Change only that office light's source radius. Keep framing, intensity and shadow quality fixed. Repeat the same turn three times per variant.
3. Compare the first quarter-second with the last 45 frames. Measure each pixel's temporal standard deviation in brightness in the wall patch x 627-680, y 280-355, then average over that patch. Check the lit wall at x 430-483 for unrelated noise.
4. **Proposed acceptance.** If A shows persistent noise, target at least 30% less variation in B, with visible caster contact and no distracting hard edge. If grain clears while stationary, compare a smooth turn with the scripted snap before changing the lighting. Investigate floor or blind shimmer independently.

## 2. Preserve the current frame budget

The first two December 21 runs predate the 4 cm office light adjustment. The last two include the change and a revised payment preview. All scripts passed on the RTX 5080, DX12 Development Editor in game mode, offscreen at 1920 x 1080 and 100% scale, uncapped without audio or screenshot readbacks.

| Route and CSV time | Frames | Frame p95 | GPU p95 | Worst frame | Over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Walk at 14:31:51 | 6,611 | 5.43 ms | 4.81 ms | 9.82 ms | 0 |
| Order at 14:32:32 | 5,102 | 5.81 ms | 5.14 ms | 10.08 ms | 0 |
| Walk at 14:35:40 | 6,752 | 5.27 ms | 4.72 ms | 9.97 ms | 0 |
| Order at 14:36:21 | 5,482 | 5.31 ms | 4.76 ms | 10.52 ms | 0 |

The final pair covered 53 seconds. These short captures support a regression check. They do not establish a performance gain.

Increasing local shadow rays globally could raise costs across multiple rooms. Compare three warmed runs each of `walkprofile` and `profile` separately from image capture. Flag a median p95 GPU increase above 0.5 ms on either route. These measurements exclude startup and leave performance on slower hardware open.

## 3. Prove one save across a restart

Engineering can map the versioned fields from `FCompanySimulation::Snapshot()` into a [USaveGame object](https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine). Include the board catalog version and validate array lengths before calling `Restore()`. Serialize fields individually. Let the game mode restore the company before enabling input, then rebuild the visible props. Start at a safe office pose for this test.

Use an isolated test slot. After a 24 GB shipment, wait for successful save completion, exit, relaunch and confirm $7,280, the displayed 20,160-point board and rejection of a duplicate shipment. Repeat with the kit in hand and a test in progress as separate cases. A corrupt or incompatible slot must leave the running company intact. This is a proposed integration test. The current model supports in-memory snapshots only.
