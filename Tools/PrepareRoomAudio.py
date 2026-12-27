"""Offline VXR1 rebuild and EVC1 provenance check. Requires NumPy and FFmpeg."""
from pathlib import Path
import argparse, csv, hashlib, io, json, re, runpy, struct, subprocess
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT/'Saved/Audio23'
# The AGY worktree shares the original private recordings, read-only.
if not CACHE.exists() and (ROOT.parent/'VectraReal/Saved/Audio23').is_dir():
    CACHE = ROOT.parent/'VectraReal/Saved/Audio23'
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

def steady_room(samples):
    """Derive a steady air bed from the room recording without repeating its bird calls."""
    # Use a typical short window's spectrum, excluding the isolated taps
    # and chirps. Smooth neighboring bins to keep a sustained note out of the bed.
    n = 4096
    frames = np.lib.stride_tricks.sliding_window_view(samples,n)[::n//4]
    bands = np.fft.rfft(frames*np.hanning(n))
    median = np.median(np.abs(bands),axis=0)
    floor = np.convolve(np.pad(median,(3,3),mode="edge"),np.ones(7)/7,mode="valid")
    f = np.fft.rfftfreq(len(samples),1/RATE)
    color = np.interp(f,np.fft.rfftfreq(n,1/RATE),floor)
    # Use the recording's own spectral variation but break the timing
    # alignment of individual transients with deterministic phase offsets.
    transform = np.fft.rfft(samples)
    phase = np.random.Generator(np.random.PCG64(46)).uniform(-np.pi,np.pi,len(f))
    mag = np.abs(transform)
    envelope = np.maximum(np.convolve(np.pad(mag,(40,40),mode="edge"),np.ones(81)/81,mode="valid"),1.e-8)
    spectrum = np.exp(1j*phase)*np.minimum(mag/envelope,2.8)*color / np.sqrt(1+(f/2500)**4)
    spectrum *= np.minimum(1.,(f/50.)**2)
    bed = np.fft.irfft(spectrum,n=len(samples))
    return bed*np.sqrt(np.mean(samples**2)/np.mean(bed**2))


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
    if key=='Room':
        samples=steady_room(samples)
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

def craft_bank(register):
    # The original interface edits are archived as PCM in Craft. Verify both
    # sides against the six independently recorded hashes in playback order.
    order=('Seat2','Seat3','Seat0','Seat1','Settle2','Settle3')
    trims={r[0]:r for r in register if r[0].startswith('SE-Craft-')}
    if set(trims)!={'SE-Craft-'+key for key in order}:
        raise SystemExit('Missing or unexpected Craft take')
    data=(OUT/'Craft.pcm').read_bytes()
    if len(data)!=4+len(order)*14400 or data[:4]!=b'EVC1':
        raise SystemExit('Invalid Craft header or length')
    for i,key in enumerate(order):
        row=trims['SE-Craft-'+key]
        start=4+i*14400
        if (len(row)!=14 or row[3]!=key+'.mp3' or row[6]!='150' or not row[8] or
                sha((ROOT/'Saved/Craft32'/row[3]).read_bytes())!=row[12] or
                sha(data[start:start+14400])!=row[13]):
            raise SystemExit('Craft master or edit differs for '+key)
    return ['SE-Craft','Silicon Envy via ElevenLabs','WorkshopAudio','Craft.pcm','Interface',
            'PCM16 mono 48 kHz',900,'Starter paid plan, integrated game use only',
            'SE-Craft rows and Source/Vectra/CraftChime.h','Studio register',
            'Six trims for three fits, correction, Relay and payment',
            'EVC1, six 150 ms edits in playback order',sha(data),'']

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--check',action='store_true',help='Verify both banks and the register without writing')
    mode.add_argument('--register-only',action='store_true',help='Update only the register after byte comparison')
    args=parser.parse_args()
    b=bytearray(struct.pack('<4sII',b'VXR1',RATE,0))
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
                     f'In {t}s, HP {hp} Hz, speed {rate}, edge fades, {db} dBFS RMS'+(' / steady spectrum, phase edit 46' if k=='Room' else ''),sha(raw.read_bytes()),sha(data)])
    # Only call the cached renderer. Neither verification nor rebuilding
    # requests new takes, checks a subscription or needs service credentials.
    agy=runpy.run_path(str(ROOT/'Tools/GenerateElevenLabsSFX.py'))
    for k,data,row in agy['render_cached']():
        if len(k)>15 or any(r[4]==k for r in rows):
            raise SystemExit('Duplicate or invalid recording name: '+k)
        b+=struct.pack('<16sI',k.encode('ascii'),len(data)//2)+data
        seen.add(row[3])
        rows.append(row)
    struct.pack_into('<I',b,8,len(rows))
    bank=OUT/'Rooms.pcm'
    reg=ROOT/'Design/AudioAssets.csv'
    with reg.open(encoding='utf-8-sig',newline='') as f:
        register=list(csv.reader(f))
    if any(len(r)!=14 for r in register) or len({r[0] for r in register})!=len(register):
        raise SystemExit('Invalid or duplicate audio register entry')
    if (args.check or args.register_only) and bank.read_bytes()!=b:
        raise SystemExit('Rooms bank differs')
    craft=craft_bank(register)
    rooms=['SE-Rooms','See Credits.txt and SE-AGY rows','WorkshopAudio','Rooms.pcm','World interactions','PCM16 mono 48 kHz','',
           'CC0 recordings and paid ElevenLabs game effects. Embedded game use only.',
           'Content/WorkshopAudio/Credits.txt and SE-ROOM and SE-AGY rows','Credits included',
           f'{len(rows)} edited room, kitchen, weather, fan, sports and interface takes',
           'Tools/PrepareRoomAudio.py',sha(b),'']
    if args.check:
        by_id={r[0]:r for r in register}
        for row in [rooms,craft,*rows]:
            if by_id.get(row[0])!=[str(v) for v in row]:
                raise SystemExit('Source, take or rights entry differs for '+row[0])
        if sum(r[0].startswith(('SE-ROOM-','SE-AGY-')) for r in register)!=len(rows):
            raise SystemExit('Stale recording entries')
    else:
        if not args.register_only:
            bank.write_bytes(b)
            note=OUT/'Credits.txt'
            tag=credits[1]
            note.write_text(note.read_text(encoding='utf8').split(tag)[0].rstrip()+'\n'+'\n'.join(credits)+'\n',encoding='utf8')
        # Preserve unrelated credits and private source annotations verbatim.
        original=reg.read_bytes().splitlines(keepends=True)
        sep='\r\n' if original[0].endswith(b'\r\n') else '\n'
        lines=io.StringIO()
        csv.writer(lines,lineterminator=sep).writerows([rooms,*rows,craft])
        keep=[line for line in original if not line.startswith((b'SE-ROOM-',b'SE-AGY-',b'SE-Rooms,',b'SE-Craft,'))]
        insert=next(i for i,line in enumerate(keep) if line.startswith(b'SE-Craft-'))
        keep.insert(insert,lines.getvalue().encode('utf8'))
        reg.write_bytes(b''.join(keep))
    print('Rooms',len(rows),'takes',len(seen),'sources',len(b),'bytes',sha(b))
    print('Craft 6 sources and 6 archived trims',craft[12])

if __name__=='__main__':
    main()
