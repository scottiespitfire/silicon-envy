"""Exercise the milestone CLI with synthetic in-memory UE records. No launch or disk writes."""
from contextlib import redirect_stdout, redirect_stderr
from io import StringIO
from pathlib import Path
import re
import sys
from unittest import TestCase, main
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import Acceptance


class AcceptanceTest(TestCase):
    def setUp(self):
        self.root = Path(__file__).resolve().parent / "Fixtures/Saved/Power37"
        self.records = {}
        self.small = self.root / "power10.txt"
        self.large = self.root / "power11.txt"
        self.perf = self.root / "perf2.txt"
        self.first = self.run_record(self.small, "1920x1080", "small")
        self.second = self.run_record(self.large, "3840x2160", "large")
        self.monitor = self.run_record(self.perf, "3840x2160", "perf", monitor=True)
        self.capture()

    def run_record(self, summary, size, run, monitor=False):
        kind, folder, flags, marker = (
            ("Monitorprofile", "Performance", "-VectraMonitorTest -VectraGlassProfile", "MONITOR")
            if monitor else ("Craft", "CraftProfile", "-VectraPower37", "POWER37"))
        path = self.root.parent / folder / f"Run-{run}" / f"Vectra{kind}.log"
        self.records[summary] = (
            f"{kind} | offscreen {size} | 100% render scale | preset 2\n"
            f"UE confirmed {size}, initial primary 100%, secondary 100%.\n"
            f"PASS - VECTRA {kind.lower()} test. See {path}\n")
        log = (
            f'LogInit: Command Line: -abslog="{path}" -d3d12 -RenderOffscreen '
            f'-VectraPreset=2 -VectraScale=3 {flags} '
            '-ExecCmds="t.MaxFPS 0,r.VSync 0,r.ScreenPercentage,'
            'r.SecondaryScreenPercentage.GameViewport,r.DFShadowScatterTileCulling"\n'
            'r.DFShadowScatterTileCulling = "0"\n'
            f'Scene viewport resized to {size}, mode Windowed.\n'
            'REALISM_GRAPHICS preset=2 percent=100 limit=-1 shadow=2 reflections=2 indirect=2 showFPS=0\n'
            't.MaxFPS = "0"\nr.VSync = "0"\n'
            'r.ScreenPercentage = "100"\nr.SecondaryScreenPercentage.GameViewport = "100"\n')
        if monitor:
            self.csv = path.parent / "Saved/Profiling/CSV/Profile(20261226_234346).csv"
            log += f"LogCsvProfiler: Display: Capture Ended. Writing CSV to file : {self.csv}\n"
        else:
            self.assertEqual(len(Acceptance.ROUTE), 57)
            for name, fields in Acceptance.expected_checks():
                log += f"LogTemp: Display: POWER37 {name} ok=1 t=43.46 {fields}\n"
        self.records[path] = log + f"LogTemp: Display: VECTRA_{marker}_PASS\nLog file closed, 12/26/26 23:49:07\n"
        return path

    def capture(self, ms=12):
        self.records[self.csv] = ("FrameTime,GameThreadTime,RenderThreadTime,GPUTime\n" +
                                  f"{ms},2,3,4\n" * 1000)
        # Include a rounded 100.0 FPS miss to guard against using the summary
        # display value as the strict threshold.
        target, count = ("met", 0) if ms <= 10 else ("missed", 1000)
        details = (
            "Development editor, offscreen DX12, 3840x2160 at 100%, no audio, no screenshots\n"
            f"100 FPS average target {target}\n"
            f"Mean {1000/ms:.1f} FPS, {count} frames over 10 ms\n"
            f"1% low {1000/ms:.1f} FPS (mean of slowest 1% frame times)\n"
            f"1000 frames in {ms:.2f} s | 0 above 16.67 ms\n")
        for name, value in (("FrameTime", ms), ("GameThreadTime", 2), ("RenderThreadTime", 3), ("GPUTime", 4)):
            details += f"{name}: median {value:.2f}, p95 {value:.2f}, p99 {value:.2f}, max {value:.2f} ms\n"
        start, end = self.records[self.perf].split("PASS - ")
        self.records[self.perf] = ("\n".join(start.splitlines()[:2]) + "\n" + details +
                                   f"Raw local capture: {self.csv}\nPASS - " + end)

    def assess(self, *args):
        def read(path, **kwargs):
            if path not in self.records:
                raise FileNotFoundError(str(path))
            return self.records[path]

        def glob(path, pattern):
            return [p for p in self.records if p.parent == path and p.match(pattern)]

        output = StringIO()
        with (patch.object(Path, "read_text", read), patch.object(Path, "glob", glob),
              patch.object(Path, "open", lambda path, **kw: StringIO(read(path))),
              redirect_stdout(output), redirect_stderr(output)):
            result = Acceptance.main([str(self.root), *args])
        self.assertIn("Human sign-off: PENDING", output.getvalue())
        return result, output.getvalue()

    def test_manual_pass_is_nested_only_in_mat_restore(self):
        step = "QA38 manual46 clean_rework ok=1\n"
        manual = "LogTemp: Display: VECTRA_MANUAL46_PASS\n"
        end = "LogTemp: Display: VECTRA_RESUME38_PASS\n"
        valid = step + manual + end
        Acceptance.verify_markers(valid, "RESUME38", "mat")
        Acceptance.verify_markers(end, "RESUME38", "mat")
        for stage, text in (("tim", valid), ("mat", step + end), ("mat", manual + end),
                            ("mat", step + end + manual), ("mat", valid + end),
                            ("mat", manual + valid), ("mat", valid + step)):
            with self.assertRaises(ValueError):
                Acceptance.verify_markers(text, "RESUME38", stage)

    def test_complete_capture_is_not_target_or_human_approval(self):
        code, output = self.assess()
        self.assertEqual(code, 0)
        self.assertEqual(output.count("57/57"), 2)
        self.assertIn("capture COMPLETE", output)
        self.assertIn("target MISSED", output)
        self.assertEqual(self.assess("--strict-fps")[0], 1)
        self.capture(10.001)
        code, output = self.assess("--strict-fps")
        self.assertEqual(code, 1)
        self.assertIn("Mean 100.0 FPS", output)
        self.capture(10)
        code, output = self.assess("--strict-fps")
        self.assertEqual(code, 0)
        self.assertIn("target MET", output)

    def test_missing_inputs_never_fall_back_to_old_runs(self):
        self.records[self.root / "power9.txt"] = self.records[self.small]
        self.records[self.root / "perf1.txt"] = self.records[self.perf]
        for path in (self.small, self.large, self.perf, self.first, self.second, self.monitor, self.csv):
            with self.subTest(path=path):
                data = self.records.pop(path)
                self.assertEqual(self.assess()[0], 2)
                self.records[path] = data
        self.assertEqual(self.assess("--power", "power9.txt", "power11.txt", "--perf", "perf1.txt")[0], 0)

    def test_duplicate_and_redirected_runs(self):
        for args in (("--power", "power10.txt", "power10.txt"), ("--perf", "../perf2.txt")):
            self.assertEqual(self.assess(*args)[0], 2)
        for path, data in (
            (self.large, self.records[self.small]),
            (self.large, self.records[self.small].replace("1920x1080", "3840x2160")),
            (self.second, self.records[self.first].replace("1920x1080", "3840x2160")),
            (self.first, self.records[self.first] * 2),
            (self.small, self.records[self.small] * 2),
            (self.csv.with_name("duplicate.csv"), self.records[self.csv]),
        ):
            with self.subTest(path=path), patch.dict(self.records, {path: data}):
                self.assertEqual(self.assess()[0], 2)

    def test_ue_path_arguments_with_or_without_quotes(self):
        for name in ("abslog", "UserDir"):
            for path in ("C:/qa/run", "C:/qa with spaces/run"):
                quoted = f'"{path}"' if " " in path else path
                command = f"UE -{name}={quoted} -game"
                self.assertEqual(Acceptance.launch_path(command, name), Path(path))
                for bad in (command + " " + command, f'UE -{name}="broken', f'UE -{name}=abc"def',
                            f'UE -{name}=bad -{name.upper()}="broken', f"UE -x-{name}=abc"):
                    with self.assertRaises(ValueError):
                        Acceptance.launch_path(bad, name)

    def test_fallback_materials_or_fonts_cannot_qualify(self):
        for line in ("LogStreaming: Warning: LoadPackage: SkipPackage: /Game/Vectra/Art/M_Envy",
                     "LogTemp: Warning: Identity: invalid or missing SourceCodePro-Medium.ttf. Using engine font."):
            with self.subTest(line=line), patch.dict(self.records, {self.monitor: line + "\n" + self.records[self.monitor]}):
                self.assertEqual(self.assess()[0], 2)

    def test_live_widget_requires_its_own_capture_and_threshold(self):
        # A smooth projected HUD cannot make a slow 3D widget pass.
        perf = self.root / "live.txt"
        args = ("--strict-fps", "--live", perf.name)
        self.assertEqual(self.assess(*args)[0], 2)
        self.assertEqual(self.assess("--live", self.perf.name)[0], 2)
        csv, monitor = self.csv, self.monitor
        original = self.records[self.perf]
        def live(text):
            return (text.replace("Monitorprofile", "Glassprofile").replace("monitorprofile", "glassprofile")
                    .replace("Run-perf", "Run-glass").replace("-VectraGlassProfile", "-VectraGlassProfile -VectraWidgetPilot")
                    .replace("LogCsvProfiler:", "LogCsvProfiler: Display: Capture Starting\n"
                             "LogTemp: Display: VECTRA_GLASS 960x540\nLogCsvProfiler:"))
        live_log = Path(live(str(monitor)))
        live_csv = Path(live(str(csv)))
        self.records[live_log] = live(self.records[monitor])
        self.records[live_csv] = self.records[csv]
        self.records[perf] = live(original)
        self.capture(10)
        self.assertEqual(self.assess(*args)[0], 1)
        self.records[live_csv] = self.records[csv]
        self.records[perf] = live(self.records[self.perf])
        self.assertEqual(self.assess(*args)[0], 0)
        for old, new in (("-VectraWidgetPilot", ""), ("960x540", "1x1"), ("Capture Starting", "no start"),
                         ("VECTRA_GLASS", "missing"), ("VECTRA_GLASS", "VECTRA_GLASS 960x540\nVECTRA_GLASS")):
            with self.subTest(old=old), patch.dict(self.records, {
                    live_log: self.records[live_log].replace(old, new)}):
                self.assertEqual(self.assess(*args)[0], 2)
        self.capture(12)
        self.assertEqual(self.assess(*args)[0], 1)

    def test_diagnostic_runs_cannot_qualify(self):
        for old, new in (
            ("t.MaxFPS 0,", "t.MaxFPS 0,r.HZBOcclusion 1,"),
            ("-d3d12", "-d3d12 -csvExecCmds=120:ProfileGPU"),
            ("-d3d12", "-d3d12 -csvGpuStats"),
            ("-d3d12", "-d3d12 -UseFixedTimeStep"),
            ("-d3d12", '-d3d12 -ExecCmds="r.Lumen.Reflections.Allow 0"'),
            ("REALISM_GRAPHICS", "REALISM_OVERRIDE x\nREALISM_GRAPHICS"),
            ('r.DFShadowScatterTileCulling = "0"', 'r.DFShadowScatterTileCulling = "1"'),
        ):
            with self.subTest(new=new), patch.dict(self.records, {
                    self.monitor: self.records[self.monitor].replace(old, new)}):
                self.assertEqual(self.assess()[0], 2)

    def test_checkpoint_header_belongs_to_craft_run(self):
        for path, header, expected in (
            (self.small, "Checkpoint run Run-small\n", 0),
            (self.large, "Checkpoint run Run-small\n", 2),
            (self.large, "Checkpoint run Run-large\n" * 2, 2),
            (self.perf, "Checkpoint run Run-perf\n", 2),
        ):
            summary = self.records[path].replace("UE confirmed", header + "UE confirmed")
            with self.subTest(path=path, header=header), patch.dict(self.records, {path: summary}):
                self.assertEqual(self.assess()[0], expected)

    def test_success_labels_with_impossible_state(self):
        forged = re.sub(r"(job|fit|cash)=\d+", r"\g<1>=0", self.records[self.first])
        self.assertEqual(forged.count(" ok=1 "), 57)
        with patch.dict(self.records, {self.first: forged}):
            self.assertEqual(self.assess()[0], 2)
        for name, field, changed in (
            ("restored_defect", "rig=1", "rig=0"),
            ("Eli_shipped", "cash=648", "cash=461"),
            ("Nora_accepted", "job=1", "job=0"),
            ("Nora_checkout", "cash=513", "cash=648"),
            ("Nora_four_screws", "screws=4", "screws=3"),
            ("partial_lead_denied", "riser=1", "riser=0"),
            ("Nora_power", "rig=1", "rig=0"),
            ("Nora_hairpin", "cash=538", "cash=513"),
            ("Nora_paid_once", "cash=538", "cash=563"),
            ("pin_reload", "serial=6", "serial=0"),
            ("broken_seal_save", "screws=0", "screws=4"),
            ("peel_tab", "fit=2", "fit=3"),
        ):
            with self.subTest(name=name):
                original = self.records[self.second]
                line = next(row for row in original.splitlines() if f"POWER37 {name} " in row)
                self.assertIn(field, line)
                bad = original.replace(line, line.replace(field, changed))
                with patch.dict(self.records, {self.second: bad}):
                    self.assertEqual(self.assess()[0], 2)

    def test_invalid_evidence(self):
        for path, source, changed in (
            (self.large, "preset 2", "preset 1"),
            (self.small, "secondary 100%", "secondary 80%"),
            (self.large, "PASS - ", "FAIL - "),
            (self.large, "Run-large", ".."),
            (self.first, "ok=1", "ok=0"),
            (self.first, "POWER37 seed_M02", "POWER37 cold_running"),
            (self.first, "POWER37 seed_M02", "skipped"),
            (self.second, "chips=3", "chips=2"),
            (self.first, "VECTRA_POWER37_PASS", "VECTRA_POWER37_FAIL"),
            (self.second, "Log file closed", "Log interrupted"),
            (self.second, "3840x2160", "1920x1080"),
            (self.monitor, "-VectraGlassProfile", ""),
            (self.monitor, 'r.VSync = "0"', 'r.VSync = "1"'),
            (self.second, "shadow=2", "shadow=1"),
            (self.first, "Log file closed", "VECTRA_POWER37_PASS\nLog file closed"),
            (self.monitor, "VECTRA_MONITOR_PASS", "VECTRA_POWER37_PASS"),
            (self.monitor, 'r.ScreenPercentage = "100"', 'r.ScreenPercentage = "80"'),
            (self.monitor, str(Path("Run-perf/Saved")), "Run-other"),
            (self.perf, "average target missed", "average target met"),
            (self.perf, "Mean 83.3 FPS", "Mean 101 FPS"),
            (self.perf, "1% low", "Minimum"),
            (self.csv, "12,2,3,4", "nan,2,3,4"),
            (self.csv, "12,2,3,4", "16,2,3,4"),
        ):
            with self.subTest(source=source):
                self.assertIn(source, self.records[path])
                data = self.records[path].replace(source, changed, 1)
                with patch.dict(self.records, {path: data}):
                    self.assertEqual(self.assess()[0], 2)


if __name__ == "__main__":
    main()
