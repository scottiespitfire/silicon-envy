"""Rebuild VXR1 from the private source cache. Requires NumPy and FFmpeg."""
from pathlib import Path
import csv, hashlib, io, json, re, struct, subprocess, sys
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT/'Saved/Audio23'
OUT = ROOT/'Content/WorkshopAudio'
RATE = 48000
# key, source number, in, duration, high-pass, speed
TAKES = [
 ('Tap','0652',.32,2.12,88,1),
 ('Cup','3313',.17,1.77,150,1),
 ('Pan','0650',6.6,2.12,95,.95),
 ('Simmer','0149',2.5,5.6,96,1),
 ('Sip','CoffeeSip1',.057,.56,130,1),
 ('Sip2','CoffeeSip3',.008,.56,130,1),
 ('Eat','EL7',.495,1.75,110,1),
 ('Eat2','RamB0',.08,1.66,110,1),
 ('Eat3','RamB2',.1,1.27,110,1),
 ('Dribble','Dribble3',.127,.26,60,1),
 ('Catch','Catch3',.107,.26,70,1),
 ('Net','Net0',.275,.26,85,1),
 ('Pad','Thermal2',.136,.044,98,1),
 ('Pad2','Thermal0',.55,.044,98,1),
 ('Fabric','Fabric3',.012,.434,58,1),
 ('Spray','PanFill0',.027,1.51,91,1),
 ('Coffee','Steam1',.14,1.51,120,1),
 ('Off','TurnKey2',0,.29,100,1),
 ('On','TurnKey0',.376,.265,100,1),
 ('Grind','2539',.26,1.55,62,1),
 ('Pour','1966',.06,1.55,120,1),
 ('Beans','539273',.726,.675,82,.86),
 ('Bag','1434',.28,.48,100,1),
 ('Cupboard','0046',1.386,.398,58,1),
 ('Dish','0627',1.663,.255,95,1),
 ('WaterPlant','0563',3.15,.76,70,1),
 ('Room','2458',8.6,14.7,46,1),
 ('Rain','1289',13.2,16.8,80,1),
 ('Wind','0659',51.4,15.8,88,1),
 ('DeskFan','2434',.48,8.32,50,1),
 ('GPUFan','0126',.7,8.1,60,1),
 ('Inhale','2195',.045,1.32,130,1),
 ('Exhale','2195',1.34,1.54,98,1),
 ('Inhale2','2195',3.84,1.26,130,1),
 ('Exhale2','2195',5.17,1.47,98,1),
 ('Key','1735',.114,.206,100,1),
 ('Switch','0027',2.234,.19,100,1),
 ('Slide','0336',.14,.566,90,1.16),
 ('SlideClose','0336',3.44,.567,90,1.2),
 ('Window','1495',1.27,.47,80,1),
 ('Roll','EL1',.157,.59,58,1.16),
 ('RollBack','EL3',0,.515,58,1),
 ('Latch','Lid1',.272,.51,74,1.1),
 ('Hinge','Frost0',.006,.59,80,1),
 ('Cloth','1433',5.3,.45,64,.62),
 ('Tin','1196',2.02,.31,110,1),
 ('BiteFirst','R41Apple0',.366,.450,88,1.016),
 ('BiteA','R41Apple1',.257,.450,88,1.03),
 ('BiteB','R41Apple3',.175,.450,88,1.02),
 ('BiteC','R41Apple2',.225,.450,88,1.08),
 ('SteelCan','R41Can2',.277,1.82,76,1.15),
 ('GardenA','0563',2.55,.76,74,1),
 ('GardenB','0563',5.41,.76,74,1),
 ('SpoutA','R41Soil2',.095,.78,110,1),
 ('SpoutB','R41Soil3',.065,.78,110,1),
 ('CanB','R41TinFill0',.075,1.82,75,.94),
 ('CanC','R41TinFill1',.088,1.82,85,.98),
 ('ToastA','R41Toast0',.159,.57,150,1),
 ('ToastB','R41Toast1',.145,.60,165,.97),
 ('ToastC','R41Toast3',.242,.47,145,.95),
 ('WaterSipA','R41WaterSip0',.094,.564,106,1),
 ('WaterSipB','R41WaterSip3',.095,.60,110,.99),
 ('WaterSipC','R41WaterSip1',.093,.635,122,1.02),
 ('CremaA','R41Crema0',.183,1.335,112,1),
 ('CremaB','R41Crema1',.113,1.335,105,1),
 ('CremaC','R41Crema3',.123,1.335,110,1),
 ('ShutterA','R41Shutter1',.002,.296,128,1),
 ('ShutterB','R41Shutter2',.012,.246,128,1),
 ('ShutterC','R41Shutter3',.009,.244,130,.99),
]
def sha(b):
    return hashlib.sha256(b).hexdigest()

def render(key,src,start,length,hp,speed):
    path=CACHE/(src+'.wav')
    if src.startswith('R41'):
        path=CACHE/(src+'.source')
    # Keep the licensed source untouched. Only the short edited mono layers ship.
    pcm=subprocess.check_output(['ffmpeg','-nostdin','-v','error','-ss',str(start),'-i',str(path),
        '-ac','1','-af',f'highpass=f={hp},aresample={RATE},asetrate={round(RATE*speed)},aresample={RATE}',
        '-t',str(length),'-f','f32le','-'])
    samples=np.frombuffer(pcm,'<f4').astype('float64')
    assert abs(len(samples)-int(length*RATE))<96,(key,len(samples))
    samples-=np.mean(samples)
    n=int(RATE*(.001 if length<.8 else .009))
    samples[:n]*=np.linspace(0,1,n)
    release=6*n if key.startswith("Pad") else 3*n
    samples[-release:]*=np.linspace(1,0,release)
    power=np.mean(samples**2)**.5
    assert power>1e-5,key
    # PlayFixture uses the recorded level. Match energy between three shutters.
    target=.037 if key.startswith('Shutter') else .1
    samples*=min(target/power,.77/np.abs(samples).max())
    cooked=np.round(samples*32767).astype('<i2').tobytes()
    return cooked, round(20*np.log10(np.mean(samples**2)**.5),2)

def source(src):
    if src.startswith('R41'):
        rec=next(t for t in json.loads((CACHE/'ElevenLabs41.json').read_text()) if t[0]==src[3:])
        raw=CACHE/(src+'.source')
        if sha(raw.read_bytes())!=rec[4]: raise ValueError('Mismatch for '+src)
        return 'Silicon Envy via ElevenLabs','SFX v3 '+rec[1],'https://elevenlabs.io/sound-effects/game',raw,'Starter paid plan, in-game sound','Generated compressed audio'
    if not src.isdigit():
        take=next(t for t in json.loads((CACHE/'ElevenLabs23.json').read_text()) if t[0]==src)
        return 'Silicon Envy via ElevenLabs','SFX v2 '+take[1],'https://elevenlabs.io/sound-effects/game',CACHE/(src+'.source'),'Starter paid plan, in-game sound','Generated compressed audio'
    if src=='539273':
        raw=CACHE/'539273.mp3'
        return 'paulmerlo','Freesound','https://freesound.org/people/paulmerlo/sounds/539273/',raw,'CC0 1.0','High quality MP3 preview'
    raw=CACHE/(src+'.wav')
    sitemap=(CACHE/'bs.xml').read_text(encoding='utf8')
    detail=(CACHE/(src+'.html')).read_text(encoding='utf8')
    assert 'CC0' in detail and 'Yes, because I intentionally release' in detail
    url=re.search(r'https://bigsoundbank.com/[^<>\n ]+-s'+src+'.html',sitemap)[0]
    return 'Joseph SARDIN','BigSoundBank',url,raw,'Author permits commercial incorporation and edits. Keep source acknowledgement.','BWF WAV'

# Keep the in-game use notes in the generated register. Rebuilding used to
# discard these annotations, and --check rejected a documented bank.
ROOM_USES = {
    'Tap': '0.21.2 watering can B',
    'Sip': '0.21.2 juice | 0.21.7 sparkling at 2.78 s',
    'Pour': '0.21.2 juice | 0.21.7 sparkling at 2.78 s',
    'Beans': '0.21.2 cat bowl',
    'Bag': '0.21.2 apple skin B',
    'Dish': '0.21.2 cat tin and bowl',
    'WaterPlant': '0.21.2 watering can B',
    'Latch': '0.21.7 sparkling juice cap at 0.96 s',
    'Cloth': '0.21.2 apple B and cat tin contact',
}

def main():
    b=bytearray(struct.pack('<4sII',b'VXR1',RATE,len(TAKES)))
    rows=[]
    credits=['','Apartment, workshop and outdoors | Rooms.pcm',
             'Edited 48 kHz mono excerpts. Sources and authors follow.',
             'https://bigsoundbank.com/licenses.html',
             'https://creativecommons.org/publicdomain/zero/1.0/']
    seen=set()
    for k,src,t,d,hp,rate in TAKES:
        data,db=render(k,src,t,d,hp,rate)
        assert len(k)<16
        b+=struct.pack('<16sI',k.encode('ascii'),len(data)//2)+data
        author,site,url,raw,rights,fmt=source(src)
        if src not in seen:
            credits.append(f'{author} | {site} | {url}')
            seen.add(src)
        usage='Rooms.pcm / '+k
        if k in ROOM_USES:
            usage+=' | '+ROOM_USES[k]
        rows.append(['SE-ROOM-'+k,author,site,raw.name,k,fmt+' to mono 48k PCM16',int(round(d*1000)),rights,
                     url,'Credit supplied in WorkshopAudio/Credits.txt',usage,
                     f'In {t}s, HP {hp} Hz, speed {rate}, edge fades, {db} dBFS RMS',sha(raw.read_bytes()),sha(data)])
    bank=OUT/'Rooms.pcm'
    if '--check' in sys.argv:
        if bank.read_bytes()!=b:raise SystemExit('Rooms bank differs')
        with (ROOT/'Design/AudioAssets.csv').open(encoding='utf-8-sig',newline='') as f:
            register=list(csv.reader(f))
        if any(len(r)!=14 for r in register) or len({r[0] for r in register})!=len(register):
            raise SystemExit('Invalid or duplicate audio register entry')
        by_id={r[0]:r for r in register}
        if by_id.get('SE-Rooms',['',''])[-2]!=sha(b):
            raise SystemExit('Rooms bank digest differs from register')
        for row in rows:
            if by_id.get(row[0])!=[str(v) for v in row]:
                raise SystemExit('Source, take or rights entry differs for '+row[0])
        if sum(r[0].startswith('SE-ROOM-') for r in register)!=len(rows):
            raise SystemExit('Stale recording entries')
    else:
        bank.write_bytes(b)
        note=OUT/'Credits.txt'
        tag=credits[1]
        note.write_text(note.read_text(encoding='utf8').split(tag)[0].rstrip()+'\n'+'\n'.join(credits)+'\n',encoding='utf8')
        reg=ROOT/'Design/AudioAssets.csv'
        original=reg.read_bytes()
        old=b''.join(line for line in original.splitlines(keepends=True)
                     if not line.startswith((b'SE-ROOM-',b'SE-Rooms,'))).rstrip(b'\r\n')
        rows.insert(0,['SE-Rooms','See Credits.txt','WorkshopAudio','Rooms.pcm','World interactions','PCM16 mono 48 kHz','',
                     'CC0 recordings and paid ElevenLabs game effects. Embedded game use only.',
                     'Content/WorkshopAudio/Credits.txt and SE-ROOM rows','Credits included',
                     f'{len(TAKES)} edited room, kitchen, weather, fan, sports and interface takes',
                     'Tools/PrepareRoomAudio.py',sha(b),''])
        sep='\r\n' if b'\r\n' in old else '\n'
        lines=io.StringIO()
        csv.writer(lines,lineterminator=sep).writerows(rows)
        reg.write_bytes(old+(sep+lines.getvalue()).encode('utf8'))
    print('Rooms',len(TAKES),'takes',len(seen),'sources',len(b),'bytes',sha(b))

if __name__=='__main__':
    main()
