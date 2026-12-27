"""Offline only. Render embedded reward effects from authorized local alternate takes."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import subprocess
import wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
REGISTER = ROOT / "Design/AudioAssets.csv"
BANK = ROOT / "Content/WorkshopAudio/Rewards.pcm"
RATE = 48000
FRAMES = RATE // 2
# Event, private audition, contact trim (ms), damped resonances (ms, Hz, peak, decay ms).
EDITS = (
    ("Research A", "TurnKey1", 956, 130, ((21, 614, .34, 62), (95, 948, .40, 94))),
    ("Research B", "TurnKey3", 193, 130, ((28, 601, .35, 65), (111, 969, .38, 96))),
    ("Sale A", "Lid0", 17, 210, ((23, 293, .28, 55), (68, 832, .38, 88), (152, 1212, .26, 69))),
    ("Sale B", "Lid2", 237, 220, ((21, 306, .26, 52), (74, 851, .36, 84), (143, 1243, .27, 68))),
    ("Review A", "Thermal1", 208, 110, ((18, 778, .32, 73), (124, 599, .32, 91))),
    ("Review B", "Thermal3", 147, 110, ((20, 764, .31, 75), (137, 583, .34, 87))),
)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def level(signal):
    return 10 * np.log10(max(1e-12, np.mean(signal ** 2)))


def render(path, start, length, strikes):
    raw = subprocess.check_output([
        "ffmpeg", "-nostdin", "-v", "error", "-i", str(path), "-ac", "1",
        "-af", "highpass=f=150,lowpass=f=7100,aresample=48000", "-f", "f32le", "-"
    ])
    contact = np.frombuffer(raw, "<f4")[start * 48:(start + length) * 48].astype(float)
    if len(contact) != length * 48 or np.max(np.abs(contact)) < 1e-5:
        raise ValueError("Empty or truncated reward contact")
    contact -= contact.mean()
    contact[:96] *= np.linspace(0, 1, 96)
    contact[-960:] *= np.linspace(1, 0, 960)
    signal = np.zeros(FRAMES)
    signal[:len(contact)] = contact * (.84 / np.max(np.abs(contact)))
    for onset, hz, height, decay in strikes:
        t = np.arange(FRAMES - onset * 48) / RATE
        phase = 2 * np.pi * hz * t
        attack = 1 - np.exp(-t / .0016)
        body = np.sin(phase) + .22 * np.sin(2.76 * phase) * np.exp(-t / .018)
        signal[onset * 48:] += height * attack * body * np.exp(-t * 1000 / decay)
    signal[-960:] *= np.linspace(1, 0, 960)
    signal *= min(.019 / np.sqrt(np.mean(signal ** 2)), .163 / np.max(np.abs(signal)))
    data = np.rint(signal * 32768).astype("<i2")
    if not -38 < level(data / 32768.) < -33 or data[0] or data[-1]:
        raise ValueError("Unexpected level or boundary samples")
    return data.tobytes()


def render_bank():
    with (ROOT / "Design/AudioAuditions.csv").open(encoding="utf-8-sig", newline="") as f:
        auditions = {r["file"]: r for r in csv.DictReader(f)}
    rows, takes = [], []
    for label, name, start, length, strikes in EDITS:
        rel = f"Saved/Audio23/{name}.source"
        row = auditions[rel]
        source = ROOT / rel
        if not source.exists():
            source = ROOT.parent / "VectraReal" / rel
        if (row["provider"] != "ElevenLabs SFX v2" or not row["rights"].startswith("Starter subscription |")
                or sha(source.read_bytes()) != row["master_sha256"]):
            raise ValueError(f"Unverified master or rights for {name}")
        data = render(source, start, length, strikes)
        takes.append(data)
        rows.append(["SE-Reward-" + name, "Silicon Envy via ElevenLabs", "eleven_text_to_sound_v2",
                     name + ".source", "Interface", "PCM16 mono 48 kHz", "500",
                     "Starter paid plan, integrated game use only", row["id"], "Studio register", label,
                     f"Rewards.pcm @ {start}ms for {length}ms, band limit, edge fades, original resonances, level match",
                     row["master_sha256"], sha(data)])
    if len(set(takes)) != 6 or len({r[12] for r in rows}) != 6:
        raise ValueError("Expected six independent takes")
    bank = b"EVR1" + b"".join(takes)
    rows.insert(0, ["SE-Rewards", "Silicon Envy via ElevenLabs", "WorkshopAudio", "Rewards.pcm",
                    "Interface", "PCM16 mono 48 kHz", "3000", "Starter paid plan, integrated game use only",
                    "Design/AudioAuditions.csv, SE-Reward rows and Tools/PrepareRewards.py", "Studio register",
                    "Two edits each for research, sale and review", "EVR1, six 500 ms edits in playback order",
                    sha(bank), ""])
    return bank, rows


def register(check, bank, rows):
    original = REGISTER.read_bytes().splitlines(keepends=True)
    with REGISTER.open(encoding="utf-8-sig", newline="") as f:
        entries = list(csv.reader(f))
    if any(len(r) != 14 for r in entries) or len({r[0] for r in entries}) != len(entries):
        raise ValueError("Invalid or duplicate audio register entry")
    if check:
        if BANK.read_bytes() != bank or [r for r in entries if r[0].startswith("SE-Reward")] != rows:
            raise ValueError("Rewards bank or register differs")
    else:
        sep = "\r\n" if original[0].endswith(b"\r\n") else "\n"
        block = io.StringIO()
        csv.writer(block, lineterminator=sep).writerows(rows)
        keep = b"".join(line for line in original if not line.startswith((b"SE-Rewards,", b"SE-Reward-")))
        BANK.write_bytes(bank)
        REGISTER.write_bytes(keep.rstrip(b"\r\n") + sep.encode() + block.getvalue().encode())
    print("Rewards: six registered ElevenLabs alternate edits", len(bank), "bytes", sha(bank))


def bounce(path, duration):
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getframerate(), wav.getsampwidth()) != (2, RATE, 2):
            raise ValueError("Expected 48 kHz stereo PCM16")
        data = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2).astype(float)
    if abs(len(data) / RATE - duration) > .2 or np.max(np.abs(data)) >= 32767:
        raise ValueError(f"Truncated or clipped bounce {path.name}")
    return data / 32768


def check_mix(path, bank):
    mix = bounce(path, 8.2)
    reference = np.frombuffer(bank, "<i2", offset=4).reshape(6, FRAMES) / 32768
    levels = []
    for i in range(8):
        window = mix[int((i + .14) * RATE):int((i + .99) * RATE)]
        levels.append(level(window))
        if i == 7:
            break
        # Mixer scheduling may shift the start by a buffer. Require a waveform
        # match to the actual take, not just energy from the synthesized fallback.
        expected = reference[i % 6]
        mono = window.mean(axis=1)
        norm = np.linalg.norm(expected) * np.linalg.norm(mono)
        correlation = np.fft.irfft(np.fft.rfft(mono, 65536) * np.fft.rfft(expected, 65536).conj())
        if not norm or correlation.max() / norm < .72:
            raise ValueError(f"Wrong or missing effect in slot {i + 1}")
    if abs(levels[6] - levels[0] + 6.02) > .6 or levels[7] > -78:
        raise ValueError("Interface volume or mute regression")
    print("RewardMix: six edits matched. Half gain delta %.2f dB, mute %.1f dBFS" %
          (levels[6] - levels[0], levels[7]))


def check_fan(path):
    mix = bounce(path, 7.95)
    idle, low, high, far, off = (level(mix[int(a * RATE):int(b * RATE)]) for a, b in
                                ((1, 1.9), (2.48, 2.93), (3.25, 4.1), (5.2, 6.1), (7.1, 7.7)))
    print("FanMix: idle %.1f, 2180 RPM 10%% %.1f, 100%% %.1f, distant %.1f, off %.1f dBFS" %
          (idle, low, high, far, off))
    if not (idle > -76 and low > idle + 2 and high > low + 1 and -84 < far < high - 3 and off < -76):
        raise ValueError("Missing RPM, independent load, distance or shutdown response")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify masters, edits and register without writing")
    parser.add_argument("--mix", type=Path, help="Validate the non-realtime RewardMix.wav")
    parser.add_argument("--fan", type=Path, help="Validate the non-realtime FanMix.wav")
    args = parser.parse_args()
    bank, rows = render_bank()
    register(args.check or args.mix or args.fan, bank, rows)
    if args.mix:
        check_mix(args.mix, bank)
    if args.fan:
        check_fan(args.fan)


if __name__ == "__main__":
    main()
