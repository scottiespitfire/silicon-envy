"""Refresh and build a development-only, already provisioned 5.9 RTX sandbox.
Never edits the playable .uproject, packaged engine, plugin files or player saves.
"""
import argparse,json,hashlib,shutil,subprocess,sys
from pathlib import Path

game=Path(__file__).resolve().parents[1]
lab=game.parent/'RenderingLab'/'RTXLab'/'VectraReal'

def sync(controls=False):
    if lab.resolve()!=lab or not lab.is_dir() or (game/'Plugins/DLSS').exists():
        raise SystemExit('Expected isolated RTXLab and stock production tree')
    desc=json.loads((lab/'Vectra.uproject').read_text(encoding='utf-8'))
    if not {'DLSS','StreamlineCore','StreamlineDLSSG','StreamlineReflex'}<={p['Name'] for p in desc['Plugins'] if p['Enabled']}:
        raise SystemExit('Provision NVIDIA source separately before syncing')
    if hashlib.sha256((lab.parent/'DLSS-official.zip').read_bytes()).hexdigest()!='774182b2abacb536db1e46b3b272919bf77bd4dd65d2c2c2a1142a5bdab41576':
        raise SystemExit('Review SDK revision before enabling')
    files=0
    for folder in ('Config','Content','Source'):
        for src in (game/folder).rglob('*'):
            if not src.is_file():continue
            dest=lab/src.relative_to(game)
            if dest.resolve()!=dest or not src.resolve().is_relative_to(game):
                raise SystemExit('Refusing redirected input/output')
            if not dest.is_file() or dest.read_bytes()!=src.read_bytes():
                dest.parent.mkdir(parents=True,exist_ok=True)
                shutil.copy2(src,dest)
                files+=1
    if controls:
        import runpy
        runpy.run_path(str(game/'Tools/RTXOverlay.py'))['apply'](lab)
    # Enable Super Resolution in test runs. Check generated frame state independently.
    launcher=(game/'Tools/Vectra.py').read_text(encoding='utf-8')
    old='-ExecCmds={settings},{NATIVE_SCALE}'
    if launcher.count(old)!=1:raise SystemExit('Review launcher change')
    launcher=launcher.replace(old,old+'{lab_override}')
    anchor='        if mode.startswith("graphics"):'
    if launcher.count(anchor)!=1:raise SystemExit('Review graphics checks')
    launcher=launcher.replace(anchor,'        lab_override=",r.NGX.DLSS.Enable 1,r.NGX.DLSS.Enable,r.Streamline.DLSSG.Enable" if profiling else ""\n'+anchor)
    target=lab/'Tools/Vectra.py'
    if target.resolve()!=target:raise SystemExit('Unexpected redirect')
    compile(launcher,str(target),'exec')
    target.write_text(launcher,encoding='utf-8')
    print(f'Synced {files} files, test harness only. Project descriptor and plugins untouched.',flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build',action='store_true')
    parser.add_argument('--controls',action='store_true',help='Opt into the lab-only DLSS/DLAA settings')
    args=parser.parse_args()
    sync(args.controls)
    if args.build:
        sys.exit(subprocess.call([sys.executable,'-I','-B','Tools/Vectra.py','build','--workspace'],cwd=lab))

