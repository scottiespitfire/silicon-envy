# Free furniture placement | Round 31

**December 22, 2026 | Cherry Hill 0.21.1 | Reference review for the director and all six leads**

Scott wants to decide where each item goes, including furniture already in the apartment. He liked the freedom to arrange equipment in Data Center Tycoon and wants the ease of rearranging a room in The Sims. This extends the [Round 31 playtest](PlaytestBrief.md) request for physical furniture and boxed Workshop deliveries.

**Player test.** Unbox the bench, put it at an angle in the former office, move the home computer into the other room and tuck the chair under the desk. Place a plant on the desk, move the desk with its contents, then move just the plant to a shelf. Start a card, turn the loaded bench, save, quit and resume. You should be able to finish the same card, test it, print a label and ship it from the new layout.

**Scope.** Research and engineering guidance for the ongoing build. No change to the playable editor or personal saves. Use the existing six leads. Department reviews of this supplement are pending.

## What the reference shows

The local Steam manifest identifies Data Center Tycoon, app 5458740, build 27475435. A read-only check of one local save found 712 placement records. All 338 records without a snap parent were buildable items, including 19 workstations at distinct locations. The other 374 were hardware parts occupying unique slots on 38 racks. The sample had only quarter-turn headings. These observations describe one layout. They do not establish a rotation limit, how the game decides where a shelf fits, or how it implements parenting internally. No proprietary content or save data is needed to run our test.

The [developer's December 15 and 17 notes](https://steamcommunity.com/app/5458740/allnews/) describe previews using the actual shapes, moving stacks together, putting shelves back on walls, preserving cable bends and undoing a blueprint paste. The 25 cm increment applies to blueprints. For apartment furniture allow continuous movement with optional alignment. Reserve precise sockets for things that physically need them, such as a card seating in a riser.

## Give the player direct control

- Open B, point at the object and pick it up where the cursor touches it. Keep that point under the cursor during movement and rotation. Let the player orbit above the room or work from eye level. Hide only the ceiling and walls between the camera and the edit. Leave the walking pawn in place.
- Preview the actual object and its supported contents. Aim at a floor, wall, shelf or tabletop for height. Offer a grid toggle, edge alignment, quick turns and a fine rotation control. Allow temporary snap release. Keep keyboard selection, nudging, rotation and confirmation available. Suppress unrelated prompts while editing.
- A desk carries the items resting on it. Picking up one item detaches only that item on confirmation. A nearby chair remains independent. Treat rugs as a floor layer. Use several simple shapes for table legs, tops and chair backs so a chair can actually slide under a desk. Allow harmless visual overhang when the support feet fit.
- Show the exact obstruction and a short action such as "Turn the bench to reach the mat." Use shape and text as well as color. Esc cancels a held move first. Z undoes a placement with a fresh safety check. Preserve the prior state on cancel, stale input or a failed move.
- Unpack a Workshop purchase into this same preview. A cancelled or interrupted placement leaves the item available in its box. Mark the individual item installed only on confirmation. Charge once at purchase. Repositioning owned equipment is free.

## Where 0.21.1 constrains the player

All source paths below are inside [Source/Vectra](../Source/Vectra). These are observations from the inspected revision. Check the active Round 31 work before integrating.

| Current behavior | Required change |
| --- | --- |
| `HomeControls.cpp::PreviewDecor` toggles the bench and cycles desk choices. `WorkshopMovement.h::HomeOffset` gives the desk 0, -15 or -30 cm on X. The chair follows a rail. | Use one proposed pose per item. Preserve existing paint, undo and separation between preview and committed state. |
| `ModularBay.h::Check` tests a particular room, path and 60.75 cm cable reach, then accepts only Original or Inset. `Design/Prototype/BayPlacement.h` also suppresses other previews. | Retain finite coordinate checks and revision checks. Test the proposed layout, including alternate routes and rotated extents. Permit placing an unplugged item with a clear power indicator and reconnect option. Preserve a way to power essential equipment. |
| `WorkshopInteraction.h::NearbyStation` selects the station from the player's side of Y = 220. `FirstOrderScreen.cpp` also tests fixed axes and room coordinates for packing and the printer. | Select the nearest visible, reachable interaction on the aimed-at object. Transform the eye and aim into each candidate's local frame. Resolve overlapping targets by distance and occlusion. |
| `WorkshopMovement.h` sweeps the pawn against pre-expanded boxes. `WorkshopShipping.cpp` and `WorkshopRooms.cpp` use preset offsets. | Derive walking collision, delivery locations, views, sound, lighting, sockets and lead endpoints from the same committed pose. Remove the object's old blocker. Apply the pawn radius once. Keep fixed outlets and the front door in the building frame. |
| `CompanySession.cpp` persists a layout byte and a bay flag. `CompanySave.cpp` validates the legacy fields. | Migrate the actual old pose, orientation and chair stop. Give each owned instance a stable ID, definition, parent or room, local pose and optional socket. Keep jobs, pad order, serials, inventory and money attached to existing identities. Only save committed edits. |

Use [Unreal scene component attachment](https://dev.epicgames.com/documentation/unreal-engine/components-in-unreal-engine) for movable groups. Compute each child's world pose from its parent and local pose. Record cross-object cables separately by endpoint IDs so rerouting never pulls an outlet off a wall. Reject missing parents, cycles, duplicate slots and invalid poses before applying a save. Keep the previous save recoverable.

## Reproducible engineering check

From an x64 MSVC developer prompt, compile [FreePlacementProbe.cpp](Prototype/FreePlacementProbe.cpp) with `cl /std:c++20 /EHsc /W4 /WX` in a scratch output directory, then run the resulting executable. It includes the project's real bay and station headers. The first two lines characterize the current implementation. The assertions exercise an independent proposed picker and socket math.

| Probe | Result on December 22 |
| --- | --- |
| Request a 1 cm shift in negative X from the original bench pose | The production check returned Unsupported after its other checks passed. |
| Swap the station identities in a synthetic scene and aim from 100 cm in front | The old selector still returned Office then Lab. The example picker identified the moved bench and PC correctly. It also rejected a view facing away and a distant target, and chose the nearer of two aligned stations. |
| Rotate about an off-center grip through 360 integer headings | Grip and approach checks passed. Ten real bench sockets passed 3,600 local-to-world-to-local checks. |
| Run [BayPlacementTest.cpp](Prototype/BayPlacementTest.cpp) separately | Existing preview, four obstruction cases, revalidation, undo and company reset passed. |

The example tests horizontal front edges only. It does not check visibility through walls, solve a path, validate a save or change Unreal gameplay. Preserve the old preset tests as migration fixtures when opening up the editor.

## Review before calling it playable

| Lead | Check |
| --- | --- |
| Game Design | Receive two pieces of equipment, place one, cancel the other, reload and finish installing it without another charge. |
| Engineering | Move the loaded bench across rooms, rotate 37 degrees and verify the whole job from board placement through pickup. No phantom collision or controls at its former position. |
| Art | Check the chair under the desk, a rotated tabletop plant, a rug under furniture and a wall print at both walking and close distances. Check contact shadows after moves. |
| Player Experience | With pointer and keyboard separately, select a child or its parent, override snap, undo and exit. Check blocked reasons, reduced motion and readability at 1080p and 4K. |
| Sound and Narrative | Confirm that fans, printer and contact sounds follow the committed object, with no duplicate preview sounds. Ensure instructions still make sense after a room swap. |
| Quality | Use isolated saves. Verify build and reload from each prior preset, a blocked door, an alternate viable path, a carried tray, an inaccessible work side, save during preview and recovery after cancel. Check the exact card and payout once. |
