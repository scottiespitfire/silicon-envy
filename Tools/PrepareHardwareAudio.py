"""Private editor audition bank. Requires Python 3.10+ and numpy. No downloads.

From VectraReal use python -B Tools/PrepareHardwareAudio.py --zip "<path>" once.
Rebuild from Saved/AudioSource/MGW with no arguments. --check compares the
local bank byte for byte. --register initializes the MGW inventory once.
Keep the purchased WAVs, bank, receipt and licence outside distributed builds.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import re
import struct
import wave
import zipfile

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Saved/AudioSource'
BANK = OUT / 'Hardware.pcm'
REGISTER = ROOT / 'Design/AudioAssets.csv'
ZIP_SHA = '0d5c0c874570e3f9a2fe8f0506a73773a6e58fef277a286029984c528b0772e6'
RATE = 48000

# EHardware order. Per gesture: dBFS RMS measured over reference ms,
# then three source names and edit ranges in ms. Leave headroom for room taps.
# Extract the first light contact only from the memory recordings, not the
# two full mechanical DIMM latches. The three tool edits fit 210 ms turns.
SCORE = [
    ('Package', -36, 306, [('Processor_Install_01',22,183), ('Processor_Install_02',15,160), ('Processor_ToGet_03',11,208)]),
    ('Chip', -42, 306, [('RAM_Insert_01',1,104), ('RAM_Insert_04',0,112), ('RAM_Insert_07',0,104)]),
    ('Cooler', -34, 306, [('Cooling_Set_01',17,207), ('Cooling_Set_02',18,193), ('Cooling_Mount_InstallRemove_02',2,175)]),
    ('Fan', -36, 306, [('InstallRemove_CoolingFan_06',0,196), ('InstallRemove_CoolingFan_04',0,236), ('InstallRemove_CoolingFan_03',0,178)]),
    ('Harness', -35, 426, [('Connect_ProcessorPower_02',0,151), ('MboardPower_SupplyWire_OnOff_02',0,212), ('PowerSupply_ConnectionWires_02',0,133)]),
    ('LiftCooler', -37, 306, [('Cooling_Mount_InstallRemove_01',9,248), ('Cooling_Mount_InstallRemove_04',0,245), ('Cooling_Mount_InstallRemove_05',10,183)]),
    ('LiftFan', -38, 306, [('InstallRemove_CoolingFan_01',0,171), ('InstallRemove_CoolingFan_02',0,111), ('InstallRemove_CoolingFan_05',14,151)]),
    ('TakeTray', -40, 238, [('Take_Item_06',0,179), ('Take_Item_08',6,162), ('Take_Item_09',0,188)]),
    ('OpenCarton', -36, 512, [('MboardBox_OpenClose_01',9,493), ('MboardBox_OpenClose_02',14,482), ('Open_Box_01',12,493)]),
    ('Pack', -39, 760, [('Open_Box_07',0,412), ('Open_Box_06',8,392), ('MboardBox_OpenClose_03',0,337)]),
    ('Driver', -37, 185, [('Tighten_Screwdriver_01',319,468), ('Tighten_Screwdriver_02',73,223), ('Tighten_Screwdriver_03',94,244)]),
    ('Pads', -42, 230, [('Take_Item_03',0,299), ('Take_Item_04',0,267), ('Processor_ToGet_02',22,331)]),
    ('Paste', -42, 230, [('ThermalPaste_Take_01',14,241), ('ThermalPaste_Take_02',6,240), ('ThermalPaste_Take_03',115,266)])
]


def extract(archive):
    base = OUT / 'MGW'
    if hashlib.sha256(archive.read_bytes()).hexdigest() != ZIP_SHA:
        raise ValueError('Source archive differs from the purchased master')
    if base.resolve() != base:
        raise ValueError("Unexpected redirect of local sound directory")
    with zipfile.ZipFile(archive) as z:
        files = [item for item in z.infolist() if not item.is_dir()]
        if len(files) != 218:
            raise ValueError("Expected 109 WAV pairs")
        members = {}
        for item in files:
            match = re.fullmatch(r'PC Building SFX/(PC44khz16bit|PC96khz24bit)/([a-zA-Z0-9_]+_\d\d\.wav)', item.filename)
            kind = (item.external_attr >> 16) & 0o170000
            if not match or item.file_size > 1_200_000 or kind not in (0, 0o100000):
                raise ValueError("Unexpected archive member")
            path = base.joinpath(*match.groups())
            if path in members or path.resolve() != path:
                raise ValueError("Unexpected duplicate or redirect")
            members[path] = item
        for path, item in members.items():
            data = z.read(item)
            if path.exists():
                if path.read_bytes() != data:
                    raise ValueError(f"Conflicting local source {path.name}")
            else:
                path.parent.mkdir(exist_ok=True, parents=True)
                with path.open('xb') as target:
                    target.write(data)


def sources():
    groups = []
    for folder, rate, width in [('PC96khz24bit', 96000, 3), ('PC44khz16bit', 44100, 2)]:
        parent = OUT / 'MGW' / folder
        files = {}
        for path in sorted(parent.glob('*.wav'), key=lambda p: p.name.lower()):
            if path.resolve() != path or path.stat().st_size > 1_200_000:
                raise ValueError('Unexpected source path or size')
            with wave.open(str(path), 'rb') as w:
                if (w.getframerate(), w.getsampwidth(), w.getnchannels()) != (rate, width, 2):
                    raise ValueError(f'Unexpected WAV format in {path.name}')
            files[path.stem] = path
        groups.append(files)
    if len(groups[0]) != 109 or groups[0].keys() != groups[1].keys():
        raise ValueError('Need both formats of all 109 recordings. Reimport with --zip.')
    return groups


def samples(path):
    with wave.open(str(path), 'rb') as w:
        raw = w.readframes(w.getnframes())
    b = np.frombuffer(raw, 'u1').reshape(-1,3).astype('i4')
    # Shift the 24-bit sign into bit 31 before averaging left and right.
    return ((b[:,0]<<8)+(b[:,1]<<16)+(b[:,2]<<24)).reshape(-1,2).mean(axis=1)/2147483648.


def edit(x, start, stop, level, reference):
    x = x[96*start:96*stop]
    if len(x) != 96*(stop-start):
        raise ValueError("Incomplete source")
    # Windowed sinc anti-aliasing, then 2:1 decimation and low rumble removal.
    kernel = np.sinc(np.arange(-40,41)*.38)*np.hanning(81)
    x = np.convolve(x, kernel/kernel.sum(), mode='same')[::2]
    x -= np.convolve(x, np.full(361,1/361), mode='same')
    x[:72] *= np.linspace(0,1,72)
    x[-720:] *= np.linspace(1,0,720)**2
    energy = np.sqrt(np.sum(x*x)/(48*reference))
    if not energy > 1e-6:
        raise ValueError('Silent take')
    gain = min(10**(level/20)/energy, .195/np.max(np.abs(x)))
    return np.rint(32767*x*gain).astype('<i2')


def inventory(master, alternate, assigned):
    with REGISTER.open('x', newline='', encoding='utf-8') as f:
        out = csv.writer(f, lineterminator='\n')
        out.writerow(['id','creator','collection','filename','category','formats','duration_ms',
                      'rights','evidence','attribution','usage','edits','master_sha256','alternate_sha256'])
        for i, (name, path) in enumerate(master.items(),1):
            with wave.open(str(path),'rb') as wav:
                ms = wav.getnframes()/96
            cue, edits = assigned.get(name, ('Library only','None'))
            out.writerow([f'MGW-{i:03d}','MGW Sound Design','PC Building SFX',path.name,name.rsplit('_',1)[0],
                          'stereo PCM 96k/24 + 44.1k/16',ms,'MGW commercial game incorporation and edits permitted. No distribution of isolated recordings or edits.',
                          'https://mgw-sound-design.itch.io/pc-building-sfx | Saved/AudioSource/MGW-License-Agreement.pdf | SHA256 76cbf647daa94ca0ea2cfdc9dbdea14d262b7da630bf31c38d08eb95458b9d2d',
                          'Optional. Credit MGW Sound Design.',cue,edits,
                          hashlib.sha256(path.read_bytes()).hexdigest(),
                          hashlib.sha256(alternate[name].read_bytes()).hexdigest()])


def verify_sources(master, alternate):
    # The central register also contains entries for other sound libraries.
    with REGISTER.open(encoding='utf-8-sig', newline='') as f:
        rows = [r for r in csv.DictReader(f) if r['id'].startswith('MGW-')]
    if len(rows) != 109 or len({r['id'] for r in rows}) != len(rows):
        raise ValueError('Incomplete MGW rights register')
    indexed = {row['filename']: row for row in rows}
    for name, path in master.items():
        record = indexed.get(path.name)
        if (not record or hashlib.sha256(path.read_bytes()).hexdigest() != record['master_sha256']
                or hashlib.sha256(alternate[name].read_bytes()).hexdigest() != record['alternate_sha256']):
            raise ValueError(f'Source does not match register for {name}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--zip', type=Path, help='Purchased PC Building SFX.zip')
    parser.add_argument('--check', action='store_true', help='Compare without replacing the bank')
    parser.add_argument('--register', action='store_true', help='Initialize inventory without overwriting existing entries')
    args = parser.parse_args()
    if args.zip:
        extract(args.zip)
    master, alternate = sources()
    if REGISTER.exists() or args.check:
        verify_sources(master, alternate)
    lengths, payload, assigned = [], bytearray(), {}
    for group, level, reference, takes in SCORE:
        if len(takes) != 3:
            raise ValueError(f'Expected three takes for {group}')
        for i, (name, start, stop) in enumerate(takes,1):
            pcm = edit(samples(master[name]), start, stop, level, reference)
            if name in assigned or len(pcm)>RATE or not np.max(np.abs(pcm)) or pcm[0] or pcm[-1]:
                raise ValueError(f'Bad edit for {name}')
            lengths.append(len(pcm))
            payload.extend(pcm.tobytes())
            assigned[name] = (f'Editor {group} {i}', f'{start}-{stop} ms; mono 48k/16; band limit; fades; {level} dBFS target over {reference} ms')
    header = struct.pack(f'<4sII{len(lengths)}I', b'VXH1', RATE, len(lengths), *lengths)
    blob = header + payload
    if len(blob)>1024*1024 or BANK.resolve()!=BANK:
        raise ValueError('Unexpected output size or path')
    if args.check:
        if BANK.read_bytes()!=blob:
            raise ValueError('Private bank does not match the source edits')
    else:
        temp = BANK.with_suffix('.pcm.tmp')
        with temp.open('xb') as f:
            f.write(blob)
        temp.replace(BANK)
    if args.register:
        inventory(master, alternate, assigned)
    print(f'{len(master)} source pairs, {len(lengths)} mono 48k edits, {len(blob)} bytes')
    print(BANK, hashlib.sha256(blob).hexdigest())


if __name__ == '__main__':
    main()
