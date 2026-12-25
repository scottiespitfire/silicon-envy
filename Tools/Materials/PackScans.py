"""Pack seven CC0 scans and one procedural tone into two 4K surface data textures."""
from pathlib import Path
import hashlib,json,struct,zipfile,io,csv
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
raw=ROOT/'Saved/Overhaul/Sources'
dest=ROOT/'Saved/Surface'
dest.mkdir(exist_ok=True,parents=True)
index=json.loads((raw.parent/'texture-index.json').read_text(encoding='utf8'))
mapping=['wood_table_001','grey_plaster','denim_fabric','rough_concrete','bark_brown_01','asphalt_02','Metal032','Metal032']
rows=[]
def scanned(i,key):
 metal=key=='Metal032'
 def channel(kind,rgb=False):
  suffix=({'Diffuse':'Color','nor_dx':'NormalDX','Rough':'Roughness'}.get(kind,kind) if metal else kind)
  path=raw/f'{key}_{suffix}.jpg'
  if metal and not path.exists():
   with zipfile.ZipFile(raw/'Metal032.zip') as z:path.write_bytes(z.read('Metal032_2K-JPG_'+suffix+'.jpg'))
  if not metal:
   rec=json.loads((raw/(key+'.json')).read_text())[kind]['2k']['jpg']
   assert hashlib.md5(path.read_bytes()).hexdigest()==rec['md5']
  img=Image.open(path).convert('RGB' if rgb else 'L')
  assert img.size==(2048,2048)
  return np.asarray(img,dtype=np.float32)/255.
 n=channel('nor_dx',True)
 d=channel('Diffuse')
 r=channel('Rough')
 a=channel('AO') if not metal else 1.
 h=channel('Displacement')
 slope=(n[:,:,:2]-.5)
 if i==7:
  # A satin finish for non-metallic housings. Finer noise than brushed stock.
  slope*=.36
  d=.38*d+.62*h
  r=.45*r+.55*h
 gain=np.clip((d-d.mean())/max(float(d.std()),.035),-3,3)
 sheen=np.clip((r-r.mean())/max(float(r.std()),.05),-3,3)
 cav=np.clip(h.mean()-h,0.,1.)
 field=np.dstack((.5+slope[:,:,0],.5+slope[:,:,1],.5+.13*gain-.13*cav-.15*(1.-a),.5+.13*sheen+.18*cav))
 author='ambientCG' if metal else ', '.join(index[key]['authors'])
 link='https://ambientcg.com/view?id=Metal032' if metal else 'https://polyhaven.com/a/'+key
 rows.append([i,key,author,link,'CC0 1.0','No credit required','Commercial use and redistribution','2K, tiled DX normals, relative color, cavity, roughness'])
 return np.clip(field*255.+.5,0,255).astype('uint8')
for j,bank in enumerate(('Home','Works')):
 rgba=np.empty((4096,4096,4),'uint8')
 for k in range(4):
  i=j*4+k
  print(i,mapping[i],flush=True)
  x,y=(k%2)*2048,(k//2)*2048
  rgba[y:y+2048,x:x+2048]=scanned(i,mapping[i])
 path=dest/f'T_Envy{bank}.tga'
 path.write_bytes(struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,4096,4096,32,40)+rgba[:,:,[2,1,0,3]].tobytes())
 print(path.name,hashlib.sha256(path.read_bytes()).hexdigest())
with (ROOT/'Design/SurfaceAssets.csv').open('w',newline='',encoding='utf-8') as fp:
 out=csv.writer(fp);out.writerow(['Tile','Source','Artist','Origin','License','Attribution','Reuse','Processing']);out.writerows(rows)

