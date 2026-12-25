# Realism coverage | Round 28

**Round 31B follow-up.** Use the [graphics handoff and integration checks](RealismFollowThrough.md) alongside this historical snapshot. It covers the movable tops, visual progression, the separate renderer lab and the remaining proof for the full directive.

The initial observations below informed a second revision. The updated 4K rear-window view now includes short blades, clover and daisies. The new 4K cable view shows exposed forearm, hairs, glove and plug. The 1080p life test shows pouring, boil, rain and changing skies. Remaining gaps include angular close leaves, repeated exterior surfaces, fur grooming, wrist and facial deformation and full physical fluids. See [the revision record](RealismReview.md).

The eye-height apartment and the assembly close-up are the first acceptance views. Preserve the desk silhouette, email cue, readable contacts, fan emblems and shadows. Prioritize material scale on the cupboards, leaf silhouettes near the rail and the contact between plants and soil.

## Reproduce the register

Run `python -I -B Tools/Materials/AuditArt.py` from VectraReal to regenerate [ArtInventory.csv](ArtInventory.csv). Add `--check` for a comparison without writing. Review changed files before accepting a new snapshot. Unknown Content assets require classification. The local M_Envy package contains both atlas names and the current Envy.ush shader text. The script checks those bytes and compares both PCM bank hashes with [AudioAssets.csv](AudioAssets.csv).

The Round 28 snapshot covers 254 files including all 40 in Content with three placeholders and all 138 in Source. It includes the Windows icon, packaging settings, original concept references, Blender and material tools, available local scan inputs, import atlases and the Milo study. The register records each path, byte count and SHA-256. Local caches under Saved are optional and can change the comparison on a clean checkout. Private audio sources, captures, temporary files, build outputs and installed engine packages stay outside this register.

Filter **Bindings** to locate C++ construction, assignment, forwarded finish and setup calls. **Parameters** lists named material controls. **Refs** identifies explicit asset and include paths. This source scan cannot resolve every helper, conditional, live instance or engine default. Repeated procedural components share a source file hash. The register counts files and call sites, not visible meshes or draw calls. Package dependencies, compiled shader permutations, texture residency and final rights clearance remain separate checks.

## Material paths

| Surface | Evidence and use | Remaining validation |
| --- | --- | --- |
| Main opaque surface | VectraLab.cpp selects M_Envy and passes it into the room, furniture, equipment, kitchen, yard, court, shipping and hardware builders. BasicShapeMaterial is the engine fallback. | Check packaged startup for missing shaders or a silent fallback. |
| T_EnvyHome | Slots 0–3 hold table wood, plaster, denim and concrete. T_EnvyWorks slots 4–7 hold bark, asphalt, metal and satin derived from the same metal source. | Both 4096-square atlases contain four 2048-square tiles. Check mip seams, alignment and scale on moving cupboard fronts. |
| Surface response | BuildEnvy.py and Envy.ush combine tint, normal XY, relative brightness, cavity and roughness. Metalness and emission come from controls. FirstOrderScreen.cpp applies DetailTier to matching first-slot instances. | Height contributes cavity. AO is an approximation. Dedicated displacement, coating, anisotropy, subsurface profiles, handling marks and a per-slot progression audit remain open. |
| Overrides | YardTree.cpp selects bark 4 and plant detail 8. WorkshopYard.cpp selects asphalt 5. YardWildlife.h selects fur 9 and feathers 10. BenchHarness.cpp uses skin 11. YardLife.cpp modulates paving and leaves with Moisture. | Check these branches separately at each fidelity tier. Explicit organic paths can bypass the shared detail multiplier. |
| Transparent and atmospheric | WorkshopRooms.cpp uses the engine unlit translucent material on glass. KitchenGeometry.h uses it for alpha finishes when available. YardLife.cpp requests the engine volumetric cloud instance. | Confirm these engine paths cook. Check reflections, glass depth, cloud noise and exposure in motion. |
| Legacy and external | M_Loft, M_Workshop, T_LoftFields and T_WorkshopMasks remain in Content without direct runtime references in the scan. Engine shapes, Entry map, UI defaults and fallback materials remain external. | Keep legacy assets until an Unreal dependency and cook inspection confirms safe removal. |

## Visual acceptance queue

The observations below use the 1920 × 1080 Starter captures in `Saved/StarterProfile/Run-ius4n1ta/Saved` and the 3840 × 2160 outdoor captures in `Saved/OutdoorProfile/Saved`, reviewed at reduced size. These images precede some shader and geometry revisions. Recheck the same cameras after integration.

| Area | What is present | Next acceptance check |
| --- | --- | --- |
| Apartment and furnishings | StarterHUD shows a readable mail cue and strong daylight. Cupboard grain is oversized and the curtain folds look evenly spaced. | Compare all cupboard finishes as doors slide. Verify the revised timber threshold preserves painted fronts. Inspect cloth variation, bed, rug, trim, doors, hinges and practical lights in both rooms. |
| PC and workspace | StarterHUD shows the monitor, fan, mailer and desk accessories. MonitorGeometry and FanGeometry are included by WorkshopMonitor.cpp. | Check key legends, ports, mouse wheel, cabling, speakers and radio from the chair. Inspect TV and wall displays for shimmer. |
| GPU and tools | StarterBench shows socket pads, traces and exposed contacts. StarterRig shows both Logo 03 hubs, fins, shroud and test lead. | Rotate under side light and check thermal pads, paste spread, screws, pipes, blade roots, bearing gaps, mat contact and cable strain relief. Inspect hand contact and stationary reflections. |
| Appliances, food and water | KitchenWater.h models the jet, rising level and damped ripples. Kitchen.cpp, KitchenPantry.h, KitchenRamen.h and Neighborhood.cpp supply the new original food and packaging geometry. Printed labels, folded pouches, enamel, metal rims and food finishes use existing materials. The jars simulate gloss with opaque surfaces. | Compare shelf contact and labels in daylight and under the kitchen light. Check that the tin and all its artwork leave the shelf together. Watch the bag tip, the espresso surface through two sips and garnish through three bites. Verify sink shutoff, steam, cup and tank menisci, boiling and pours in motion. Check wet counter response, rain accumulation, reflections and drying separately. |
| Yard, buildings and sky | MaterialGround shows distinct concrete and asphalt. MaterialSky shows cloud depth. OutdoorCourt shows repeated horizontal grain across the fence. | Break up plank repeats. Check window reflections, distant facades, grate depth, sky noise and the indoor to outdoor exposure change. |
| Grass and soil | MaterialGrass shows clean but isolated clumps. OutdoorGarden shows an even green base under the bench. | Add sparse short growth and darker contact around roots. Evaluate the new grass shader, seed heads and shade transitions moving past the border. |
| Leaves and bark | MaterialLeaves shows textured bark and conspicuous angular leaf edges. OutdoorBird shows smooth potted foliage. | Spend silhouette detail on reachable leaves first. Inspect underside transmission, vein contrast, wind, rain and seasonal transitions. Preserve distant grouping. |
| Fur | The OutdoorGarden squirrel sits on the slat. Squirrel and tabby coats use layered silhouettes and directional shading. | Inspect the tabby near the bowl, the squirrel's delayed tail curl and the transition to rest. Check whiskers and thin highlights for temporal trails. |
| Feathers | OutdoorBird shows grounded toes and a recognizable robin. Wing coverts and six primaries per side follow the wrist. | Record one takeoff and landing. Inspect barb alignment, folded tips and contact during the two hops. |
| Hair and skin | BenchHarness.cpp generates forearm skin and 284 tapered hairs using fibre slot 9. FounderPortrait.py and Milo are Blender studies outside Content. | Verify skin tone under warm and cool light, wrist deformation and hair aliasing. A rigged head and hands still need skin maps, a subsurface profile, scalp coverage and distance-tested hair cards. |
| Packaging and later spaces | Delivery and shipping use generated geometry. The carton export remains a study. | Examine tape, seams, printer, label and carried object alignment. Apply these checks again when garage, lab, production and campus assets become playable. |

## Provenance and release limits

- [SurfaceAssets.csv](SurfaceAssets.csv) records six Poly Haven sources and one ambientCG source under CC0. Credits are optional. Preserve the authors and links. Slot 7 reuses Metal032 with reduced normal strength and altered brightness and roughness.
- The supplied Logo 03 artwork and splash have project approval. Preserve the original files and confirm rights before external distribution. Keep Source Code Pro copyright and OFL text with the fonts. [VisualIdentity.md](VisualIdentity.md) documents the master files and UI responsibilities.
- [Workshop audio credits](../Content/WorkshopAudio/Credits.txt) identify the CC0 bank sources. Keep MGW recordings and isolated edits private. Stable Audio previews remain outside Content pending clearance. [AudioProduction.md](AudioProduction.md) and the audio register govern those separate decisions.
- Source hashes document local versions. A project classification records origin and supplies no third-party license. Review engine dependencies under the applicable Unreal terms before release.
- Repeat paired captures at both resolutions, test motion and reduced motion, then measure native, upscaled and generated frames separately. Include frame-time tails and memory. Still images cannot establish 100 FPS, stability or the absence of ghosting.
