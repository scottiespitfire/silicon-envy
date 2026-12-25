"""Offline Stable Audio 3 previews for Silicon Envy. Run with --help from any folder."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import sys
import tempfile
import time
import wave


GAME = Path(__file__).resolve().parents[1]
HOME = GAME.parent / "StableAudio"
PYTHON = HOME / "env/Scripts/python.exe"
ENGINE = HOME / "stable-audio-3-main/optimized/tflite"
RUNNER = ENGINE / "scripts/sa3_tflite.py"
MODELS = ENGINE / "models"
OUTPUT = GAME / "Saved/StableAudio"
REVISION = "4007b6f2987bcb760626c2b4ae3e3541753984e9"
# Model, decoder, default duration, maximum duration in seconds.
PRESETS = {
    "sfx": ("sm-sfx", "same-s", 3, 120),
    "draft": ("sm-music", "same-s", 20, 120),
    "music": ("medium", "same-l", 30, 380),
}


def environment():
    env = os.environ.copy()
    for key in ("PYTHONPATH", "PYTHONHOME", "HF_TOKEN", "HUGGING_FACE_HUB_TOKEN"):
        env.pop(key, None)
    env.update(HF_HUB_OFFLINE="1", HF_HUB_DISABLE_TELEMETRY="1",
               PYTHONNOUSERSITE="1", PYTHONIOENCODING="utf-8")
    return env


def run(cmd, **kwargs):
    process = subprocess.run(cmd, cwd=ENGINE, env=environment(), stdin=subprocess.DEVNULL,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             encoding="utf-8", errors="replace", **kwargs)
    if process.returncode:
        raise RuntimeError(f"{Path(cmd[0]).name} exited {process.returncode}\n{process.stdout[-2200:]}")


def check():
    for line in (HOME / "weights.sha256").read_text(encoding="ascii").splitlines():
        digest, rel = line.split(maxsplit=1)
        with (MODELS / rel).open("rb") as weight:
            if hashlib.file_digest(weight, "sha256").hexdigest() != digest:
                raise RuntimeError(f"Model failed verification: {rel}")
    run([PYTHON, "-I", "-B", "-c",
         "import numpy, soundfile, sentencepiece; from ai_edge_litert.compiled_model import CompiledModel"])
    run([PYTHON, "-X", "utf8", "-B", RUNNER, "--help"])
    run(["ffmpeg", "-version"])
    print("Stable Audio 3 | offline Windows CPU | models verified | sfx, draft, music")
    print(f"Previews: {OUTPUT}")


def generate(args, parser):
    dit, decoder, default, maximum = PRESETS[args.kind]
    seconds = args.seconds if args.seconds is not None else default
    if not 0.5 <= seconds <= maximum:
        parser.error(f"{args.kind} duration is 0.5 to {maximum} seconds")
    if not args.prompt or not args.prompt.strip():
        parser.error("Supply a description with --prompt")
    seed = args.seed if args.seed is not None else secrets.randbits(31)
    if not 0 <= seed < 2**31 or not 1 <= args.threads <= 32:
        parser.error("Use a seed from 0 to 2147483647 and 1 to 32 threads")
    if not shutil.which("ffmpeg"):
        raise RuntimeError("FFmpeg is required for the 48 kHz export")
    folder = "sa3-m" if dit == "medium" else f"sa3-{dit}"
    for rel in ("t5gemma/encoder_fp16", f"{folder}/dit_w8a8", f"{decoder}/dec_w8a8"):
        weight = MODELS / "tflite" / (rel + ".tflite")
        if not weight.is_file():
            raise RuntimeError(f"Missing local model: {weight}")

    OUTPUT.mkdir(parents=True, exist_ok=True)
    take = Path(tempfile.mkdtemp(prefix=f"{args.kind}-{seed}-", dir=OUTPUT))
    target = take / "preview.wav"
    with tempfile.TemporaryDirectory(dir=take) as staging:
        raw = Path(staging) / "native.wav"
        converted = Path(staging) / "preview.wav"
        start = time.monotonic()
        run([PYTHON, "-X", "utf8", "-B", RUNNER,
             "--dit", dit, "--decoder", decoder, "--precision", "w8a8",
             "--prompt", args.prompt, "--seconds", str(seconds), "--seed", str(seed),
             "--steps", "8", "--threads", str(args.threads), "--out", raw])
        # Leave a little headroom for peaks introduced by sample-rate conversion.
        run(["ffmpeg", "-nostdin", "-v", "error", "-i", raw, "-af", "volume=-2dB,aresample=48000",
             "-ac", "2", "-c:a", "pcm_s16le", converted])
        with wave.open(str(converted), "rb") as wav:
            if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 48000):
                raise RuntimeError("Unexpected PCM format")
            if abs(wav.getnframes() - seconds * 48000) > 3:
                raise RuntimeError("Unexpected audio length")
            if not any(any(chunk) for chunk in iter(lambda: wav.readframes(48000), b"")):
                raise RuntimeError("Output is silent")
        metadata = dict(model=dit, decoder=decoder, engine="Stable Audio 3 LiteRT CPU",
                        code_revision=REVISION, precision="w8a8", prompt=args.prompt, seed=seed,
                        seconds=seconds, threads=args.threads, steps=8, sample_rate=48000, export_gain_db=-2,
                        render_seconds=round(time.monotonic() - start, 2),
                        license="https://huggingface.co/stabilityai/stable-audio-3-optimized/blob/main/LICENSE.md")
        (take / "take.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
        converted.rename(target)
    print(target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=["check", *PRESETS],
                        help="check installation, generate effects, draft music or render Medium music")
    parser.add_argument("--prompt", "-p", help="Text description of the desired audio")
    parser.add_argument("--seconds", type=float)
    parser.add_argument("--seed", type=int, help="Repeat a previous take with the same settings")
    parser.add_argument("--threads", type=int, default=8)
    args = parser.parse_args()
    if not PYTHON.is_file() or not RUNNER.is_file():
        raise RuntimeError(f"Local Stable Audio installation missing at {HOME}")
    if args.kind == "check":
        check()
    else:
        generate(args, parser)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, wave.Error) as error:
        sys.exit(str(error))
