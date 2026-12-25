"""Build an original 27-inch office workstation. Run in Blender 5.3 background mode.

    blender --background --factory-startup --python-exit-code 1 --python Tools/Blender/WorkshopMonitor.py

Creates an isolated Blender library and C++ data in Saved/BlenderPreview.
Append -- --publish to update the generated Source/Vectra/MonitorGeometry.inl.
"""

import math
from pathlib import Path
import sys
import tempfile

import bmesh
import bpy
from mathutils import Vector


# Blender coordinates are authored in cm with the viewer looking along +Y.
# Material name, linear RGB, roughness, metallic.
SURFACES = (
    ("Display", (.006, .009, .011), 1., 0.),
    ("Graphite", (.035, .044, .055), .52, .08),
    ("Black", (.008, .011, .014), .68, 0.),
    ("Anodized", (.135, .157, .175), .34, .68),
    ("Keycaps", (.083, .099, .113), .54, 0.),
    ("Print", (.56, .59, .60), .64, 0.),
    ("Accent", (.012, .235, .204), .46, .08),
    ("Power", (.21, .95, .62), .4, 0.),
)
DISPLAY, CASE, BLACK, ALLOY, KEY, INK, TEAL, LED = range(len(SURFACES))


def material(spec):
    name, rgb, rough, metal = spec
    mat = bpy.data.materials.new("M_Office" + name)
    mat.diffuse_color = (*rgb, 1)
    node = mat.node_tree.nodes.get("Principled BSDF")
    node.inputs["Base Color"].default_value = (*rgb, 1)
    node.inputs["Roughness"].default_value = rough
    node.inputs["Metallic"].default_value = metal
    if name == "Power":
        node.inputs["Emission Color"].default_value = (*rgb, 1)
        node.inputs["Emission Strength"].default_value = 1.25
    if name == "Display":
        node.inputs["Specular IOR Level"].default_value = 0.0
    return mat


def panel(bm, points, tint):
    face = bm.faces.new([bm.verts.new(p) for p in points])
    face.material_index = tint


def attach(bm, part, tint):
    verts = {v: bm.verts.new(v.co) for v in part.verts}
    for face in part.faces:
        other = bm.faces.new([verts[v] for v in face.verts])
        other.material_index = tint
        other.smooth = face.smooth
    part.free()


def box(bm, center, dims, tint=CASE, bevel=0, steps=2):
    part = bmesh.new()
    verts = bmesh.ops.create_cube(part, size=1)["verts"]
    bmesh.ops.scale(part, vec=dims, verts=verts)
    if bevel:
        bmesh.ops.bevel(part, geom=list(part.edges), affect="EDGES",
                        offset=bevel, segments=steps, profile=.5, clamp_overlap=True)
    bmesh.ops.translate(part, verts=list(part.verts), vec=center)
    attach(bm, part, tint)


def cylinder(bm, start, end, radius, tint, n=20):
    part = bmesh.new()
    a, b = Vector(start), Vector(end)
    bmesh.ops.create_cone(part, cap_ends=True, cap_tris=False, segments=n,
                          radius1=radius, radius2=radius, depth=(b-a).length)
    turn = Vector((0, 0, 1)).rotation_difference(b-a)
    for v in part.verts:
        v.co = turn @ v.co + (a+b)*.5
    attach(bm, part, tint)


def shell(bm, rings, tint, smooth=False):
    # Counterclockwise rings as seen from above, from base to top.
    part = bmesh.new()
    last = None
    for points in rings:
        row = [part.verts.new(p) for p in points]
        if last is None:
            part.faces.new(list(reversed(row)))
        else:
            for i in range(len(row)):
                f = part.faces.new([last[i-1], last[i], row[i], row[i-1]])
                f.smooth = smooth
        last = row
    part.faces.new(last)
    bmesh.ops.recalc_face_normals(part, faces=list(part.faces))
    attach(bm, part, tint)


def wire(bm, points, radius=.16):
    # Corner cutting plus parallel transport keeps chord spacing and roll smooth.
    path = list(map(Vector, points))
    for _ in range(2):
        path = [path[0]] + [a.lerp(b, t) for a, b in zip(path, path[1:])
                            for t in (.25, .75)] + [path[-1]]
    rings, axis = [], Vector((1, 0, 0))
    for i, p in enumerate(path):
        tangent = (path[min(i+1, len(path)-1)]-path[max(0, i-1)]).normalized()
        normal = tangent.cross(axis).normalized()
        axis = normal.cross(tangent).normalized()
        rings.append([p + radius*(math.cos(t)*axis + math.sin(t)*normal)
                      for t in (i*math.tau/8 for i in range(8))])
    shell(bm, rings, BLACK, True)


def display(bm):
    panel(bm, [(-44, 20, 94.125), (16, 20, 94.125),
               (16, 20, 127.875), (-44, 20, 127.875)], DISPLAY)


def monitor(bm):
    # Recessed glass, outer shell and the quiet strip below the active area.
    box(bm, (-14, 21.17, 110.35), (61.92, 2.25, 36.91), CASE, .42, 4)
    box(bm, (-14, 22.40, 110.38), (61.2, .48, 36.16), BLACK, .2)
    box(bm, (-14, 22.65, 110.45), (60.95, .55, 35.78), CASE, .24)
    box(bm, (-14, 23.67, 109), (36.4, 2.12, 24), CASE, .98, 3)
    box(bm, (-14, 20.033, 111), (60.83, .048, 34.65), BLACK)
    for side in (-1, 1):
        box(bm, (-14+side*30.53, 20.022, 111), (.74, .48, 35.10), CASE, .11)
        box(bm, (-14+side*30.20, 19.988, 111), (.08, .13, 34.15), BLACK)
    box(bm, (-14, 20.021, 128.437), (61.50, .46, .69), CASE, .13)
    box(bm, (-14, 20.007, 93.005), (61.68, .61, 1.92), CASE, .20, 3)
    box(bm, (-14, 19.704, 93.842), (61.04, .052, .074), ALLOY)
    # Debossed controls and a recessed LED along the right side.
    for i in range(5):
        x = 9.3+i*1.34
        box(bm, (x, 20.28, 91.913), (.92, .61, .24), BLACK, .09)
        box(bm, (x, 19.692, 92.59), (.38, .04, .073), ALLOY)
    box(bm, (14.65, 19.684, 92.97), (.74, .065, .25), BLACK, .03)
    box(bm, (14.65, 19.643, 92.97), (.48, .047, .13), LED, .02)
    # Original three-bar workshop mark.
    for i, h in enumerate((.32, .56, .82)):
        box(bm, (-14.38+i*.38, 19.681, 92.49+h*.5), (.22, .065, h), ALLOY)
    for i in range(62):
        x = -40.87 + i*.88
        box(bm, (x, 22.366, 128.54), (.37, .62, .07), BLACK)
        box(bm, (x, 22.928, 125.68), (.37, .045, 1.28), BLACK)
    for x in (-29., 1.):
        for z in (99.2, 118.8):
            cylinder(bm, (x, 24.71, z), (x, 24.83, z), .34, BLACK, 12)
            box(bm, (x, 24.84, z), (.36, .045, .083), ALLOY)


def stand(bm):
    box(bm, (-14, 24, 75.28), (23.8, 16.5, .56), BLACK, .23)
    box(bm, (-14, 24, 75.87), (24.2, 17.2, .88), CASE, .39, 3)
    box(bm, (-14, 24, 76.295), (23.39, 16.33, .14), ALLOY, .065)
    box(bm, (-14, 24, 76.398), (23.18, 16.1, .14), CASE, .065)
    box(bm, (-14, 26.4, 76.63), (8.24, 6.8, .37), BLACK, .18)
    box(bm, (-14, 26.55, 86.09), (6.73, 4.76, 18.84), CASE, .56, 3)
    box(bm, (-14, 24.18, 85.83), (4.64, .32, 17.92), ALLOY, .14)
    box(bm, (-14, 26.78, 101.14), (5.74, 3.68, 14.45), ALLOY, .4)
    box(bm, (-14, 26.31, 107.09), (9.56, 3.36, 7.06), BLACK, .6)
    cylinder(bm, (-20, 26.41, 107.28), (-8, 26.41, 107.28), 2.11, CASE, 32)
    for s in (-1, 1):
        x = -14+6*s
        cylinder(bm, (x, 26.41, 107.28), (x+.23*s, 26.41, 107.28), 1.56, ALLOY)
        cylinder(bm, (x+.23*s, 26.41, 107.28), (x+.31*s, 26.41, 107.28), .79, BLACK)
    box(bm, (-6.57, 24.52, 97.31), (2.6, 1.32, 3.78), BLACK, .21)
    wire(bm, [(-6.57, 24.52, 96), (-6.57, 24.52, 94.3), (-5, 25.8, 87),
              (-5.7, 30.9, 81), (-4.9, 33.16, 75.31), (-.3, 35, 75.31),
              (3.3, 36, 75.31)], .26)
    cylinder(bm, (4, 36, 75), (4, 36, 75.37), 2.44, BLACK, 32)
    cylinder(bm, (4, 36, 75.36), (4, 36, 75.42), 1.97, CASE, 32)
    box(bm, (3.39, 36, 75.43), (1.69, 1.78, .13), BLACK, .06)


# Original square key legends. The 3x5 masks are merged horizontally per row.
FONT = dict(zip("1234567890QWERTYUIOPASDFGHJKLZXCVBNM", (
    "26227", "71747", "71717", "55711", "74717", "74757", "71222", "75757", "75717", "75557",
    "75573", "55575", "74747", "65655", "72222", "55222", "55557", "72227", "25552", "65644",
    "25755", "34716", "65556", "74744", "74357", "55755", "11152", "55655", "44447",
    "71247", "55255", "34443", "55552", "65656", "65555", "57555")))


def keyboard(bm):
    box(bm, (-14, -14, 75.31), (34.44, 13.57, .62), BLACK, .28)
    box(bm, (-14, -14, 75.97), (34.81, 13.76, .92), CASE, .41, 3)
    box(bm, (-14, -14.17, 76.423), (34.02, 12.81, .13), BLACK, .06)
    for i in range(3):
        box(bm, (-.35+.67*i, -7.45, 76.437), (.38, .14, .05), LED if i==0 else BLACK)

    def key(x, y, w, tint, char=""):
        def ring(d, z):
            a, b, r = w*.5-d, .872-d, .115
            return [(x+u, y+v, z) for u, v in
                    ((-a+r, -b), (a-r, -b), (a, -b+r), (a, b-r),
                     (a-r, b), (-a+r, b), (-a, b-r), (-a, -b+r))]
        shell(bm, [ring(0, 76.45), ring(.122, 77.244), ring(.202, 77.33)], tint)
        if char:
            for r, mask in enumerate(FONT[char]):
                bits = f"{int(mask):03b}0"
                start = None
                for c, bit in enumerate(bits):
                    if bit == "1" and start is None:
                        start = c
                    if bit == "0" and start is not None:
                        left, right = x-.48+.097*start, x-.48+.097*c
                        top = y+.462-.098*r
                        panel(bm, [(left, top-.099, 77.347), (right, top-.099, 77.347),
                                   (right, top, 77.347), (left, top, 77.347)], INK)
                        start = None
        elif w < 5:
            box(bm, (x-.22, y+.22, 77.345), (.53, .097, .034), INK)

    for r, (widths, group) in enumerate((
            ([1]*17, ""), ([1]*13+[2, 1, 1], "1234567890"),
            ([1.5]+[1]*12+[1.5, 1, 1], "QWERTYUIOP"),
            ([1.75]+[1]*11+[2.25, 1, 1], "ASDFGHJKL"),
            ([2.25]+[1]*10+[1.75, 1, 1, 1], "ZXCVBNM"),
            ([1.25]*3+[6.25]+[1]*7, ""))):
        left = -14 - 17*.98
        for i, units in enumerate(widths):
            j = i-1
            char = group[j] if 0 <= j < len(group) else ""
            tint = TEAL if (r, i) in ((0, 0), (3, 12)) else KEY if char else CASE
            key(left+.98*units, -9.05-r*1.984-(.28 if r else 0), units*1.96-.15, tint, char)
            left += 1.96*units
    wire(bm, [(-14,-7.37,75.8), (-14,-5.3,75.42), (-11,-2,75.17),
              (-4,3.8,75.17), (-.2,11.5,75.17), (.83,18,75.17),
              (.44,30,75.17), (2.38,34.12,75.24), (3.25,35.4,75.43)])


def mouse(bm):
    def ring(z, a, b, offset):
        points = []
        for i in range(28):
            t = math.tau*i/28
            c, s = math.cos(t), math.sin(t)
            points.append((17+a*math.copysign(abs(c)**.80, c)*(1-.08*s),
                           -14+offset+b*math.copysign(abs(s)**.86, s), z))
        return points
    shell(bm, [ring(75, 2.82, 5.1, 0), ring(75.46, 3.23, 5.56, 0),
               ring(76.6, 3.19, 5.5, 0)], BLACK, True)
    shell(bm, [ring(76.54, 3.23, 5.54, 0), ring(77.25, 3.26, 5.49, -.04),
               ring(77.98, 3.03, 4.98, -.24), ring(78.51, 2.61, 4.02, -.68),
               ring(78.95, 1.72, 2.41, -1.11), ring(79.04, .91, 1.23, -1.2)], CASE, True)
    cylinder(bm, (16.54, -11.55, 78.13), (17.46, -11.55, 78.13), 1.05, BLACK, 24)
    cylinder(bm, (16.88, -11.55, 78.13), (17.12, -11.55, 78.13), 1.077, ALLOY, 24)
    box(bm, (17, -14.06, 78.99), (.65, .97, .22), BLACK, .094)
    box(bm, (17, -14.06, 79.09), (.35, .09, .047), TEAL)
    wire(bm, [(17, -9, 76.34), (17, -7.3, 75.94), (16.86, -5.1, 75.17),
              (15.3, -.3, 75.17), (8.4, 7.4, 75.17), (5.5, 13.83, 75.17),
              (5.9, 29.44, 75.17), (4.7, 33.7, 75.24), (3.83, 35.67, 75.44)])


def make_asset(scene, model, materials):
    bm = bmesh.new()
    model(bm)
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bmesh.ops.scale(bm, vec=(.01,)*3, verts=list(bm.verts))
    name = "Office_" + model.__name__
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for mat in materials:
        mesh.materials.append(mat)
    mesh.update()
    if mesh.validate():
        raise ValueError(f"Invalid {name}")
    uv = mesh.uv_layers.new(name="UV0")
    for f in mesh.polygons:
        a = max(range(3), key=lambda axis: abs(f.normal[axis]))
        for i in f.loop_indices:
            x, y, z = mesh.vertices[mesh.loops[i].vertex_index].co
            if f.material_index == DISPLAY:
                assert abs(y-.2)<1e-5 and f.normal.y<-.999
                coords = ((x+.44)/.60, (z-.94125)/.3375)
            else:
                coords = ((y,z), (x,z), (x,y))[a]
            uv.data[i].uv = coords
    scene.collection.objects.link(bpy.data.objects.new(name, mesh))
    return mesh


def pack(meshes):
    vertices, lookup = [], {}
    indices = [[] for _ in SURFACES]
    for mesh in meshes:
        uv = mesh.uv_layers[0].data
        for f in mesh.polygons:
            tri = []
            for i in f.loop_indices:
                x,y,z = mesh.vertices[mesh.loops[i].vertex_index].co
                nx,ny,nz = mesh.corner_normals[i].vector
                u,v = uv[i].uv
                # Mirror X/Y to Unreal, keeping the index order for clockwise fronts.
                data = tuple(round(q, 4) for q in (y*100,x*100,z*100,ny,nx,nz,u,1-v))
                if data not in lookup:
                    lookup[data] = len(vertices)
                    vertices.append(data)
                tri.append(lookup[data])
            points = [Vector(vertices[j][:3]) for j in tri]
            normal = (points[1]-points[0]).cross(points[2]-points[0]).normalized()
            normals = [Vector(vertices[j][3:6]) for j in tri]
            assert all(.999 < n.length < 1.001 for n in normals)
            if normal.dot(sum(normals, Vector((0, 0, 0)))) >= 0:
                raise ValueError(f"Unexpected winding in {mesh.name} at {points}")
            indices[f.material_index].extend(tri)
    assert len(indices[0]) == 6
    assert {vertices[i] for i in indices[0]} == {
        (20, -44+60*u, 127.875-33.75*v, -1, 0, 0, u, v)
        for u in (0,1) for v in (0,1)}
    assert min(v[2] for v in vertices)==75
    print("Vertices:", len(vertices), "Triangles:", sum(map(len, indices))//3)
    return vertices, indices


def floats(row):
    def fmt(n):
        if n == int(n):
            return str(int(n))
        return f"{n:.5f}".rstrip("0") + "f"
    return ",".join(fmt(n) for n in row)


HEADER = "// Generated from Tools/Blender/WorkshopMonitor.py. Office-local centimeters."


def encode(vertices, sections):
    data = [HEADER, "namespace VectraMonitor", "{",
            "struct FVertex { float X,Y,Z,NX,NY,NZ,U,V; };",
            "struct FSection { int First, Count; float R,G,B,Roughness,Metallic; };",
            "static constexpr FVertex Vertices[] = {"]
    data.extend("{"+floats(v)+"}," for v in vertices)
    data.extend(["};", "static constexpr int Indices[] = {"])
    for section in sections:
        for i in range(0, len(section), 24):
            data.append(",".join(map(str, section[i:i+24])) + ",")
    data.extend(["};", "static constexpr FSection Sections[] = {"])
    start = 0
    for section, (name, rgb, rough, metal) in zip(sections, SURFACES):
        data.append("{"+floats([start, len(section), *rgb, rough, metal])+"}, // "+name)
        start += len(section)
    data.extend(["};", "}", ""])
    return "\n".join(data)


def main():
    if not bpy.app.background or bpy.data.filepath:
        raise RuntimeError("Use background factory startup without a user file")
    root = Path(__file__).resolve().parents[2]
    saved = root / "Saved" / "BlenderPreview"
    saved.mkdir(exist_ok=True, parents=True)
    scene = bpy.data.scenes.new("WorkshopMonitor")
    scene.unit_settings.system = "METRIC"
    materials = list(map(material, SURFACES))
    meshes = [make_asset(scene, m, materials) for m in (display, monitor, stand, keyboard, mouse)]
    scene.view_layers[0].update()
    text = encode(*pack(meshes))
    if len(text) >= 5_000_000:
        raise ValueError("Mesh exceeds the export budget")
    out = Path(tempfile.mkdtemp(prefix="Monitor-", dir=saved))
    bpy.data.libraries.write(str(out / "WorkshopMonitor.blend"), {scene}, compress=True)
    target = out / "MonitorGeometry.inl"
    target.write_text(text, encoding="ascii", newline="\n")
    if "--" in sys.argv and "--publish" in sys.argv[sys.argv.index("--")+1:]:
        dest = root / "Source" / "Vectra" / target.name
        if dest.exists() and not dest.read_text(encoding="ascii").startswith(HEADER):
            raise ValueError("Destination contains another asset")
        dest.write_bytes(target.read_bytes())
    print("PASS - verified workstation:", out, len(text), "bytes")


if __name__ == "__main__":
    main()
