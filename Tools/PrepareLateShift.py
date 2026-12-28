"""Build the private Night Drive expansion offline. Requires the studio originals."""
from pathlib import Path
import argparse
import csv
import io
import json
import struct
import numpy as np
from PrepareAirwaves import OUT, RIGHTS, REGISTER, ROOT, RATE, digest, load_audio, fade, normalize, trim
from InspectAudioBanks import decode

BASE = ROOT/'Saved/LateShift47'
PAGE = OUT.with_name("Airwaves01.pcm")
TAKES = dict(Truck=2, Bike=1, Party=2, Crickets=1, Thunder=1, Rattle=1,
             Workers=2, Factory=0, FaultHeat=2, FaultBuzz=2, FaultBearing=2, Oscillate=2, RingCall=1)
REPORTS = ('RptQuiet','RptShort','RptCrunch','RptEco','RptRival','RptScandal','RptJules','RptShop',
           'OnAirJ','IntroJ','ReviewJ','NoisyJ','EliCall','EliWin','NoraCall','NoraWin',
           'SamLead','HanaLead','SamThanks','HanaThanks','SamIssue','HanaIssue','NoraIssue','EliIssue')
LABEL = {key: 'Report'+str(83+i) for i,key in enumerate(REPORTS)}


def filtered(x, cutoff):
    freq = np.fft.rfftfreq(len(x), 1/RATE)
    return np.fft.irfft(np.fft.rfft(x)/(1+(freq/cutoff)**4),n=len(x))


def loop(x):
    # Equal-power seam for steady ambience. The fan mixer makes its own loops.
    n = int(.27*RATE)
    w = np.linspace(0,np.pi/2,n)
    x[:n] = x[-n:]*np.cos(w)+x[:n]*np.sin(w)
    return x[:-n]


def mix(key, path):
    if key.startswith("Radio"):
        x = trim(load_audio(path,2,27),.009)
        if len(x)<RATE*60 or np.std(x[:,0]-x[:,1])<.001:
            raise ValueError('Missing stereo field or short song')
        return normalize(fade(x,.02,.20),.125,.81)
    if key not in TAKES:
        return normalize(fade(trim(load_audio(path,1,78))[:,0],.004,.025),.105,.75)
    x = load_audio(path,1,24 if key=="Thunder" else 48)[:,0]
    if key in ('FaultHeat','FaultBuzz','FaultBearing','Oscillate'):
        if key=='Oscillate':
            # A fan hunts twice before reaching a steady speed.
            up = filtered(x[int(.9*RATE):int(3.6*RATE)],1800)
            x = np.tile(np.concatenate((up[::2],up[::-2])),2)
        else:
            x = filtered(x[12000:-12000],3400 if key!='FaultHeat' else 1800)
        return normalize(fade(x,.01,.03),.09,.55)
    cutoff = dict(Truck=2400,Bike=2600,Crickets=5000,Factory=2400,Party=1450,
                  Workers=2900,Thunder=880,Rattle=3800,RingCall=2800)[key]
    x = filtered(x,cutoff)
    if key in ('Crickets','Factory'):
        x = loop(x)
    if key=='RingCall':
        x=x[:int(.9*RATE)]
    attack = .32 if key in ('Truck','Bike','Party','Workers') else .004
    return normalize(fade(x,attack,.25 if len(x)>RATE*3 else .04),.08,.60)


def render():
    plan=json.loads((BASE/'Production.json').read_text(encoding='utf-8-sig'))
    sources=json.loads((BASE/'Generations.json').read_text())
    keys=plan['specs']
    cost=sum(r['credits'] for r in sources)
    if len({r['generation'] for r in sources})!=len(sources) or cost>plan['approved_limit']:
        raise ValueError('Review credit ledger')
    selected={f"Raw/{k}_{TAKES.get(k,0)}.source":k for k in keys}
    files={r['file']:r for r in sources}
    if not selected.keys()<=files.keys() or len(files)!=len(sources):
        raise ValueError('Incomplete source list')
    bank=bytearray(struct.pack('<4sII',b'EVB1',RATE,len(selected)))
    entries=[]
    used={}
    for name,source in selected.items():
        record=files[name]
        path=BASE/name
        if source!=record['source'] or not path.resolve().is_relative_to(BASE.resolve()):
            raise ValueError('Unexpected source')
        song=source.startswith('Radio')
        key=LABEL.get(source,source)
        if song:
            index=int(source[5:])
            key=f'Song{index//2+1}P{index%2+1:02}'
        if len(key)>15 or key in used.values():
            raise ValueError('Invalid clip name')
        x=mix(source,path)
        if len(x)>RATE*(600 if song else 11.9):
            raise ValueError('Long take '+source)
        pcm=np.rint(x*32767).astype('<i2')
        pcm[0]=pcm[-1]=0
        if np.max(abs(pcm.astype('i')))>30000 or np.std(pcm)<5:
            raise ValueError('Invalid take '+source)
        data=pcm.tobytes()
        bank.extend(struct.pack('<16sI',key.encode('ascii'),pcm.size))
        bank.extend(data)
        used[name]=key
        usage=('Radio' if song or key.startswith('DayDJ') or source=='OnAirJ' else
               'TV' if source.startswith('Rpt') else 'Customer' if source in LABEL else 'Effects')
        entries.append(['SE-Page01-'+key,'Silicon Envy via ElevenLabs','Late shift edits',key,usage,
                        '48 kHz PCM16 '+('stereo' if song else 'mono'),round(len(x)/48,2),RIGHTS,
                        record['generation'],'Studio register',key,source,digest(data),''])
    decode('Airwaves01',bytes(bank))
    entries.append(['SE-Page01','Silicon Envy via ElevenLabs','WorkshopAudio',PAGE.name,'Night Drive',
                    '48 kHz PCM16','',RIGHTS,'Private LateShift47 ledger','Studio register',
                    f'{len(used)} local edits','Tools/PrepareLateShift.py',digest(bank),''])
    output=io.StringIO(newline='')
    ledger=csv.writer(output,lineterminator='\n')
    ledger.writerow(['file','generation','credits','model','node','voice','key','sha256'])
    for r in sources:
        path=(BASE/r['file']).resolve()
        if not path.is_relative_to(BASE.resolve()) or digest(path.read_bytes())!=r['sha256']:
            raise ValueError('Source changed '+r['source'])
        spec=keys[r['source']]
        ledger.writerow([r['file'],r['generation'],r['credits'],r['model'],spec['node_id'],
                         spec.get('voice_id',''),used.get(r['file'],''),r['sha256']])
    print(f"Airwaves01 {len(used)} entries, {len(bank)} bytes, {cost:.2f} credits for {len(sources)} renders")
    return bank,entries,output.getvalue().encode()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    before=REGISTER.read_bytes()
    bank,entries,ledger=render()
    rows=io.StringIO(newline='')
    csv.writer(rows,lineterminator='\n').writerows(entries)
    content=b''.join(line for line in before.splitlines(keepends=True)
                     if not line.startswith((b'SE-Page01-',b'SE-Page01,'))).rstrip(b'\r\n')
    content+=b'\n'+rows.getvalue().encode()
    if before!=REGISTER.read_bytes():
        raise SystemExit('Asset register changed during build')
    for path,data in ((PAGE,bank),(BASE/'ProductionLedger.csv',ledger),(REGISTER,content)):
        if path.exists() and path.read_bytes()==data:
            continue
        if args.check:
            raise SystemExit('Mismatch in '+path.name)
        tmp=path.with_suffix(path.suffix+'.tmp')
        with tmp.open('xb') as f:
            f.write(data)
        tmp.replace(path)


if __name__=='__main__':
    main()
