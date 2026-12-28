# Solo verification

Run from the active project root in PowerShell. Check [the queue](StudioQueue.md) for scope and freeze the build before capturing evidence. No simultaneous editor, graphics benchmark or local GPU inference.

## Apartment and neighborhood 0.21.48

Use the current editor module and one isolated Unreal process at a time. Run `python -I -B Tests/Neighborhood48.py --low` for the Performance preset or omit `--low` for Quality. This route uses an unsaved retail fixture and a disposable directory under Saved/Block48QA. Review the images as well as the result marker. The customer photo must show the same card in Edition48 and Review48. A black rectangle fails even if the material exists.

During a fresh playtest, stand in 3B and press N. Accept a neighbor's card, approach the front door and look down at the teal sleeve. Use E there or reopen N at the door. At the installed bench use N to check the card, select the repair indicated by the failed reading and retest. Return it at the door. Verify one $42 payment in the side balance and unchanged company cash. Try storage and reinstallation, then reload. Check a real customer approval in Collection and enter the Showcase twice on the same day. Only the first entry can count.

The approval replay below also tests talking to Sam with R during assembly, using Y at the leased apartment's front door and returning through the garage exit. The household route with `life --bowl` covers the interrupted meal. Inspect Tank, BeanPour, Noodles, SofaEspresso and SofaBite for a connected grip. In `walk`, compare the label at staging and collection. Check the court and gate at walking speed with `outdoor --rain --uhd --preset quality --material-review`. A silent capture cannot establish perceived sound direction or loudness.

## Select one short loop while editing

After a C++ edit run `python -I -B Tools/Vectra.py build --workspace`. Run a matching model check or reproduce directly in a disposable profile. Choose a compatible recording from the same gameplay revision. Regenerate the recording after save, accounting, order or fixture changes.

```powershell
python -I -B Tools/Vectra.py craft --record-stages --res 1920x1080 --workspace --no-build --preset quality
# Substitute the printed Run-... ID after the full command succeeds.
python -I -B Tools/Vectra.py craft --resume-stage tim --stage-run Run-EXAMPLE --res 1920x1080 --workspace --no-build --preset quality
```

Use `--uhd` in place of `--res 1920x1080` for a 4K replay. A restore verifies a named state against the saved company in a fresh process. It does not prove every interaction after that point. Use the full route for order logic. The TIM replay adds zoom, held movement, release, movement over a clean area, zoom out and eight captures. It uses Slate events inside an offscreen viewport. Physical mouse, Windows focus and subjective feel need separate inspection.

| Choose a point | Valid state |
| --- | --- |
| arrival, order, unbox, mat | New company, kit ordered, open carton, first bench |
| pads, paste, cooler, power | First reflow, fitted pads, exposed cooler, connected rig |
| fault, shipping | Faulted second bank with pause and resume, then approved Eli result |
| approval, offers | Eli's installation, framed award and research restore, then specialist quote selection |
| stencil, memory, cables, benchmark | Nora empty mat, reflowed chips, screwed cooler, stock result |
| tuned, tim | Paid challenge, thermal and memory probes, fan edit, 30-second stress and comparison, then repaired board ready for fresh pads and a paste stroke |

### Player Agency and Immersion, 0.21.46

The serial suite enables the pointer test on both mat replays. For a single check set `$env:VECTRA_MANUAL46='1'`, run the mat restore with the matching recording and remove the variable afterwards. Require the manual pass and the restore pass. Verify a still stencil makes no progress, a sweep works, empty space stays cold, the final chip can burn independently and the repair works. Backspace puts the tool away before U. The Enter assist remains available.

At the desk compare the requested board with the cart and confirm when the buyer locks. Look for a single sender in Mail. With a failed tune, try L on Relay for advice and compare the automatic stability result with the packing decision and the customer reply. Check the last history row by mouse and the pinned run by keyboard. Confirm repeat runs do not pay the same challenge twice. W frames the customer photo in Album. Check A and S separately for additional panels and restore a saved choice.

Run `acoustics` for isolated room, fan, wind, rain and stopped playback, `graphics` for the room tone setting and `starter --drop` for pizza, printer and PC focus. Use the same workspace, build and quality flags as above. Listen to room tone with and without T in Audio settings at a fixed level. Compare game-only and Discord separately. Offscreen checks cannot establish that a new player understood the objective or identified a sound.

### Solo business checks, 0.21.41 through 0.21.45

The power replay injects a damaged regulator in an isolated save and verifies exposure, tool hold, confirmation and a single $18 charge. The approval replay opens Service, releases a revision and tests an early purchase lock. It then accelerates a separate company to five approvals using simulation commands. It buys the rig, leases the garage, hires Sam, enters the aisle on foot and repositions for two interaction checks. Production buys a kit, pays Sam, reloads, advances the test clock and waits for shipping approval before collecting once. Inspect Revenue45.png for the $149 receipt, $105 materials, $12 wage and $32 profit. The original restored slot must stay byte-identical.

Use P on the desktop for Company Path. Check FirstPath45 and Path45 at both resolutions. After the first approval, Y opens the design comparison without drafting. After the lease and first sale, the Cedar quote should show $926 up front, $264 self-funded profit, $214 funded profit and a $50 financing fee. Y opens the missing $165 reflow station for review with $997 unchanged. Enter remains the separate customer action.

The R1 continuation checks the valuation page and uses the actual garage inputs to reject an occupied trolley position, cancel, apply a different setup and reload the saved finish. It forces the pending-save UI state, checks that Escape leaves the player on the garage floor, then buys a reflow station without leaving the property. It tests two stocked kits, the $24 wage quote, visible assembly and probe change, and a reload at $598. A separate high-temperature customer fixture in memory drives E at the shelf, E at the bench, guided repair, release and confirmation. One $12 debit and a valid repaired snapshot are required. This tests the pending-save UI in isolation from the file rejection fixtures. It does not induce a storage failure.

After a fresh stage recording, run the dedicated audio pass separately. In PowerShell use the following commands with that recording's ID. This profile records the UE mixer at a fixed 30 Hz simulation clock and runs a separate test of the assembly contacts, fan, mute and restart. The regular 45 Hz replays are silent.

~~~powershell
$env:VECTRA_GARAGE_MIX45='1'
try {
    python -I -B Tools/Vectra.py craft --resume-stage approval --stage-run Run-EXAMPLE --res 1920x1080 --workspace --no-build --preset quality
} finally {
    Remove-Item Env:VECTRA_GARAGE_MIX45
}
~~~

FounderToGarage45Test uses a continuously running new company for each of four research choices with owner and technician labor. It buys the eight starting tools, qualifies five designs, adds the reflow station, leases the garage and settles two lots. Only a separate scratch instance is restored during this check. The route assumes successful clean builds and advances simulation time between actions. It does not cover free navigation or every optional expense.

Use the native service and factory tests for returns, stale requests, owner-run batches, wages, protected cash and repeated buyers across a research release. Human review still covers the uninterrupted progression from a new company, free walking, workstation reach and physical input.

## Milestone checks

When the project version changes, match the title in Play-VectraReal.cmd, then run `.\Tools\CheckLauncher.ps1 -Sync` on the studio PC. The launcher check below is read-only. The art registry check requires a local inventory generated with `python -I -B Tools/Materials/AuditArt.py` on the same workstation. This writes the ignored Design/LocalOnly/ArtInventory.csv file. The earlier public inventory is historical. Contributors without the studio's audio banks can run the [source checkout tests](../REPOSITORY.md) independently.

```powershell
.\Tools\CheckLauncher.ps1
python -I -B Tools/Vectra.py check
python -I -B Tools/Materials/AuditArt.py --check
.\Tools\WorkflowModels.cmd
python -I -B Tests/LocalLaunchTest.py
python -I -B Tests/WorkflowTest.py
python -I -B Tests/AcceptanceTest.py
python -I -B Tests/MotionCheckTest.py
python -I -B Tools/Workflow.py --run --strict-fps
```

The final command runs the offscreen suite serially on a current editor module. It prints a new local folder under Saved. To check existing evidence without relaunching, use `python -I -B Tools/Workflow.py Saved/Workflow38 --strict-fps` with the desired batch folder. Keep the referenced Run directories and that folder together. If verification fails, retain the evidence, correct the cause and rerun the affected checks. Never reuse partial captures as proof.

The suite requires two native Quality routes with 57 ordered checks each, a sealed 18-stage recording, 23 distinct replays, two TIM traces and motion sequences, two initial paths, save/reload, audio and two recomputed native 4K monitor profiles. Missing or inconsistent evidence exits 2. A missed 100 FPS average exits 1 with strict mode. Without strict mode it is reported separately. A motion review flag requires inspection. Successful automation leaves human approval pending. Check the real desktop shortcut, contact and sound by hand before declaring those reviewed.

From 0.21.47, both the matching projected reference (perf2.txt) and the in-world Relay screen (live.txt) must qualify. The live route verifies the 960×540 widget on the physical monitor in the 3840×2160 viewport. Use --legacy-projection only to inspect older archives without the live route. A projected result alone cannot qualify a new build.

For performance work, record the same native Quality route before and after, using an uncapped, unmodified launch. Keep the CSV and Unreal log for each sample. Report the spread across runs, the 1% lows and slow frames alongside the strict result. Compare matching views and the walking route for lighting instability or missing objects. Diagnostic GPU statistics, custom console commands, a changed shadow safety path and fixed-rate runs cannot qualify the monitor test. Report render scaling separately. Keep the complete tracked Content directory with local source checkpoints, including LFS objects. Exclude private audio banks. WindowsRelease checks the stage manifest for the apartment material and both texture atlases, the live screen material, fonts and logo. Treat a game load warning for any of these as a failed comparison.

Expected game states are explicit in Tools/Acceptance.py. Review intended economy or progression changes against the design before updating those expectations. Keep new functional checks and a case that should fail. Run additional affected routes for changed features, including accessibility, graphics, alternate settings or spatial sound as applicable.
