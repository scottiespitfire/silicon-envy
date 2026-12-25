import runpy,subprocess
from pathlib import Path
import time,sys,shutil,os
os.chdir(Path(__file__).resolve().parents[2])
v=runpy.run_path('Tools/Vectra.py');v['workspace_environment'](); engine=v['find_engine']('5.9',None)
root=Path.cwd(); target=root/'Saved/Overhaul/Materials'; target.mkdir(parents=True,exist_ok=True)
args=[str(engine/'Binaries/Win64/UnrealEditor-Cmd.exe'),str(root/'Vectra.uproject'),'-run=pythonscript','-script='+str(root/'Tools/Materials/BuildEnvy.py'),'-EnablePlugins=PythonScriptPlugin','-unattended','-nullrhi','-nosound','-nop4','-NoZenAutoLaunch','-NoSplash','-NoLiveCoding','-NoCrashDialog','-NoTrace','-UserDir='+str(target),'-abslog='+str(target/'Material.log'),'-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+str(root/'DerivedDataCache')]+v['SOLO_OPTIONS']
mat=root/'Content/Vectra/Art/M_Envy.uasset'
backup=target/('M_Envy-'+str(time.time_ns())+'.bak')
if mat.exists():
    mat.rename(backup)
try:
    with (target/'cmd.log').open('wb') as f:
        result=subprocess.run(args,env=v['tool_environment'](),timeout=240,stdout=f,stderr=subprocess.STDOUT)
    if result.returncode or not mat.exists() or 'VECTRA_MATERIAL_PASS' not in (target/'Material.log').read_text(errors='ignore'):
        raise RuntimeError('Check Saved/Overhaul/Materials/Material.log')
except BaseException:
    if backup.exists():os.replace(backup,mat)
    raise
print('Built',mat.name,mat.stat().st_size)
