# First asset handoff | Bay Parts shipping carton

**Status.** Blender 5.3.1 generated and reimported one FBX mesh with 1,612 triangles, two material slots, five vertex colors and the intended dimensions. Reopening the Blender library confirmed one mesh and zero degenerate triangles. The game still uses the procedural carton. Unreal import, appearance and performance remain untested.

## Reproduce in PowerShell from the Vectra directory

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup --disable-autoexec --python-exit-code 1 --python .\Tools\Blender\PrototypeCarton.py
```

The script creates a unique folder in `Saved/BlenderPreview` and prints the path on success. Append `SM_PrototypeCarton` from its Blender library for further editing. Keep generated files out of the live game until Technical Art reviews the comparison.

## Match the existing delivery

The [generator](../Tools/Blender/PrototypeCarton.py) follows [Shipment in WorkshopDelivery.cpp](../Source/Vectra/WorkshopDelivery.cpp). The kraft body measures 45.6 by 31.6 cm with a 2.7 mm bevel. Double flaps, folded tape, paired arrows and labels bring the total to **45.98 × 32.16 × 32.39 cm**. Teal route marks identify the kit. The barcode is decorative. Blender uses meters with unit object scale, Z up, the front facing negative Y and the origin beneath the body center.

Use vertex color RGB for base color. Assign matte card and printed labels roughness 0.82, packing tape 0.38, both nonmetallic. The marks use one-sided triangles above the surface. This revision needs no UV textures. Inspect the finer bars for shimmer before approving them.

## Unreal acceptance test

1. Import the FBX as a static mesh into a scratch project. Keep vertex colors, use scale 1 and verify the bounds above within 0.1 cm. Check the two material assignments and outward-facing labels.
2. In an isolated comparison scene, place the bottom pivot at office-local **(-220, -190, 0.12) cm**. If retaining the existing actor at Z 16.2 cm, offset the mesh down 16.08 cm. Face the printed side toward office +Y. Preserve the existing no-collision behavior, lighting channels 0 and 1 and shadow casting.
3. Match the standing delivery angle in `Saved/WalkProfile/Saved/Delivery.png`. Approach from both sides and inspect the floor contact, lid seam, label stability and tape highlights. Reject scale errors, mirrored markings, flicker or clipping. Compare frame timings in the same lighting.
4. After a separate integration change, rerun `python Tools\Vectra.py walk --workspace`. The package must appear once, disappear on unpack and leave one tray on the shelf. Keep the current mesh available until the replacement passes.

## 0.6.1 handoff | From Bay Parts to the bench

This review covers source revision `5a20bc5` and the existing 0.6.0 cart capture. The single-step unpack check above is historical. Opening the carton now reveals twelve separate pieces. Each moves into a matching organizer pocket before the player carries the full tray.

| Asset | Current production route | Constraint for the artist |
| --- | --- | --- |
| Office computer and stand | `WorkshopMonitor.py` exports Blender geometry into `MonitorGeometry.inl`. `WorkshopMonitor.cpp` builds the runtime mesh. Unreal draws the idle and interactive mail views. | Preserve the 60 × 33.75 cm display opening and screen UVs. |
| Delivery box | `WorkshopDelivery.cpp` builds sealed and open versions from instanced primitives. The Blender sample covers only the solid sealed carton. | Create a hollow body, separate hinged flaps, cut tape and matching lime labels. Preserve a 44.56 × 30.56 cm interior for the rotated 43.8 × 29.8 cm insert. Clearance is 3.8 mm on each side. |
| Organizer | The same C++ builder fills the shelf, carried and bench trays. Moving pieces use individual actors. The 43.2 × 29.8 cm tray base rests on the shelf at Z 87 cm. | Retain the twelve pocket origins and visibility tags. Keep the PCB off the bench tray once it sits on the jig. |
| Sample and stands | `FirstOffice.cpp` builds the desk cradle. `VectraLab.cpp` builds the mounted card and the separate rotating bench fixture. | Keep the office supports at Y 42 and 64 cm, the card pivot at (9, 53, 88.94) cm and the moving bench foot on Z 81 cm. |

**First detailed asset.** Start with the dual-fan shroud. The five Bay Parts illustrations in `StoreView.inl` are screen-space drawings. `PartsCatalog.h` supplies one PCB, one GPU package, eight 4 GB chips, one heatsink and one shroud. Tray and bench models share the PCB's 11.6 × 29.6 cm body and twin 11-blade fans, but the two shrouds differ. The tray frame is 10.79 × 29.52 cm. The bench shell is 12 × 30 cm. Its width exceeds the 11.11 cm gap between the tray dividers. Revise the pocket layout before using one full-size mesh throughout. Keep the hubs separately rotatable and use the same silver slash, lime stripe and hub mark in the catalog and physical part.

**One QA run.** Compare `Cart.png`, `OpenBox.png`, `Piece.png`, `Stock.png` and `Bench.png` from the walk test. Check in motion that opening transfers zero pieces, one tap transfers only the PCB and holding through the remaining eleven moves the shroud last. Fit the 24 GB build, stand up and verify two unused memory chips remain and no second shroud appears. Fail on clipping, a duplicate or a missing piece. This is a proposed visual check. The source audit cannot verify motion, imported materials or launch stability.
