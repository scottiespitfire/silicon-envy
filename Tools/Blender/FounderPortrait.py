"""Original adult founder portrait, Blender 5.3, all dimensions in cm.
blender -b --factory-startup -t 6 --python-exit-code 1 -P Tools/Blender/FounderPortrait.py [-- --draft]
Only writes to Saved/Overhaul/Characters. Retains the lineup generator unchanged.
"""
import runpy
import random
import sys
from pathlib import Path
from math import cos, sin, exp, pi, sqrt, atan2, asin
import bpy
from mathutils import Vector as V

base = Path(__file__).resolve()
out = base.parents[2] / 'Saved' / 'Overhaul' / 'Characters'
draft = '--draft' in sys.argv
if not bpy.app.background or bpy.data.filepath:
    raise RuntimeError('Use a separate factory-startup background process.')
bpy.ops.wm.read_factory_settings(use_empty=True)
lib = runpy.run_path(str(base.with_name('Founders.py')))
obj, loft, ell, finish, rgb, stroke, band = [lib[k] for k in ('obj','loft','ell','finish','rgb','stroke','band')]
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
rng=random.Random(220)
r=rng.uniform
def group(name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    obj.__globals__['COL']=c

def material(code, kind, scale, bump, shade, hi):
    m=finish(code,kind)
    n=m.node_tree.nodes
    link=m.node_tree.links.new
    shader=n['Principled BSDF']
    def connect(typ,loc):
        node=n.new(typ)
        node.location=loc
        return node
    tex=connect('ShaderNodeTexCoord',(-1120,40))
    tex.object=root
    def noise(freq,y):
        a=connect('ShaderNodeTexNoise',(-900,y))
        a.inputs['Scale'].default_value=freq
        a.inputs['Detail'].default_value=3.5
        link(tex.outputs['Object'], a.inputs['Vector'])
        return a.outputs['Fac']
    pores=noise(scale,-260)
    broad=noise(.8,230)
    ramp=connect('ShaderNodeValToRGB',(-560,240))
    for node,color,pos in zip(ramp.color_ramp.elements,(shade,hi),(.24,.76)):
        node.position=pos
        node.color=(*rgb(color),1)
    link(broad,ramp.inputs[0])
    link(ramp.outputs[0],shader.inputs['Base Color'])
    relief=connect('ShaderNodeBump',(-440,-150))
    link(pores,relief.inputs['Height'])
    relief.inputs['Strength'].default_value=.34
    relief.inputs['Distance'].default_value=bump
    link(relief.outputs['Normal'],shader.inputs['Normal'])
    if kind=='skin':
        shader.inputs['Subsurface Weight'].default_value=.29
        shader.inputs['Subsurface Scale'].default_value=.095
        shader.inputs['Subsurface Radius'].default_value=(1.,.48,.28)
        gloss=connect('ShaderNodeMapRange',(-310,80))
        gloss.inputs['To Min'].default_value=.31
        gloss.inputs['To Max'].default_value=.62
        link(broad,gloss.inputs[0])
        link(gloss.outputs[0],shader.inputs['Roughness'])
    return m

def patch(name,par,col,kind,grid,wrap=False):
    count=len(grid[0])
    faces=[]
    for j in range(len(grid)-1):
        for i in range(count-int(not wrap)):
            a=j*count+i
            b=j*count+(i+1)%count
            faces.append((a,b,b+count,a+count))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([v for row in grid for v in row],[],faces)
    for p in mesh.polygons: p.use_smooth=True
    return obj(name,par,data=mesh,color=col,kind=kind)

group('01  |  Skin and head planes')
root=obj('Milo  /  neutral',None)
head=obj('Cervical pivot',root,(0,-.5,0),(0,-2,2))
skin='b47351'
lip='9d5146'
material(skin,'skin',29,.012,'b47452','c68661')
material(lip,'skin',22,.012,'863f37','c97e65')
material('354853','cotton',21,.021,'2b404d','384c56')
material('21313a','cotton',32,.019,'192930','2e4249')
def G(t): return exp(-t*t)
# Horizontal sections through the mandibular angle, malar arch and skull.
rows=[(-10.5,.1,.2,-4.8),(-10.15,2.1,2.1,-4.8),(-9.6,3.4,4.65,-2.95),
      (-8.5,5.2,6.8,-.72),(-7.2,6.12,7.7,.1),(-5.7,6.4,8.43,.62),
      (-3.5,6.92,9.04,1.17),(-1.8,7.23,9.48,1.44),(0,7.08,9.68,1.53),
      (2.,7.14,9.51,1.49),(5.,7.29,9.16,1.51),(7.,6.8,8.47,1.65),
      (9.,5.5,6.98,1.74),(10.7,3.,4.,1.8),(11.35,.12,.13,1.8)]
def section(z):
    i=next((i for i in range(len(rows)-1) if z<=rows[i+1][0]),len(rows)-2)
    a,b,c,d=rows[max(0,i-1)],rows[i],rows[i+1],rows[min(i+2,len(rows)-1)]
    t=max(0,min(1,(z-b[0])/(c[0]-b[0])))
    return tuple(b[k]+.5*t*(c[k]-a[k]+t*(2*a[k]-5*b[k]+4*c[k]-d[k]+t*(3*(b[k]-c[k])+d[k]-a[k]))) for k in range(1,4))

def mouth(x): return -6.36+.22*(x/2.4)**2-.055*G((abs(x)-.48)/.36)
def front(x,z,s=None):
    w,h,y=s or section(z)
    ax=abs(x)
    q=max(0,1-(x/w)**2)
    # Eye sockets, zygomatic arch, glabella, nasion to alae, philtrum, mental eminence.
    f= -.43*G((ax-3.18)/1.9)*G(z/1.14)+.49*G((ax-2.98)/2.12)*G((z-1.41)/.7)
    f+=.32*G((ax-4.)/1.98)*G((z+2.08)/1.28)-.125*G((ax-5.)/1.21)*G((z+4.73)/1.5)
    f+=(.78*G((z+.84)/2.45)+1.12*G((z+2.7)/1.98))*G(x/(.71+.26*G((z-1)/1.11)))
    f+=1.64*G(x/.94)*G((z+3.17)/.82)+1.02*G((ax-1.17)/.54)*G((z+3.72)/.62)
    f+=.5*G(x/.34)*G((z+4.01)/.47)+.13*G((ax-.35)/.18)*G((z+5.15)/.7)
    f+=.76*G(x/2.55)*G((z+5.83)/1.54)+.56*G(x/2.52)*G((z+9.)/.94)
    f-=.2*G(x/1.69)*G((z+7.64)/.38)+.13*G((ax-2.42)/.31)*G((z+6.23)/.37)
    f-=.105*G((ax-(1.47-.45*(z+4.)))/.19)*G((z+4.8)/1.)
    return y-h*q**.403-f*min(1.,q*3.)
def point(x,z,off=0): return (x,front(x,z)-off,z)
grid=[]
for j in range(231):
    z=-10.5+21.85*j/230
    s=section(z)
    w,h,y=s
    ring=[]
    for i in range(280):
        a=(i-140)*pi/140
        x=w*sin(a)
        ring.append((x,front(x,z,s) if cos(a)>0 else y-h*cos(a),z))
    grid.append(ring)
patch('Continuous facial planes',head,skin,'skin',grid,True)
for d in (-1,1):
    ell(head,'Ala shadow','391d19',point(d*.94,-4.036,.02),(.281,.095,.125),(36,-15*d,18*d),'skin')
    ell(head,'Auricle',skin,(7.01*d,0,-1.65),(1.13,1.32,2.96),(5,8*d,0),'skin')
    ell(head,'Concha',lip,(7.45*d,-.93,-1.68),(.51,.36,1.43),kind='skin')
    stroke(head,'Helix',skin,[(d*x,y,z) for x,y,z in [(7.,-1.,-.6),(7.23,-1.02,.65),(7.95,-.54,.65),(8.03,-.54,-.84),(7.61,-.72,-2.64),(7.04,-.83,-3.8)]],.21,'skin')
    stroke(head,'Antihelix',skin,[(d*7.32,-1.23,-2.72),(d*7.62,-1.31,-1.52),(d*7.48,-1.25,-.56)],.135,'skin')
for d in (-1,1):
    grid=[]
    for j in range(13):
        t=j/12
        row=[]
        for i in range(81):
            x=(i-40)*.061
            a=max(0,1-(x/2.44)**2)
            z=mouth(x)+d*t*a*(.51+.16*G((abs(x)-.57)/.34) if d==1 else .7)
            row.append(point(x,z,a*(.29*(1-t)+.29*sin(pi*t))+.012))
        grid.append(row)
    patch('Vermilion',head,lip,'skin',grid[::d])
stroke(head,'Labial seam','482222',[(*point(x,mouth(x),.03+.32*(1-(x/2.44)**2)),1-(x/2.44)**2) for x in [i*.122 for i in range(-20,21)]],.055,'skin')
group('02  |  Cornea, lids and brow fibres')
batches={}
def fibre(name,colour,pts,width,par=head):
    key=(name,colour,par)
    if key not in batches:
        data=bpy.data.curves.new(name,'CURVE')
        data.dimensions='3D'
        data.bevel_depth=.01
        data.resolution_u=2
        data.bevel_resolution=0
        data.twist_smooth=4
        batches[key]=obj(name,par,data=data,color=colour,kind='hair')
        shaft=finish(colour,'hair').node_tree.nodes['Principled BSDF']
        shaft.inputs['Roughness'].default_value=.45
        shaft.inputs['Anisotropic'].default_value=.36
    spline=batches[key].data.splines.new('POLY')
    spline.points.add(len(pts)-1)
    for i,(q,v) in enumerate(zip(spline.points,pts)):
        q.co=(*v,1)
        q.radius=width*100*(.05+.95*(1-i/(len(pts)-1))**.57)
def edges(u):
    m=.052*u-.06
    a=max(0.,1-u*u)**.76
    return m-.321*a,m+.463*a*(1-.19*u)
def eye(u,z):
    x=d*(3.17+u*1.48)
    return (x,front(x,z)-.05-max(0,1-u*u)*(.38-.24*z*z),z)
for d in (-1,1):
    us=[(i-40)/40 for i in range(81)]
    def aperture(u,t):
        low,high=edges(u)
        return eye(u,low+t*(high-low))
    patch('Moist sclera',head,'e4d5c7','eye',[[aperture(u,j/16) for u in us[::d]] for j in range(17)])
    # Clip iris filaments and annulus to the actual opening between the lids.
    for name,col,radius,gap in [('Limbus','221d1b',.611,.017),('Iris','70462b',.551,.034),('Pupil','141310',.245,.06)]:
        grid=[]
        for j in range(21):
            row=[]
            for i in range(65):
                rel=radius*(i-32)/32
                u=(rel-.055-.054*d)/1.48
                low,high=edges(u)
                size=sqrt(max(0,radius**2-rel**2))
                z=max(low,min(high,.065+size*(j/10-1)))
                x,y,z=eye(u,z)
                row.append((x,y-gap,z))
            grid.append(row[::d])
        patch(name,head,col,'eye',grid)
        finish(col,'eye').node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.16
    for i in range(97):
        a=i*2*pi/97
        pts=[]
        for rho in [.264,r(.32,.46),r(.47,.551)]:
            u=(rho*cos(a)-.055-.054*d)/1.48
            z=.065+rho*sin(a)
            if edges(u)[0]<z<edges(u)[1]:
                x,y,z=eye(u,z)
                pts.append((x,y-.047,z))
        if len(pts)>1: fibre('Iris striae',rng.choice(['936832','3c291b','a57743']),pts,.012)
    for i,rad in [(-.16,.067),(.27,.031)]:
        x,y,z=eye(i*d/1.48,.246)
        ell(head,'Window glint','fff6e4',(x,y-.078,z),(rad,.022,rad*.8),kind='gleam')
    for upper in [0,1]:
        side=2*upper-1
        def lid(u,t):
            z=edges(u)[upper]
            x,y,_=eye(u,z)
            z+=side*t*(1.05 if upper else .93)*max(0,1-u*u)**.61
            blend=t*t*(3-2*t)
            return (x,(1-blend)*(y-.066)+blend*(front(x,z)+.03)-.045*sin(pi*t),z)
        patch('Orbital fold',head,skin,'skin',[[lid(u,j/14) for u in us[::d*side]] for j in range(15)])
        stroke(head,'Lash margin','4b291f' if upper else 'a76754',[(*lid(u,0),1-u*u) for u in us[::4]],.065 if upper else .046,'skin')
        if upper:
            stroke(head,'Palpebral crease','8e503c',[(*lid(u,.77),1-u*u) for u in us[::4]],.032,'skin')
        for i in range(90 if upper else 36):
            u=r(-.73,.98)
            x,y,z=lid(u,0)
            length=r(.17,.34)*(1. if upper else .57)
            fibre('Lashes','39241d',[(x+d*t*(u+.55)*.142,y-t*length,z+side*t*t*length*.86) for t in (0,.4,.71,1)],.013)
    for i in range(404):
        u=r(0,1)
        x=1.36+u*4.08
        z=1.51+.42*sin(u*pi)-.27*u*u+r(-.288,.24)*(1-.61*u)
        dx=r(.35,.82)*(.31+u)
        dz=r(.21,.45)*(1-1.57*u)
        fibre('Brows',rng.choice(['221a15','332019','523426']),[point(d*(x+t*dx),z+t*dz+.033*sin(t*pi),.026+.055*sin(t*pi)) for t in (0,.33,.66,1)],r(.008,.018))
group('03  |  Brushed waves and beard')
shades=['221814','231915','30201b','432b20','5a3928','79533c']
def tone():
    return rng.choices(shades,weights=(3,4,4,3,2,.5))[0]
# Hairline wraps past the temple to the nape. Each natural lock shares a direction.
def hairline(a):
    return 5.62+.53*G((abs(a)-.38)/.25)-.45*G((abs(a)-.72)/.14)-4.6/(1+exp(-19*(abs(a)-1.03)))-4.71/(1+exp(-13*(abs(a)-1.98)))
def scalp(a,t,lift=0):
    z=hairline(a)+(11.35-hairline(a))*t
    w,h,y=section(z)
    v=cos(a)
    q=sin(a)
    norm=V((q*sqrt(1-t*t),-v*sqrt(1-t*t),t))
    p=V((w*q,y-h*(v**.806 if v>0 else v),z))
    return p+norm*(.01+lift)
angles=[2*pi*(i/172-.5) for i in range(172)]
patch('Tapered undercut',head,'211611','hair',[[scalp(a,j/52,.005+j*.003) for a in angles] for j in range(53)],True)
for i in range(1980):
    a=r(-pi,pi)
    t=r(.005,.97)
    fore=G(a/1.04)
    lift=r(.28,.61)+fore*(1-t)*r(1.34,2.59)
    sweep= .16*cos(a)+fore*.64+r(-.15,.15)
    reach=r(.26,.61)+.24*fore
    for k in range(9):
        b=a+r(-.021,.021)
        h=max(.001,min(.999,t+r(-.044,.044)))
        bump=lift*r(.81,1.17)
        lock=[]
        for j in range(11):
            f=j/10
            angle=b+sweep*f+.09*sin(2*pi*f)*fore
            q=min(.9999,h+reach*f*(1-h)**.43)
            h0=scalp(angle,q,.04+(.09+q*.15)+bump*sin(pi*f*.91))
            if q>.96:
                h0+=V((.4,1,0))*(q-.96)*f*30
            lock.append(h0)
        fibre('Directional clumps',tone(),lock,r(.011,.033))
for d in (-1,1):
    for i in range(4950):
        # Faded sideburn to under-chin; cheek boundary falls toward the mouth.
        a=r(.015,1.38)
        low=-10.15+2.95*(a/1.38)**2
        high=-7.29+2.76*a+.51*a*a+2.86*G((a-1.38)/.165)+r(-.57,.34)
        z=r(low,high)
        w=section(z)[0]
        x=sin(a)*w
        length=r(.24,.76)+.28*G((z+8.87)/1.4)
        lean=r(-.19,.22)+.34*sin(a)
        pts=[]
        for j in range(6):
            t=j/5
            zz=z-t*length
            xx=x+t*lean-.25*t*G((z+9.42)/.93)
            # Blend growth at the jaw into a hanging silhouette.
            yy=front(x,z)-.015-.15*sin(t*2.2)
            if zz>-9.32 and xx<section(zz)[0]-.04:
                yy=min(yy,front(xx,zz)-.05)
            pts.append((d*xx,yy,zz))
        fibre('Short boxed beard',tone(),pts,r(.007,.021))
    for i in range(530):
        x=r(.035,2.56)
        z=r(-5.74,-4.53-.41*min(1,x)+r(-.24,.12))
        dx=r(.08,.67)
        dz=r(-.84,-.45)
        fibre('Moustache',tone(),[point(d*(x+t*dx),z+t*dz,.02+.22*t+.077*sin(pi*t)) for t in (0,.27,.58,.81,1)],r(.009,.019))
    for i in range(590):
        a=d*r(.0,1.58)
        z=hairline(a)-r(.02,.24)
        x=section(z)[0]*sin(a)
        if cos(a)>.21:
            lock=[point(x,z,.02),scalp(a,.016,.1),scalp(a+.015,.052,.13),scalp(a+.05,.12,.19)]
            fibre('Fine roots',tone(),lock,r(.004,.011))
    for i in range(140):
        x=r(.8,5.6)*d
        z=r(-3.7,-1.38)
        size=r(.008,.046)
        ell(head,'Pigmentation','ad6a48',point(x,z,.007),(size,.016,size*.78),kind='skin')
    for i in range(130):
        x=d*r(.014,1.18)
        z=r(-7.82,-7.18)-abs(x)*.17
        fibre('Soul patch',tone(),[point(x+t*.085*d,z-t*.65,.04+.125*t) for t in (0,.4,.7,1)],r(.009,.018))
group('04  |  Canvas overshirt')
loft(root,'Neck',skin,[(-22,10,8,1),(-16,6,5.66,1.24),(-12,5.27,5.41,1.21),(-8,5.02,5.43,1.26),(-4,5.94,5.79,1.61)],'skin',sub=2)
shirt='354853'
loft(root,'Canvas overshirt',shirt,[(-63,17,11),(-50,18,11),(-39,19,11.64),(-31,20,12),(-23,21,11),(-20,21,10),(-18,18,9),(-15,8.9,7.5),(-13.9,6,5.79)],power=.77,n=48,sub=2)
loft(root,'Crew neckline','21313a',[(-17,9,8),(-16,8,7.66),(-14,6.62,6.51),(-13.8,6.12,6.16)],sub=2)
# Turned lapels, folded shirt fronts, offset pocket, hardware and long rolled sleeves.
thread='707b78'
lining='21313a'
def panel(name,par,c,rows):
    rings=[]
    for z,x0,y0,x1,y1,bow in rows:
        face=[(x0+(x1-x0)*t,y0+(y1-y0)*t-bow*sin(t*pi),z) for t in (0,.035,.27,.5,.73,.965,1)]
        rings.append(face+[(x,y+.46,z) for x,y,z in reversed(face)])
    return lib['surface'](name,par,c,rings,'cotton',2)
def seam(par,points):
    for a,b in zip(points,points[1:]):
        p,q=V(a),V(b)
        n=max(1,round((p-q).length/.45))
        for i in range(n):
            fibre('Topstitch',thread,[p.lerp(q,i/n),p.lerp(q,(i+.72)/n)],.036,par)
panel('Heavy knit tee',root,lining,[(z,-w,y,w,y,.27) for z,w,y in [(-32,.8,-12.12),(-27,3.1,-11.68),(-22,4.6,-10.9),(-18,4.79,-9.09),(-15,4.86,-7.36),(-14,4.79,-6.41)]])
for d in [-1,1]:
    collar=[(-22.11,7.24,-11.41,7.66,-11.54,.07),(-21.69,6.71,-11.34,7.96,-11.41,.14),(-17.,4.16,-9.22,10.04,-8.37,.69),(-13.,5.37,-5.43,8.81,-3.63,.48),(-12.24,5.56,-4.02,8.32,-2.07,.21),(-12.19,5.61,-3.94,8.3,-2.03,.16)]
    panel('Collar point',root,shirt,[(z,d*a,b,d*c,e,f) for z,a,b,c,e,f in collar])
    seam(root,[(d*7.51,-11.59,-21.69),(d*8.92,-9.98,-19.1),(d*9.64,-8.34,-17.13)])
    collar_edge=[(d*7.26,-11.5,-21.99),(d*6.71,-11.38,-21.57),(d*4.38,-9.14,-17.),(d*5.44,-5.6,-13.17),(d*5.67,-4.06,-12.2)]
    stroke(root,'Pressed edge',lining,collar_edge,.089)
    placket=[(-57.,.03,-11.02,3.15,-11.04,.09),(-39.,.03,-11.72,3.16,-11.61,.08),(-32.,.03,-12.,3.25,-11.92,.08),(-26.,1.71,-11.7,4.81,-11.61,.11),(-22.,3.62,-11.03,6.81,-10.84,.2),(-18.,4.69,-9.22,7.1,-9.25,.31),(-15.,5.06,-7.1,7.4,-6.8,.23)]
    panel('Shirt facing',root,shirt,[(z,d*a,b,d*c,e,f) for z,a,b,c,e,f in placket])
    stroke(root,'Front stitching',lining,[(d*a,b-.02,z) for z,a,b,c,e,f in placket],.067)
    if d==-1:
        for z,x,y in [(-23.64,-4.28,-11.59),(-31.7,-1.54,-12.11),(-40,-1.58,-11.83)]:
            ell(root,'Pewter snap','696d68',(x,y,z),(.55,.16,.55),kind='metal')
            ell(root,'Socket','262733',(x,y-.09,z),(.31,.13,.31),kind='metal')
    else:
        panel('Chest pocket',root,shirt,[(-38,10,-11.52,12,-10.83,.12),(-36,5.6,-12.,16,-8.42,.92),(-26,5.6,-11.85,16,-8.39,.74),(-25,5.6,-11.85,16,-8.39,.74)])
        stroke(root,'Bound pocket',lining,[(5.6,-11.99,-25.24),(10.9,-10.91,-25.24),(16,-8.41,-25.24)],.16)
    shoulder=V((d*18,0,-23))
    elbow=V((d*23,-.78,-51))
    wrist=V((d*20,-17,-72))
    g=obj('Arm pivot',root,shoulder)
    def limb(name,par,color,axis,rows,kind):
        levels=[]
        for t,w,depth,warp in rows:
            loop=[]
            for i in range(48):
                a=2*pi*i/48
                crease=warp*(sin(6*a+5*t)+.38*sin(11*a-7*t))
                loop.append(((w+crease)*cos(a),(depth+crease)*sin(a),t*axis.length))
            levels.append(loop)
        mesh=lib['surface'](name,par,color,levels,kind,2)
        mesh.rotation_euler=axis.to_track_quat('Z','Y').to_euler()
    limb('Sleeve cap',g,shirt,elbow-shoulder,[(-.189,2.5,3,.02),(-.116,6.,6,.09),(.022,7.38,8,.16),(.47,6.3,6.91,.21),(.61,6.54,7.01,.41),(.72,6.1,6.83,.37),(.76,6.47,6.92,.21),(.78,6.8,7.11,.27),(.94,6.26,6.57,.17),(.99,6.24,6.56,.19)],'cotton')
    fore=obj('Elbow pivot',g,elbow-shoulder)
    limb('Pronator and radial taper',fore,skin,wrist-elbow,[(-.15,4,4,.05),(-.06,5.31,5.4,.04),(.12,5.5,5.37,.095),(.27,5.3,4.91,.109),(.52,4.52,3.82,.085),(.87,3.36,2.76,.07),(.93,3.39,2.68,.15),(1.,3.24,2.64,.06)],'skin')
    limb('Rolled cuff',fore,shirt,wrist-elbow,[(-.21,6.2,6.61,.17),(-.18,6.63,6.77,.21),(-.08,6.91,7.14,.24),(-.05,6.44,6.45,.27),(-.045,6.68,6.91,.18),(.072,6.4,6.8,.13),(.09,6.08,6.7,.12)],'cotton')

    # Elliptical cross section from the carpals to the knuckle line.
    hand=obj('Carpal pivot',fore,wrist-elbow)
    hand.rotation_euler=(-.60,d*.14,-d*.19)
    loft(hand,'Palm',skin,[(-10.,1.6,3.71,0.,-.66*d),(-9.32,2.12,4.04,0.,-.44*d),(-7.,2.42,4.32),(-4.2,2.41,4.04),(-1.2,2.64,3.29),(1.,2.64,3.21)],'skin',sub=2)
    for n,length in enumerate([6.37,7.31,6.85,5.28]):
        joint=obj('MCP '+str(n+1),hand,(0,(n-1.5)*1.92,-8.73),(1.1*(n-1),d*3*n,0))
        size=.96-.047*n
        for idx,portion in enumerate((.45,.319,.231)):
            end=length*portion
            base_r=size*(1-.069*idx)
            limb_r=base_r*.91
            loft(joint,'Phalanx',skin,[(-end-.31,limb_r*.58,limb_r*.62),(-end,limb_r,limb_r),(-end*.71,limb_r,limb_r),(-.11,base_r,base_r),(.31,base_r*.78,base_r*.78)],'skin',sub=2)
            if idx<2:
                joint=obj('PIP' if idx==0 else 'DIP',joint,(0,0,-end),(0,d*(19+idx*5),0))
            else:
                ell(joint,'Nail','d3a28c',(d*limb_r*.94,0,-end*.55),(.11,.57,.72),kind='skin')
    stroke(hand,'Thenar',skin,[(d*.2,-2.52,-2.6,1.51),(-d*.81,-4.24,-4.45),(-d*1.72,-5.46,-6.48,.88),(-d*2.82,-5.71,-7.71,.77)],1.38,'skin')
    ell(hand,'Thumb pad',skin,(-d*2.78,-5.68,-7.61),(1.07,1.02,1.32),kind='skin')
    for i in range(420):
        a=r(0,2*pi)
        t=r(.15,.84)
        radius=5.68-2.83*t
        rotation=(wrist-elbow).to_track_quat('Z','Y')
        lock=[rotation@V(((radius+.29*sin(k*pi))*cos(a),(radius+.28*sin(k*pi)-t*.51)*sin(a),t*(wrist-elbow).length+k*1.16)) for k in (0,.38,.69,1)]
        fibre('Vellus',tone(),lock,.008,fore)

# Lightweight armature. Preserve the rest socket hierarchy and drive it via bone parents.
group('05  |  Upper body rig')
armature=bpy.data.armatures.new('Founder controls')
rig=obj('Founder controls',root,data=armature)
rig.show_in_front=True
armature.display_type='STICK'
bpy.context.view_layer.objects.active=rig
rig.select_set(True)
bpy.context.view_layer.update()
slots=[]
bpy.ops.object.mode_set(mode='EDIT')
def control(name,a,b,par=None,slot=None):
    bone=armature.edit_bones.new(name)
    bone.head=a
    bone.tail=b
    bone.parent=par
    if slot: slots.append((slot,name,slot.matrix_world.copy()))
    return bone
spine=control('Chest',(0,0,-42),(0,0,-14))
control('Neck',(0,0,-9),(0,0,5),spine,head)
for upper in [o for o in root.children if o.name.startswith('Arm pivot')]:
    lower=next(o for o in upper.children if o.name.startswith('Elbow pivot'))
    palm=next(o for o in lower.children if o.name.startswith('Carpal pivot'))
    a,b,c=[o.matrix_world.translation for o in (upper,lower,palm)]
    suffix='.L' if a.x>0 else '.R'
    hum=control('UpperArm'+suffix,a,b,spine,upper)
    rad=control('Radius'+suffix,b,c,hum,lower)
    control('Hand'+suffix,c,c+V((0,0,-9)),rad,palm)
bpy.ops.object.mode_set(mode='OBJECT')
for slot,name,matrix in slots:
    slot.parent=rig
    slot.parent_type='BONE'
    slot.parent_bone=name
    slot.matrix_world=matrix
bpy.context.view_layer.update()
for slot,name,matrix in slots:
    assert (matrix.translation-slot.matrix_world.translation).length<.001, name
rig.select_set(False)
group('06  |  Daylight')
world=bpy.data.worlds.new('Slate bounce')
scene.world=world
world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.089,.119,.14,1)
world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.48
for name,xyz,w,size,color in [
    ('North window',(-41,-41,35),62000,47,'fff1e1'),
    ('Bounce',(37,-19,8),9800,43,'cde3ff'),
    ('Sun edge',(28,30,25),56500,31,'ffddb0')]:
    lamp=bpy.data.lights.new(name,'AREA')
    lamp.energy=w
    lamp.color=rgb(color)
    lamp.shape='DISK'
    lamp.size=size
    ob=obj(name,None,xyz,data=lamp)
    ob.rotation_euler=(V((0,0,-5))-V(xyz)).to_track_quat('-Z','Y').to_euler()
cam=bpy.data.cameras.new('Portrait 90')
cam.lens=90
scene.camera=obj('Milo portrait',None,(-16,-111,3),data=cam)
scene.camera.rotation_euler=(V((0,0,-7))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.max_bounces=4
scene.cycles.samples=3 if draft else 12
scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED'
scene.render.threads=6
scene.render.resolution_x=880
scene.render.resolution_y=1040
scene.render.resolution_percentage=50 if draft else 100
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=-.31
out.mkdir(exist_ok=True,parents=True)
scene.render.filepath=str(out/('Draft.png' if draft else 'Milo.png'))
print('Groom fibres',sum(len(b.data.splines) for b in batches.values()))
if not draft:
    for file in (base,base.with_name('Founders.py')):
        text=bpy.data.texts.new(file.name)
        text.write(file.read_text(encoding='utf-8-sig'))
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_perspective='CAMERA'
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Milo.blend'),compress=True)
bpy.ops.render.render(write_still=True)
