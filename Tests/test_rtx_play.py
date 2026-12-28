"""Offline launch and evidence checks. No SDK, UE processes, or player profiles."""
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import RTXLab
import RTXOverlay
import RTXPlay

V = dict(SOLO_OPTIONS=["-NoEOS"], VIEWPORT_LOG="-log", NATIVE_SCALE="r.ScreenPercentage",
         game_resolution=lambda _: "-Res=3840x2160wf", interrupted_play=lambda _: False)
BASE = Path("Engine")
QA = RTXPlay.LAB / "Saved/RTXChecks/QA"
AUDIO = ("FAudioMixerWasapi initialized:\nStarting AudioMixerPlatformInterface::RunInternal()\n"
         "VECTRA_AIRWAVES 208\nVECTRA_ROOM_TAKES 89\n")


def feature(scale=100):
    src, quality = ("3840x2160", "DLAA") if scale == 100 else ("2573x1448", "MaxQuality")
    return (f"RTX_LAB temporal=3 scale={scale} available=1 enabled=1\n"
            f"Creating   NGX DLSS Feature  SrcRect=[0x0->{src}], DestRect=[0x0->3840x2160], "
            f"NGXPerfQuality={quality}(5), DenoiseMode=Off\n")


def route(scale):
    return (AUDIO + feature(scale) + "VECTRA_OUTDOOR_STEP\nVECTRA_ROUTE_RAIN 1.00 damp=1.00\n" * 26
            + "VECTRA_ROUTE_RADIO 1\nVECTRA_OUTDOOR_PASS\nLog file closed\n"
            f"REALISM_GRAPHICS preset=2 percent={scale} limit=0 shadow=2 reflections=2 indirect=2 showFPS=0\n"
            f'r.ScreenPercentage = "{scale}"\nr.SecondaryScreenPercentage.GameViewport = "100"\n'
            'r.DynamicRes.OperationMode = "0"\nr.VSync = "0"\nt.MaxFPS = "0"\n'
            + "".join(f'{k} = "{v}"\n' for k, v in RTXPlay.QUALITY_CONTROLS.items()))


class RTXLightingTests(unittest.TestCase):
    def test_reject_costlier_shadows_after_switch_to_dlss(self):
        for mode, scale in (("dlaa", 100), ("dlss", 67)):
            report = route(scale).replace('RayCountDirectional = "3"', 'RayCountDirectional = "6"')
            with self.assertRaises(ValueError):
                RTXPlay.verify_log(report, mode)


class RTXTests(unittest.TestCase):
    def test_single_reflex_provider(self):
        def enabled(desc):
            return {p["Name"] for p in json.loads(desc)["Plugins"] if p.get("Enabled")}
        play = enabled(RTXLab.descriptor(playable=True))
        old = enabled(RTXLab.descriptor())
        self.assertEqual({"DLSS", "StreamlineNGXCommon"}, play.intersection(RTXLab.PLUGINS))
        self.assertIn("Reflex", play)
        self.assertNotIn("Reflex", old)
        self.assertIn("StreamlineReflex", old)
        self.assertNotIn("DLSS", enabled((RTXPlay.GAME / "Vectra.uproject").read_bytes()))

    def test_compatible_controls(self):
        changes = RTXOverlay.preflight(playable=True)
        def source(name):
            return changes[Path("Source/Vectra") / name].decode()
        self.assertIn('TEXT("DLSS"),TEXT("DLAA")', source("SettingsView.inl"))
        self.assertIn("Graphics.Temporal!=3", source("FirstOrderScreen.cpp"))
        self.assertIn("RTX_PLAY_FALLBACK", source("RealismGraphics.cpp"))
        self.assertIn("NativeQuality=Preset==2 && (Percent()==100 || Temporal==3);",
                      source("RealismGraphics.cpp"))
        self.assertIn("RTXPlayTitleQA", source("VectraLab.cpp"))
        self.assertNotIn(b"RTXPlayTitleQA", b"".join(RTXOverlay.preflight().values()))
        self.assertFalse(any(path.suffix == ".pcm" for path in RTXLab.project_files()))

    def test_actual_play(self):
        args = RTXPlay.game_args(V, BASE, RTXPlay.PROFILE)
        for option in ("-game", "-Res=3840x2160wf", "-NoEOS", "-d3d12", f"-UserDir={RTXPlay.PROFILE}"):
            self.assertIn(option, args)
        for option in ("-nosound", "-RenderOffscreen", "-VectraLab", "-RTXPlayTest", "-VectraWalkTest"):
            self.assertNotIn(option, args)

    def test_no_shared_saves(self):
        for profile, mode in ((RTXPlay.PROFILE, "title"), (QA, None), (RTXPlay.GAME, "dlss")):
            with self.assertRaises(ValueError):
                RTXPlay.game_args(V, BASE, profile, mode)

    def test_profile_arguments(self):
        for mode, index in (("dlss", 1), ("dlaa", 3)):
            args = RTXPlay.game_args(V, BASE, QA, mode)
            for option in ("-RTXPlayTest", "-VectraRainRoute", "-VectraPreset=2", f"-VectraScale={index}",
                           "-ResX=3840", "-ResY=2160"):
                self.assertIn(option, args)
            self.assertNotIn("-nosound", args)

    def test_evidence_requires_real_ngx(self):
        for mode, scale in (("dlaa", 100), ("dlss", 67)):
            report = route(scale)
            self.assertTrue(RTXPlay.verify_log(report, mode))
            for broken in ("Creating", "VECTRA_ROUTE_RADIO 1", "VECTRA_OUTDOOR_STEP", "DenoiseMode=Off",
                           "enabled=1", "DestRect=[0x0->3840x2160]", "VECTRA_ROUTE_RAIN", "FAudioMixerWasapi"):
                with self.assertRaises(ValueError):
                    RTXPlay.verify_log(report.replace(broken, "", 1), mode)

    def test_no_upscaling_in_native_result(self):
        with self.assertRaises(ValueError):
            RTXPlay.verify_log(route(100).replace("SrcRect=[0x0->3840x2160]", "SrcRect=[0x0->2573x1448]"), "dlaa")

    def test_balanced_keeps_native_dlaa(self):
        args = RTXPlay.game_args(V, BASE, QA, "balanced")
        self.assertIn("-VectraPreset=1", args)
        self.assertIn("-VectraScale=3", args)
        with self.assertRaises(ValueError):
            RTXPlay.verify_log(route(100), "balanced")
        report = route(100).replace("preset=2", "preset=1").replace(
            "shadow=2 reflections=2 indirect=2", "shadow=1 reflections=1 indirect=1")
        self.assertTrue(RTXPlay.verify_log(report, "balanced"))

    def test_fallback(self):
        report = (AUDIO + "VECTRA_PLAY_STARTED\nRTX_PLAY_FALLBACK\nRTX_PLAY_TITLE temporal=0 scale=100 title=1\n"
                  "RTX_LAB temporal=0 scale=100 available=0 enabled=0\nLog file closed")
        self.assertFalse(RTXPlay.verify_log(report, "fallback"))
        with self.assertRaises(ValueError):
            RTXPlay.verify_log(report + "\n" + feature(), "fallback")


if __name__ == "__main__":
    unittest.main()
