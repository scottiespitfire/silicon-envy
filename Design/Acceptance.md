# Solo verification

Run from the active project root in PowerShell. Check [the queue](StudioQueue.md) for scope and freeze the build before capturing evidence. No simultaneous editor, graphics benchmark or local GPU inference.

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

The suite requires two native Quality routes with 57 ordered checks each, a sealed 18-stage recording, 22 distinct replays, two TIM traces and motion sequences, two initial paths, save/reload, audio and a recomputed 4K monitor profile. Missing or inconsistent evidence exits 2. A missed 100 FPS average exits 1 with strict mode. Without strict mode it is reported separately. A motion review flag requires inspection. Successful automation leaves human approval pending. Check the real desktop shortcut, contact and sound by hand before declaring those reviewed.

Expected game states are explicit in Tools/Acceptance.py. Review intended economy or progression changes against the design before updating those expectations. Keep new functional checks and a case that should fail. Run additional affected routes for changed features, including accessibility, graphics, alternate settings or spatial sound as applicable.
