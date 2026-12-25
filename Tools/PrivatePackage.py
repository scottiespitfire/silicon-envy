"""Private Windows playtest. Build launcher, audit a clean stage, verify extracted delivery."""
import hashlib, os, re, runpy, subprocess, sys, tempfile, zipfile
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
RUN=ROOT/'Saved/AGYPackage-0.21.32'
STAGE=RUN/'Windows'
TEST=RUN/'Extracted32'
LAUNCH=runpy.run_path(str(ROOT/'Tools/Vectra.py'))
NAME='SiliconEnvy-0.21.32-Coop-Win64'
OUT=RUN/'Delivery32'/(NAME+'.zip')
START='Silicon Envy.exe'
MANIFEST='Manifest_NonUFSFiles_Win64.txt'
PAK='Vectra/Content/Paks/Vectra-Windows.pak'

def digest(path):
    with path.open('rb') as file:
        return hashlib.file_digest(file,'sha256').digest()

def launcher():
    compiler=Path(os.environ['WINDIR'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    src=RUN/'PrivateLauncher.cs'
    options=' '.join(LAUNCH['SOLO_OPTIONS'])
    if '"' in options or '@@' in options:
        raise ValueError('Unexpected startup option')
    src.write_text((ROOT/'Tools/PrivateLauncher.cs').read_text('utf8').replace('@@OFFLINE@@',options),encoding='utf-8-sig')
    subprocess.run([compiler,'/nologo','/target:winexe','/platform:x64','/optimize+','/debug-',
                    '/r:System.Web.Extensions.dll','/r:System.Windows.Forms.dll','/r:System.Drawing.dll',
                    '/win32icon:'+str(ROOT/'Build/Windows/Application.ico'),'/out:'+str(RUN/START),src],check=True)
    subprocess.run([RUN/START,'--check'],timeout=25,check=True)
    print('Launcher passed offline. Host/guest symmetry, peer filtering, invalid input and solo isolation.')

def safe(name):
    parts=name.casefold().replace('\\','/').split('/')
    if {'source','saved','intermediate','private','savegames','savegamesqa','.git','__pycache__'}.intersection(parts) or \
            re.search(r'\.(sav\w*|cpp|h|cs|inl|py|pdb|obj|log|bak|zip|key|pem|env|uproject|dmp|wav|flac|ps1|bat|cmd)$',name,re.I):
        raise ValueError('Unexpected private or development entry: '+name)
    if name.startswith('/') or ':' in name or '..' in parts or '\\' in name:
        raise ValueError('Invalid member name')

def bundle():
    OUT.parent.mkdir(exist_ok=True)
    if OUT.exists() or TEST.exists(): raise ValueError('Use a fresh output directory')
    subprocess.run([sys.executable,'-I','-B',ROOT/'Tools/StageHardware.py','audit','--package',STAGE],check=True)
    files={}
    for row in (STAGE/MANIFEST).read_text('utf-8-sig').splitlines():
        name=row.split('\t')[0]
        safe(name)
        path=STAGE/name
        if not path.is_file() or path.resolve()!=path or name in files: raise ValueError(name)
        if name=='Vectra.exe':continue # use the private launcher, not the unconfigured bootstrap
        if name not in ('NOTICES.txt','Vectra/Binaries/Win64/Vectra.exe','Vectra/Content/Splash/Splash.png',
                        'Engine/Config/StagedBuild_Vectra.ini','Engine/Content/Renderer/TessellationTable.bin',
                        'Engine/Content/Slate/Cursor/invisible.cur') and not (
                        name.startswith(('Engine/Binaries/','Engine/Plugins/','Vectra/Binaries/Win64/')) and
                        (name.endswith('.dll') or (name.endswith('.json') and 'Vulkan/' in name))):
            raise ValueError('Unapproved dependency: '+name)
        files[name]=path
    manifest=(STAGE/'Manifest_UFSFiles_Win64.txt').read_text('utf-8-sig')
    for i in range(4):
        if f'Vectra/Content/Founders/Cast{i}.sev' not in manifest: raise ValueError('Missing founder')
    files[PAK]=STAGE/PAK
    files[START]=RUN/START
    files['START HERE.txt']=ROOT/'Tools/PrivatePlay.txt'
    if not {'Vectra/Binaries/Win64/Vectra.exe','NOTICES.txt'}<=files.keys(): raise ValueError('Incomplete manifest')
    for row in (STAGE/'Manifest_UFSFiles_Win64.txt').read_text('utf-8-sig').splitlines():
        member=row.split('\t')[0]
        if member!='Vectra/Vectra.uproject': # Unreal's required runtime descriptor, no source
            safe(member)
    with zipfile.ZipFile(OUT,'x',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
        for name,path in files.items():
            if not path.stat().st_size and not name.endswith('.ini'): raise ValueError(name)
            z.write(path,NAME+'/'+name)
    with zipfile.ZipFile(OUT) as z:
        if z.testzip() or z.namelist()!=[NAME+'/'+k for k in files]: raise ValueError('Archive integrity')
        z.extractall(TEST)
    game=TEST/NAME
    for name,original in files.items():
        if digest(game/name)!=digest(original):raise ValueError(name)
    subprocess.run([game/START,'--check'],check=True,timeout=25)
    print('Verified extracted ZIP',OUT,len(files),OUT.stat().st_size,digest(OUT).hex())

def gpu_costs(folder):
    """Use Unreal's extended footer column list. Passes may overlap, never sum them."""
    import csv, statistics
    source,=(folder/'Saved/Profiling/CSV').glob('*.csv')
    with source.open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.reader(f))
    if rows[-1][:2]!=['[HasHeaderRowAtEnd]','1'] or rows[-2][:len(rows[0])]!=rows[0]:
        raise ValueError('Incomplete GPU profiler CSV')
    ranks=[]
    for idx,key in enumerate(rows[-2]):
        if not key.startswith('GPU/'):continue
        values=[float(row[idx] or 0) if idx<len(row) else 0. for row in rows[1:-2]]
        ranks.append((statistics.mean(values),key))
    if not ranks or max(ranks)[0]<=0:raise ValueError('No GPU pass measurements')
    print('Diagnostic only. Mean GPU ms by pass (overlapping)')
    for cost,key in sorted(ranks,reverse=True)[:10]:print(f'{key} {cost:.3f}')

def profile(route, passes=False):
    """Measure the extracted Windows game. Keep each route separate and uncapped."""
    game=TEST/NAME
    exe=game/'Vectra/Binaries/Win64/Vectra.exe'
    if digest(exe)!=digest(STAGE/'Vectra/Binaries/Win64/Vectra.exe') or digest(game/PAK)!=digest(STAGE/PAK):
        raise ValueError('Extracted game no longer matches audited stage')
    folder=Path(tempfile.mkdtemp(prefix=('passes-' if passes else '')+route+'-',dir=RUN))
    log=folder/'Run.log'
    print(folder,flush=True)
    outdoor=route!='walk'
    command=[exe,'-unattended','-nosplash','-NoP4','-NoLiveCoding','-NoCrashDialog','-NoTrace',
             '-NoZenAutoLaunch','-DDC=(InstalledEnginePak,Local)',f"-LocalDataCachePath={RUN/'ddc'}",
             *LAUNCH['SOLO_OPTIONS'],f'-UserDir={folder}',f'-abslog={log}','-Multiprocess','-nosound',
             '-VectraPreset=2','-VectraScale=3','-VectraWalkTest','-VectraProfile',
             '-d3d12','-RenderOffscreen','-windowed','-ForceRes','-ResX=3840','-ResY=2160',
             '-NoScreenMessages','-NoShaderWorker',LAUNCH['VIEWPORT_LOG'],
             '-ExecCmds=t.MaxFPS 0,r.VSync 0,r.DynamicRes.OperationMode,'+LAUNCH['NATIVE_SCALE']]
    if passes:
        # Instrumented diagnostic only. Never use for final FPS qualification.
        command[-1]+=',r.GPUCsvStatsEnabled 1'
    if outdoor: command.append('-VectraOutdoor')
    if route=='rain': command.append('-VectraRainRoute')
    subprocess.run(command,cwd=exe.parent,timeout=450,check=True)
    report=log.read_text('utf-8-sig',errors='replace')
    marker='VECTRA_OUTDOOR_PASS' if outdoor else 'VECTRA_WALK_PASS'
    if marker not in report or any(issue in report for issue in ('LogTemp: Error:', 'Ensure condition failed',
            'Fatal error:', 'LogEOSShared: FEOSSDKManager::Initialize', 'LogAnalytics: Created an analytics provider')):
        raise ValueError('Failed game route, inspect '+str(log))
    if outdoor and report.count('VECTRA_OUTDOOR_STEP')!=26:
        raise ValueError('Incomplete outdoor route')
    if report.count('VECTRA_ROUTE_RAIN 1.00 damp=1.00')!=(26 if route=='rain' else 0):
        raise ValueError('Unexpected rain route')
    shadows=re.findall(rf'{re.escape(LAUNCH["SHADOW_PATH"])}\s*=\s*"(\d+)"',report,re.IGNORECASE)
    if not shadows or shadows[-1]!='0':
        raise ValueError('Missing tiled shadow path')
    if LAUNCH['logged_resolution'](report)!=(3840,2160) or not LAUNCH['outdoor_settings_match'](report,2,100):
        raise ValueError('Unverified output or active settings')
    if LAUNCH['report_performance'](folder,3840,2160,outdoor=outdoor,build=NAME+' '+route):
        raise ValueError('Missing or invalid timing samples')
    if passes:gpu_costs(folder)

if __name__=='__main__':
    if sys.argv[1] in ('walk','dry','rain'):
        profile(sys.argv[1], '--passes' in sys.argv[2:])
    else:
        {'launcher':launcher,'bundle':bundle}[sys.argv[1]]()
