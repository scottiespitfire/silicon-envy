"""UE 5.9 PythonScript commandlet for the original workshop surface material."""

import math
from pathlib import Path
import random
import struct

import unreal as ue


ART = "/Game/Vectra/Art"
TEX = "T_WorkshopMasks"
MAT = "M_Workshop"
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
edit = ue.MaterialEditingLibrary


def bake_masks(source, side=512):
    # Periodic coordinates prevent seams between adjacent tiles. R stores grain,
    # G stores matte stipple and B stores low-frequency finish variation.
    rng = random.Random(721)
    image = bytearray(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, side, side, 24, 32))
    sin, cos = math.sin, math.cos

    def pack(x):
        return max(0, min(255, round(128 + x)))

    for j in range(side):
        y = math.tau * j / side
        for i in range(side):
            x = math.tau * i / side
            wave = y + 0.047 * sin(x + 2*y) + 0.011 * cos(3*x - 12*y) + 0.005 * sin(7*x + 15*y)
            rings = 27 * wave + 2.6 * sin(5*wave) + 0.6 * cos(14*wave + x)
            pores = rng.gauss(0., 1.)
            grain = 33 * sin(rings) - 44 * max(0., cos(2*rings))**8
            grain += 19 * sin(89*wave + sin(2*x)) + 11 * sin(157*wave) + pores * 7
            broad = 19 * sin(7*x + cos(3*y)) * cos(11*y - sin(5*x)) + 12 * sin(13*x + 6*y)
            image.extend((pack(broad), pack(pores * 39 + broad), pack(grain)))
    source.write_bytes(image)


def texture():
    path = ART + "/" + TEX
    if not assets.does_asset_exist(path):
        source = Path(__file__).resolve().with_name(TEX + ".tga")
        bake_masks(source)
        task = ue.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", ART)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", False)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not isinstance(tex, ue.Texture2D):
        raise RuntimeError("Workshop mask import failed")
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    if not assets.save_loaded_asset(tex, False):
        raise RuntimeError("Cannot save workshop mask texture")
    return tex


def build():
    if assets.does_asset_exist(ART + "/" + MAT):
        raise RuntimeError("M_Workshop already exists. Move it aside before regenerating.")
    masks = texture()
    mat = tools.create_asset(MAT, ART, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create M_Workshop")

    def node(kind, x, y, **props):
        expr = edit.create_material_expression(mat, getattr(ue, "MaterialExpression" + kind), x, y)
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def scalar(name, default, x, y):
        return node("ScalarParameter", x, y, parameter_name=name, default_value=default)

    def link(source, dest, pin, channel=""):
        if not edit.connect_material_expressions(source, channel, dest, pin):
            raise RuntimeError(f"Cannot connect {channel!r} to {pin}: {dest}")

    def binary(kind, a, b, x, y):
        op = node(kind, x, y)
        link(a, op, "A")
        link(b, op, "B")
        return op

    def output(expr, name):
        if not edit.connect_material_property(expr, "", getattr(ue.MaterialProperty, "MP_" + name)):
            raise RuntimeError("Unconnected material property " + name)

    # UV0 is mesh-local, so carried and rotating pieces keep their finish.
    tex = node("TextureSample", -1800, -220, texture=masks, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    grain = scalar("Grain", 0.0, -1770, -480)
    detail = scalar("Detail", 0.0, -1770, 160)
    color = node("VectorParameter", -650, -510, parameter_name="Color",
                 default_value=ue.LinearColor(0.42, 0.42, 0.42, 1.0))
    rough = scalar("Roughness", 0.55, -660, 265)
    metal = scalar("Metallic", 0.0, -300, 65)
    emission = scalar("Emission", 0.0, -620, 650)

    def weighted(channel, weight, strength, y):
        center = node("Subtract", -1470, y, const_b=0.5)
        link(tex, center, "A", channel)
        scaled = node("Multiply", -1270, y, const_b=strength)
        link(center, scaled, "A")
        return binary("Multiply", scaled, weight, -1080, y)

    pattern = binary("Add", weighted("R", grain, 1.15, -290),
                     weighted("G", detail, 0.38, 25), -880, -100)
    tint = node("Add", -640, -130, const_b=1.0)
    link(pattern, tint, "A")
    output(binary("Multiply", tint, color, -320, -220), "BASE_COLOR")
    finish = node("Multiply", -640, 70, const_b=-0.32)
    link(pattern, finish, "A")
    output(binary("Add", finish, rough, -310, 305), "ROUGHNESS")
    output(metal, "METALLIC")
    output(binary("Multiply", color, emission, -315, 610), "EMISSIVE_COLOR")
    usage = ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
    edit.set_base_material_usage(mat, usage, True)
    if not edit.has_material_usage(mat, usage):
        raise RuntimeError("Instanced static mesh usage was not applied")
    # SetBaseMaterialUsage refreshes the edited graph with or without an RHI.
    # The explicit shader compile can only run when a renderer is available.
    if "-nullrhi" not in ue.SystemLibrary.get_command_line().lower():
        errors = edit.recompile_material(mat)
        if errors:
            raise RuntimeError(str(errors))
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Cannot save M_Workshop")
    ue.log("VECTRA_MATERIAL_PASS " + mat.get_path_name())


build()
