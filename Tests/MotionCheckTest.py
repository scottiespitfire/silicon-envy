"""Offline fixtures for the TIM motion gate. No Unreal or profile required."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import MotionCheck

MotionCheck.require_pillow(__file__)
from PIL import Image, ImageDraw


class MotionCheckTest(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.path = Path(directory.name)

    def shot(self, i):
        return self.path / f"Motion38_{i}.png"

    def captures(self, positions=range(8), tint=False):
        for i, offset in enumerate(positions):
            # Alpha deliberately zero to exercise Unreal framebuffer behavior.
            img = Image.new("RGBA", (800, 450), (27 + (i if tint else 0), 33, 38, 0))
            draw = ImageDraw.Draw(img)
            draw.rectangle((205, 160, 470, 267), (38, 91, 74, 0))
            draw.rectangle((245, 181, 310, 240), (145, 164, 168, 0))
            x = 255 + offset * 3
            draw.line((x, 205, x + 62, 142), (235, 238, 226, 0), width=14)
            # Progress moves in every frame, even if the tool is frozen.
            draw.rectangle((580, 125, 587 + 21*i, 155), (176, 231, 60, 0))
            img.save(self.shot(i))

    def cli(self, *options):
        return subprocess.run([sys.executable, "-I", "-B", str(ROOT / "Tools/MotionCheck.py"),
                               str(self.path), *options], capture_output=True, text=True)

    def test_motion_deterministic_and_no_output_files(self):
        self.captures()
        result = self.cli("--size", "800x450")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("8 distinct", result.stdout)
        self.assertEqual(result.stdout, self.cli().stdout)
        self.assertEqual(set(self.path.iterdir()), {self.shot(i) for i in range(8)})

    def test_frozen_despite_moving_hud(self):
        self.captures([0] * 8)
        result = self.cli()
        self.assertEqual(result.returncode, 1)
        self.assertIn("frozen", result.stdout)

    def test_moving_badge_over_static_bench(self):
        self.captures([0] * 8)
        for i in range(8):
            with Image.open(self.shot(i)) as source:
                img = source.copy()
            x = 370 + i*8
            ImageDraw.Draw(img).rectangle((x, 249, x+14, 256), (214,238,134,0))
            img.save(self.shot(i))
        with self.assertRaisesRegex(ValueError, "insufficient local motion"):
            MotionCheck.analyze(self.path)

    def test_noise_only(self):
        self.captures([0] * 8, tint=True)
        with self.assertRaisesRegex(ValueError, "negligible"):
            MotionCheck.analyze(self.path)

    def test_repeated_frame(self):
        self.captures([0, 1, 2, 3, 4, 5, 2, 7])
        with self.assertRaisesRegex(ValueError, "2 and 6"):
            MotionCheck.analyze(self.path)

    def test_jump_marked_for_review(self):
        self.captures([0, 1, 2, 3, 40, 41, 42, 43])
        result = self.cli()
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
        self.assertIn("REVIEW jumps 3->4", result.stdout)

    def test_blank(self):
        self.captures()
        for shade in (0, 127, 255):
            Image.new("L", (800, 450), shade).save(self.shot(3))
            with self.assertRaisesRegex(ValueError, "Motion38_3.png: blank"):
                MotionCheck.analyze(self.path)

    def test_invalid_dimensions(self):
        self.captures()
        with self.assertRaisesRegex(ValueError, "expected 3840x2160"):
            MotionCheck.analyze(self.path, (3840, 2160))
        Image.new("RGB", (1280, 720)).save(self.shot(4))
        with self.assertRaisesRegex(ValueError, "expected 800x450"):
            MotionCheck.analyze(self.path)
        Image.new("RGB", (128, 72)).save(self.shot(0))
        with self.assertRaisesRegex(ValueError, "unsupported capture"):
            MotionCheck.analyze(self.path)

    def test_missing_or_corrupt_png(self):
        self.captures()
        self.shot(7).unlink()
        with self.assertRaisesRegex(ValueError, "Motion38_7.png"):
            MotionCheck.analyze(self.path)
        self.shot(7).write_bytes(self.shot(6).read_bytes()[:150])
        with self.assertRaisesRegex(ValueError, "Motion38_7.png"):
            MotionCheck.analyze(self.path)


if __name__ == "__main__":
    unittest.main()
