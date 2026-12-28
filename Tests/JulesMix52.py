"""Compare only Jules's spoken request with an isolated 3–11 s native mixer capture."""
import array
import json
import math
from pathlib import Path
import re
import struct
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
RATE = 48000


def request():
    with (ROOT / "Content/WorkshopAudio/Airwaves01.pcm").open("rb") as stream:
        magic, rate, count = struct.unpack("<III",stream.read(12))
        if magic != 0x31425645 or rate != RATE or count > 256:
            raise ValueError("Unexpected Night Drive bank")
        for _ in range(count):
            key, size = struct.unpack("<16sI",stream.read(20))
            if key.rstrip(b"\0") == b"Report92" and 6*RATE < size < 8*RATE:
                return array.array("h",stream.read(2*size))
            stream.seek(2*size,1)
    raise ValueError("Missing Jules request")


def compare(ref, mix):
    # Downsample a short selection of energetic speech over the whole take.
    # Coarse envelope correlation identifies the mixer offset before testing
    # the adjacent samples at full rate. No decoded recording leaves memory.
    def level(values):
        step = 240
        return [math.sqrt(sum(v*v for v in values[i:i+step])/step)
                for i in range(0,len(values)-step,step)]
    def corr(a,b):
        return sum(x*y for x,y in zip(a,b))/math.sqrt(max(1,sum(x*x for x in a)*sum(y*y for y in b)))
    a,b = level(ref),level(mix)
    _,coarse = max((corr(a,b[i:i+len(a)]),i) for i in range(len(b)-len(a)+1))
    sample = ref[::127]
    return max((corr(sample,mix[i:i+len(ref):127]),i) for i in
               range(max(0,(coarse-1)*240),min((coarse+1)*240+1,len(mix)-len(ref)+1)))


def review(name):
    if not re.fullmatch(r"jules-[a-z0-9_]+",name):
        raise ValueError("Expected a Jules capture ID")
    folder=ROOT/"Saved/Studio/captures"/name
    meta=json.loads((folder/"route.json").read_text())
    if not (meta["passed"] and meta["route"]=="jules" and meta["fps"]==30 and
            meta["start"]==3 and meta["seconds"]==8 and not meta["test_only"] and
            meta["audio"]=="non-realtime"):
        raise ValueError("Expected passing full 8s phone take at 30 Hz")
    path,=(folder/"Saved").rglob("StudioMix51.wav")
    with wave.open(str(path),"rb") as wav:
        if (wav.getnchannels(),wav.getsampwidth(),wav.getframerate()) != (2,2,RATE):
            raise ValueError("Expected stereo PCM16 48 kHz")
        samples=array.array("h",wav.readframes(wav.getnframes()))
    ref=request()
    correlation,lag=compare(ref,samples[::2])
    peak=max(abs(x) for x in samples)
    print(name,meta["version"],"correlation",round(correlation,3),
          "voice start (ms)",round(lag*1000/RATE,1),"peak (dBFS)",round(20*math.log10(max(peak,1)/32768),2))
    if correlation<.70 or abs(lag/RATE-.1)>.1 or peak>=32767:
        raise ValueError("Review timing, missing voice or full-scale samples")


if __name__=="__main__":
    review(sys.argv[1])
