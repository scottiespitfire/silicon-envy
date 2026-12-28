"""Offline edits for the neighborhood, workshop, TV and radio session."""
import csv
import hashlib
import json
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT/'Saved/SoundPass2'
RATE = 48000


def sources():
    return {Path(x['file']).stem:x for x in json.loads((BASE/'Generations.json').read_text())}


def extra_edits(load_audio, normalize, fade, trim):
    records = sources()
    plan = json.loads((BASE/'Cuts.json').read_text())
    for key, rec in plan.items():
        parts = []
        for stem,a,b,gain,at in rec['layers']:
            source = records[stem]
            path = (BASE/source['file']).resolve()
            if not path.is_relative_to(BASE.resolve()) or hashlib.sha256(path.read_bytes()).hexdigest()!=source['sha256']:
                raise ValueError('Unexpected source '+stem)
            raw = load_audio(path,1,rec.get('hp',52))
            if b is None:
                x = trim(raw)[:,0]
            else:
                x = raw[round(a*RATE):round(b*RATE),0]
            if len(x)<240 or np.std(x)<1.e-6:
                raise ValueError('Invalid cut '+stem)
            if rec.get('step'):
                # Retain a short lead on the very first sole transient.
                envelope = np.std(x[:len(x)//96*96].reshape(-1,96),axis=1)
                attack = np.flatnonzero(envelope>envelope.max()*.14)[0]*96
                x = x[max(0,attack-480):]
                x = np.pad(x,(max(0,480-attack),round(.34*RATE)))[:round(.34*RATE)]
                x *= np.exp(-np.maximum(np.arange(len(x))/RATE-.16,0)*19.)
                x = np.tanh(x/max(4.5*np.std(x),.0001))
            if 'lp' in rec:
                freq = np.fft.rfftfreq(len(x),1/RATE)
                x = np.fft.irfft(np.fft.rfft(x)/(1+(freq/rec['lp'])**4),n=len(x))
            parts.append((normalize(fade(x,.0015,.015),1.,9.),gain,round(at*RATE)))
        n = max(len(x)+at for x,gain,at in parts)
        mix = np.zeros(n)
        for x,gain,at in parts:
            mix[at:at+len(x)] += x*gain
        if 'duration' in rec:
            target=round(rec['duration']*RATE)
            # Correct short timing differences, or shorten the stable mid-run
            # of a printer or grinder without changing the start or stop.
            if rec.get('machine') and n>target+2400:
                pos=round(target*.47)
                blend=1440
                left,right=mix[:pos+blend],mix[n-target+pos:]
                left[-blend:] = left[-blend:]*np.linspace(1,0,blend)+right[:blend]*np.linspace(0,1,blend)
                mix=np.concatenate((left,right[blend:]))
            else:
                mix=np.interp(np.linspace(0,n-1,target),np.arange(n),mix)
        if key.startswith(('Upstairs','Traffic','Mower')):
            fade(mix,.36,.53)
        if key.startswith(('InhaleHD','ExhaleHD','PumpHD','ClothHD')):
            fade(mix,.045,.12)
        if key.startswith('Report') and len(mix)>RATE*11.5:
            raise ValueError('Commercial exceeds broadcast slot')
        ids=' / '.join(records[a[0]]['generation'] for a in rec['layers'])
        yield key,mix,rec['rms'],rec['peak'],ids,' + '.join(a[0] for a in rec['layers'])


def program_records():
    records = sources()
    for station, pair in enumerate((('Velvet','Orchard'),('Bypass','ArcadeLane'),('Pelican','Dahlia')),1):
        yield 'Song'+str(station),[dict(records[k+'_0'],session=2) for k in pair]


def ledger():
    records=sources()
    spec=json.loads((BASE/'Production.json').read_text())
    cuts=json.loads((BASE/'Cuts.json').read_text())
    selected={stem:[] for stem in records}
    for name,rec in cuts.items():
        for layer in rec['layers']:
            selected[layer[0]].append(name)
    for name,pair in program_records():
        for rec in pair:
            selected[Path(rec['file']).stem].append(name)
    total=sum(rec['credits'] for rec in records.values())
    if total>spec['approved_limit'] or len(records)!=len({r['generation'] for r in records.values()}):
        raise ValueError('Check production manifest')
    with (BASE/'ProductionLedger.csv').open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f)
        w.writerow(['date','source','prompt_node','generation','model','credits','used_in','sha256','file'])
        for key,rec in records.items():
            node=spec['specs'][rec['source']]
            if hashlib.sha256((BASE/rec['file']).read_bytes()).hexdigest()!=rec['sha256']:
                raise ValueError('Source hash '+key)
            w.writerow(['2026-12-27',key,node['node_id'],rec['generation'],rec['model'],round(rec['credits'],6),
                        ' '.join(selected[key]),rec['sha256'],rec['file']])
    print(len(records),'renders,',sum(bool(x) for x in selected.values()),'sources used,',round(total,2),'credits')


if __name__=='__main__':
    ledger()
