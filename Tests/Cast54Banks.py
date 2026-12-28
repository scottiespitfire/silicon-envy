"""Verify the private cast and stereo music against the shipping catalog."""
from pathlib import Path
import array, re, struct, zlib

root = Path(__file__).resolve().parents[1]
folder = root / 'Content/WorkshopAudio'
catalog = (root / 'Source/Vectra/CastLines54.inl').read_text('utf-8-sig')
records = re.findall(r'\{TEXT\("(\w+)"\),TEXT\("([^"]+)"\),TEXT\("(.+)"\),(\d+)u,0x(\w+)u\}', catalog)
assert len(records) == catalog.count('{TEXT(') == 66
expected = {k:(int(n),int(crc,16)) for k,actor,line,n,crc in records if actor and line}
assert len(expected) == len(records)

def samples(data):
    x = array.array('h', data)
    assert len(x) and 2000 < max(max(x),-min(x)) <= 26100
    assert abs(x[0]) <= 1 and abs(x[-1]) <= 1
    return x

def verify(page):
    magic,rate,count = struct.unpack_from('<4sII',page)
    assert magic == b'VC54' and rate == 48000 and 1 <= count <= 512
    offset = 12 + 24 * count
    keys = set()
    for i in range(count):
        raw,n,crc = struct.unpack_from('<16sII',page,12+i*24)
        key = raw.rstrip(b'\0').decode('ascii')
        assert key not in keys and expected[key] == (n,crc) and 0 < n < rate*12
        audio = page[offset:offset+2*n]
        assert len(audio) == n*2 and zlib.crc32(audio) == crc
        samples(audio)
        offset += 2*n
        keys.add(key)
    assert offset == len(page)
    return keys

pages = sorted(folder.glob('Cast[0-9][0-9].pcm'))
assert pages, 'Local assets needed for this private check'
keys = set()
for p in pages:
    page = p.read_bytes()
    names = verify(page)
    assert not keys & names
    keys.update(names)
    broken = bytearray(page)
    broken[-2] ^= 8
    for damage in [page[:-2],bytes(broken)]:
        try: verify(damage)
        except AssertionError: pass
        else: raise ValueError('Damaged test fixture accepted')
assert keys == expected.keys()
print(f'{len(keys)} voices and reports / {len(pages)} pages, matched checksums and rejected corruption')
with (folder/'Airwaves02.pcm').open('rb') as f:
    assert struct.unpack('<4sII',f.read(12)) == (b'EVB1',48000,3)
    for station in range(1,4):
        raw,n = struct.unpack('<16sI',f.read(20))
        assert raw.rstrip(b'\0').decode() == f'Song{station}P03' and n%2==0 and 60*96000 <= n <= 600*96000
        x = samples(f.read(n*2))
        assert len(x)==n and x[::2]!=x[1::2]
        print(f'Station {station}: {n/96000:.2f}s, stereo')
    assert not f.read(1)
