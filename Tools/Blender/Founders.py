"""Silicon Envy • founder appearance study, authored in centimetres.

From Vectra, in Blender 5.3:
  blender --background --factory-startup --python-exit-code 1 --python Tools/Blender/Founders.py
Append -- --draft for a fast proof image. The full run also saves Founders.blend.
All meshes, materials and lights are generated here. No add-ons or external assets.
"""
import bpy
import bmesh
import math
from math import pi, sin, cos, sqrt, radians
from mathutils import Vector as V
from pathlib import Path
from dataclasses import dataclass, asdict
from functools import lru_cache
import random
import sys


@dataclass(frozen=True)
class Look:
    name: str
    height: float
    build: float
    jaw: float
    skin: str
    hair: str
    iris: str
    cut: str
    outfit: str
    coat: str
    tee: str
    pants: str
    shoe: str
    pose: str
    glasses: str = ""
    gloves: str = ""
    beard: bool = False
    smile: float = 1.0
    freckles: bool = False


# All four bodies share the same sockets. Reorder looks or swap a field here.
PEOPLE = [
    Look("Ren", 1., .96, .91, "e9aa7a", "211e28", "63402a", "wave", "bomber",
         "eca334", "f2ece0", "283747", "335266", "easy", smile=.96),
    Look("Nia", .974, .91, .88, "89503b", "291f29", "65321f", "puff", "coveralls",
         "207475", "f2e4cc", "195c60", "704838", "hip", glasses="dfb570", gloves="9fbfbb", smile=1.3),
    Look("Eli", 1.067, 1.13, 1.04, "edb392", "83412a", "476465", "watchcap", "shacket",
         "bc5438", "25303b", "39424a", "a86237", "driver", beard=True, smile=.72, freckles=True),
    Look("Isa", .951, .93, .87, "c8835e", "352534", "664128", "bob", "hoodie",
         "536d9d", "fff2d6", "bc9467", "9a4041", "pocket", smile=1.35, freckles=True)
]
SOOT, CREAM, STEEL, LIME = "19232e", "eee7d8", "97a9ad", "b4e346"
OUT = Path(__file__).resolve().parents[2] / "Saved" / "Founders"
ARGS = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
DRAFT = "--draft" in ARGS
COL = None


def rgb(code):
    return tuple(((int(code[i:i+2], 16)/255+.055)/1.055)**2.4 for i in (0, 2, 4))


def mix(a, b, t):
    return "".join(f"{round(int(a[i:i+2],16)*(1-t)+int(b[i:i+2],16)*t):02x}" for i in (0, 2, 4))


def dark(c, t=.23):
    return mix(c, "131322", t)


def light(c, t=.19):
    return mix(c, "ffeacb", t)


@lru_cache(None)
def finish(code, kind="cotton"):
    mat = bpy.data.materials.new(kind.title()+" • "+code)
    mat.diffuse_color = (*rgb(code), 1)
    node = mat.node_tree.nodes.get("Principled BSDF")
    node.inputs["Base Color"].default_value = mat.diffuse_color
    node.inputs["Roughness"].default_value = {
        "eye":.34, "skin":.57, "metal":.31, "hair":.59, "rubber":.56}.get(kind, .76)
    if kind in ("skin","hair","eye"):
        node.inputs["Specular IOR Level"].default_value = .31
    if kind == "metal":
        node.inputs["Metallic"].default_value = .65
    if kind == "cotton":
        node.inputs["Sheen Weight"].default_value = .13
    if kind == "gleam":
        node.inputs["Emission Color"].default_value = mat.diffuse_color
        node.inputs["Emission Strength"].default_value = .55
    return mat


def obj(name, parent, pos=(0,0,0), rot=(0,0,0), data=None, color=None, kind="cotton"):
    ob = bpy.data.objects.new(name, data)
    COL.objects.link(ob)
    ob.parent = parent
    ob.location = pos
    ob.rotation_euler = [radians(a) for a in rot]
    if color:
        ob.data.materials.append(finish(color, kind))
    if data is None:
        ob.empty_display_size = 1.5
    return ob


def surface(name, parent, color, rings, kind="cotton", sub=1):
    """Closed quad loft. Longitudinal rings can change profile and direction."""
    n = len(rings[0])
    pts = [p for r in rings for p in r]
    faces = []
    for j in range(len(rings)-1):
        for i in range(n):
            a, b = n*j+i, n*j+(i+1)%n
            faces.append((a,b,b+n,a+n))
    faces += [tuple(reversed(range(n))), tuple(range(len(pts)-n, len(pts)))]
    data = bpy.data.meshes.new(name)
    data.from_pydata(pts, [], faces)
    bm = bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(data)
    bm.free()
    for p in data.polygons:
        p.use_smooth = True
    ob = obj(name, parent, data=data, color=color, kind=kind)
    if sub:
        mod = ob.modifiers.new("Soft profile", "SUBSURF")
        mod.levels, mod.render_levels = 1, sub
    return ob


def signed(v, power):
    return math.copysign(abs(v)**power, v)


def loft(parent, name, color, rows, kind="cotton", power=1., n=24, sub=1):
    # Profile tuple is (z, x radius, depth, optional y and x offsets).
    rings = []
    for row in rows:
        z, rx, ry, cy, cx = (*row, 0, 0)[:5]
        rings.append([(cx+rx*signed(cos(i*2*pi/n), power), cy+ry*signed(sin(i*2*pi/n), power), z)
                      for i in range(n)])
    return surface(name, parent, color, rings, kind, sub)


def ell(parent, name, color, pos, size, rot=(0,0,0), kind="cotton"):
    data = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=16, radius=1.)
    bm.to_mesh(data)
    bm.free()
    for p in data.polygons:
        p.use_smooth = True
    ob = obj(name, parent, pos, rot, data, color, kind)
    ob.scale = size
    return ob


def box(parent, name, color, pos, size, radius=.2, rot=(0,0,0), kind="cotton"):
    data = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.)
    bmesh.ops.scale(bm, verts=bm.verts[:], vec=V(size))
    bm.to_mesh(data)
    bm.free()
    ob = obj(name, parent, pos, rot, data, color, kind)
    mod = ob.modifiers.new("Bound edge", "BEVEL")
    mod.width, mod.segments = radius, 4
    mod.harden_normals = True
    return ob


def stroke(parent, name, color, pts, radius=.2, kind="cotton", loop=False):
    """Spline with per-point weights for brows, piping, hems and hair locks."""
    data = bpy.data.curves.new(name, "CURVE")
    data.dimensions = "3D"
    data.resolution_u = 6
    data.bevel_depth = radius
    data.bevel_resolution = 3
    data.use_fill_caps = True
    s = data.splines.new("BEZIER")
    s.bezier_points.add(len(pts)-1)
    for b,p in zip(s.bezier_points, pts):
        b.co = p[:3]
        b.handle_left_type = b.handle_right_type = "AUTO"
        b.radius = p[3] if len(p)>3 else 1.
    s.use_cyclic_u = loop
    return obj(name, parent, data=data, color=color, kind=kind)


def band(parent, name, color, a, b, r1, r2=None, kind="cotton"):
    """Tapered segment with a rolled edge at each end."""
    r2 = r1 if r2 is None else r2
    axis = V(b)-V(a)
    ob = loft(parent, name, color, [(axis.length*t, r*q, r*q)
        for t,r,q in [(0,r1,.86),(.018,r1,1.),(.11,r1,1.),(.88,r2,1.),(.985,r2,1.),(1,r2,.86)]], kind, n=16)
    ob.location = a
    ob.rotation_euler = axis.to_track_quat("Z","Y").to_euler()
    return ob


def features(parent, p, rng):
    g = obj("Face • sculpt", parent)
    s, h, j = p.skin, p.hair, p.jaw
    tone, deep = mix(s,"a73b2e",.24), mix(s,"532127",.65)
    jaw = [(-14.3,2.1,3.6,-3.),(-13.7,6.3*j,7.7,-2.1),(-11.2,9.4*j,10.1,-1.1),
           (-7.6,11.7*j,11.75,-.55),(-4.8,12.35,12.38,-.28),(-1.7,12.48,12.28,-.1),
           (2,12.65,12.24,.04),(7.4,12.38,12.1,.55),(11,10.8,10.5,.77),
           (14.6,7.1,7.8,.9),(15.75,2.9,3.,1.)]
    loft(g,"Head • cheek and jaw profile",s,jaw,"skin",.91,n=48,sub=2)
    for d in [-1,1]:
        ell(g,"Ear",s,(12.2*d,0,-2.4),(2.28,1.93,3.39),(0,10*d,0),"skin")
        ell(g,"Concha",tone,(12.94*d,-1.55,-2.3),(1.07,.41,1.99),(0,10*d,0),"skin")
        if p.cut in ("puff","bob"):
            ell(g,"Earring","f5be6e",(13.28*d,-1.5,-4.93),(.66,.52,.66),kind="metal")
            if p.cut=="puff":
                stroke(g,"Hoop","ffc778",[(d*(13.33+1.44*cos(t*pi/6)),-1.3,-6.29+1.46*sin(t*pi/6))
                    for t in range(12)],.19,"metal",True)
        # The eye groups follow the cheeks, with darker upper lids and a clear catchlight.
        eye = obj("Eye L" if d<0 else "Eye R",g,(4.95*d,-11.5,-1.),(0,0,d*17))
        scale = .89 if p.beard else .925 if p.cut=="wave" else 1.
        ell(eye,"Sclera","fff4e7",(0,.19,0),(2.63,1.1,1.95*scale),kind="eye")
        ell(eye,"Limbal ring","27202a",(-d*.13,-.75,.02),(1.58,.39,1.77*scale),kind="eye")
        ell(eye,"Iris",p.iris,(-d*.13,-.94,0),(1.38,.31,1.52*scale),kind="eye")
        ell(eye,"Pupil","171220",(-d*.15,-1.12,.15),(.92,.24,1.15*scale),kind="eye")
        ell(eye,"Eye light","fffaf0",(-.59,-1.349,.76),(.38,.108,.365),kind="gleam")
        ell(eye,"Eye light","cdebf5",(.49,-1.303,-.55),(.15,.074,.15),kind="gleam")
        lash = [(-2.63*d,-.03,-.1,.18),(-1.53*d,-.39,1.48*scale,.79),
                (0,-.31,1.88*scale,1.13),(1.62*d,-.24,1.42*scale,.97),(2.77*d,.02,.04,.14)]
        stroke(eye,"Upper eyelid",dark(h,.49),lash,.235 if p.beard else .26,"hair")
        brow = 3.4+(.48 if d==1 else 0.)+(.5 if p.glasses else 0.)
        stroke(eye,"Eyebrow",dark(h),[(-2.7*d,-.21,brow,.46),(-1.8*d,-.31,brow+.22,1.),
            (.3*d,-.25,brow+.68,1.14),(1.62*d,-.02,brow+.5,.78),(2.78*d,.33,brow-.2,.15)],
            .76 if p.beard else .51,"hair")
        if p.freckles:
            for _ in range(13):
                x,z = rng.uniform(3.9,8.7),rng.uniform(-5.63,-3.42)
                y = -.22-12.34*(1-(x/12.29)**2.19)**.455
                r = rng.uniform(.078,.171)
                ell(g,"Freckles",deep,(x*d,y-.038,z),(r,.113,r),kind="skin")
    # A modeled nose bridge with small nostril wings and underside shading.
    loft(g,"Nose",mix(s,tone,.31),[(-5.67,.73,.42,-12.27),(-5.25,1.5,.95,-12.87),
        (-4.45,1.71,1.62,-13.15),(-3.64,1.33,1.58,-13.09),(-2.13,.81,1.12,-12.52),
        (.73,.68,.86,-11.8),(1.72,1.12,.56,-11.21)],"skin",n=20,sub=2)
    for d in (-1,1):
        ell(g,"Alar",mix(s,tone,.33),(d*1.06,-12.96,-4.76),(.88,.93,.7),kind="skin")
        ell(g,"Nostril",deep,(d*.92,-13.75,-5.04),(.38,.16,.15),(0,-d*14,0),"skin")
    # Lip line and parted smile are shaped to sit against the chin.
    mouth = [(-3.65,-11.84,-7.46,.09),(-2.45,-12.29,-7.96,.82),
             (-.25,-12.55,-8.16,1.),(2.5,-12.21,-7.81,.71),(3.75,-11.79,-7.05,.07)]
    stroke(g,"Smile",mix(deep,"380e22",.59),mouth,.58*p.smile,"skin")
    if p.smile>1.15:
        stroke(g,"Teeth","fff5e4",[(-2.9,-12.52,-7.88,.15),(-1.5,-13.02,-7.95,.92),
               (0,-13.24,-7.97,1.),(1.53,-13.01,-7.89,.9),(2.94,-12.51,-7.63,.09)],.26)
    stroke(g,"Lower lip",mix(s,"a43838",.38),[(-2.25,-12.05,-8.54,.13),
           (0,-12.24,-8.92,1.),(1.96,-12.11,-8.57,.11)],.34,"skin")
    if p.beard:
        loft(g,"Beard",h,[(-16.16,3.2,3.5,-5.7),(-15.65,7.,8.04,-3.5),
            (-13.,10.69,11.71,-1.68),(-11.,11.7,12.24,-1.17),(-9.45,11.55,11.58,-.84),
            (-9.21,10.4,10.,-.72)],"hair",.95)
        ell(g,"Chin tuft",h,(0,-12.26,-10.46),(2.35,.84,.96),kind="hair")
        for d in [-1,1]:
            stroke(g,"Sideburn",h,[(12.1*d,-2.4,6.,.52),(11.67*d,-4.51,-2.41,.69),
                (10.36*d,-6.43,-7.54,1.),(7.33*d,-9.24,-9.78,.91),(2.4*d,-11.05,-12.1,.58)],1.95,"hair")
            ell(g,"Beard edge",h,(5.65*d,-10.77,-9.96),(2.37,1.41,2.51),(0,19*d,0),"hair")
            stroke(g,"Moustache",dark(h,.11),[(.03,-12.91,-6.14,.74),(1.84*d,-12.78,-6.26,1.),
                (3.65*d,-12.18,-6.54,.83),(5.85*d,-11.85,-7.62,.37)],.84,"hair")
    if p.glasses:
        for d in [-1,1]:
            ring = [(d*5.21+4.19*cos(t*pi/10),-14.38+.23*abs(cos(t*pi/10)),
                     -.79+3.89*sin(t*pi/10)) for t in range(20)]
            stroke(g,"Wire frame",p.glasses,ring,.23,"metal",True)
            stroke(g,"Temple",p.glasses,[(9.3*d,-14.26,-.4),(10.9*d,-13.,-.16),
                   (12.93*d,-4.,-.11),(12.94*d,.68,-.53)],.205,"metal")
        stroke(g,"Bridge",p.glasses,[(-1.17,-14.19,.2),(0,-14.59,.68),(1.17,-14.19,.2)],.22,"metal")


def hair(parent, p, rng):
    h = p.hair
    g = obj("Hair • "+p.cut,parent)
    # A fitted shell from nape to crown, with the temples cut above each ear.
    rings = []
    for j in range(16):
        ring = []
        for i in range(48):
            a = i*pi/24
            edge = -.13-.68*sin(a)+.032*cos(a*5+.24)
            theta = edge+(pi/2-.016-edge)*j/15
            r = cos(theta)*(.97 if j==0 else 1.015)
            ring.append((13.25*r*cos(a),.68+13.39*r*sin(a),.83+15.87*sin(theta)))
        rings.append(ring)
    surface("Hairline",g,h,rings,"hair")
    if p.cut=="wave":
        ell(g,"Crown",h,(0,.65,11.),(13.35,12.65,7.82),kind="hair")
        for d in (-1,1):
            ell(g,"Taper",h,(d*11.84,-1.53,5.1),(2.34,6.26,6.58),kind="hair")
        for i in range(5):
            c = light(h,.018*i)
            stroke(g,"Swept fringe",c,[(8.-i,-8.+i*2.,10.2+i,.47),
                (4.-i,-10.2+i,14.3+i*.67,1.),(-3.-i*.55,-11.55+i*1.5,13.71+i*.47,1.18),
                (-9.-i*.7,-9.05+i*1.2,9.11+i*.79,.91),(-10.34-i*.88,-7.46+i*1.4,5.89+i,.07)],3.07,"hair")
        stroke(g,"Part",h,[(6.95,-9.5,10.36,.28),(10.6,-7.,11.7,1.),(12.1,-3.,8.2,1.),
                (12.36,-3.64,2.26,.18)],2.76,"hair")
        stroke(g,"Fringe",h,[(6.35,-9.,12.,.5),(1.,-11.7,10.3,1.),(-4.3,-12.2,9.34,.7),
                (-7.5,-10.6,5.55,.03)],1.78,"hair")
    elif p.cut=="puff":
        ell(g,"Updo",h,(0,2.12,9.42),(13.95,12.74,9.96),kind="hair")
        ell(g,"Wrap","d99041",(-.37,1.84,16.15),(11.43,11.94,2.16))
        ell(g,"Puff",h,(-1.,3.,22.15),(12.1,11.8,10.1),kind="hair")
        for i in range(52):
            a = i*2.39996
            z = 1-2*(i+.5)/52
            d = sqrt(1-z*z)
            r = rng.uniform(3.12,4.98)
            ell(g,"Coil",light(h,rng.uniform(0,.04)),
                (-1.+10.32*d*cos(a),2.57+10.12*d*sin(a),22.93+8.7*z),
                (r,r*.94,r*1.04),kind="hair")
        for d in [-1,1]:
            stroke(g,"Tendril",h,[(d*10.2,-7.,10.,1.),(d*11.5,-6.67,6.,.88),
                (d*10.72,-7.39,3.62,.58),(d*11.79,-7.51,1.18,.37),(d*11.29,-7.88,.37,.03)],.93,"hair")
    elif p.cut=="watchcap":
        color="325556"
        loft(g,"Watch cap",color,[(6.84,12.62,12.02),(7.31,14.45,13.98),
            (13.,14.3,14.,1.),(18.,11.6,11.21,2.),(21.4,7.2,7.8,2.9,-1.),(22.5,2.,2.,3.,-1.2)])
        loft(g,"Turned cuff",dark(color,.18),[(5.91,13.11,12.91),(6.,14.73,14.26),
            (7.,14.81,14.37),(11.26,14.68,14.16),(11.86,14.38,13.74),(11.91,13.,12.9)])
        for i in range(68):
            a=i*pi/34
            stroke(g,"Knit rib",color,[(14.31*cos(a),13.86*sin(a),6.14,.36),
                  (14.7*cos(a),14.3*sin(a),7.8),(14.69*cos(a),14.24*sin(a),10.7),
                  (14.33*cos(a),13.9*sin(a),11.51,.38)],.14)
        box(g,"Woven tab","b88a51",(-6.7,-12.78,8.42),(3.74,.53,4.23),.19,(0,0,-26))
    else:
        ell(g,"Bob",h,(0,5.38,-.84),(15.97,10.11,18.8),kind="hair")
        for d in [-1,1]:
            ell(g,"Bob sides",h,(d*12.62,.7,-1.4),(4.32,8.06,15.7),(0,-d*7,0),"hair")
            for i in range(3):
                stroke(g,"Wave",light(h,i*.029),[(d*5.,-2.+i,13.,.67),(d*11.,-3.8+i*2.,9.,1.42),
                    (d*(13.67+i*.72),-3.21+i,1.,1.1),(d*(13.45+.57*i),-2.1+i,-7.83,.93),
                    (d*15.4,-.1+i,-13.,.42),(d*(15.4+i*.3),1.,-12.65,.31)],3.19,"hair")
        for i in range(4):
            stroke(g,"Parted curl",light(h,i*.024),[(4.,-7.+i,10.,.6),(0,-10.+i*1.87,13.6+i*.6,1.12),
                (-7.-i,-10.28+i,10.13+i*.47,1.14),(-11.16-i,-8.+i,4.+i*.51,.78),
                (-10.69-i,-7.1+i,-.61+i,.066)],3.06,"hair")
        stroke(g,"Parted curl",h,[(3.,-8.,10.7,.2),(7.,-9.8,11.58,1.23),
            (10.8,-8.15,7.,1.),(12.,-6.71,1.12,.08)],2.78,"hair")
        for z in (6.7,8.08):
            band(g,"Hair clip","e3ac54",(8.23,-12.38,z+1.2),(12.61,-9.75,z-.55),.34,kind="metal")


def shoes(parent,p,d,x,y):
    g=obj("Footwear",parent,(x,y,0),(0,0,d*(17 if y<0 else 8)))
    sole=[(.02,6.4,13.5,-3.28),(.24,6.56,13.56,-3.28),(2.3,6.59,13.55,-3.28),(3.,6.3,13.,-3.11)]
    loft(g,"Tread",SOOT,sole,"rubber",.64)
    loft(g,"Foxing",CREAM,[(1.63,6.74,13.64,-3.26),(1.88,6.8,13.72,-3.26),
        (3.75,6.78,13.63,-3.25),(4.36,6.55,13.47,-3.11)],"rubber",.64)
    loft(g,"Upper",p.shoe,[(3.91,6.37,13.5,-3.21),(5.39,6.61,13.34,-3.15),(7.,6.31,12.5,-2.71),
         (8.66,5.99,10.4,-.79),(11.,5.43,8.23,1.22),(14.,5.5,7.5,1.61),(14.51,4.87,7.,1.4)],power=.73)
    for i in range(4):
        z=8.31+i*.93
        y=-12.19+i*1.44
        stroke(g,"Lace",CREAM,[(-3.46,y+.74,z-.42),(0,y,z),(3.46,y+.74,z-.42)],.29)
    for q in (-1,1):
        stroke(g,"Quarter",light(p.shoe,.38),[(6.45*q,-9.,5.09,.42),(6.51*q,-4.,6.01),
            (5.7*q,1.78,9.7,.9),(5.44*q,4.8,10.02,.35)],.83)


def trousers(parent,p):
    g=obj("Trousers",parent)
    c=p.pants
    for d in (-1,1):
        step=(-d if p.pose in ("hip","driver") else d)
        x=d*(14.85 if step>0 else 9.85)
        y=-3.8*step
        shoes(g,p,d,x,y)
        rows=[(12.29,6.4,6.9,1.+y,x),(13.23,6.71,7.17,1.+y,x),(17.32,6.69,7.2,.85+y,x),
              (19.16,7.68,7.3,.7+y,x),(21.38,7.81,8.05,.72+y,x),(25.,7.29,7.34,.61+y*.85,x),
              (33.,7.54,7.99,.59+y*.7,x*.63+4.05*d),(41.,7.01,7.9,-.32+y*.61,x*.51+5.1*d),
              (43.41,7.95,8.27,-.92+y*.61,x*.48+5.61*d),(46.25,7.28,8.27,-1.,x*.48+5.61*d),
              (50.31,7.7,8.95,-.33+y*.56,x*.46+5.73*d),(64.,8.93,10.13,.54+y*.27,d*10.38),
              (77.,9.89,11.43,.73,d*9.66),(84.,10.12,11.92,.62,d*9.06),
              (93.32,9.27,10.45,.87,d*8.91)]
        # Blend each thigh into half of the seat. At the waistband the
        # inseams meet on a common plane and follow the jacket hem.
        rings=[]
        for z,rx,ry,cy,cx in rows:
            t=min(1.,max(0.,(z-69.)/15.))
            ring=[]
            for k in range(32):
                a=k*pi/16
                u,v=signed(cos(a),.9),signed(sin(a),.9)
                xleg=cx+d*rx*u
                xhip=d*(max(0.,u)*(rx+abs(cx))-.055)
                ring.append((xleg*(1.-t)+xhip*t,cy+ry*v,z))
            rings.append(ring)
        surface("Leg",g,c,rings)
        band(g,"Trouser cuff",dark(c,.13),(x,1.+y,12.53),(x,.85+y,17.28),7.75,7.66)
        if p.outfit in ("shacket","hoodie","coveralls"):
            box(g,"Utility pocket",light(c,.065),(d*16.96,-6.,61.36),(8.71,3.25,12.41),1.38,(0,0,d*39))
            box(g,"Pocket flap",dark(c,.08),(d*17.62,-7.,65.71),(9.34,2.5,4.19),.68,(0,0,d*39))
            ell(g,"Snap",STEEL,(d*18.39,-8.09,65.),(.63,.47,.64),kind="metal")
    loft(g,"Waistband",c,[(84.,16.8,10.04,.7),(87.4,18.81,10.63,.6),
        (92.81,18.78,11.86,.5),(95.44,16.4,10.69,.52)],power=.79)
    stroke(g,"Fly",dark(c,.13),[(0,-10.34,80.3,.26),(.65,-11.28,84.),
        (.68,-10.82,89.),(.68,-10.32,92.)],.14)


def branded(g, pos, rot):
    patch=obj("Workshop tab",g,pos,rot)
    box(patch,"Canvas tab",SOOT,(0,0,0),(5.98,.53,3.97),.25)
    for i in (-1,1):
        box(patch,"Stitch",CREAM if i==1 else LIME,(i*.82,-.32,0),(1.06,.21,2.4),
            .096,(0,25,0))


def clothing(parent,p):
    g=obj("Workwear • "+p.outfit,parent)
    c=p.coat
    hoodie=p.outfit=="hoodie"
    jumpsuit=p.outfit=="coveralls"
    bomber=p.outfit=="bomber"
    lower = 88.4 if not jumpsuit else 92.5
    rows=[(lower,17.28,10.63),(lower+.73,18.91,11.81),(95.,19.02,11.81),
          (101.,16.8 if jumpsuit else 19.81,11.49),(110.,18.38,11.91),
          (116.5,19.91,12.76),(122.,20.61,12.18),(127.,21.34,11.49),
          (130.,20.65,10.72),(132.22,17.61,9.87),(134.26,9.6,7.87),(134.68,7.51,6.43)]
    loft(g,"Jacket",c,rows,power=.79,sub=2)
    # The insert and plackets follow the front of the jacket at each height.
    if not hoodie:
        faces, lips=[],[[],[]]
        for z,w,depth in rows:
            gap=(.15+max(0,z-112.)*.39 if jumpsuit else
                 (1.+max(0,z-111.)*.32 if bomber else 4.96+.079*(z-88)))
            gap=min(gap,w*.77)
            edge=lambda x: -depth*max(0.,1-abs(x/w)**2.53)**.395-.3
            skin=[(x,edge(x),z) for x in [-gap,-gap*.94,-gap*.6,0.,gap*.6,gap*.94,gap]]
            faces.append(skin+[(x,y+.6,z) for x,y,z in reversed(skin)])
            for i,d in enumerate((-1,1)):
                lips[i].append((d*gap,edge(gap)-.11,z))
        surface("Jersey",g,p.tee,faces)
        for i,d in enumerate((-1,1)):
            stroke(g,"Placket",dark(c,.19),lips[i],.55 if bomber else .64)
            if not bomber and not jumpsuit:
                for x,y,z in lips[i][2:8:2]:
                    ell(g,"Button",STEEL,(x,y-.61,z),(.56,.24,.56),kind="metal")
        if bomber or jumpsuit:
            z=111. if bomber else 109.6
            box(g,"Zipper pull",STEEL,(0,-12.95,z),(1.35,.52,3.23),.17,kind="metal")
            box(g,"Zipper notch",SOOT,(0,-13.26,z-.61),(.52,.19,.75),.08)
    if hoodie or bomber:
        loft(g,"Hem ribbing",dark(c,.21),[(lower-.16,17.91,11.12),(lower+.19,18.8,11.61),
             (lower+4.14,19.33,12.07),(lower+4.38,19.,11.86)],power=.79)
    if jumpsuit:
        loft(g,"Belt",SOOT,[(92.,19.,11.8),(92.36,19.84,12.37),
            (96.74,19.73,12.41),(97.,19.13,11.9)],"rubber",.8)
        box(g,"Buckle",STEEL,(0,-12.43,94.5),(6.3,1.,3.85),.46,kind="metal")
        box(g,"Keeper",SOOT,(0,-13.1,94.5),(4.63,.43,2.19),.16)
        for d in (-1,1):
            box(g,"Loop",light(c,.14),(d*10.42,-11.44,94.5),(2.6,1.1,5.32),.27,(0,0,d*16))
    if hoodie:
        ell(g,"Hood",dark(c,.12),(0,5.7,130.),(18.1,11.4,9.85))
        for d in (-1,1):
            stroke(g,"Hood edge",light(c,.05),[(0,-11.31,127.2,.5),(9.4*d,-9.24,131.3),
                (13.*d,-4.37,134.),(11.*d,4.,135.)],2.91)
            stroke(g,"Drawcord",CREAM,[(4.45*d,-12.1,128.76),(4.86*d,-13.,123.),
                (4.2*d,-13.56,118.),(4.43*d,-13.71,114.31+d*1.91)],.29)
            band(g,"Aglet",STEEL,(4.43*d,-13.71,114.31+d*1.91),
                 (4.43*d,-13.71,112.74+d*1.91),.38,kind="metal")
        box(g,"Muff pocket",dark(c,.09),(0,-11.23,101.8),(25.,3.,12.56),1.46)
        for d in (-1,1):
            stroke(g,"Pocket binding",dark(c,.22),[(9.*d,-12.87,107.7),(10.5*d,-12.72,104.),
                (12.1*d,-12.11,99.)],.57)
        branded(g,(-10.63,-12.06,119.9),(0,0,-13))
    elif bomber:
        stroke(g,"Knit collar",dark(c,.36),[(0,-12.9,111.61,.27),(6.14,-11.91,126.96,.64),
            (9.36,-7.65,133.),(8.46,3.,134.4),(0,9.,134.72),(-8.46,3.,134.4),(-9.36,-7.65,133.),
            (-6.14,-11.91,126.96,.64),(0,-12.96,111.61,.27)],1.56)
        for d in [-1,1]:
            stroke(g,"Slant pocket",dark(c,.43),[(8.4*d,-11.74,96.7),(12.*d,-10.95,102.),
                 (15.*d,-9.,106.56)],.75)
        branded(g,(-10.7,-11.97,121.),(0,0,-12))
    else:
        for d in [-1,1]:
            box(g,"Collar",light(c,.088),(d*9.,-9.35,129.),(5.6,3.18,12.32),.72,(14,-d*18,d*13))
            box(g,"Patch pocket",dark(c,.077),(d*12.84,-10.74,116.63),(10.07,2.,11.14),.86,(0,0,d*19))
            box(g,"Flap",light(c,.084),(d*12.96,-11.73,120.57),(10.48,1.61,3.99),.74,(0,0,d*19))
            ell(g,"Press stud",STEEL,(d*12.91,-12.58,120.32),(.62,.51,.62),kind="metal")
        branded(g,(-12.56,-11.94,115.31),(0,0,-17))
    loft(g,"Neck",p.skin,[(127.32,7.28,6.41),(134.47,6.47,5.67),(139.42,6.12,5.84),
        (145.24,7.39,7.15)],"skin")
    if not hoodie:
        loft(g,"Crew neck",p.tee,[(131.,8.,7.12),(132.61,8.66,7.76),(135.,7.53,7.17),
            (135.61,7.17,6.76)])


def driver_grip(g,p):
    # Grip axis is vertical. Thumb crosses the four curled fingers.
    skin=p.gloves or p.skin
    band(g,"Handle","1a2b35",(0,0,-7.),(0,0,5.7),2.42,2.11,"rubber")
    band(g,"Ferrule","ed9b35",(0,0,4.92),(0,0,6.53),2.3,2.01,"rubber")
    band(g,"Chrome shaft",STEEL,(0,0,6.),(0,0,16.77),.47,kind="metal")
    band(g,"Bit","374654",(0,0,16.45),(0,0,18.45),.49,.17,"metal")
    band(g,"End cap","e58134",(0,0,-7.54),(0,0,-6.31),2.33,kind="rubber")
    ell(g,"Palm",skin,(1.74,1.56,-.41),(2.93,3.21,4.98),kind="skin")
    for i in range(4):
        z=2.98-i*2.04
        stroke(g,"Fingers",skin,[(3.26,1.,z-.33),(3.16,-1.37,z-.17),
            (1.74,-2.91,z),(-.55,-3.01,z),(-2.09,-2.19,z,.61)],1.08-i*.046,"skin")
        ell(g,"Fingertip",skin,(-1.89,-2.54,z),(.88,.81,.89),kind="skin")
    stroke(g,"Thumb",skin,[(.57,2.2,-1.55,1.6),(-2.06,2.15,.74,1.36),
        (-3.35,.27,2.18),(-3.2,-1.81,2.82,.76)],1.34,"skin")
    ell(g,"Thumb tip",skin,(-3.13,-1.65,2.81),(1.05,1.38,1.17),kind="skin")


def prototype(g,p):
    # A small board under inspection. Keep the fingertips on the edges.
    glove=p.gloves or p.skin
    ell(g,"Palm",glove,(-8.51,1.64,-5.46),(4.51,2.51,4.1),kind="skin")
    box(g,"Sample card","0b5353",(0,0,0),(23.1,.63,11.9),.26)
    box(g,"Back plate","9eabad",(-11.55,0,.06),(.71,1.9,12.04),.18,kind="metal")
    for z in (-3.,1.,4.11):
        box(g,"Output","33424b",(-10.82,-.61,z),(1.56,1.3,2.45),.13,kind="metal")
    for x in (-8.4,8.65):
        for z in (-4.88,4.88):
            ell(g,"Mount","c0c9b9",(x,-.35,z),(.38,.16,.38),kind="metal")
    box(g,"Package",SOOT,(0,-.42,.15),(5.96,.56,5.96),.21)
    box(g,"Substrate","328477",(0,-.73,.15),(5.17,.19,5.17),.18)
    box(g,"Silicon","bcc6d5",(0,-.9,.15),(3.37,.42,3.37),.18,kind="metal")
    for i in range(28):
        box(g,"Edge connector","e8ad53",(-4.89+i*.38,-.42,-5.91),(.25,.17,1.41),.05,kind="metal")
    for d in [-1,1]:
        for j in range(4):
            box(g,"GDDR",SOOT,(d*4.83,-.6,-3.15+j*2.22),(2.49,.55,1.83),.13)
            box(g,"Power stage",STEEL,(d*7.18,-.72,-3.15+j*2.22),(1.28,.79,1.42),.11,kind="metal")
            for t in range(3):
                box(g,"Surface mount","cbb493",(d*(8.37+.72*t),-.54,-3.15+j*2.22),
                    (.42,.38,.66),.077,kind="metal")
    stroke(g,"Opposing thumb",glove,[(-10.4,1.,-5.7,1.1),(-11.81,-1.,-4.92),
           (-10.66,-2.34,-3.25),(-9.7,-2.23,-2.08,.74)],1.26,"skin")
    ell(g,"Thumb",glove,(-9.7,-2.21,-2.08),(1.07,1.,1.23),kind="skin")
    for i in range(4):
        x=-8.6+i*1.72
        stroke(g,"Support",glove,[(x,2.,-4.79),(x+.21,.12,-7.06),(x+.21,-1.04,-6.15,.75)],.98,"skin")
        ell(g,"Finger pad",glove,(x+.21,-1.04,-6.15),(.76,.79,.82),kind="skin")


def hand(g,p,d):
    c=p.gloves or p.skin
    kind="rubber" if p.gloves else "skin"
    ell(g,"Palm",c,(0,0,-3.04),(3.11,4.06,5.),kind=kind)
    for i,length in enumerate([5.94,6.34,5.83,4.58]):
        y=-2.73+i*1.83
        end=(-d*1.18,y-.36,-5.52-length)
        stroke(g,"Finger",c,[(.24*d,y,-5.09),(d*.32,y,-7.14),
               (-d*.07,y-.16,-5.62-length*.71),end],1.03-i*.042,kind)
        ell(g,"Finger end",c,end,(.94-i*.04,.97-i*.038,.94),kind=kind)
    stroke(g,"Thumb",c,[(.23*d,-2.21,-1.7,1.49),(-.3*d,-4.,-3.32),(-1.51*d,-4.63,-6.41,.79)],1.48,kind)
    ell(g,"Thumb tip",c,(-1.48*d,-4.61,-6.37),(1.18,1.23,1.26),kind=kind)


def arm(parent,p,d):
    g=obj("Sleeve • L" if d<0 else "Sleeve • R",parent)
    hip=(p.pose=="hip" and d==-1)
    grip=(p.pose=="driver" and d==1)
    pocket=(p.pose=="pocket" and d==1)
    holding=(p.pose=="easy" and d==-1)
    a=V((d*19.,0,125.))
    b=V((d*24.43,1.,99.6))
    w=V((d*26.,-4.61,77.6))
    if hip:
        b,w=V((d*37.,1.,104.9)),V((d*23.,-9.65,94.5))
    if grip:
        b,w=V((d*26.48,-.68,101.)),V((d*29.82,-20.63,111.))
    if pocket:
        b,w=V((d*29.2,-1.61,103.)),V((d*15.07,-10.31,101.31))
    if holding:
        b,w=V((-27.,-1.93,102.)),V((-19.32,-20.49,104.))
    c=p.coat
    short=p.outfit in ("coveralls","shacket")
    ell(g,"Shoulder cap",c,a,(7.84,8.61,7.48))
    band(g,"Upper sleeve",c,a,b,7.94,6.52)
    ell(g,"Elbow",c,b,(6.51,6.6,6.63))
    delta=w-b
    if short:
        band(g,"Forearm",p.skin,b,w,4.94,3.31,"skin")
        band(g,"Folded fabric",light(c,.079),b-.07*delta,b+.23*delta,6.86,6.63)
        band(g,"Cuff fold",light(c,.136),b+.16*delta,b+.32*delta,6.91,6.38)
    else:
        band(g,"Lower sleeve",c,b,w-.1*delta,6.52,5.21)
        band(g,"Cuff",dark(c,.28),w-.26*delta,w,5.04,4.3)
    band(g,"Wrist",p.gloves or p.skin,w-.13*delta,w+.076*delta,3.6,3.41,"skin")
    if p.gloves or (p.pose=="easy" and d==1):
        band(g,"Ground strap",SOOT,w-.167*delta,w-.048*delta,4.21,4.22,"rubber")
        ell(g,"Contact",STEEL,w-.1*delta+V((0,-4.,0)),(1.16,.44,1.09),kind="metal")
    if grip:
        driver_grip(obj("Hand • driver",g,w+V((-1.,-4.18,1.5)),(-9.,-21.,0.)),p)
    elif holding:
        prototype(obj("Hand • sample",g,w+V((11.,-3.52,6.31)),(-7.,12.,-7.)),p)
    elif pocket:
        ell(g,"Hand tucked",p.skin,w+V((-d*1.91,.5,-.18)),(4.14,2.64,3.27),kind="skin")
        stroke(g,"Thumb",p.skin,[(14.7,-11.35,102.33),(12.67,-12.49,104.05),(10.09,-13.,104.49,.61)],1.22,"skin")
        ell(g,"Thumb tip",p.skin,(10.21,-12.93,104.49),(.99,.86,.86),kind="skin")
    else:
        palm=obj("Hand",g,w,(-21.,d*50.,-d*50.) if hip else (-5.,d*6.,-d*8.))
        hand(palm,p,d)


def founder(p,i):
    global COL
    COL=bpy.data.collections.new(f"{i+1:02d}   {p.name}")
    bpy.context.scene.collection.children.link(COL)
    root=obj("Founder • "+p.name,None,((-124.,-44.,40.,124.)[i],0,0),(0,0,(9.,-7.,-10.,-8.)[i]))
    root.scale=(p.height,)*3
    for key,value in asdict(p).items():
        root[key]=value
    body=obj("Body",root)
    body.scale=(p.build,1.,1.)
    trousers(body,p)
    clothing(body,p)
    for d in (-1,1):
        arm(body,p,d)
    head=obj("Head",root,(0,-1.,151.61),(0,(-3.,2.,-1.,4.)[i],(-3.,10.,6.,-4.)[i]))
    rng=random.Random(p.name)
    features(head,p,rng)
    hair(head,p,rng)


def studio(scene):
    global COL
    COL=bpy.data.collections.new("Studio • soft daylight")
    scene.collection.children.link(COL)
    data=bpy.data.meshes.new("Infinity cove")
    profile=[(-600.,0.),(145.,0.)]+[(145.+130*sin(pi*i/40),130.-130*cos(pi*i/40))
            for i in range(1,21)]+[(275.,770.)]
    data.from_pydata([(x,y,z) for y,z in profile for x in (-920.,920.)],[],
                     [(i,i+1,i+3,i+2) for i in range(0,2*len(profile)-2,2)])
    for f in data.polygons:
        f.use_smooth=True
    obj("Cove",None,data=data,color="889b9d")
    camera=bpy.data.cameras.new("Lineup")
    camera.type="ORTHO"
    camera.ortho_scale=349.
    camera.clip_end=4000.
    scene.camera=obj("Lineup",None,(0,-770.,138.),data=camera)
    scene.camera.rotation_euler=(V((0,0,92.))-scene.camera.location).to_track_quat("-Z","Y").to_euler()
    world=bpy.data.worlds.new("Bounce")
    scene.world=world
    world.node_tree.nodes.get("Background").inputs["Color"].default_value=(.52,.56,.68,1)
    world.node_tree.nodes.get("Background").inputs["Strength"].default_value=.24
    for name,xyz,w,size,color in [
        ("Key",(-309,-283,373.),3860000,287.,"fff2dc"),
        ("Fill",(298,-235,225.),1450000,252.,"e3ebff"),
        ("Rim",(42.,116.,333.),3010000,244.,"fff2db")]:
        lamp=bpy.data.lights.new(name,"AREA")
        lamp.energy=w
        lamp.color=rgb(color)
        lamp.shape="DISK"
        lamp.size=size
        ob=obj(name,None,xyz,data=lamp)
        ob.rotation_euler=(V((0,0,111.))-V(xyz)).to_track_quat("-Z","Y").to_euler()


def main():
    if not bpy.app.background or bpy.data.filepath:
        raise RuntimeError("Use Blender in background mode with factory startup and no existing file.")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name="Silicon Envy • Founders"
    scene.unit_settings.system="METRIC"
    scene.unit_settings.scale_length=.01
    for i,look in enumerate(PEOPLE):
        founder(look,i)
    studio(scene)
    scene.render.engine="CYCLES"
    scene.cycles.device="CPU"
    scene.cycles.max_bounces=4
    scene.cycles.samples=5 if DRAFT else 28
    scene.cycles.use_denoising=True
    scene.render.threads_mode="FIXED"
    scene.render.threads=12
    scene.render.resolution_x=3072
    scene.render.resolution_y=1840
    scene.render.resolution_percentage=46 if DRAFT else 100
    scene.render.image_settings.file_format="PNG"
    scene.view_settings.view_transform="AgX"
    scene.view_settings.exposure=-.49
    scene.view_settings.look="AgX - Medium High Contrast"
    scene.render.filepath="//Founders.png"
    OUT.mkdir(exist_ok=True,parents=True)
    if not DRAFT:
        # Open directly on the composition, with the generator embedded as
        # a plain text block for artists reviewing the file away from the repo.
        source=bpy.data.texts.new("Founders.py")
        source.write(Path(__file__).read_text(encoding="utf-8"))
        for area in bpy.context.screen.areas:
            if area.type=="VIEW_3D":
                view=area.spaces.active
                view.region_3d.view_perspective="CAMERA"
                view.overlay.show_overlays=False
                view.shading.color_type="MATERIAL"
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"Founders.blend"),compress=True)
    scene.render.filepath=str(OUT/"Founders.png")
    bpy.ops.render.render(write_still=True)
    print("Founders study",len(scene.objects),"objects rendered to",OUT)


if __name__=="__main__":
    main()
