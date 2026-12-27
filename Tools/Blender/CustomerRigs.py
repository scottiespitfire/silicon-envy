"""Original customer PC installations, in centimetres, for the in-game inbox.

blender -b --factory-startup --python-exit-code 1 -P Tools/Blender/CustomerRigs.py
Append -- 0 through -- 7 for a single original twin photo. To publish the
single / triple variants and all three layouts' matching trim masks without
replacing original photos, append -- variants [optional edition numbers].
For masks only append -- masks [optional edition numbers]. CPU rendering only.
"""
from math import pi, sin, cos
from pathlib import Path
from random import Random
import sys

import bpy
import bmesh
from mathutils import Matrix, Vector as V

output = Path(__file__).resolve().parents[2] / 'Content' / 'Identity' / 'Customers'
tau = 2*pi
targets = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
mode = targets.pop(0) if targets and targets[0] in ('variants', 'masks') else 'original'


def obj(name, data, at=(0, 0, 0)):
    o = bpy.data.objects.new(name, data)
    sc.collection.objects.link(o)
    o.location = at
    return o


def mat(name, color, rough=.42, metal=0, glow=0, texture=0):
    m = bpy.data.materials.new(name)
    n = m.node_tree.nodes
    bs = n.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = (*color, 1)
    bs.inputs['Roughness'].default_value = rough
    bs.inputs['Metallic'].default_value = metal
    if glow:
        bs.inputs['Emission Color'].default_value = (*color, 1)
        bs.inputs['Emission Strength'].default_value = glow
    if texture:
        noise = n.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = 34
        noise.inputs['Detail'].default_value = 2
        xyz = n.new('ShaderNodeTexCoord')
        bump = n.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = texture
        bump.inputs['Distance'].default_value = .006
        for a, b in ((xyz.outputs['Object'], noise.inputs['Vector']),
                     (noise.outputs['Fac'], bump.inputs['Height']),
                     (bump.outputs['Normal'], bs.inputs['Normal'])):
            m.node_tree.links.new(a, b)
    return m


def solid(key, at, paint, rot=(0, 0, 0)):
    if key not in meshes:
        part = bmesh.new()
        shape, size, edge = key
        if shape == 'round':
            r, h, count = size
            bmesh.ops.create_cone(part, cap_ends=True, cap_tris=False, segments=count,
                                  radius1=r, radius2=r, depth=h)
        else:
            verts = bmesh.ops.create_cube(part, size=1)['verts']
            bmesh.ops.scale(part, vec=size, verts=verts)
        if edge:
            bmesh.ops.bevel(part, geom=list(part.edges), affect='EDGES', offset=edge,
                            segments=3, clamp_overlap=True)
        part.normal_update()
        for face in part.faces:
            face.smooth = shape == 'round' and abs(face.normal.z) < .999
        data = bpy.data.meshes.new(shape)
        part.to_mesh(data)
        part.free()
        data.materials.append(paint)
        meshes[key] = data
    item = obj(paint.name, meshes[key], at)
    item.rotation_euler = rot
    item.material_slots[0].link = 'OBJECT'
    item.material_slots[0].material = paint
    return item


def box(at, size, paint, edge=0, rot=(0, 0, 0)):
    return solid(('block', size, edge), at, paint, rot)


def disc(at, r, h, paint, edge=.02, count=56, up=False):
    solid(('round', (r, h, count), edge), at, paint, (0, 0, 0) if up else (pi/2, 0, 0))


def wire(points, r, paint, closed=False):
    data = bpy.data.curves.new(paint.name, 'CURVE')
    data.dimensions = '3D'
    data.bevel_depth = r
    data.bevel_resolution = 3
    data.resolution_u = 8
    path = data.splines.new('BEZIER')
    path.bezier_points.add(len(points)-1)
    path.use_cyclic_u = closed
    for p, c in zip(path.bezier_points, points):
        p.co = c
        p.handle_left_type = p.handle_right_type = 'AUTO'
    obj('Sleeve', data)
    data.materials.append(paint)


def ring(x, y, z, r, t, paint):
    wire([(x+cos(a*pi/6)*r, y, z+sin(a*pi/6)*r) for a in range(12)], t, paint, True)


def screw(x, y, z, r=.19):
    disc((x, y, z), r, .10, steel, .025, 20)
    disc((x, y-.055, z), r*.50, .015, ink, 0, 6)


def lamp(at, dest, size, energy, color):
    light = bpy.data.lights.new('Softbox', 'AREA')
    light.energy = energy
    light.color = color
    light.shape = 'DISK'
    light.size = size
    item = obj('Area', light, at)
    item.rotation_euler = (V(dest)-V(at)).to_track_quat('-Z', 'Y').to_euler()


def impeller(x, y, z, radius, gpu=False):
    # Continuous twisted camber. Backward swept tips terminate under the lip.
    disc((x, y+.69, z), radius, .13, ink)
    for i in range(-17, 18):
        v = i/18
        box((x+radius*v, y+.56, z), (.069,.1,1.98*radius*(1-v*v)**.5), fin)
    ring(x, y, z, radius, .26, graphite)
    ring(x, y-.21, z, radius, .051 if gpu else .115, steel if gpu else led)
    pts, faces = [], []
    for i in range(11 if gpu else 9):
        start = len(pts)
        for j in range(10):
            t = j/9
            for k in range(6):
                u = k/5
                a = tau*i/(11 if gpu else 9)+.21*sin(3.7*t)+(.54+.05*t)*(u-.5)
                r = radius*(.21+.74*t)
                pts.append((x+cos(a)*r, y+(u-.5)*.67-.10*sin(pi*u), z+sin(a)*r))
                if k and j:
                    p = start+j*6+k
                    faces.append((p-7,p-1,p,p-6))
    mesh = bpy.data.meshes.new('Swept blades')
    mesh.from_pydata(pts, [], faces)
    mesh.materials.append(blade if gpu else rotor)
    for p in mesh.polygons:
        p.use_smooth = True
    item = obj('Rotor', mesh)
    item.modifiers.new('Injection thickness', 'SOLIDIFY').thickness=.058
    bevel = item.modifiers.new('Rounded airfoil', 'BEVEL')
    bevel.width, bevel.segments = .024, 2
    r = radius*.27
    disc((x,y,z),r,.92,graphite,.082)
    disc((x,y-.466,z),r*.86,.10,ink,.03)
    ring(x,y-.486,z,.89*r,.033,steel)
    if gpu:
        # Processor motif printed on the production hubs, without lettering.
        k=radius/5.15
        box((x,y-.53,z),(.89*k,.015,.89*k),chip,.007)
        for i in (-1,0,1):
            for sign in (-1,1):
                box((x+i*.24*k,y-.53,z+sign*.63*k),(.15*k,.015,.16*k),ivory)
                box((x+sign*.63*k,y-.53,z+i*.24*k),(.16*k,.015,.15*k),ivory)
            box((x+i*.125*k,y-.544,z-i*.118*k),(.39*k,.016,.089*k),ink,0,(0,-.78,0))
    else:
        disc((x,y-.52,z),.70*r,.054,steel)


def inlay(at, size, edge, rot=(0,0,0)):
    # The customer's case lighting, loom and factory processor caps stay
    # independent of the player's trim, even when originally the same hue.
    strips.append(box(at, size, tint, edge, rot))


def card(fans):
    # Vertical PCIe riser and slotted rear I/O bracket on the left.
    box((-17,-13,15.4),(1.22,7.8,15.8),steel,.16)
    for i in range(12):
        box((-17,-16.92,10+i*.85),(.61,.08,.33),ink,.039)
    for i in range(2):
        box((-11+20*i,-13,8.96),(2.4,6.4,1.6),graphite,.13)
        screw(-11+20*i,-16.22,8.91)
    box((-2,-11.6,15.5),(30.3,.39,12.6),ink,.17)
    box((-2,-12.04,15.7),(30.4,.37,12.5),steel,.12)
    box((-2,-13.82,15.7),(29.72,3.2,11.21),ink,.19)
    for i in range(113):
        box((-16.6+i*.26,-13.90,15.78),(.075,3.32,11.42),fin,.013)
    for x in [-14.21,-8.9,3,8.6]:
        box((x,-12.7,21.65),(.29,1.81,.2),gold,.055)
    # Fan cutouts are recessed in the face, with a stepped turned edge.
    y, z = -16.59, 15.7
    if fans == 1:
        # Open end over the fin stack, as on the one-rotor production card.
        box((-7.83,-15.9,z),(18.57,1.01,11.68),shell,.32)
        box((12.24,-15.9,z),(1.75,1.01,11.68),shell,.22)
        for side in (-1,1):
            box((6.15,-15.9,z+side*5.39),(11.66,1.01,.9),shell,.13)
            wire([(1.45,-15.74,z+side*3.28),(10.98,-15.74,z+side*3.28)],.108,fin)
        for i in range(-8,9):
            box((6.15+i*.55,-15.96,z),(.21,.70,10.19),shell,.052,(0,.10472,0))
            box((6.15+i*.55,-16.315,z),(.055,.04,10.19),fin,.014,(0,.10472,0))
        inlay((6.15,-16.448,z+5.31),(9.62,.11,.25),.047)
    else:
        box((-2,-15.9,z),(30.23,1.01,11.68),shell,.38)
    for sign in (-1,1):
        box((-2,y+.1,z+sign*5.655),(27.83,.26,.225),steel,.065)
        if fans==3:
            # Centre rail stays outside all three blade tracks.
            box((-2,y+.028,z+sign*5.06),(6.22,.33,1.29),graphite,.099)
            for offset, length in ((7.32,8.14),(-4.52,2.48)):
                inlay((-2+sign*offset,y+.025,z+sign*5.02),(length,.25,.36),.065)
        else:
            inlay((-2+sign*2.16,y+.029,z),(.35,.235,10.78),.093)
        for side in (-1,1):
            screw(-2+side*14.26,y-.005,z+sign*4.83,.22)
        if fans==2 or (fans==1 and sign<0):
            impeller(-2+sign*8.15,y-.48,z,5.15,True)
    if fans==3:
        for i in (-1,0,1):
            impeller(-2+9.30*i,y-.48,z,5.15*.79,True)
            inlay((-2+i*.385,y-.174,z+5.06),(.19,.091,.854),.023,(0,.40,0))
    else:
        box((-2,y-.024,z),(3.87,.34,11.34),graphite,.16)
        for sign in (-1,1):
            for i in range(8):
                box((-2,y-.23,z+sign*(2.31+.41*i)),(3.15,.12,.19),blade,.037,(0,-.087,0))
        for i in (-1,0,1):
            inlay((-2+i*.595,y-.235,z),(.29,.051,1.43),.02,(0,.40,0))
    # The starter tower is powered by the slot.
    if edition == 6:
        return
    # Keyed connector and ribbon of separately sleeved PCIe power leads.
    box((7.6,-12.93,22.16),(3.8,2.4,1.85),ink,.19)
    box((7.6,-14.18,22.16),(1.24,.19,1.1),blade,.058)
    for k in range(8):
        s=(k-3.5)*.417
        wire([(7.6+s,-13,22.68),(7.68+s,-13,24.66-s*.45),(10.3+s,-12.7,25.66-s),
              (16.7,-10,24-s),(18,-2.9,21.6-s),(18,.2,21-s)],.201,
             accent if k in (2,5) else braid)
    box((7.62,-13,23.47),(3.62,.61,.39),ink,.071)


def chassis():
    box((0,1,21.15),(44,1,42.3),case,.39)
    box((-3,.03,24),(30,.47,29),pcb,.20)
    for sign in (-1,1):
        box((sign*21.6,-9.77,21.3),(1.18,22.23,42.6),case,.19)
        box((sign*21.4,-20.91,21.25),(2.3,.26,42.4),case,.095)
        for z in (2.4,39.7):
            screw(sign*21.33,-21.1,z,.33)
            disc((sign*21.39,-21.25,z),.19,.1,ink)
        box((sign*20.48,-16.7,24),(.21,.54,30),led,.099)
        box((0,-9.9,21.35+sign*20.77),(43,22.36,1.1),case,.24)
    box((0,-9.41,4.59),(41.84,20.62,7.09),case,.31)
    box((0,-19.8,7.57),(40.9,.21,.39),trim,.09)
    for row in range(3):
        for col in range(41):
            box((-16+col*.79,-19.761,4.24+row*.72),(.35,.099,.55),ink,.045,(0,-.31,0))
    # Motherboard traces, castellated heat spreaders, standoffs and full DIMMs.
    for i in range(53):
        x,z=rng.uniform(-17,10),rng.uniform(20,37)
        box((x,-.29,z),(rng.uniform(.31,2.51),.083,.064),fin)
        box((x,-.45,z),(.44,.4,.227),ink,.038)
    for i in range(8):
        disc((-10.39,-.88,24+i*1.59),.49,1.66,steel)
        disc((-10.39,-1.73,24+i*1.59),.43,.057,graphite)
    box((-14,-2.4,28.83),(5,4.64,15.31),graphite,.41)
    for i in range(9):
        box((-14,-4.81,31+i*.56),(4.97,.23,.21),fin,.041,(0,-.27,0))
    for x in [2.74,4.75,6.76,8.77]:
        box((x,-2.37,29),(1.15,4.47,13.93),ink,.19)
        box((x,-4.75,29),(1.17,.99,12.78),trim,.26)
        box((x,-5.26,29),(.44,.12,11.55),led,.054)
        for s in (-1,1):
            box((x,-3.28,29+s*6.73),(1.21,2.71,.69),ivory,.12)
    for i in range(11):
        z=27.1+i*.41
        wire([(11.35,-.24,z),(11.35,-4,z),(12.37,-5.18,z),(14.3,-5.9,z-.81),
              (16.89,.61,z-1.01)],.197,braid if i%4 else trim)
    for z in (17.6,32.31):
        box((15.98,-1.1,z),(10.21,1.41,13.83),case,.32)
        impeller(16.1,-2.71,z,5.39)
    box((-4.47,-2.86,30.01),(9.67,5.94,9.68),graphite,.64)
    if index==0:
        for i in range(27):
            box((-4.47,-5.7,25.24+.368*i),(10.44,6.05,.142),fin,.036)
        impeller(-4.47,-9.53,30.01,5.34)
    else:
        disc((-4.47,-5.98,30.01),4.51,2.9,trim,.25,72)
        ring(-4.47,-7.44,30.01,4.06,.155,led)
        disc((-4.47,-7.46,30.01),3.72,.32,ink,.13,72)
        for i in range(3):
            ring(-4.47,-7.65,30.01,1.4+.29*i,.064,led if i==1 else steel)
        for s in (-1,1):
            wire([(-8,-4,30+s),(-12,-8,30+s*1.57),(-13.3+s,-12,34+s*1.6),
                  (-9+2*s,-12,37),(-6+2*s,-11,41)],.72,braid)
            disc((-8.65,-5.01,30+s),.87,2.,steel)


def surroundings():
    box((0,-4,-1.26),(174,108,2.5),wood,.24)
    box((0,32,32),(177,1,122),wall)
    if index==0:
        # Window light and a little speckled planter on the sill.
        for i in range(4):
            box((26,30,11+i*4),(60,1.77,2),ivory,.15)
        disc((28,-16,5.71),5.1,11.4,pottery,.39,56,True)
        disc((28,-16,11.37),4.6,.33,ink,.059,44,True)
        for i in range(23):
            a=i*2.399
            r=2.23+i*.38
            pts, faces = [], []
            for j in range(16):
                t=j/15
                # The inside leaves lean up along the tower with room for the side frame.
                rho=1.18+(r-1.18)*t**1.41
                if cos(a)<0:
                    rho=min(rho,4.92)
                h=11.2+(14-.50*i)*t+3.27*sin(t*pi)
                for k in range(7):
                    side=(k-3)/3
                    breadth=(.076+1.66*sin(t*pi)**.70)
                    pts.append((28+rho*cos(a)-side*breadth*sin(a),
                                -16+rho*sin(a)+side*breadth*cos(a),
                                h+side*side*.30*breadth))
                    if j and k:
                        p=j*7+k
                        faces.append((p-8,p-1,p,p-7))
            mesh=bpy.data.meshes.new('Rosette')
            mesh.from_pydata(pts,[],faces)
            mesh.materials.append(leaf)
            for face in mesh.polygons:
                face.use_smooth=True
            obj('Tapered leaves',mesh).modifiers.new('Leaf thickness','SOLIDIFY').thickness=.085
    if index==2:
        # Muted, out-of-focus cutting bench. Pure shapes, no UI lettering.
        box((48,-5,24),(47,2,32),graphite,.64)
        box((48,-6.03,24),(45,.17,30),screen,.07)
        for i in range(7):
            for j in range(4):
                box((30.5+j*10.15+rng.random()*2,-6.18,11+i*1.42),
                    (3+rng.random()*6,.13,.99),clips[(i+j)%4],.06)
        for i in range(3):
            box((31+14*i,-6.19,28),(10,.21,7.55),clips[i],.07)


def render(edition_id, fans):
    global edition, strips, tint
    edition=edition_id
    strips=[]
    which=(0,1,2,0,1,2,0,1)[edition]
    global sc, index, rng, meshes, steel, ink, graphite, case, ivory, blade, chip, rotor
    global gold, fin, accent, shell, led, trim, braid, pcb, wall, wood, leaf, pottery, clips, screen
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc, index, rng, meshes=bpy.context.scene, which, Random(793+which), {}
    steel=mat('Turned aluminium',(.51,.55,.59),.28,.86)
    ink=mat('Carbon',(.008,.010,.015),.49,.09)
    graphite=mat('Anodized',(.044,.051,.061),.33,.46,texture=.12)
    ivory=mat('Porcelain',(.78,.80,.75),.42)
    chip=mat('Processor',(.49,.89,.117),.32,glow=.26)
    blade=mat('Satin impeller',(.057,.069,.078),.29,.28,texture=.16)
    gold=mat('Heat pipe',(.72,.37,.15),.25,.83)
    fin=mat('Nickel',(.236,.286,.30),.38,.69)
    pcb=mat('PCB',(.018,.041,.037),.41)
    braid=mat('Sleeve',(.029,.036,.049),.59,texture=.51)
    case=mat('Enclosure',[(.74,.71,.64),(.026,.032,.054),(.102,.118,.13)][which],.37,.22,texture=.11)
    shell=mat('Shroud',[(.04,.055,.062),(.036,.068,.147),(.66,.65,.59)][which],.33,.32,texture=.16)
    trim=mat('Chamfer',[(.58,.38,.19),(.19,.2,.31),(.49,.36,.28)][which],.29,.79)
    led=mat('Light pipe',[(1,.42,.14),(.045,.64,1),(.94,.67,.44)][which],.28,glow=[1.4,4,1.5][which])
    rotor=mat('Intake',[(.155,.125,.11),(.031,.094,.172),(.085,.095,.102)][which],.36,.24)
    accent=mat('Inlay',[(.373,.714,.028),(.024,.71,.94),(.91,.26,.029)][which],.29,.15,glow=.21)
    wall=mat('Plaster',[(.63,.51,.35),(.014,.008,.033),(.08,.11,.14)][which],.8)
    wood=mat('Counter',(.26,.12,.068),.55)
    leaf=mat('Leaf',(.154,.334,.064),.43)
    pottery=mat('Planter',(.68,.31,.15),.33)
    screen=mat('Display',(.009,.017,.041),.44,glow=1)
    clips=[mat('Timeline',c,.46,glow=1) for c in ((.036,.14,.63),(.42,.12,.67),(.23,.57,.42),(.48,.24,.16))]
    if edition >= 3:
        # Home theater, open overclocking rig, retail floor, Eli's hand-me-down and Nora's racer.
        colors = [((.033,.047,.045),(.47,.29,.14)), ((.31,.31,.345),(.66,.05,.02)),
                  ((.02,.025,.034),(.12,.7,.53)), ((.026,.03,.036),(.43,.8,.016)),
                  ((.12,.13,.156),(.88,.29,.01))]
        shroud, stripe = colors[edition-3]
        shell = mat('Custom finish',shroud,.3,.45,texture=.14)
        accent = mat('Trim detail',stripe,.36,.14,glow=.17)
        if edition in (3,6):
            led = mat('Dark intake',(.048,.059,.05),.33,.36)
            case = mat('Old tower',(.073,.075,.077) if edition==6 else (.53,.49,.4),.48,.25,texture=.19)
        if edition == 4:
            led = mat('Violet LEDs',(.8,.075,.83),.29,glow=3.5)
    tint = accent if fans==2 else mat('Unpainted trim',(.51,.51,.51),.33,.15,glow=.19)
    photograph=mode=='original' or (mode=='variants' and fans!=2)
    if photograph:
        surroundings()
        chassis()
    card(fans)
    aim=[(3.3,-13.7,18.9),(-2.,-15.1,19.),(4.7,-14.6,18.1)][which]
    at=[(22,-68,29.6),(-20,-60.5,15.26),(25.8,-68.7,36.8)][which]
    if edition>=3:
        at=[(12,-68,25),(-32,-58,31),(13,-67,16),(-22,-65,31),(27,-62,20)][edition-3]
        aim=[(-2,-14,19),(-4,-14,18),(1,-14,18),(-3,-14,18),(4,-14,18)][edition-3]
    cam=bpy.data.cameras.new('Phone')
    cam.lens=[38,39,38][which]
    sc.camera=obj('Customer',cam,at)
    sc.camera.rotation_euler=((V(aim)-V(at)).to_track_quat('-Z','Y').to_matrix() @
                              Matrix.Rotation([-.044,.069,-.02][which],3,'Z')).to_euler()
    cam.dof.use_dof=True
    cam.dof.focus_distance=(V((-2,-17,16))-V(at)).length
    cam.dof.aperture_fstop=2.35
    cam.dof.aperture_blades=7
    sc.unit_settings.scale_length=.01
    world=bpy.data.worlds.new('Room')
    sc.world=world
    world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.22,.25,.33,1)
    world.node_tree.nodes.get('Background').inputs['Strength'].default_value=[.54,.13,.39][which]
    lamp((-21,-39,44),aim,23,[18300,4200,17500][which],[(1,.81,.59),(.27,.47,1),(.89,.91,1)][which])
    lamp((26,-34,21),aim,16,[7200,3900,12300][which],[(.69,.82,1),(.18,.62,1),(1,.71,.48)][which])
    lamp((10,-16,39),(-3,-14,14),8,[1390,1080,590][which],[(1,.53,.21),(.08,.56,1),(1,.71,.4)][which])
    if which==1:
        lamp((-20,-26,24),(-2,-15,16),8,1850,(1,.035,.33))
        lamp((5,-19,8.9),(-2,-14,18),5,490,(.37,.08,1))
    sc.render.engine='CYCLES'
    sc.cycles.device='CPU'
    sc.cycles.max_bounces=4
    sc.cycles.samples=14
    sc.cycles.use_denoising=True
    sc.cycles.denoiser='OPENIMAGEDENOISE'
    if hasattr(sc.cycles,'denoising_use_gpu'):
        sc.cycles.denoising_use_gpu=False
    sc.render.threads_mode='FIXED'
    sc.render.threads=7
    sc.render.resolution_x=960
    sc.render.resolution_y=540
    sc.render.resolution_percentage=100
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.render.image_settings.color_depth='8'
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    output.mkdir(parents=True,exist_ok=True)
    stem = f'user{edition}x{fans}'
    if photograph:
        sc.render.filepath=str(output/(f'user{edition}.png' if mode=='original' else f'{stem}.png'))
        bpy.ops.render.render(write_still=True)
    if mode=='original':
        return
    # Render the same geometry and optics as a raw linear mask. These inlays
    # are visible on the front of the shroud and clear the rotor rims.
    for item in sc.objects:
        if item!=sc.camera and item not in strips:
            item.hide_render=True
    world.node_tree.nodes.get('Background').inputs['Strength'].default_value=0
    mask=mat('Inlay coverage',(0,0,0))
    nodes=mask.node_tree.nodes
    shader=nodes.new('ShaderNodeEmission')
    shader.inputs['Color'].default_value=(1,1,1,1)
    mask.node_tree.links.new(shader.outputs[0],nodes.get('Material Output').inputs['Surface'])
    for item in strips:
        item.material_slots[0].material=mask
    sc.cycles.use_denoising=False
    sc.cycles.max_bounces=0
    sc.cycles.samples=12
    sc.cycles.use_adaptive_sampling=False
    sc.view_settings.look='None'
    sc.view_settings.view_transform='Raw'
    sc.render.dither_intensity=0
    sc.render.filepath=str(output/f'{stem}_mask.png')
    bpy.ops.render.render(write_still=True)


for number in (list(map(int,targets)) or range(8)):
    for count in ((1,3,2) if mode!='original' else (2,)):
        render(number,count)
