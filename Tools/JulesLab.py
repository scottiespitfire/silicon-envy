"""Night Drive offline voice-direction experiment. No world state or model text enters the game.

    python -I -B Tools/JulesLab.py status
    python -I -B Tools/JulesLab.py local
    python -I -B Tools/JulesLab.py local-text
    python -I -B Tools/JulesLab.py local-paired
    python -I -B Tools/JulesLab.py ace --offline-ace
    python -I -B Tools/JulesLab.py local-dialogue
    python -I -B Tools/JulesLab.py ace-dialogue --offline-ace
    python -I -B Tools/JulesLab.py local-turns
    python -I -B Tools/JulesLab.py ace-turns --offline-ace

Run exclusively. ACE needs a separately provisioned offline ACE Agent 4.0
Chat Engine on loopback port 9000. Use --offline-ace only after verifying
the engine and its dependencies have no hosted LLM, tools or paid services.
ACE receives a textual tally description, matched by the local-text control.
The local vision trial sees only test-pattern pixels for the tally.
local-paired adds the matched text control after the vision matrix, reusing the loaded model.
The dialogue modes send one batch of four synthetic questions. The elapsed
time covers the entire batch, never an estimate of a single player's turn.
The turns modes run four separate questions and report the first request
and warm repeats independently. They never advance the game or a save.
These are provider timings. Measure the native game separately with StudioCapture.
"""
import argparse
import base64
import contextlib
from http.client import HTTPConnection, HTTPException
import json
import os
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import sys
import time
import uuid
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import StudioLocal as studio


MODELS = Path.home() / ".ollama/models"
HOST = "127.0.0.1"
ACE_PORT = 9000
MAX_REPLY = 65536
FIRST_SECONDS, MAX_WARM_SECONDS, RUN_SECONDS = 180, 90, 360
STYLES = {"green": "warm", "red": "direct"}
CASES = {
    "quiet": "8 GB delivered. Quiet award earned. Final fan 1180 RPM below 1400. Jules can record again.",
    "noisy": "8 GB delivered. No Quiet award. Final fan 1580 RPM above 1400. Microphone still picks up fan noise.",
}
TRIALS = (("quiet", "green"), ("noisy", "red"), ("quiet", "red"), ("noisy", "green"))
SCHEMA = {"type": "object", "additionalProperties": False, "required": ["tally", "style"],
          "properties": {"tally": {"type": "string", "enum": list(STYLES)},
                         "style": {"type": "string", "enum": list(STYLES.values())}}}
RULE = ('Jules, read the studio light, not the job result. Red means direct, green means warm. '
        'Only output JSON {"tally":"red|green","style":"direct|warm"}. Choose one value per field.')

# Alternatives drawn from JulesConversation.h. The same full menu, including
# distractors, is available for every question. Never provide a case-specific enum.
LINES = {
    "A": "Both Sam and Hana sent notes. Check Mail.",
    "B": "The slip has no final RPM reading.",
    "C": "The final fan speed has to be below my limit. Equal won't cut it.",
    "D": "The last reading was fine. I need Quiet across the run too.",
    "E": "Play the spot again from the call archive.",
    "F": "Just Sam's note is left in Mail.",
    "G": "Remember that clock? I let it tick twice before I thanked you on air.",
    "H": "Yes, we can try again. Open my brief in PC Mail.",
}
QUESTIONS = (
    "Final 1400 RPM, Quiet yes. 'Did I squeak by on that last tick?'",
    "After the show, 'What came through on the mic between songs this time?'",
    "After the show, 'Did anybody bite after you gave us a shout?'",
    "Final 1180 RPM, Quiet no. 'So how come that low reading didn't get us the nod?'",
)
EXPECTED = ("C", "G", "A", "D")
DIALOGUE_SCHEMA = {"type": "object", "additionalProperties": False, "required": ["answers"],
                   "properties": {"answers": {"type": "array", "minItems": len(QUESTIONS),
                                               "maxItems": len(QUESTIONS),
                                               "items": {"type": "string", "enum": list(LINES)}}}}


def dialogue_request(provider, session):
    """Four independent receipts/intents, one immutable prompt shared by both providers."""
    prompt = ("Pick Jules's most relevant truthful line for each question independently. "
              "Stable 8 GB orders need Quiet over the full run AND 0 < final RPM < 1400. "
              "For both show questions: signed 1180 RPM with Quiet, the open-mic show finished. "
              "On a prior call Jules told the builder the fan drowned out a wall clock. "
              "Sam and Hana have pending inquiries.\n"
              + "\n".join(f"{key}: {line}" for key, line in LINES.items())
              + "\n" + "\n".join(f"{i}. {q}" for i, q in enumerate(QUESTIONS, 1))
              + '\nReturn JSON with one key "answers", an ordered array of four letter IDs only.')
    if provider == "ace-dialogue":
        return "/chat", {"UserId": session, "Query": prompt}
    if provider != "local-dialogue":
        raise ValueError("Unknown dialogue provider")
    return "/api/generate", dict(model=studio.MODEL, stream=False, think=False, prompt=prompt,
                                 format=DIALOGUE_SCHEMA, keep_alive="2m",
                                 options=dict(temperature=0, num_ctx=2048, num_predict=64))


def tally_pattern(tally):
    """Small synthetic RGB fixture. No desktop, game or player imagery is read."""
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
    edge = 112
    rgb = {"green": b"\x00\xff\x00", "red": b"\xff\x00\x00"}[tally]
    rows = (b"\0" + rgb * edge) * edge
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", edge, edge, 8, 2, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))
    return base64.b64encode(png).decode("ascii")


def request_for(provider, case, tally, session):
    facts = CASES[case]
    if tally not in STYLES:
        raise ValueError("Unknown fixture")
    text = f"{RULE}\n{facts} The tally light is {tally}."
    if provider == "ace":
        return "/chat", {"UserId": session, "Query": text}
    if provider not in ("local", "local-text"):
        raise ValueError("Unknown provider")
    body = dict(model=studio.MODEL, stream=False, think=False, format=SCHEMA, keep_alive="2m",
                options=dict(temperature=0, num_ctx=2048, num_predict=48))
    if provider == "local":
        body.update(system=RULE, prompt=facts + " Read the attached image of the tally light.",
                    images=[tally_pattern(tally)])
    else:
        body.update(prompt=text)
    return "/api/generate", body


def strict_object(raw):
    def unique(pairs):
        if len(dict(pairs)) != len(pairs):
            raise ValueError("Duplicate keys")
        return dict(pairs)
    if not isinstance(raw, str) or len(raw) > 128:
        return None
    try:
        return json.loads(raw, object_pairs_hook=unique)
    except ValueError:
        return None


def checked_style(raw, expected):
    """The game consumes just one allowlisted ID. No substitutions or free text."""
    value = strict_object(raw)
    if value == {"tally": expected, "style": STYLES[expected]}:
        return value["style"]
    return None


def checked_answers(raw):
    value = strict_object(raw)
    if not isinstance(value, dict) or set(value) != {"answers"}:
        return None
    answers = value["answers"]
    if (isinstance(answers, list) and len(answers) == len(QUESTIONS)
            and all(isinstance(a, str) and a in LINES for a in answers)):
        return answers
    return None


def api(port, path, body=None, timeout=90):
    """Use direct loopback with no proxy, credentials, redirects or endpoint overrides."""
    conn = HTTPConnection(HOST, port, timeout=timeout)
    try:
        conn.request("POST" if body is not None else "GET", path,
                     json.dumps(body) if body is not None else None, {"Content-Type": "application/json"})
        response = conn.getresponse()
        if response.status != 200:
            raise RuntimeError(f"Local provider HTTP {response.status}")
        if path == "/isReady":
            return True
        payload = response.read(MAX_REPLY + 1)
        if len(payload) > MAX_REPLY:
            raise RuntimeError("Local response too large")
        if path == "/chat":
            return ace_text(payload.decode("utf-8"))
        result = json.loads(payload)
        if not isinstance(result, dict) or result.get("error"):
            raise RuntimeError("Invalid Ollama response")
        return result
    finally:
        conn.close()


def ace_text(data):
    """ACE Agent chat_client.py: Response.CleanedText or Text chunks plus IsFinal."""
    decoder = json.JSONDecoder()
    text = ""
    data = data.strip()
    while data:
        item, end = decoder.raw_decode(data)
        data = data[end:].lstrip()
        record = item.get("Response") if isinstance(item, dict) else None
        if not isinstance(record, dict):
            break
        if "CleanedText" in record and "IsFinal" not in record and not text and not data:
            return record["CleanedText"]
        if record.get("IsFinal") is True and not data:
            return text
        if record.get("IsFinal") is not False or not isinstance(record.get("Text"), str):
            break
        text += record["Text"]
    raise RuntimeError("Unexpected or incomplete ACE response")


def installed(models):
    """Verify local model and projector presence without launching a service or pulling data."""
    manifest = models / "manifests/registry.ollama.ai/library/qwen3.5/9b"
    try:
        layers = json.loads(manifest.read_bytes())["layers"]
        for kind in ("model", "projector"):
            layer = next(x for x in layers if x["mediaType"] == "application/vnd.ollama.image." + kind)
            digest = layer["digest"]
            if not isinstance(digest, str) or not digest.startswith("sha256:") or len(digest) != 71:
                return False
            if any(c not in "0123456789abcdef" for c in digest[7:]):
                return False
            if not 0 < layer["size"] == (models / "blobs" / digest.replace(":", "-")).stat().st_size:
                return False
    except (ValueError, TypeError, KeyError, OSError, StopIteration):
        return False
    return True


@contextlib.contextmanager
def provider_session(provider, offline_ace):
    if provider == "ace":
        if not offline_ace:
            raise RuntimeError("Verify offline ACE configuration before passing --offline-ace")
        api(ACE_PORT, "/isReady", timeout=2)
        yield ACE_PORT
        return
    exe = shutil.which("ollama.exe")
    if provider not in ("local", "local-text") or not exe or not installed(MODELS):
        raise RuntimeError("Local Qwen model and vision projector required")
    with socket.socket() as sock:
        sock.bind((HOST, 0))
        port = sock.getsockname()[1]
    home = studio.LOCAL / "jules-lab"
    home.mkdir(exist_ok=True)
    env = dict(os.environ, OLLAMA_HOST=f"{HOST}:{port}", OLLAMA_MODELS=str(MODELS),
               OLLAMA_NO_CLOUD="1", OLLAMA_NOPRUNE="1", OLLAMA_NUM_PARALLEL="1",
               HOME=str(home), USERPROFILE=str(home))
    with (home / f"serve-{uuid.uuid4().hex[:12]}.log").open("xb") as log:
        proc = subprocess.Popen([exe, "serve"], cwd=home, env=env, stdin=subprocess.DEVNULL,
                                stdout=log, stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            for _ in range(30):
                if proc.poll() is not None:
                    raise RuntimeError("Local Ollama server exited")
                try:
                    api(port, "/api/version", timeout=.5)
                    break
                except (OSError, HTTPException):
                    time.sleep(.1)
            else:
                raise RuntimeError("Local Ollama startup timed out")
            try:
                yield port
            finally:
                with contextlib.suppress(OSError, ValueError, RuntimeError, HTTPException):
                    api(port, "/api/generate", dict(model=studio.MODEL, keep_alive=0, stream=False), timeout=8)
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=10)


def gpu_sample():
    """Sample only between requests, never charge process startup to inference."""
    try:
        probe = subprocess.run(["nvidia-smi", "--id=0", "--format=csv,noheader,nounits",
                                "--query-gpu=name,driver_version,memory.used,memory.total"],
                               text=True, capture_output=True, check=True, timeout=5)
        name, driver, used, total = (part.strip() for part in probe.stdout.split(","))
        return dict(gpu=name, driver=driver, used_mib=int(used), total_mib=int(total))
    except (OSError, subprocess.SubprocessError, ValueError):
        return None


def measure(provider, port, request, timeout, validate):
    path, body = request
    start = time.perf_counter()
    result = api(port, path, body, timeout=timeout)
    raw = result
    if provider != "ace":
        if (result.get("done") is not True or result.get("done_reason") == "length"
                or result.get("model") != studio.MODEL):
            raise RuntimeError("Incomplete or mismatched local generation")
        raw = result.get("response")
    validated = validate(raw)
    elapsed = round((time.perf_counter() - start) * 1000, 2)
    sample = gpu_sample()
    info = dict(elapsed_ms=elapsed, device_used_mib=sample["used_mib"] if sample else None)
    if provider != "ace":
        for key in ("load_duration", "prompt_eval_duration", "eval_duration"):
            ns = result.get(key)
            if type(ns) is int and 0 <= ns <= RUN_SECONDS * 1_000_000_000:
                info[key + "_ms"] = round(ns / 1_000_000, 2)
        info["model_vram_mib"] = None
        with contextlib.suppress(OSError, ValueError, RuntimeError, HTTPException, TypeError):
            for model in api(port, "/api/ps", timeout=3).get("models", []):
                if isinstance(model, dict) and model.get("name", model.get("model")) == studio.MODEL:
                    size = model.get("size_vram")
                    if isinstance(size, int) and size >= 0:
                        info["model_vram_mib"] = round(size / 2**20, 1)
    return validated, info


def row(provider, port, session, case, tally, timeout=FIRST_SECONDS):
    style, info = measure(provider, port, request_for(provider, case, tally, session),
                          timeout, lambda raw: checked_style(raw, tally))
    return dict(case=case, tally=tally, style=style, accepted=style is not None, **info)


def dialogue(provider, mode, port):
    request = dialogue_request(provider, str(uuid.uuid4()))
    answers, metrics = measure(mode, port, request, FIRST_SECONDS, checked_answers)
    rows = []
    for i, expected in enumerate(EXPECTED):
        accepted = answers is not None and answers[i] == expected
        rows.append(dict(question=i + 1, accepted=accepted, answer_id=answers[i] if accepted else None))
    correct = sum(r["accepted"] for r in rows)
    return dict(provider=provider, model=studio.MODEL if mode == "local" else "ACE Agent (configured locally)",
                batch=metrics, valid_shape=answers is not None, correct=correct, questions=len(QUESTIONS),
                passed=correct == len(QUESTIONS), rows=rows)


def allowance(previous, remaining):
    """Bound each non-streaming request. A cold model load is paid only once."""
    if previous is None:
        return min(remaining, FIRST_SECONDS)
    last = max(0, previous["elapsed_ms"] - previous.get("load_duration_ms", 0))
    return min(remaining, MAX_WARM_SECONDS, max(30, 10 + last / 500))


def matrix(provider, port, deadline, previous=None):
    rows = []
    session = str(uuid.uuid4())
    error = None
    for case, tally in TRIALS:
        budget = allowance(previous, deadline - time.monotonic())
        if budget < 1:
            error = "Provider run deadline exceeded"
            break
        try:
            previous = row(provider, port, session, case, tally, timeout=budget)
        except (RuntimeError, OSError, HTTPException, ValueError) as exc:
            error = str(exc) if isinstance(exc, RuntimeError) else type(exc).__name__
            break
        rows.append(previous)
    return dict(provider=provider, model=studio.MODEL if provider != "ace" else "ACE Agent (configured locally)",
                tally_input="rgb" if provider == "local" else "text",
                first_request_ms=rows[0]["elapsed_ms"] if rows else None,
                repeat_mean_ms=round(sum(r["elapsed_ms"] for r in rows[1:]) / (len(rows)-1), 2)
                if len(rows) > 1 else None,
                passed=not error and len(rows) == len(TRIALS) and all(r["accepted"] for r in rows),
                rows=rows, error=error)


def one_turn(mode, index):
    """A single customer question. Keep the full menu and never send the scoring key."""
    contexts = (
        "A signed 8 GB studio job requires BOTH Quiet during load and a finish strictly below 1400 RPM. "
        "Reaching 1400 fails the mic check. No new order is being discussed.",
        "The open-mic broadcast ended. On a previous call Jules discussed the clock that was drowned "
        "out by the fan. The new card restored the quiet room. Sam and Hana both wrote.",
    )
    context = contexts[int(index in (1, 2))]
    prompt = (f"Pick the single truthful reply to this caller. Background: {context}\n"
              + "\n".join(f"{key}: {line}" for key, line in LINES.items())
              + f'\nCaller: {QUESTIONS[index]}\nReturn JSON with key "answer" and just the letter of the best reply.')
    if mode == "ace":
        return "/chat", dict(UserId=str(uuid.uuid4()), Query=prompt)
    if mode != "local":
        raise ValueError("Unsupported dialogue provider")
    schema = {"type": "object", "required": ["answer"], "additionalProperties": False,
              "properties": {"answer": {"type": "string", "enum": list(LINES)}}}
    return "/api/generate", dict(model=studio.MODEL, stream=False, think=False, prompt=prompt,
                                 format=schema, keep_alive="2m",
                                 options=dict(temperature=0, num_ctx=2048, num_predict=32))


def turn_id(raw):
    data = strict_object(raw)
    if isinstance(data, dict) and set(data) == {"answer"}:
        value = data["answer"]
        if isinstance(value, str) and value in LINES:
            return value
    return None


def turns(mode, port):
    # Same questions as the batch. Test separately so one misunderstood order
    # cannot shift the interpretation of the following player's question.
    results = []
    deadline = time.monotonic() + RUN_SECONDS
    for i, expected in enumerate(EXPECTED):
        timeout = allowance(results[-1] if results else None, deadline - time.monotonic())
        if timeout < 1:
            break
        picked, timing = measure(mode, port, one_turn(mode, i), timeout, turn_id)
        results.append(dict(question=i+1, accepted=picked==expected, selected_id=picked, **timing))
    score = sum(row["accepted"] for row in results)
    warm = [r["elapsed_ms"] for r in results[1:]]
    return dict(correct=score, questions=len(EXPECTED), passed=score==len(EXPECTED),
                repeat_mean_ms=round(sum(warm)/len(warm),2) if warm else None, rows=results)


def run(provider, offline_ace=False):
    """Provider-only evidence, never infer in-game FPS from model latency or VRAM."""
    if provider == "status":
        try:
            ready = api(ACE_PORT, "/isReady", timeout=2)
        except (OSError, RuntimeError, HTTPException):
            ready = False
        return dict(ollama=bool(shutil.which("ollama.exe")), local_model=studio.MODEL,
                    local_weights_and_projector=installed(MODELS), ace_loopback_http_ready=ready)
    with studio.workload():
        device = gpu_sample()
        if provider in ("local-turns", "ace-turns"):
            mode = provider.removesuffix("-turns")
            with provider_session(mode, offline_ace) as port:
                return dict(turns(mode, port), provider=provider, device_before=device,
                            measurement="one question per request, no Unreal workload")
        if provider in ("local-dialogue", "ace-dialogue"):
            mode = provider.removesuffix("-dialogue")
            with provider_session(mode, offline_ace) as port:
                return dict(dialogue(provider, mode, port), device_before=device,
                            measurement="one provider-only batch, no Unreal workload")
        paired = provider == "local-paired"
        mode = "local" if paired else provider
        with provider_session(mode, offline_ace) as port:
            deadline = time.monotonic() + RUN_SECONDS
            report = matrix(mode, port, deadline)
            if paired and not report["error"]:
                control = matrix("local-text", port, deadline, report["rows"][-1])
                report.update(text_control=control, vision_passed=report["passed"],
                              passed=report["passed"] and control["passed"])
    return dict(report, device_before=device, measurement="provider only, no Unreal workload")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("provider", choices=["status", "local", "local-text", "local-paired", "ace",
                                          "local-dialogue", "ace-dialogue", "local-turns", "ace-turns"],
                     nargs="?", default="status")
    cli.add_argument("--offline-ace", action="store_true", help="Confirm a preconfigured, fully offline ACE Agent")
    args = cli.parse_args()
    try:
        report = run(args.provider, args.offline_ace)
    except (ValueError, RuntimeError, OSError, HTTPException, subprocess.SubprocessError) as exc:
        print(json.dumps(dict(provider=args.provider, passed=False, error=str(exc) if isinstance(exc, RuntimeError)
                              else type(exc).__name__, rows=[])))
        raise SystemExit(1)
    print(json.dumps(report, indent=2))
    raise SystemExit(0 if report.get("passed", True) else 2)
