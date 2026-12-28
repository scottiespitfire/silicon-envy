"""Build or check the offline private EVB1 bank. Never contacts a service.

Run python -B Tools/PrepareAirwaves.py [--check] from the active project.
Requires NumPy, FFmpeg and the private originals. The local Selections.json
uses clip names with file, sha256, generation, credits, source ID, gain
and trim information. Source files and alternatives stay in Saved.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import re
import struct
import subprocess
import numpy as np
from InspectAudioBanks import read_bank
from PrepareNeighborhoodAudio import BASE, extra_edits, program_records

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT/'Saved/AudioReview47'
OUT = ROOT/'Content/WorkshopAudio/Airwaves.pcm'
REGISTER = ROOT/'Design/AudioAssets.csv'
RATE = 48000
RIGHTS = 'Private playtest. Integrated game use only. Verify plan rights before distribution.'


def digest(b):
    return hashlib.sha256(b).hexdigest()


def load_audio(path, channels, highpass):
    args = ['ffmpeg','-nostdin','-v','error','-i',str(path),'-ac',str(channels),
            '-af',f'highpass=f={highpass},aresample={RATE}','-f','f32le','-']
    return np.frombuffer(subprocess.check_output(args), '<f4').astype('d').reshape(-1, channels)


def normalize(x, target, ceiling):
    x = np.array(x, dtype='d', copy=True)
    x -= x.mean(axis=0)
    rms = np.sqrt(np.mean(x*x))
    if not np.isfinite(rms) or rms < 1e-6:
        raise ValueError('Silent or non-finite take')
    return x * min(target/rms, ceiling/np.max(np.abs(x)))


def fade(x, head=.001, tail=.012):
    n, m = min(len(x)//3,round(head*RATE)), min(len(x)//3,round(tail*RATE))
    if min(n,m) < 2:
        raise ValueError('Short take')
    x[:n] *= np.linspace(0.,1.,n).reshape((n,)+(1,)*(x.ndim-1))
    x[-m:] *= np.linspace(1.,0.,m).reshape((m,)+(1,)*(x.ndim-1))
    return x


def layer(parts, seconds):
    mix = np.zeros(round(seconds*RATE))
    for wave, at, speed, amplitude in parts:
        index = np.arange(0,len(wave)-1,speed)
        part = np.interp(index,np.arange(len(wave)),wave)
        start = round(at*RATE)
        n = min(len(part),len(mix)-start)
        mix[start:start+n] += amplitude * part[:n]
    return mix


def decode_take(rec, song=False):
    session = BASE if rec.get('session')==2 else CACHE
    file = (session/rec['file']).resolve()
    if not file.is_relative_to(session.resolve()) or digest(file.read_bytes())!=rec['sha256']:
        raise ValueError('Source mismatch for '+rec['source'])
    x = load_audio(file,2 if song else 1,rec.get('highpass',27 if song else 75))
    a,b = round(rec.get('start',0)*RATE),round(rec.get('end',len(x)/RATE)*RATE)
    if not 0<=a<b<=len(x):
        raise ValueError('Invalid trim for '+rec['source'])
    return x[a:b]


def trim(x, ratio=.005):
    hot = np.flatnonzero(np.max(np.abs(x),axis=1)>max(1.e-6,np.max(np.abs(x))*ratio))
    if not len(hot):
        raise ValueError('Empty or silent recording')
    return x[max(0,hot[0]-1920):hot[-1]+12000]


def playlist(records):
    # Keep the first beat. Bring the next song in under the resolved tail.
    parts = []
    for rec in records:
        x = trim(decode_take(rec,True), .012)
        x = normalize(fade(x,.004,.15),rec.get('rms',.125),.78)
        if len(x)<RATE*3 or np.std(x[:,0]-x[:,1])<.0001:
            raise ValueError('Short or mono song '+rec['source'])
        parts.append(x)
    n = int(.85*RATE)
    # Equal-power crossfade. Each take is long enough for both overlaps.
    w = np.linspace(0,np.pi/2,n).reshape(-1,1)
    for i in range(1,len(parts)):
        parts[i-1][-n:] = parts[i-1][-n:]*np.cos(w) + parts[i][:n]*np.sin(w)
        parts[i] = parts[i][n:]
    return np.concatenate(parts)


def contact(x, grass):
    # Align to the first significant 5 ms block. Keep the softer part of
    # each sole strike and fade the field noise between gestures.
    env = np.std(x[:len(x)//240*240].reshape(-1,240),axis=1)
    if not len(env) or env.max()<1.e-6:
        raise ValueError('Silent footstep')
    i = max(0,int(np.flatnonzero(env>env.max()*(.26 if grass else .15))[0])*240-510)
    y = np.zeros(len(x))
    y[:len(x)-i] = x[i:,0]
    fade(y,.002,.105)
    freq = np.fft.rfftfreq(len(y),1/RATE)
    if grass:
        y = np.fft.irfft(np.fft.rfft(y)/(1+(freq/3700.)**2),n=len(y))
        y *= np.exp(-np.maximum(0.,np.arange(len(y))/RATE-.125)*9.)
    return np.tanh(y/max(np.std(y)*4.0,1.e-6))


def step(key, rec, selections):
    # Blend separate toe and heel details from two distinct recordings.
    # Shift the secondary impact slightly so feet still have individual weight.
    grass = key.startswith('Grass')
    other = selections[rec['texture']]
    own = contact(decode_take(rec),grass)
    other_wave = contact(decode_take(other),grass)
    first = rec.get('weight',1.)
    index = int(key[-1])
    y = layer([(own,0,.96+.014*(index%5),first),
               (other_wave,.009+.002*(index%4),.94+.012*index,.67)],len(own)/RATE)
    return y


def selections():
    path = CACHE/'Selections.json'
    if not path.exists():
        raise SystemExit("Private session missing. No game files changed.")
    records = json.loads(path.read_text(encoding='utf-8-sig'))
    names = ['BounceHD','BounceHD1','BounceHD2','TapeRip1','BoxThud1','PizzaBite0','LabelHD']
    names += [f'Grass{i}' for i in range(8)] + [f'Song{i}' for i in range(1,5)]
    names += [f'Report{i}' for i in range(1,75)] + [f'Paver{i}' for i in range(8)]
    names += ['Doorbell0','Doorbell1','TapeRip0']
    if set(names)!=set(records):
        raise ValueError('Mismatched session: '+str(set(names)^set(records)))
    if (BASE/'Cuts.json').exists():
        for key, pair in program_records():
            # Lead with the established opener and alternate the two sessions.
            a,b,c=records[key]
            records[key]=[a,pair[0],b,pair[1],c]
    for key in names:
        rec = records[key]
        if key.startswith('Song'):
            yield (key,playlist(rec),.125,.83,' / '.join(r['generation'] for r in rec),
                   ('0.85 s transitions, ' if len(rec)>1 else 'news theme, ')+', '.join(r['source'] for r in rec))
            continue
        report = key.startswith('Report')
        if key.startswith(('Grass','Paver')):
            x = step(key, rec, records)
        else:
            x = decode_take(rec)
        if report:
            x = trim(x)
        if 'speed' in rec:
            axis = np.arange(0,len(x)-1,rec['speed'])
            x = np.interp(axis,np.arange(len(x)),x[:,0])[:,None]
        if key.startswith('Doorbell'):
            # The second note has already rung. Ease the decay into room tone.
            x *= np.cos(np.clip((np.arange(len(x))/RATE-.31)/.54,0,1)*np.pi/2)[:,None]**2
        elif key.startswith(('TapeRip','LabelHD')):
            freq = np.fft.rfftfreq(len(x),1/RATE)
            x = np.fft.irfft(np.fft.rfft(x[:,0])/(1+(freq/7200.)**2),n=len(x))
        if rec.get('texture')=='ToastB':
            _, rooms = read_bank('Rooms')
            crumb = rooms['ToastB'].astype('d') / 32768
            x = layer([(normalize(x[:,0],.06,.55),.02,.92,.46),
                       (normalize(crumb,.06,.55),0,.83,.84)],.54)
        yield (key,x,rec.get('rms',.103),rec.get('peak',.78),
               rec['generation'],f"{rec['source']} / {rec['credits']:.2f} credits / "
               f"{rec.get('start',0):.3f}s / {rec.get('texture','isolated')}")


def render():
    assets = {item[0]:item for item in selections()}
    if (BASE/'Cuts.json').exists():
        for item in extra_edits(load_audio,normalize,fade,trim):
            if item[0] in assets:
                raise ValueError('Duplicate clip '+item[0])
            assets[item[0]]=item
    rows = []
    bank = bytearray(struct.pack('<4sII',b'EVB1',RATE,len(assets)))
    for key, x, target, ceiling, source, edits in assets.values():
        song, report = key.startswith('Song'),key.startswith('Report')
        if not re.fullmatch('[A-Za-z0-9]{1,15}',key) or len(x)>RATE*(600 if song else 11.9):
            raise ValueError('Clip out of bounds: '+key)
        if song and (x.ndim!=2 or x.shape[1]!=2 or np.min(np.std(x,axis=0))<.001):
            raise ValueError('Invalid stereo: '+key)
        x = fade(x,.015 if song else .0015,.125 if song else .018)
        pcm = np.rint(normalize(x,target,ceiling)*32767).astype('<i2')
        pcm[0]=pcm[-1]=0
        if np.max(abs(pcm.astype('i')))>31000 or np.std(pcm)<5:
            raise ValueError('Hot or silent clip: '+key)
        bank.extend(struct.pack('<16sI',key.encode('ascii'),pcm.size))
        bank.extend(pcm.tobytes())
        rows.append(['SE-Air-'+key,'Silicon Envy via ElevenLabs','Airwaves edits',key,
                     'Radio' if song or key.startswith('Host') else
                     'Sponsor' if report and int(key[6:])>74 else 'Local news' if report else 'Foley',
                     '48 kHz PCM16 '+('stereo' if song else 'mono'),round(len(x)/48,2),
                     RIGHTS,source,'Studio register',key,edits,digest(pcm.tobytes()),''])
    if len(bank)>384*1024**2 or not 0<len(rows)<=256:
        raise ValueError('Bank too large')
    rows.append(['SE-Airwaves','Silicon Envy via ElevenLabs','WorkshopAudio',OUT.name,'Apartment',
                 '48 kHz PCM16','',RIGHTS,'SE-Air rows and private production ledger','Studio register',
                 f'{len(assets)} local edits','Tools/PrepareAirwaves.py',digest(bank),''])
    return bank,rows


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    bank,rows=render()
    raw=REGISTER.read_bytes()
    lines=[line for line in raw.splitlines(keepends=True) if not line.startswith((b'SE-Air-',b'SE-Airwaves,'))]
    text=io.StringIO(newline='')
    csv.writer(text,lineterminator='\n').writerows(rows)
    # Keep extension rows after the base bank so both builders are idempotent.
    extensions=[line for line in lines if line.startswith(b'SE-Page')]
    lines=[line for line in lines if not line.startswith(b'SE-Page')]
    content=b''.join(lines).rstrip(b'\r\n')+b'\n'+text.getvalue().encode('utf8')
    content+=b''.join(extensions)
    if args.check:
        if not OUT.exists() or bank!=OUT.read_bytes() or content.splitlines()!=raw.splitlines():
            raise SystemExit('Airwaves bank or source register differs')
    else:
        if OUT.exists() and OUT.read_bytes()!=bank:
            prior=OUT.read_bytes()
            archive=CACHE/('Airwaves-'+digest(prior)[:16]+'.pcm')
            archive.parent.mkdir(exist_ok=True,parents=True)
            if not archive.exists():
                archive.write_bytes(prior)
        if raw!=REGISTER.read_bytes():
            raise SystemExit('Register changed during build')
        # A running editor can have a read-only view of the station music.
        # Never truncate its backing file on a failed write.
        if not OUT.exists() or OUT.read_bytes()!=bank:
            pending=OUT.with_suffix('.pcm.tmp')
            try:
                with pending.open('xb') as out:
                    out.write(bank)
                pending.replace(OUT)
            except FileExistsError:
                raise
            except OSError:
                pending.unlink(missing_ok=True)
                raise
        REGISTER.write_bytes(content)
    print('Airwaves:',len(rows)-1,'edits,',len(bank),'bytes,',digest(bank))


if __name__=='__main__':
    main()

