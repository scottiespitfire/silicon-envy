"""Bake our four original founders into joint-local meshes. Blender background only."""
import bpy, struct, sys, math
from pathlib import Path
from dataclasses import replace
from collections import defaultdict
from mathutils import Vector

root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import Founders as art

def group(ob,center):
    chain=[ob.name.split('.')[0]]
    while ob.parent:
        ob=ob.parent
        chain.insert(0,ob.name.split('.')[0])
    if 'Head' in chain:return 1
    arm=next((x for x in chain if x.startswith('Sleeve ') and x[-1] in 'LR'),None)
    if arm:
        upper=chain[-1] in ('Shoulder cap','Upper sleeve','Elbow')
        return (2 if arm.endswith('L') else 4)+int(not upper)
    if 'Trousers' in chain and chain[-1] not in ('Waistband','Fly'):
        return 6 if center.x<0 else 7
    return 0

def encode(i,look):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    art.finish.cache_clear()
    art.founder(replace(look,pose="walk"),i)
    rig=next(x for x in art.COL.objects if not x.parent)
    rig.location=(0,0,0)
    rig.rotation_euler=(0,0,0)
    rig.scale=(1,1,1)
    for ob in art.COL.objects:
        if ob.type=='CURVE':
            ob.data.resolution_u=3
            ob.data.bevel_resolution=1
        if ob.name.startswith('Head') and ob.parent==rig: ob.rotation_euler=(0,0,0)
    bpy.context.view_layer.update()
    tree=bpy.context.evaluated_depsgraph_get()
    groups=defaultdict(lambda:[bytearray(),[]])
    for ob in art.COL.objects:
        if ob.type not in ('MESH','CURVE'):continue
        node=ob.evaluated_get(tree)
        mesh=node.to_mesh()
        mat=ob.data.materials[0]
        kind=mat.name.split()[0]
        tm=node.matrix_world
        normal=tm.to_3x3().inverted().transposed()
        pts=[tm@v.co for v in mesh.vertices]
        center=sum(pts,Vector())/len(pts)
        part=group(ob,center)
        rgb=tuple(round(max(0,min(1,c))**(1/2.2)*255) for c in mat.diffuse_color[:3])
        finish={'Metal':1,'Skin':2,'Hair':3,'Eye':4,'Gleam':4,'Rubber':5}.get(kind,0)
        vert,tri=groups[(part,finish,*rgb)]
        offset=len(vert)//9
        for v,p in zip(mesh.vertices,pts):
            n=(normal@v.normal).normalized()
            vert.extend(struct.pack('<hhhbbb',round(-p.y*100),round(-p.x*100),round(p.z*100),round(-n.y*127),round(-n.x*127),round(n.z*127)))
        mesh.calc_loop_triangles()
        for face in mesh.loop_triangles:
            tri.extend(offset+j for j in face.vertices)
        node.to_mesh_clear()
    assert {key[0] for key in groups}==set(range(8))
    data=bytearray(struct.pack('<4sffI',b'SEV1',look.height,look.build,len(groups)))
    for key,(vert,tri) in sorted(groups.items()):
        assert len(vert)//9<=65535 and len(tri)>0
        data.extend(struct.pack('<5BII',*key,len(vert)//9,len(tri)))
        data.extend(vert)
        data.extend(struct.pack('<%dH'%len(tri),*tri))
    out=root/'Content'/'Founders'/('Cast%d.sev'%i)
    out.parent.mkdir(exist_ok=True)
    out.write_bytes(data)
    print('VISIT_CAST',look.name,len(groups),sum(len(x[1])//3 for x in groups.values()),len(data),flush=True)
if __name__=='__main__':
    assert bpy.app.background
    for i,p in enumerate(art.PEOPLE):encode(i,p)
