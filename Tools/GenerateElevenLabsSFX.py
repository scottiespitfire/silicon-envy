"""Generate studio-grade SFX takes via ElevenLabs API, verify balance & SHA-256,
normalize to 48 kHz mono PCM16, and pack into Content/WorkshopAudio/Rooms.pcm.

Usage (PowerShell, never commits or prints the key):
    $env:ELEVENLABS_API_KEY = "<your-key>"
    python Tools/GenerateElevenLabsSFX.py --check
    python Tools/GenerateElevenLabsSFX.py --generate --pack
"""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess, sys, urllib.request, urllib.error

try:
    import numpy as np
except ImportError:
    np = None

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "Saved" / "AudioAGY"
MANIFEST = CACHE / "ElevenLabsAGY.json"
ROOMS_PCM = ROOT / "Content" / "WorkshopAudio" / "Rooms.pcm"
RATE = 48000

# (bank_key, duration_sec, highpass_hz, target_rms, prompt)
SOUNDS = [
    ("YardStep0", 0.5, 55, 0.085, "Single casual sneaker footstep on short suburban backyard grass and dry earth, soft blade rustle and muted soil compression, close dry outdoor foley, isolated single step, no birds, no wind, no voices."),
    ("YardStep1", 0.5, 55, 0.085, "Single natural rubber-soled shoe step onto backyard lawn grass and firm dirt, subtle blade crunch, dry close outdoor foley, no ambience, no voices."),
    ("YardStep2", 0.5, 55, 0.085, "One quiet footstep stepping on short green grass and soft soil, delicate natural lawn compression, isolated close foley, no wind, no voices."),
    ("YardStep3", 0.5, 55, 0.085, "Single light sneaker step on garden turf with faint soil grit, dry close outdoor foley, no background noise, no voices."),
    ("Doorbell0", 1.5, 60, 0.110, "Warm two-tone apartment mechanical doorbell chime heard from inside a quiet wooden entryway, soft brass striker resonance followed by gentle room decay, clean isolated household foley, no voices, no background noise."),
    ("Doorbell1", 1.5, 60, 0.110, "Classic cozy ding-dong apartment front door chime, warm brass bar resonator inside a plaster hall, gentle natural decay, close clean household foley, no voices."),
    ("BoxThud0", 0.8, 45, 0.105, "Medium corrugated cardboard moving box setting down firmly onto a hardwood floor, hollow paperboard thump and brief settle, close dry interior foley, no voices."),
    ("BoxThud1", 0.8, 45, 0.105, "Corrugated cardboard delivery carton sliding briefly and resting on a wooden apartment floor, dry cardboard friction and soft low thud, isolated foley, no voices."),
    ("BoxThud2", 0.8, 45, 0.105, "Heavy packed cardboard moving box dropped gently onto oak floorboards, muted hollow thump and paper rattle, dry close foley, no voices."),
    ("TapeRip0", 0.6, 120, 0.090, "Quick clean rip of clear plastic packing tape pulled off a cardboard shipping box, crisp adhesive peel followed by slight box rattle, close dry foley, no voices."),
    ("TapeRip1", 0.6, 120, 0.090, "Short decisive peel of packaging tape along a corrugated moving box seam, crisp dry adhesive tear, isolated close foley, no voices."),
    ("WoodSettle0", 0.7, 45, 0.110, "Heavy wooden cabinet legs setting firmly onto a hardwood apartment floor, solid low wood thump and brief settle, close dry interior foley, no voices."),
    ("WoodSettle1", 0.7, 45, 0.110, "Solid walnut media console nudged into place on oak floorboards, grounded low wooden knock, close dry foley, no voices."),
    ("WoodDrag0", 0.8, 50, 0.085, "Short controlled drag of wooden furniture feet sliding slightly across a hardwood floor, subtle low friction creak, close dry foley, no background."),
    ("PhoneBuzz0", 0.7, 50, 0.095, "Short double vibration buzz of a smartphone resting in a hand, muted low tactile haptic motor hum, two quick pulses, close dry foley, no ringtone, no voices."),
    ("PhoneBuzz1", 0.7, 50, 0.095, "Subtle twin vibration alert of a modern smartphone, clean low mechanical buzz pulses, dry close foley, no music, no voices."),
    ("ClampLock0", 0.5, 110, 0.090, "Tightening a small metal C-clamp thumbscrew onto a painted steel balcony railing, crisp metallic click and solid steel resonance, close outdoor foley, no wind."),
    ("RailSlide0", 0.6, 140, 0.075, "Short smooth scrape of a metal bracket sliding along a tubular steel balcony rail, dry light metallic friction, isolated foley, no voices."),
    ("PizzaLid0", 0.9, 85, 0.090, "Opening a flat corrugated cardboard takeout pizza box, dry paperboard crease, cardboard tab lift and light wax paper rustle, close dry kitchen foley, no voices."),
    ("PizzaBite0", 0.7, 110, 0.095, "Single natural bite into a hot slice of thin-crust pizza, crisp baked crust crunch followed by soft warm cheese and chew, intimate dry food foley, no lip smacks, no voices."),
]


def api_key() -> str:
    key = os.environ.get("ELEVENLABS_API_KEY") or os.environ.get("XI_API_KEY") or ""
    if not key.strip():
        sys.exit("Missing ELEVENLABS_API_KEY environment variable.")
    return key.strip()


def check_balance(key: str):
    req = urllib.request.Request(
        "https://api.elevenlabs.io/v1/user/subscription",
        headers={"xi-api-key": key},
    )
    with urllib.request.urlopen(req, timeout=20) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    used = data.get("character_count", 0)
    limit = data.get("character_limit", 0)
    tier = data.get("tier", "unknown")
    print(f"ElevenLabs tier={tier} used={used} limit={limit} remaining={limit - used}")
    return data


def generate_sfx(key: str, force: bool = False):
    CACHE.mkdir(parents=True, exist_ok=True)
    records = json.loads(MANIFEST.read_text("utf-8")) if MANIFEST.exists() else {}
    for name, dur, hp, rms, prompt in SOUNDS:
        out_path = CACHE / f"{name}.mp3"
        if out_path.exists() and not force and name in records:
            print(f"SKIP {name} (cached)")
            continue
        body = json.dumps({
            "text": prompt,
            "duration_seconds": dur,
            "prompt_influence": 0.45,
        }).encode("utf-8")
        req = urllib.request.Request(
            "https://api.elevenlabs.io/v1/sound-generation?output_format=mp3_44100_128",
            data=body,
            headers={
                "xi-api-key": key,
                "Content-Type": "application/json",
                "Accept": "audio/mpeg",
            },
            method="POST",
        )
        try:
            with urllib.request.urlopen(req, timeout=60) as resp:
                raw = resp.read()
        except urllib.error.HTTPError as e:
            err = e.read().decode("utf-8", errors="replace")
            raise RuntimeError(f"ElevenLabs error on {name} (HTTP {e.code}): {err}") from e
        out_path.write_bytes(raw)
        digest = hashlib.sha256(raw).hexdigest()
        records[name] = {
            "prompt": prompt,
            "duration_seconds": dur,
            "highpass_hz": hp,
            "target_rms": rms,
            "sha256": digest,
            "bytes": len(raw),
        }
        MANIFEST.write_text(json.dumps(records, indent=2), "utf-8")
        print(f"GEN  {name}: {len(raw)} bytes sha256={digest[:12]}")


def render_cached():
    """Yield verified local edits and provenance without accessing the API or writing files."""
    if np is None:
        sys.exit("NumPy is required for --pack (pip install numpy).")
    if not shutil.which("ffmpeg"):
        sys.exit("ffmpeg is required on PATH for --pack.")
    records = json.loads(MANIFEST.read_text("utf-8"))
    for name, dur, hp, target_rms, prompt in SOUNDS:
        src = CACHE / f"{name}.mp3"
        raw = src.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        rec = records[name]
        if (rec["sha256"], rec["bytes"], rec["prompt"], rec["duration_seconds"],
            rec["highpass_hz"], rec["target_rms"]) != (digest, len(raw), prompt, dur, hp, target_rms):
            raise ValueError(f"Source or manifest mismatch: {name}")
        raw_f32 = subprocess.check_output([
            "ffmpeg", "-nostdin", "-v", "error", "-i", str(src),
            "-ac", "1", "-af", f"highpass=f={hp},aresample={RATE}",
            "-t", str(dur), "-f", "f32le", "-",
        ])
        samples = np.frombuffer(raw_f32, "<f4").astype("float64")
        if len(samples) < 16:
            raise ValueError(f"Short source: {name}")
        samples -= np.mean(samples)
        fade_in = min(int(RATE * 0.002), len(samples) // 8)
        fade_out = min(int(RATE * 0.020), len(samples) // 4)
        samples[:fade_in] *= np.linspace(0.0, 1.0, fade_in)
        samples[-fade_out:] *= np.linspace(1.0, 0.0, fade_out)
        rms = float(np.sqrt(np.mean(samples ** 2)))
        peak = float(np.max(np.abs(samples)))
        if not np.isfinite(rms) or rms <= 1e-5:
            raise ValueError(f"Invalid or silent source: {name}")
        samples *= min(target_rms / rms, 0.80 / peak)
        pcm = np.round(np.clip(samples, -1.0, 1.0) * 32767.0).astype("<i2").tobytes()
        yield name, pcm, [
            f"SE-AGY-{name}", "Silicon Envy via ElevenLabs", "ElevenLabs Sound Generation",
            f"Saved/AudioAGY/{src.name}", name, "MP3 to mono 48k PCM16", round(len(samples)*1000/RATE, 3),
            "Starter paid plan, in-game sound", f"Saved/AudioAGY/ElevenLabsAGY.json#{name}",
            "https://elevenlabs.io/sound-effects/game", f"Rooms.pcm / {name}",
            f"Up to {dur}s, HP {hp} Hz, 2/20 ms fades, RMS target {target_rms}, peak limit 0.8, prompt={prompt}",
            digest, hashlib.sha256(pcm).hexdigest(),
        ]


def pack_rooms():
    # A single writer owns the VXR1 count, all edits and the 14-column register.
    backup = CACHE.parent / "AudioBackups" / "Rooms.pcm.bak"
    if ROOMS_PCM.exists() and not backup.exists():
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOMS_PCM, backup)
    subprocess.run([sys.executable, "-B", str(ROOT / "Tools/PrepareRoomAudio.py")], check=True)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--check", action="store_true", help="Check ElevenLabs balance")
    p.add_argument("--generate", action="store_true", help="Generate SFX into Saved/AudioAGY")
    p.add_argument("--pack", action="store_true", help="Normalize & pack into Content/WorkshopAudio/Rooms.pcm")
    p.add_argument("--force", action="store_true", help="Regenerate cached takes")
    args = p.parse_args()
    if not (args.check or args.generate or args.pack):
        p.print_help()
        return
    if args.check or args.generate:
        key = api_key()
        check_balance(key)
        if args.generate:
            generate_sfx(key, force=args.force)
            check_balance(key)
    if args.pack:
        pack_rooms()


if __name__ == "__main__":
    main()
