"""Measure authored game PCM, independent of mixer gains. No audio files are exported.

Run python -B Tools/InspectAudioBanks.py from the project with NumPy installed.
Use --csv to write private per-take metrics. Review flags are listening prompts,
not a fidelity score. The low end of an impact and the top end of steam differ.
"""
import argparse
import csv
import hashlib
import zlib
from pathlib import Path
import struct
import sys

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
CONTENT = ROOT / "Content/WorkshopAudio"
FILES = {name: CONTENT / (name + ".pcm")
         for name in ("Foley", "Rooms", "Court", "Craft", "Rewards")}
FILES["Hardware"] = ROOT / "Saved/AudioSource/Hardware.pcm"
if (CONTENT / "Airwaves.pcm").exists():
    FILES["Airwaves"] = CONTENT / "Airwaves.pcm"
for page in sorted(CONTENT.glob("Airwaves[0-9][0-9].pcm")):
    FILES[page.stem] = page
for page in sorted(CONTENT.glob("Cast[0-9][0-9].pcm")):
    FILES[page.stem] = page
HARDWARE = ("Package", "Chip", "Cooler", "Fan", "Harness", "LiftCooler",
            "LiftFan", "TakeTray", "OpenCarton", "Pack", "Driver", "Pads", "Paste")
# Match the order consumed by WorkshopAudio.cpp, including fallback gestures.
FOLEY = [f"{floor}{i:02}" for floor in ("Wood", "Carpet", "Concrete") for i in range(16)]
FOLEY += [f"{verb}{part}{i}" for verb in ("Fit", "Remove") for part in HARDWARE[:5] for i in range(3)]
FOLEY += [f"{verb}{item}_{i}" for verb in ("Take", "Stow") for item in range(5) for i in range(3)]
FOLEY += ["Carton0", "Carton1", "Carton2", "Pack", "Print", "Seal"]
INDEXED = {"Foley": (b"VXF1", FOLEY),
           "Hardware": (b"VXH1", [f"{key}{i}" for key in HARDWARE for i in range(3)])}
FIXED = {
    "Court": (b"", 24000, 6000, ["Bounce"]),
    "Craft": (b"EVC1", 48000, 7200, ["Seat2", "Seat3", "Seat0", "Seat1", "Settle2", "Settle3"]),
    "Rewards": (b"EVR1", 48000, 24000, [key + v for key in ("Research", "Sale", "Review") for v in "AB"]),
}


def decode(bank, data):
    """Return (source rate, ordered mapping of names to 16-bit mono views)."""
    offset = 0
    takes = {}

    def take(key, length, limit):
        nonlocal offset
        if not key or key in takes or not 2 <= length <= limit or offset + length * 2 > len(data):
            raise ValueError(f"{bank}: invalid take {key!r} at byte {offset}")
        takes[key] = np.frombuffer(data, "<i2", length, offset)
        offset += length * 2

    if bank in FIXED:
        magic, rate, length, keys = FIXED[bank]
        if not data.startswith(magic):
            raise ValueError(f"{bank}: invalid signature")
        offset = len(magic)
        for key in keys:
            take(key, length, length)
    else:
        magic, rate, count = struct.unpack_from("<4sII", data)
        offset = 12
        if rate != 48000 or not 1 <= count <= 256:
            raise ValueError(f"{bank}: invalid rate or count")
        if bank.startswith("Cast"):
            if magic != b"VC54" or len(data) > 64 * 1024 * 1024 or int(bank[4:]) >= 64:
                raise ValueError(f"{bank}: invalid cast page")
            offset += count * 24
            for i in range(count):
                label, length, crc = struct.unpack_from("<16sII", data, 12+i*24)
                key = label.rstrip(b"\0").decode("ascii")
                if not key.isalnum() or len(key)>15:
                    raise ValueError(f"{bank}: invalid key")
                take(key, length, rate*12)
                if zlib.crc32(takes[key]) != crc:
                    raise ValueError(f"{bank}: corrupt cast line {key}")
        elif bank=="Rooms" or bank.startswith("Airwaves"):
            signature, limit = (b"EVB1",384) if bank.startswith("Airwaves") else (b"VXR1",16)
            if magic != signature or len(data) > limit * 1024 * 1024:
                raise ValueError(f"{bank}: invalid signature or size")
            for _ in range(count):
                label, length = struct.unpack_from("<16sI", data, offset)
                offset += 20
                key = label.split(b"\0", 1)[0].decode("ascii")
                stereo = bank.startswith("Airwaves") and key.startswith("Song")
                if stereo and (length%2 or length<2*rate):
                    raise ValueError("Invalid stereo length")
                take(key, length, rate * (1200 if stereo else 12 if bank.startswith("Airwaves") else 24))
        else:
            expected, keys = INDEXED[bank]
            if magic != expected or count != len(keys):
                raise ValueError(f"{bank}: invalid signature or take count")
            lengths = struct.unpack_from(f"<{count}I", data, offset)
            offset += count * 4
            for key, length in zip(keys, lengths):
                take(key, length, rate)
    if offset != len(data):
        raise ValueError(f"{bank}: {len(data)-offset} unexpected bytes")
    return rate, takes


def read_bank(bank):
    return decode(bank, FILES[bank].read_bytes())


def db(value):
    return round(20 * np.log10(max(float(value), 1e-6)), 2)


def measure(bank, index, key, rate, samples, seen):
    signal = samples / 32768.
    level = np.abs(signal)
    peak = level.max()
    dc = signal.mean()
    energy = np.cumsum(signal**2)
    rms = np.sqrt(energy[-1] / len(signal))
    # Distinguish soft preludes from a late attack on a percussive contact.
    early = np.searchsorted(energy, .01 * energy[-1]) if energy[-1] else len(signal)
    clipped = np.count_nonzero((samples == 32767) | (samples == -32768))
    # Relative to each take, so deliberately quiet contacts stay measurable.
    active = np.flatnonzero(level >= max(peak * .06, 1 / 32768.))
    onset = int(active[0]) if active.size else len(signal)
    tail = len(signal) - 1 - int(active[-1]) if active.size else len(signal)
    # Bounded FFT scratch space, including long stereo music programs.
    if len(signal) > 2**20:
        size = 65536
        spectrum = np.zeros(size//2 + 1)
        for start in range(0,len(signal),size):
            spectrum += np.abs(np.fft.rfft(signal[start:start+size]-dc, n=size))**2
    else:
        size = len(signal)
        spectrum = np.abs(np.fft.rfft(signal - dc)) ** 2
    # Half-weight DC and Nyquist in the one-sided spectrum.
    spectrum[0] *= .5
    if size % 2 == 0:
        spectrum[-1] *= .5
    total = spectrum.sum()
    resolution = rate / size
    rolloff = int(round(np.searchsorted(np.cumsum(spectrum), .99 * total) * resolution))
    treble = spectrum[int(np.ceil(18000 / resolution)):].sum() / max(total, 1.e-12)
    digest = (rate, hashlib.sha256(samples.tobytes()).digest())
    flags = []
    if clipped:
        flags.append("full-scale")
    if peak < .001 or np.std(signal) < .0001:
        flags.append("silent/near-silent")
    if abs(dc) > .001:
        flags.append("DC")
    if max(level[0], level[-1]) > .001:
        flags.append("edge")
    if digest in seen:
        flags.append("duplicate " + seen[digest])
    else:
        seen[digest] = f"{bank}/{key}"
    if rate < 44100:
        flags.append("low-rate")
    if active.size and onset > .060 * rate:
        flags.append("delayed-attack")
    if treble > .15:
        flags.append("high-treble")
    if len(signal) > 4 * rate and db(peak) - db(rms) > 28:
        flags.append("loop-transient")
    return dict(bank=bank, index=index, key=key, rate_hz=rate, frames=len(samples),
                seconds=round(len(samples) / rate, 5), peak_dbfs=db(peak), rms_dbfs=db(rms),
                dc_dbfs=db(abs(dc)), full_scale_samples=clipped, first=int(samples[0]),
                last=int(samples[-1]), onset_ms=round(1000 * onset / rate, 2),
                energy01_ms=round(1000 * early / rate, 2), tail_ms=round(1000 * tail / rate, 2),
                power99_hz=rolloff,
                above18k_percent=round(treble * 100, 3), review=" | ".join(flags))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", action="store_true", help="Save to Saved/AudioReview47/metrics.csv")
    args = parser.parse_args()
    rows, seen, errors = [], {}, []
    names, pages, cast = set(), 0, set()
    for bank in FILES:
        try:
            rate, takes = read_bank(bank)
            if bank.startswith("Cast"):
                if cast.intersection(takes):
                    raise ValueError(f"{bank}: duplicate character key")
                cast.update(takes)
            if bank.startswith("Airwaves"):
                expected = "Airwaves" if pages == 0 else f"Airwaves{pages:02}"
                if bank != expected or pages >= 16:
                    raise ValueError(f"{bank}: outside playable sequence (expected {expected}, maximum 16 pages)")
                duplicate = names.intersection(key.lower() for key in takes)
                if duplicate:
                    raise ValueError(f"{bank}: duplicate keys {sorted(duplicate)}")
                names.update(key.lower() for key in takes)
                pages += 1
        except (OSError, ValueError, struct.error) as exc:
            errors.append(f"{bank}: {exc}")
            continue
        batch, seconds = [], 0.
        for i, (key, pcm) in enumerate(takes.items()):
            channels = 2 if bank.startswith("Airwaves") and key.startswith("Song") else 1
            seconds += len(pcm)/(rate*channels)
            for ch in range(channels):
                label = key + (("-L","-R")[ch] if channels==2 else "")
                batch.append(measure(bank,i,label,rate,pcm[ch::channels],seen))
        rows.extend(batch)
        peak = max(row["peak_dbfs"] for row in batch)
        print(f"{bank:9} {len(takes):3} takes {rate} Hz {seconds:7.2f} s  peak {peak:6.2f} dBFS")
    for station in range(1, 4):
        root = f"song{station}"
        part = 1
        while part < 64 and f"{root}p{part:02}" in names and root in names:
            part += 1
        for key in names:
            if key.startswith(root + "p") and key not in {f"{root}p{i:02}" for i in range(1, part)}:
                errors.append(f"Unreachable segment {key} (next contiguous segment {part:02})")
    if args.csv and rows and not errors:
        dest = ROOT / "Saved/AudioReview47/metrics.csv"
        dest.parent.mkdir(parents=True, exist_ok=True)
        with dest.open("w", newline="", encoding="utf-8") as out:
            writer = csv.DictWriter(out, fieldnames=rows[0].keys())
            writer.writeheader()
            writer.writerows(rows)
    print(f"{len(rows)} channels, {len(seen)} unique waveforms")
    for row in rows:
        if row["review"]:
            print(f"{row['bank']}/{row['key']}: {row['review']}")
    for message in errors:
        print(message, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
