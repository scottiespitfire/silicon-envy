"""Generate the sealed Bay Parts carton in an isolated, headless Blender session."""

from pathlib import Path
import tempfile

import bmesh
import bpy


NAME = "SM_PrototypeCarton"
SIZE_CM = (45.98, 32.16, 32.39)
KRAFT = (0.46, 0.251, 0.107, 1)
TAPE = (0.77, 0.521, 0.246, 1)
PAPER = (0.81, 0.79, 0.70, 1)
INK = (0.012, 0.017, 0.022, 1)
TEAL = (0.017, 0.19, 0.16, 1)


def surface(name, roughness):
    mat = bpy.data.materials.new(name)
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    color = tree.nodes.new("ShaderNodeVertexColor")
    color.layer_name = "Col"
    tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = roughness
    return mat


def build():
    # Author in cm, then bake meters into the mesh. Leave object scale at one.
    bm = bmesh.new()
    layer = bm.loops.layers.float_color.new("Col")

    def paint(faces, color):
        for face in faces:
            face.material_index = int(color == TAPE)
            for loop in face.loops:
                loop[layer] = color

    def block(center, size, finish, radius=0):
        part = bmesh.new()
        try:
            verts = bmesh.ops.create_cube(part, size=1)["verts"]
            bmesh.ops.scale(part, vec=size, verts=verts)
            if radius:
                bmesh.ops.bevel(part, geom=list(part.edges), offset=radius,
                                segments=2, affect="EDGES", profile=0.5)
            bmesh.ops.translate(part, vec=center, verts=list(part.verts))
            copied = {v: bm.verts.new(v.co) for v in part.verts}
            paint((bm.faces.new([copied[v] for v in f.verts]) for f in part.faces), finish)
        finally:
            part.free()

    def mark(top, points, color=INK, depth=16.19):
        # Thin one-sided ink. The front label faces Blender -Y.
        coords = [(x, y, 32.39) if top else (x, -depth, y) for x, y in points]
        paint([bm.faces.new([bm.verts.new(v) for v in coords])], color)

    def stripe(top, x, y, w, h, color=INK, depth=16.19):
        mark(top, [(x, y), (x+w, y), (x+w, y+h), (x, y+h)], color, depth)

    block((0, 0, 15.64), (45.6, 31.6, 31.28), KRAFT, 0.27)
    for s in (-1, 1):
        block((0, s*7.98, 31.63), (45.6, 15.62, 0.7), KRAFT, 0.15)
        block((s*22.83, 0, 27.88), (0.32, 5, 8.4), TAPE, 0.07)
        block((s*18, 0, 32.04), (3, 31.7, 0.16), TAPE, 0.05)
        for end in (-1, 1):
            block((s*18, end*15.85, 26.58), (3, 0.24, 11), TAPE, 0.06)
    block((0, 0, 32.15), (45.8, 5, 0.14), TAPE, 0.05)
    block((3, -9, 32.07), (18, 10, 0.22), PAPER, 0.07)
    block((3, -15.85, 18.08), (19, 0.30, 13), PAPER, 0.07)

    for top in (False, True):
        # Matching route marks and a fictional barcode on the two labels.
        y = -12.8 if top else 13.0
        h = 4 if top else 5.1
        for i in range(20):
            stripe(top, -4+i*0.72, y, (0.52, 0.25, 0.36)[i % 3], h)
        stripe(top, -4, y+h+1, 4.3, 2.2, TEAL)
        stripe(top, 1.5, y+h+1, 7.5, 0.58)
        stripe(top, 1.5, y+h+2.5, 8.6, 0.58)
    for x in (-13.6, -9.4):
        stripe(False, x-0.44, 14, 0.88, 5.2, depth=15.92)
        mark(False, [(x-1.8, 19.2), (x+1.8, 19.2), (x, 21.6)], depth=15.92)
    stripe(False, -15, 12.4, 7, 0.64, depth=15.92)

    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bmesh.ops.scale(bm, vec=(0.01,)*3, verts=list(bm.verts))
    mesh = bpy.data.meshes.new(NAME)
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(surface("M_CartonMatte", 0.82))
    mesh.materials.append(surface("M_CartonTape", 0.38))
    mesh.update()
    if mesh.validate():
        raise ValueError("Unexpected invalid geometry")
    return bpy.data.objects.new(NAME, mesh)


def verify(obj):
    corners = [obj.matrix_world @ v.co for v in obj.data.vertices]
    low = [min(v[i] for v in corners) for i in range(3)]
    size = [(max(v[i] for v in corners)-low[i])*100 for i in range(3)]
    if max(abs(a-b) for a, b in zip(size, SIZE_CM)) > 0.025 or abs(low[2]) > 0.0001:
        raise ValueError(f"Check scale or pivot: {size} cm, floor {low[2]} m")
    if len(obj.data.materials) != 2 or not obj.data.color_attributes:
        raise ValueError("Missing material slots or vertex colors")
    swatches = {tuple(round(x, 2) for x in c.color[:3])
                for c in obj.data.color_attributes[0].data}
    for tint in (KRAFT, TAPE, PAPER, INK, TEAL):
        if not any(max(abs(a-b) for a, b in zip(tint, c)) < 0.02 for c in swatches):
            raise ValueError(f"Missing color {tint} in {swatches}")
    print("Carton:", [round(d, 3) for d in size], "cm,", len(obj.data.polygons), "faces")


def main():
    if not bpy.app.background or bpy.data.filepath:
        raise RuntimeError("Run headless with --factory-startup, without a user file.")
    root = Path(__file__).resolve().parents[2] / "Saved" / "BlenderPreview"
    root.mkdir(exist_ok=True, parents=True)
    out = Path(tempfile.mkdtemp(prefix="Carton-", dir=root))
    scene = bpy.data.scenes.new("PrototypeCarton")
    scene.unit_settings.system = "METRIC"
    obj = build()
    scene.collection.objects.link(obj)
    scene.view_layers[0].update()
    verify(obj)
    bpy.data.libraries.write(str(out / (NAME + ".blend")), {scene}, compress=True)
    fbx = str(out / (NAME + ".fbx"))
    with bpy.context.temp_override(scene=scene, view_layer=scene.view_layers[0]):
        result = bpy.ops.export_scene.fbx(
            filepath=fbx, object_types={"MESH"}, bake_anim=False,
            apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
            axis_forward="-Y", axis_up="Z", colors_type="SRGB")
    if result != {"FINISHED"}:
        raise RuntimeError("FBX export failed")
    check = bpy.data.scenes.new("RoundTrip")
    with bpy.context.temp_override(scene=check, view_layer=check.view_layers[0]):
        bpy.ops.wm.fbx_import(filepath=fbx, use_anim=False)
        check.view_layers[0].update()
        imported, = check.objects
        verify(imported)
    print("PASS - carton FBX round trip:", out)


if __name__ == "__main__":
    main()
