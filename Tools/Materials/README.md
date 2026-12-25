# Surface production

M_Envy is the active configurable opaque material. Its two 4096 square, four-channel masks contain seven original-provider scans and an alternate metal-derived fine finish. R and G encode tangent detail. B modulates project colors with luminance, cavity and occlusion. A modulates roughness. The material computes a conservative cavity approximation. Metallic remains an instance control. UV0 follows flexible objects, world projection follows fixed surfaces. IDs 0 through 7 reference the atlas. ID 8 uses leaf geometry and a shifted U for grass, 9 fur and hair, 10 plumage and 11 skin. These are opaque approximations. The founder study separately uses a Blender skin shader.

From VectraReal with Python, NumPy and Pillow run Tools/Materials/GetScans.py once, then Tools/Materials/PackScans.py. Close game and editor first. Run python -I -B Tools/Materials/RebuildEnvy.py with a current Development Editor module. It archives the previous graph in Saved/Overhaul/Materials and restores it on failure. It reuses existing texture assets. For changed masks, reimport textures from Saved/Surface first. After the null-RHI graph save, check DX12 logs for compilation warnings and compare the actual outdoor, life and starter captures. Run Tools/Materials/AuditArt.py and its --check mode to refresh and verify inventory.

## Archived surface generations

Use /Game/Vectra/Art/M_Workshop.M_Workshop on opaque lit surfaces. Assign a dynamic instance per finish. The graph accepts regular and instanced static meshes and uses UV channel 0. For procedural geometry, supply UV0, tangents and normals. The grain runs along U. Flat colors do not require UV variation.

| Parameter | Default | Intent |
| --- | ---: | --- |
| Color | (0.42, 0.42, 0.42, 1) | Linear RGB base tint. Alpha is unused. |
| Metallic | 0 | Keep 0 for wood, plastic and paint. Use 1 for exposed metal. |
| Roughness | 0.55 | Try 0.25 for screen glass, 0.52 for finished wood or 0.8 for plaster. |
| Grain | 0 | Set 1 for pronounced wood grain. For veneer, try 0.55. |
| Detail | 0 | Set 0.3 to 1 for fine matte stipple on walls and floors. |
| Emission | 0 | Multiplies Color to light a screen or indicator. |

The single 512 x 512 linear texture packs an original wood pattern into red, stipple into green, and an unused broad variation mask into blue. Color and roughness share this sample. Grain and Detail at zero yield an even finish. When using the same dynamic material across multiple instances, every instance gets the same parameter values.

## Regeneration on Windows

The two Unreal assets ship with the project. No Python plugin is required for play. To reconstruct the assets in a clean copy, first build the editor module, then run the following in PowerShell from the Vectra directory. The generator stops if M_Workshop exists. It reuses an existing T_WorkshopMasks texture, or generates and imports the TGA when the asset is absent.

~~~powershell
$editor = Join-Path $env:USERPROFILE 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = (Resolve-Path .\Vectra.uproject).Path
$script = (Resolve-Path .\Tools\Materials\BuildWorkshop.py).Path.Replace('\','/')
$work = Join-Path $PWD 'Saved\ArtExport'
New-Item -ItemType Directory -Path "$work\User","$work\LocalDDC","$work\Log" -Force | Out-Null
& $editor $project -EnablePlugins=PythonScriptPlugin -run=PythonScript "-Script=$script" -nullrhi -unattended -nosplash -NoP4 -NoLiveCoding -NoZenAutoLaunch '-DDC=(InstalledEnginePak,Local)' "-UserDir=$work\User" "-LocalDataCachePath=$work\LocalDDC" "-abslog=$work\Log\Workshop.log"
~~~

Check for VECTRA_MATERIAL_PASS in the commandlet log. This checks the graph and saves the assets. Run the rendered workshop test separately to compile and inspect the material on the target GPU.
