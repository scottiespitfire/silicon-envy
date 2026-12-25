"""Stage CC0 sources for PackScans from their original providers."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import urllib.request as ur,json,hashlib,zipfile,io
from PIL import Image
root=Path(__file__).resolve().parents[2]/"Saved/Overhaul/Sources"
root.mkdir(parents=True,exist_ok=True)
def fetch(url):
 req=ur.Request(url,headers={'User-Agent':'SiliconEnvyStudio/0.18 (material studio)'})
 with ur.urlopen(req,timeout=40) as f: return f.read()
index=root.parent/"texture-index.json"
if not index.exists():
 index.write_bytes(fetch("https://api.polyhaven.com/assets?t=textures"))
def load(key):
 try:
  if key=='Metal032':
   link='https://ambientcg.com/get?file=Metal032_2K-JPG.zip'
   b=fetch(link)
   if hashlib.sha256(b).hexdigest()!='4b8884843c490963d5734be036c35639d064e7a817eb61145322f69c6c19895a':raise ValueError("Review changed Metal032 source")
   z=zipfile.ZipFile(io.BytesIO(b))
   print(z.namelist()[:13]); (root/(key+'.zip')).write_bytes(b)
   for item in ('Roughness','Color','NormalDX'):
    p=next(i for i in z.namelist() if i.endswith('_'+item+'.jpg'))
    (root/(key+'_'+item+'.jpg')).write_bytes(z.read(p))
   return
  files=json.loads(fetch('https://api.polyhaven.com/files/'+key))
  (root/(key+'.json')).write_text(json.dumps(files))
  print(key,list(files.keys())[:10])
  for channel in ('Diffuse','nor_dx','Rough','AO','Displacement'):
   if channel not in files:continue
   r=files[channel].get('2k',{}).get('jpg')
   if not r or not r['url'].startswith('https://dl.polyhaven.org/'):continue
   target=root/(key+'_'+channel+'.jpg')
   data=target.read_bytes() if target.is_file() else fetch(r['url'])
   if r.get('md5') and hashlib.md5(data).hexdigest()!=r['md5']:raise ValueError('Checksum failed for '+channel)
   im=Image.open(io.BytesIO(data));im.verify()
   target.write_bytes(data); print(target.name,len(data))
 except Exception as e: raise RuntimeError(key) from e
with ThreadPoolExecutor(5) as pool:list(pool.map(load,['wood_table_001','grey_plaster','denim_fabric','rough_concrete','Metal032','bark_brown_01','asphalt_02']))
