"""Check local launch policy and interruption detection without starting Unreal."""
import os
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase, main
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import Vectra
import WindowsRelease


class LocalLaunch(TestCase):
    def test_windows_stage_rejects_graphics_fallbacks(self):
        assets = WindowsRelease.RENDER_ASSETS
        WindowsRelease.verify_visuals(assets)
        for key in ("Vectra/Content/Vectra/Art/M_Envy.uasset",
                    "Vectra/Content/Vectra/Art/T_EnvyWorks.ubulk",
                    "Vectra/Content/Identity/Fonts/SourceCodePro-SemiBold.ttf",
                    "Engine/Content/EngineMaterials/Widget3DPassThrough_Opaque.uasset"):
            with self.subTest(asset=key), self.assertRaisesRegex(ValueError, "Missing visual assets"):
                WindowsRelease.verify_visuals(assets - {key})

    def test_outdoor_profile_evidence(self):
        studio = ('REALISM_GRAPHICS preset=4 percent=100 limit=-1 shadow=1 reflections=3 indirect=3 showFPS=0\n'
                  't.MaxFPS = "0"\nr.VSync = "0"\nr.DynamicRes.OperationMode = "0"\n'
                  'r.ScreenPercentage = "100"\nr.SecondaryScreenPercentage.GameViewport = "100"\n')
        self.assertTrue(Vectra.outdoor_settings_match(studio, 4, 100))
        for bad in (studio.replace('shadow=1', 'shadow=0'),studio.replace('percent=100', 'percent=83'),
                    studio.replace('FPS = "0"', 'FPS = "100"'),studio.replace('Sync = "0"', 'Sync = "1"'),
                    studio.replace('OperationMode = "0"', 'OperationMode = "2"'),
                    studio+studio.replace('indirect=3', 'indirect=1'),
                    studio+'r.ScreenPercentage = "83"', studio+'r.SecondaryScreenPercentage.GameViewport = "67"'):
            self.assertFalse(Vectra.outdoor_settings_match(bad, 4, 100))
        ssr = studio.replace('preset=4','preset=3').replace('shadow=1 reflections=3 indirect=3',
                                                            'shadow=2 reflections=1 indirect=2')
        self.assertFalse(Vectra.outdoor_settings_match(ssr, 2, 100))
        self.assertTrue(Vectra.outdoor_settings_match(ssr, 2, 100, True))
        self.assertFalse(Vectra.outdoor_settings_match(studio, 4, 100, True))

    def test_profile_isolation(self):
        with (TemporaryDirectory() as root, patch.object(Vectra, "ROOT", Path(root)),
              patch.object(Vectra.subprocess, "run", return_value=subprocess.CompletedProcess([], 1)) as run,
              patch("builtins.print")):
            logs = set()
            for preset in (4, 2, 2):
                Vectra.test_lab(Path("Engine"), "outdoorprofile", True, preset=preset, quality_ssr=preset==2)
                command = [str(a) for a in run.call_args.args[0]]
                self.assertEqual("-VectraQualitySSR" in command, preset==2)
                self.assertIn(f"-VectraPreset={preset}", command)
                profile = next(a.split("=",1)[1] for a in command if a.startswith("-UserDir="))
                log = next(a.split("=",1)[1] for a in command if a.startswith("-abslog="))
                self.assertEqual(Path(log).parent, Path(profile))
                self.assertTrue(Path(log).is_relative_to(Path(root)/"Saved/Performance"))
                logs.add(log)
            self.assertEqual(len(logs), 3)

    def test_solo_services(self):
        with patch.dict(os.environ, {"POWERSHELL_TELEMETRY_OPTOUT": "0", "UE_HORDE_URL": "unused"}):
            child = Vectra.tool_environment()
            self.assertEqual(os.environ["POWERSHELL_TELEMETRY_OPTOUT"], "0")
            self.assertEqual(os.environ["UE_HORDE_URL"], "unused")
        self.assertNotIn("UE_HORDE_URL", child)
        for key in ("VSCMD_SKIP_SENDTELEMETRY", "DOTNET_CLI_TELEMETRY_OPTOUT", "POWERSHELL_TELEMETRY_OPTOUT"):
            self.assertEqual(child[key], "1")
        self.assertEqual(child["OTEL_SDK_DISABLED"], "true")
        args = " ".join(Vectra.SOLO_OPTIONS)
        for option in ("-NoEOS", "-UDPMESSAGING_TRANSPORT_ENABLE=false",
                       "RuntimeTelemetry", "EditorTelemetry", "ModelContextProtocol",
                       "bEnableHttp=False", "bUseNullHttp=True", "bSendUsageData=False",
                       "bSendUnattendedBugReports=False", "SendTelemetry=False"):
            with self.subTest(option=option):
                self.assertIn(option, args)

    def test_prelaunch_environment(self):
        # The probe reads only the opt-out values. No project or game data.
        shell = shutil.which("pwsh")
        if not shell:
            self.skipTest("pwsh is not available for the startup check")
        check = ("if ($env:POWERSHELL_TELEMETRY_OPTOUT -ne '1' -or "
                 "$env:DOTNET_CLI_TELEMETRY_OPTOUT -ne '1' -or "
                 "$env:VSCMD_SKIP_SENDTELEMETRY -ne '1') {exit 1}")
        subprocess.run([shell, "-NoProfile", "-NonInteractive", "-Command", check],
                       env=Vectra.tool_environment(), timeout=15, check=True)

    def test_reflex_fallback_is_isolated(self):
        with (patch.object(Vectra, "find_engine", return_value=Path("Engine")),
              patch.object(Vectra, "built_module_is_current", return_value=True),
              patch.object(Vectra, "test_lab", return_value=0) as qa,
              patch.object(sys, "argv", ["Vectra.py", "graphics", "--no-build", "--no-reflex"])):
            self.assertEqual(Vectra.main(), 0)
            self.assertTrue(qa.call_args.kwargs["no_reflex"])
            self.assertNotIn("-VectraNoReflex", Vectra.SOLO_OPTIONS)
            with (patch.object(sys, "argv", ["Vectra.py", "play", "--no-reflex"]),
                  patch("sys.stderr"), self.assertRaises(SystemExit)):
                Vectra.main()

    def test_no_implicit_build(self):
        with (patch.object(Vectra, "find_engine", return_value=Path("Engine")),
              patch.object(Vectra, "built_module_is_current", return_value=False),
              patch.object(Vectra.subprocess, "run") as child,
              patch.object(sys, "argv", ["Vectra.py", "graphics", "--workspace", "--no-build"]),
              patch("builtins.print")):
            self.assertEqual(Vectra.main(), 2)
            child.assert_not_called()

    def test_qa_and_restart_inherit_optouts(self):
        with (TemporaryDirectory() as root, patch.object(Vectra, "ROOT", Path(root)),
              patch.dict(os.environ, {"POWERSHELL_TELEMETRY_OPTOUT": "0"}),
              patch.object(Vectra.subprocess, "run", return_value=subprocess.CompletedProcess([], 1)) as run,
              patch("builtins.print")):
            graphics_profile = Path(root) / "Saved/GraphicsTests/Run-launch"
            graphics_profile.mkdir(parents=True)
            with self.assertRaisesRegex(ValueError, "dedicated test profile"):
                Vectra.test_lab(Path("Engine"), "graphics", save_profile=Path(root) / "QA")
            run.assert_not_called()
            for mode in ("graphics", "graphicsrestart", "outdooraudio", "profile"):
                # Stop at the launch boundary, before any engine runs.
                Vectra.test_lab(Path("Engine"), mode, save_profile=graphics_profile if mode.startswith("graphics") else None)
                command = run.call_args.args[0]
                if mode.startswith("graphics"):
                    self.assertIn(f"-UserDir={graphics_profile}", command)
                self.assertEqual(run.call_args.kwargs["env"]["POWERSHELL_TELEMETRY_OPTOUT"], "1")
                self.assertTrue(all(opt in command for opt in Vectra.SOLO_OPTIONS))
                self.assertFalse(any("Saved/Player" in str(a).replace(chr(92), "/") for a in command))
            self.assertEqual(run.call_count, 4)

    def test_build_editor_and_play_inherit_optouts(self):
        # Mock both process entry points. Never open the editor or real save directory.
        with (TemporaryDirectory() as root, patch.object(Vectra, "ROOT", Path(root)),
              patch.dict(os.environ, {"POWERSHELL_TELEMETRY_OPTOUT": "0"}),
              patch.object(Vectra, "find_engine", return_value=Path("Engine")),
              patch.object(Vectra, "built_module_is_current", return_value=True),
              patch.object(Vectra, "workspace_environment"),
              patch.object(Vectra, "game_resolution", return_value="-windowed"),
              patch.object(Vectra.subprocess, "run", return_value=subprocess.CompletedProcess([], 0)) as build,
              patch.object(Vectra.subprocess, "Popen") as launch,
              patch("builtins.print")):
            for mode in ("build", "editor", "play"):
                with self.subTest(mode=mode), patch.object(sys, "argv", ["Vectra.py", mode]):
                    self.assertEqual(Vectra.main(), 0)
            self.assertEqual(build.call_count, 2)
            self.assertEqual(launch.call_count, 2)
            for call in build.call_args_list + launch.call_args_list:
                self.assertEqual(call.kwargs["env"]["POWERSHELL_TELEMETRY_OPTOUT"], "1")
            self.assertEqual(os.environ["POWERSHELL_TELEMETRY_OPTOUT"], "0")
            self.assertIn("-NoEOS", launch.call_args.args[0])
            self.assertIn("-nosplash", launch.call_args.args[0])
            splash = Path(root) / "Content/Splash/Splash.png"
            splash.parent.mkdir(parents=True)
            splash.touch()
            for mode in ("play", "lab"):
                with self.subTest(splash=mode), patch.object(sys, "argv", ["Vectra.py", mode]):
                    self.assertEqual(Vectra.main(), 0)
                    self.assertEqual("-nosplash" in launch.call_args.args[0], mode == "lab")

    def test_last_session(self):
        with TemporaryDirectory() as root:
            path = Path(root) / "Previous.log"
            self.assertFalse(Vectra.interrupted_play(path))
            for prefix, expected in ((b"", False), (b"LogInit", False),
                                     (b"VECTRA_PLAY_STARTED", True),
                                     (b"VECTRA_PLAY_STARTED" + b"." * 300000, True),
                                     (b"VECTRA_AREA gate", True),
                                     (b"REALISM_GRAPHICS preset=2", True)):
                path.write_bytes(prefix)
                self.assertEqual(Vectra.interrupted_play(path), expected)
                for ending in (b"VECTRA_PLAY_ENDED", b"LogExit: Exiting.", b"Log file closed,"):
                    path.write_bytes(prefix + ending)
                    self.assertFalse(Vectra.interrupted_play(path))
                    self.assertEqual(path.read_bytes(), prefix + ending)


if __name__ == "__main__":
    main()
