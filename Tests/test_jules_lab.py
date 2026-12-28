"""CPU-only provider boundaries for Night Drive. Never launches a service or a model."""
from contextlib import nullcontext
import json
from pathlib import Path
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import JulesLab as lab


def answer(tally):
    return json.dumps({"tally": tally, "style": lab.STYLES[tally]})


class JulesLabTests(unittest.TestCase):
    def test_both_tallies_are_independent_of_outcome(self):
        self.assertEqual(set(lab.TRIALS), {(c, t) for c in lab.CASES for t in lab.STYLES})
        for case in lab.CASES:
            _, first = lab.request_for("local", case, "red", "")
            _, second = lab.request_for("local", case, "green", "")
            self.assertNotEqual(first.pop("images"), second.pop("images"))
            self.assertEqual(first, second)
            self.assertNotIn("tools", first)
        path, ace = lab.request_for("ace", "quiet", "green", "session")
        self.assertEqual((path, ace["UserId"]), ("/chat", "session"))
        self.assertEqual(set(ace), {"UserId", "Query"})
        self.assertIn("light is green", ace["Query"])

    def test_text_control_matches_ace_instructions_without_pixels(self):
        for case, tally in lab.TRIALS:
            _, ace = lab.request_for("ace", case, tally, "session")
            path, control = lab.request_for("local-text", case, tally, "")
            self.assertEqual(path, "/api/generate")
            self.assertEqual(control["prompt"], ace["Query"])
            self.assertNotIn("images", control)

    def test_dialogue_prompt_is_identical_and_hides_scoring_key(self):
        path, ace = lab.dialogue_request("ace-dialogue", "session")
        local_path, local = lab.dialogue_request("local-dialogue", "")
        self.assertEqual((path, local_path), ("/chat", "/api/generate"))
        self.assertEqual(ace["Query"], local["prompt"])
        with patch.object(lab, "EXPECTED", ("X", "Y", "Z", "Q")):
            self.assertEqual(local, lab.dialogue_request("local-dialogue", "")[1])
            self.assertEqual(ace, lab.dialogue_request("ace-dialogue", "session")[1])
        options = local["format"]["properties"]["answers"]
        self.assertEqual((options["minItems"], options["maxItems"]), (4, 4))
        self.assertEqual(options["items"]["enum"], list(lab.LINES))
        self.assertGreater(len(lab.LINES), 4)
        self.assertIn("1400 RPM, Quiet yes", local["prompt"])
        self.assertIn("1180 RPM, Quiet no", local["prompt"])
        self.assertNotIn("tools", local)

    def test_individual_turn_uses_same_question_and_menu(self):
        for i, q in enumerate(lab.QUESTIONS):
            _, ace=lab.one_turn("ace",i)
            _, local=lab.one_turn("local",i)
            self.assertEqual(local["prompt"],ace["Query"])
            self.assertIn(q,local["prompt"])
            self.assertEqual(list(lab.LINES),local["format"]["properties"]["answer"]["enum"])
        self.assertEqual(lab.turn_id('{"answer":"G"}'),"G")
        for invalid in ['{"answer":"G","cash":3}','{"answer":"I"}','{"answer":["G"]}',
                        '{"answer":"G","answer":"F"}','{"answer":"G"} extra']:
            self.assertIsNone(lab.turn_id(invalid))

    def test_dialogue_only_allows_exact_key_and_ids(self):
        for bad in [None, {}, "[]", "null", '{"answers":"CGAD"}',
                    '{"answers":["C","G","A","D"],"tools":[]}',
                    '{"answers":["C","G","A","D"],"answers":["C","G","A","D"]}',
                    '{"answers":["C","G","A","D","A"]}', '{"answers":["C","G","A"]}',
                    '{"answers":["C","G","A",{}]}', '{"answers":["C","G","A","approve"]}']:
            with self.subTest(bad=bad):
                self.assertIsNone(lab.checked_answers(bad))

    @patch.object(lab.studio, "workload", return_value=nullcontext())
    @patch.object(lab, "provider_session", return_value=nullcontext(12345))
    @patch.object(lab, "gpu_sample", return_value=dict(used_mib=6200))
    @patch.object(lab, "api")
    def test_dialogue_single_local_request_and_batch_telemetry(self, api, gpu, session, lock):
        api.side_effect = [
            dict(done=True, model=lab.studio.MODEL, load_duration=1500000, eval_duration=4000000,
                 response='{"answers":["C","G","A","D"]}'),
            {"models": [dict(name=lab.studio.MODEL, size_vram=2048 * 2**20)]}]
        report = lab.run("local-dialogue")
        session.assert_called_once_with("local", False)
        lock.assert_called_once_with()
        self.assertEqual([call.args[1] for call in api.call_args_list], ["/api/generate", "/api/ps"])
        self.assertTrue(report["passed"])
        self.assertEqual(report["correct"], 4)
        self.assertEqual(report["batch"]["model_vram_mib"], 2048)
        self.assertEqual(report["batch"]["device_used_mib"], 6200)
        self.assertEqual(report["batch"]["load_duration_ms"], 1.5)
        self.assertEqual(report["batch"]["eval_duration_ms"], 4)
        self.assertTrue(all("elapsed_ms" not in r for r in report["rows"]))

    @patch.object(lab.studio, "workload", return_value=nullcontext())
    @patch.object(lab, "provider_session", return_value=nullcontext(9000))
    @patch.object(lab, "gpu_sample", return_value=None)
    @patch.object(lab, "api", return_value='{"answers":["C","A","G","D"]}')
    def test_ace_dialogue_rejects_swapped_intent_answers(self, api, gpu, session, lock):
        report = lab.run("ace-dialogue", True)
        session.assert_called_once_with("ace", True)
        lock.assert_called_once_with()
        self.assertEqual(api.call_count, 1)
        self.assertTrue(report["valid_shape"])
        self.assertFalse(report["passed"])
        self.assertEqual(report["correct"], 2)
        self.assertEqual([r["answer_id"] for r in report["rows"]], ["C", None, None, "D"])

    def test_deadlines_distinguish_cold_model_from_repeat_work(self):
        self.assertEqual(lab.allowance(None, 300), 180)
        self.assertEqual(lab.allowance(dict(elapsed_ms=120000), 300), 90)
        self.assertEqual(lab.allowance(dict(elapsed_ms=37000, load_duration_ms=36000), 300), 30)
        self.assertEqual(lab.allowance(dict(elapsed_ms=25000), 300), 60)
        self.assertEqual(lab.allowance(None, 7), 7)

    @patch.object(lab, "row")
    def test_unfinished_matrix_retains_completed_timing_but_cannot_pass(self, row):
        row.side_effect = [dict(elapsed_ms=55000, accepted=True), TimeoutError("no response")]
        report = lab.matrix("local", 2, time.monotonic() + 200)
        self.assertFalse(report["passed"])
        self.assertEqual(report["error"], "TimeoutError")
        self.assertEqual(report["first_request_ms"], 55000)
        self.assertIsNone(report["repeat_mean_ms"])
        row.reset_mock()
        self.assertFalse(lab.matrix("local", 2, time.monotonic() - 1)["passed"])
        row.assert_not_called()

    @patch.object(lab.studio, "workload", return_value=nullcontext())
    @patch.object(lab, "provider_session", return_value=nullcontext(12345))
    @patch.object(lab, "gpu_sample", return_value=None)
    @patch.object(lab, "row")
    def test_paired_control_reuses_server_and_reports_each_matrix_separately(self, row, gpu, session, lock):
        row.side_effect = lambda p, *args, **kwargs: dict(accepted=p == "local", elapsed_ms=100)
        result = lab.run("local-paired")
        session.assert_called_once_with("local", False)
        lock.assert_called_once_with()
        self.assertEqual(row.call_count, 8)
        self.assertFalse(result["passed"])
        self.assertTrue(result["vision_passed"])
        self.assertFalse(result["text_control"]["passed"])
        self.assertEqual(result["text_control"]["tally_input"], "text")

    def test_only_matching_tally_and_exact_permitted_reading(self):
        for tally, style in lab.STYLES.items():
            self.assertEqual(lab.checked_style(answer(tally), tally), style)
        for text in ["", answer("red"), None, [], "warm", "{}", "null", "x" * 129,
                     '{"style":"direct","tally":"green"}',
                     '{"style":"pay","style":"warm","tally":"green"}',
                     '{"style":"warm","tally":"green","command":"approve"}',
                     answer("green") + "new job"]:
            with self.subTest(text=text):
                self.assertIsNone(lab.checked_style(text, "green"))

    def test_ace_complete_and_fragmented(self):
        obj = answer("green")
        clean = json.dumps({"Response": {"CleanedText": obj}})
        self.assertEqual(lab.ace_text(clean), obj)
        stream = "".join(json.dumps({"Response": {"Text": text, "IsFinal": False}})
                         for text in [obj[:6], obj[6:]])
        end = '{"Response":{"IsFinal":true}}'
        self.assertEqual(lab.ace_text(stream + end), obj)
        for bad in [stream, stream + end + end, "", "{}", clean + clean]:
            with self.assertRaises(RuntimeError):
                lab.ace_text(bad)

    def test_manifest_must_include_complete_vision_projector(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            manifest = root / "manifests/registry.ollama.ai/library/qwen3.5/9b"
            manifest.parent.mkdir(parents=True)
            (root / "blobs").mkdir()
            layers = []
            for index, kind in enumerate(("model", "projector")):
                digest = "sha256:" + str(index) * 64
                layers.append(dict(digest=digest, size=3, mediaType="application/vnd.ollama.image." + kind))
                manifest.write_text(json.dumps(dict(layers=layers)))
                blob = root / "blobs" / digest.replace(":", "-")
                blob.write_bytes(b"one")
                self.assertEqual(lab.installed(root), bool(index))
            blob.write_bytes(b"no")
            self.assertFalse(lab.installed(root))

    @patch.object(lab, "api")
    def test_probe_and_offline_consent_do_not_send_prompts(self, api):
        api.side_effect = ConnectionRefusedError
        self.assertFalse(lab.run("status")["ace_loopback_http_ready"])
        api.assert_called_once_with(9000, "/isReady", timeout=2)
        api.reset_mock()
        with self.assertRaises(RuntimeError):
            with lab.provider_session("ace", False):
                self.fail("Unverified deployment must not receive prompts")
        api.assert_not_called()

    @patch.object(lab, "api")
    def test_incomplete_or_different_model_fails(self, api):
        for edit in [dict(done=False), dict(done_reason="length"), dict(model="other")]:
            api.return_value = dict(model=lab.studio.MODEL, done=True, response=answer("red")) | edit
            with self.assertRaises(RuntimeError):
                lab.row("local", 1, "", "noisy", "red")

    @patch.object(lab, "provider_session", return_value=nullcontext(12345))
    @patch.object(lab, "gpu_sample", return_value=None)
    @patch.object(lab, "api")
    def test_provider_evidence_is_separate_from_real_game(self, api, device, provider):
        def infer(port, path, body=None, timeout=None):
            if path == "/api/ps":
                return {"models": [{"name": lab.studio.MODEL, "size_vram": 1024**3}]}
            self.assertEqual((port, path), (12345, "/api/generate"))
            tally = next(c for c in lab.STYLES if body["images"] == [lab.tally_pattern(c)])
            return dict(response=answer(tally), done=True, model=lab.studio.MODEL)
        api.side_effect = infer
        with patch.object(lab.studio, "workload", return_value=nullcontext()) as lock:
            report = lab.run("local")
        lock.assert_called_once_with()
        self.assertTrue(report["passed"])
        self.assertEqual([x["style"] for x in report["rows"]], ["warm", "direct", "direct", "warm"])
        for row in report["rows"]:
            self.assertIsNone(row["device_used_mib"])
            self.assertEqual(row["model_vram_mib"], 1024)
            self.assertNotIn("response", row)
        self.assertNotIn("fps", report)

    @patch.object(lab, "provider_session", return_value=nullcontext(12345))
    @patch.object(lab, "gpu_sample", return_value=None)
    @patch.object(lab, "api", return_value='{"style":"warm","tally":"green","money":5000}')
    def test_rejected_ace_reply_cannot_echo_or_change_state(self, api, device, provider):
        with patch.object(lab.studio, "workload", return_value=nullcontext()):
            report = lab.run("ace", True)
        self.assertFalse(report["passed"])
        self.assertTrue(all(not x["accepted"] and x["style"] is None for x in report["rows"]))
        self.assertNotIn("money", json.dumps(report))

    @patch.object(lab, "HTTPConnection")
    def test_http_redirects_and_oversized_response_fail_closed(self, http):
        response = http.return_value.getresponse.return_value
        for code in [302, 200]:
            response.status = code
            response.read.return_value = b"A" * (lab.MAX_REPLY + 1)
            with self.assertRaises(RuntimeError):
                lab.api(9000, "/chat", {})
        http.assert_called_with("127.0.0.1", 9000, timeout=90)
        self.assertEqual(http.return_value.close.call_count, 2)


if __name__ == "__main__":
    unittest.main()
