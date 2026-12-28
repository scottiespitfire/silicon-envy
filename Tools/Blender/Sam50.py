"""Bake the garage technician into SEV1 without changing the shared founder cast.
Blender 5.3 --background --factory-startup --python-exit-code 1 --python Tools/Blender/Sam50.py
"""
import sys, struct
from pathlib import Path
from math import pi, sin, cos
from dataclasses import replace
import bpy

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Founders as a
import VisitCast as cast

def tailor(p,i):
    base(p,i)
    head=next(ob for ob in a.COL.objects if ob.name=='Head')
    head.scale=(.91,.93,.94)
    hood=next(ob for ob in a.COL.objects if ob.name=='Hood')
    garment=hood.parent
    # Keep the existing eyes, parting, brow and ear sockets. Replace the
    # ellipsoid bob with overlapping locks following a side part and a
    # curved, uneven hemline that clears the hood as the head turns.
    for ob in list(a.COL.objects):
        if ob.name.split('.')[0] in {'Hood','Shoulder cap','Upper sleeve','Bob','Bob sides','Wave'}:
            bpy.data.objects.remove(ob,do_unlink=True)
        elif ob.name.startswith('Waistband'):
            # The waistband was clipping through the back of the sweatshirt.
            # Keep the trousers inside the knit up to the seated waist.
            ob.scale.y=.92
            ob.location.y=-.20
        elif ob.name.startswith('Hood edge'):
            # Bury the open spline ends in the cowl at the nape.
            point=ob.data.splines[0].bezier_points[-1]
            point.co.y=7.9
            point.co.z=130.7
            point.radius=.41
    for i in range(23):
        t=(i+.5)/23
        theta=-.53+t*(pi+1.06)
        rings=[]
        for u,r,h in [(0,.14,16.6),(.08,.44,16.1),(.2,.73,13.5),(.35,.95,8.6),
                       (.51,1.,2.3),(.66,1.,-4.),(.81,.97,-9.3),(.95,.88,-13.1),(1.,.82,-14.8)]:
            row=[]
            # Each section flattens into its neighbours, with a few fine
            # bends and a rounded inward turn toward the nape.
            bend=.08*sin(u*6+i*.69)*u+.12*(1-u)
            end=sin(i*3.51)*.88+1.5*cos(theta+.32)-1.2
            for j in range(12):
                v=2*pi*j/12
                angle=theta+bend+.161*cos(v)*(1.-.47*u**15)
                d=r*(1.+.091*sin(v)+.019*sin(i*2.11+u*8.))
                row.append((15.45*d*cos(angle)+2.25*(1.-u),
                            .74+14.89*d*sin(angle)+2.48*u*u,
                            h+end*u**5+.21*sin(v)))
            rings.append(row)
        a.surface('Waved ends',head,'413038' if i%5==3 else '32222c',rings,'hair',sub=0)
    for d in (-1,1):
        a.stroke(head,'Sideburn',p.hair,[(d*10.,-6.,10.,1.),(d*12.,-7.,3.),
            (d*12.4,-6.6,-1.,.5),(d*12.7,-6.3,-5.,.04)],1.05,'hair')
    # Gathered cowl with a rolled lip, center gusset and a stitched hem.
    a.loft(garment,'Cowl',p.coat,[(117.6,2.,1.8,11.),(121.,10.8,4.6,10.28),
        (126.,16.7,5.9,9.6),(129.,17.2,6.1,9.8),(130.6,16.2,5.8,9.67),
        (132.,16.79,6.77,9.7),(134.,15.6,6.4,9.03),(135.,12.,4.1,8.3),
        (134.,10.,3.,8.3),(130.,8.,2.,8.3)],power=.84)
    a.stroke(garment,'Gusset','293143',[(0,13.,118.7,.24),(0,15.,123.),
        (0,15.65,127.),(0,15.71,130.8,.32)],.13)
    a.loft(garment,'Waist rib','242b40',[(87.,19.,12.),(87.5,19.94,12.72),
        (89.,19.94,12.75),(89.5,19.26,12.42),(91.7,19.8,12.45),(92.,19.,12.)],power=.78)
    for d in (-1,1):
        sleeve=next(ob for ob in a.COL.objects if ob.name.startswith('Sleeve ') and ob.name.endswith('L' if d<0 else 'R'))
        # A continuous set-in sleeve from dropped shoulder to folded elbow.
        rows=[(96.6,3.,3.,1.,24.4),(98.,6.1,6.2,1.,24.4),(101.8,6.84,6.9,1.,24.),
              (103.3,6.45,6.53,.89,23.8),(104.7,7.17,7.5,.87,23.4),
              (106.2,6.56,6.79,.62,23.25),(110.,6.93,7.2,.54,22.6),
              (117.,7.39,7.98,.03,21.),(123.,7.87,8.68,0.,19.1),
              (128.,7.45,8.41,0.,17.66),(131.3,6.4,6.5,0.,15.),
              (133.,4.16,4.4,0.,12.9),(133.4,2.,2.4,0.,11.)]
        a.loft(sleeve,'Upper sleeve',p.coat,[(z,x,y,cy,cx*d) for z,x,y,cy,cx in rows],n=16)
        # A slim pencil pocket gives the working side a different silhouette.
        if d==-1:
            tab=a.obj('Shoulder cap',sleeve,(28.2*d,0.,116.),(0.,-d*13.,0.))
            a.box(tab,'Pocket','283145',(0.,0.,0.),(1.5,8.,10.),.53)
            a.box(tab,'Patch','41647a',(d*.79,0.,.45),(.32,7.,7.),.23)
            for j in (-1,1):
                a.box(tab,'Flash','e3ac54',(d*1.1,j*1.1,.62),(.21,1.11,4.),.08,(22.,0.,0.),'metal')
        a.stroke(garment,'Back yoke','435f8a',[(0,12.12,111.,.5),(d*7.,11.92,112.),
            (d*13.5,10.31,114.),(d*17.5,7.31,116.,.6)],.095)

base=a.founder
a.founder=tailor
old_group=cast.group
def station(ob,center):
    if ob.parent and (ob.parent.name.startswith('Shoulder cap') or ob.name.startswith('Shoulder cap')):
        return 2
    return old_group(ob,center)
cast.group=station
# Reuse the original joint assignment and quantization. Route only the
# exporter's destination to this technician's dedicated file.
target=Path(__file__).resolve().parents[2]/'Content'/'Founders'/'Sam50.sev'
class Destination:
    def __truediv__(self,name):
        assert name in ('Content','Founders','Cast3.sev')
        return target if name=='Cast3.sev' else self
cast.root=Destination()
assert bpy.app.background
cast.encode(3,replace(a.PEOPLE[3],name='Sam'))
data=target.read_bytes()
header=struct.unpack_from('<4sffI',data)
assert header[0]==b'SEV1' and 0<header[-1]<=128
offset=16
triangles=0
joints=set()
for section in range(header[-1]):
    joint,kind,r,g,b,n,m=struct.unpack_from('<5BII',data,offset)
    joints.add(joint)
    assert kind<=5 and 0<n<=65535 and 0<m<=500000 and m%3==0
    offset+=13+n*9
    assert max(struct.unpack_from('<%dH'%m,data,offset))<n
    offset+=2*m
    triangles+=m//3
assert offset==len(data) and joints==set(range(8))
print('SAM50 checked',len(joints),'joints',triangles,'triangles',header[-1],'sections')

