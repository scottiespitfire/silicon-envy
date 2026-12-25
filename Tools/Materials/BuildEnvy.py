"""UE 5.9 PythonScript commandlet for the Realism branch physical surface material."""

from pathlib import Path

import unreal as ue


ART = "/Game/Vectra/Art"
TEX = "T_EnvyHome"
MAT = "M_Envy"
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
edit = ue.MaterialEditingLibrary


def texture(TEX):
    path = ART + "/" + TEX
    if not assets.does_asset_exist(path):
        source = Path(__file__).resolve().parents[2] / "Saved/Surface" / (TEX+".tga")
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
    if (not tex.get_editor_property("srgb") and
            tex.get_editor_property("compression_settings")==ue.TextureCompressionSettings.TC_MASKS):
        return tex
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    if not assets.save_loaded_asset(tex, False):
        raise RuntimeError("Cannot save workshop mask texture")
    return tex


def build():
    masks = texture(TEX)
    works = texture("T_EnvyWorks")
    # Replacing a rooted graph in place asserts inside UE 5.9 MaterialEditor.
    # RebuildEnvy.py archives our previous material before opening the editor.
    if assets.does_asset_exist(ART + "/" + MAT):
        raise RuntimeError("Close UE and run Tools/Materials/RebuildEnvy.py")
    mat = tools.create_asset(MAT, ART, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create M_Envy")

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

    fields = node("TextureObject", -1800, -760, texture=masks, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    args = {
        "Fields":fields,
        "Works":node("TextureObject", -1800, -980, texture=works, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS),
        "SurfaceSlot":scalar("SurfaceSlot",-1,-1800,830),
        "DetailTier":scalar("DetailTier",1,-1800,1000),
        "Moisture":scalar("Moisture",0,-1800,1190), "PositionCM":node("WorldPosition",-1800,-530),
        "UV0":node("TextureCoordinate",-1800,-325),
        "WoodAmount":scalar("Grain",0,-1800,-135),
        "PlasterAmount":scalar("Detail",0,-1800,35),
        "ClothAmount":scalar("Fabric",0,-1800,202),
        "RockAmount":scalar("Stone",0,-1800,369),
        "FixedMapping":scalar("World",0,-1800,536),
        "MetalAmount":scalar("Metallic",0,-1800,703),
    }
    code=Path(__file__).with_name("Envy.ush").read_text(encoding="utf-8")
    pins=[]
    for k in args:
        pin=ue.CustomInput()
        pin.set_editor_property("input_name",k)
        pins.append(pin)
    shade=node("Custom",-1320,-200,code=code,description="Field samples and microrelief",
               inputs=pins,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT4)
    for k,source in args.items():
        link(source,shade,k)
    def channel(ch,y):
        pick=node("ComponentMask",-890,y,r="r" in ch,g="g" in ch,b="b" in ch,a="a" in ch)
        link(shade,pick,"")
        return pick
    color=node("VectorParameter",-620,-660,parameter_name="Color",default_value=ue.LinearColor(.42,.42,.42,1.))
    emission=scalar("Emission",0,-330,-620)
    rough=scalar("Roughness",.55,-600,271)
    output(binary("Multiply",channel("b",-256),color,-290,-220),"BASE_COLOR")
    roughness=binary("Add",channel("a",168),rough,-280,150)
    floor=scalar("MinRoughness",.065,-280,350)
    output(binary("Max",roughness,floor,80,110),"ROUGHNESS")
    # A conservative cavity proxy for indirect light. Do not darken direct light twice.
    occlusion=node("Saturate",20,655)
    link(binary("Add",channel("b",598),scalar("Fill",.13,-500,730),-250,655),occlusion,"")
    output(occlusion,"AMBIENT_OCCLUSION")
    output(args["MetalAmount"],"METALLIC")
    output(binary("Multiply",color,emission,-130,-490),"EMISSIVE_COLOR")
    normal=node("DeriveNormalZ",-475,478)
    link(channel("rg",440),normal,"")
    output(normal,"NORMAL")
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
        raise RuntimeError("Cannot save M_Envy")
    ue.log("VECTRA_MATERIAL_PASS " + mat.get_path_name())


build()
