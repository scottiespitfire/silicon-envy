"""Offline negative tests for the development checkpoints."""
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import Workflow
import Vectra


class CheckpointTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = patch.object(Vectra, "ROOT", Path(temp.name).resolve())
        root.start()
        self.addCleanup(root.stop)
        self.run_id = "Run-fixture"
        self.folder = Vectra.ROOT / "Saved/CraftProfile" / self.run_id / "Saved/SaveGamesQA"
        self.folder.mkdir(parents=True)
        self.log = self.folder.parent.parent / "VectraCraft.log"
        self.log.write_text("-VectraRecord38\n" + "".join(
            f"QA38 recorded {name}\n" for name in Vectra.STAGES38) + "VECTRA_POWER37_PASS\nLog file closed, now\n")
        for name in Vectra.STAGES38:
            (self.folder / (name + ".stage")).write_bytes(name.encode())

    def test_engineering_evidence(self):
        for name, (actions, frames) in Workflow.ENGINEERING39.items():
            rows = ["QA39 " + action + " ok=1 view=3" for action in actions.split()]
            valid = "\n".join(rows)
            self.assertEqual(Workflow.verify_engineering(name, name, valid), frames)
            for bad in (rows[1:], rows[::-1], rows + rows[:1], [rows[0].replace("ok=1", "ok=0")] + rows[1:],
                        rows + ["QA39 malformed"]):
                with self.assertRaises(ValueError):
                    Workflow.verify_engineering(name, name, "\n".join(bad))

    def test_valid_and_immutable(self):
        Vectra.seal_recording(self.run_id)
        self.assertEqual(Vectra.verified_stage(self.run_id, "tim"), b"tim")
        with self.assertRaises(FileExistsError):
            Vectra.seal_recording(self.run_id)

    def test_modified(self):
        Vectra.seal_recording(self.run_id)
        for bad in (b"", b"mat", b"tamper", b"x"*524289):
            (self.folder / "tim.stage").write_bytes(bad)
            with self.assertRaises(ValueError):
                Vectra.verified_stage(self.run_id, "tim")

    def test_outside(self):
        for name in ("Run-../..", "..", "C:/Run-abc", "Run-abc/subdir"):
            with self.assertRaises(ValueError):
                Vectra.stage_folder(name)
        with self.assertRaises(ValueError):
            Vectra.stage_data(self.folder, "../other")

    def test_incomplete(self):
        original = self.log.read_text()
        for marker in ("VECTRA_POWER37_PASS", "Log file closed,", "QA38 recorded cooler"):
            self.log.write_text(original.replace(marker, ""))
            with self.assertRaises(ValueError):
                Vectra.seal_recording(self.run_id)

    def test_duplicate(self):
        (self.folder / "tim.stage").write_bytes(b"pads")
        with self.assertRaises(ValueError):
            Vectra.seal_recording(self.run_id)

    def test_input(self):
        rows = []
        for i, phase in enumerate([4, 0, 1, 2, 2, 2, 2, 2, 3, 0, 5]):
            y = 200-i*9 if i < 9 else 210
            rows.append(f"QA38 input phase={phase} x=100 y={y} held={int(phase in (1, 2))} "
                        f"viewport={int(phase in (2, 3))} coverage={min(6,max(0,i-2))/100:.2f}")
        rows.append("QA38 stroke ok=1 initial=0.01 final=0.06 released=0.06 zoom=1.00")
        log = "\n".join(rows)
        Workflow.stroke(log)
        for bad in (log.replace(rows[0], ""), log.replace(rows[8], ""),
                    log.replace("held=1", "held=0"), log.replace("zoom=1.00", "zoom=1.75"),
                    log.replace(rows[9], rows[9].replace("0.06", "0.07"))):
            with self.assertRaises(ValueError):
                Workflow.stroke(bad)


if __name__ == "__main__":
    unittest.main()
