"""Build a deterministic local inventory. No Unreal, network or external packages."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Design/LocalOnly/ArtInventory.csv"
FIELDS = ("Path", "Bytes", "SHA256", "Class", "Use", "Origin", "Rights", "Credit",
          "Distribution", "Evidence", "Bindings", "Materials", "Parameters", "Refs")


def table(name):
    with (ROOT / "Design" / name).open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def files():
    for directory in ("Source", "Content", "Tools/Blender", "Tools/Materials",
                      "Saved/Surface", "Saved/Overhaul/Sources"):
        for path in (ROOT / directory).rglob("*"):
            if path.is_file() and "__pycache__" not in path.parts:
                yield path
    for directory in ("Saved/Overhaul/Characters", "Design/ArtDirection"):
        for path in (ROOT / directory).glob("*"):
            if path.suffix.lower() in {".blend", ".png", ".fbx", ".glb"}:
                yield path
    for name in ("Build/Windows/Application.ico", "Config/DefaultGame.ini",
                 "Config/DefaultEngine.ini", "Design/SurfaceAssets.csv", "Design/AudioAssets.csv"):
        yield ROOT / name


def inspect_source(path):
    """Index executable-looking sites with 1-based locations for manual review."""
    bindings, materials, parameters, refs = [], [], set(), set()
    source = path.read_text(encoding="utf-8-sig")
    for n, raw in enumerate(source.splitlines(), 1):
        line = raw.split("//", 1)[0]
        for match in re.finditer(r"(?:UMaterialInstanceDynamic::Create|FDye::Create|SetMaterial|CreateDynamicMaterialInstance|\w+\.Install)\s*\(([^;]*)", line):
            bindings.append(f"{n} " + " ".join(match[0].split()))
        if any(token in line for token in ("SetMaterial(", "UMaterialInstanceDynamic::Create(", "FDye::Create(", ".Install(")):
            if "CloudMat" in line:
                materials.append("Cloud instance")
            elif "Glass,Pane" in line or "0,Film" in line:
                materials.append("Unlit translucent")
            elif "Mist" in line:
                materials.append("M_Envy or unlit translucent")
            else:
                materials.append("M_Envy via project surface or forwarded slot")
        parameters.update(re.findall(r'Set(?:Scalar|Vector|Texture)ParameterValue\s*\(\s*TEXT\("(\w+)"', line))
        refs.update(re.findall(r'/(?:Game|Engine)/[\w./]+', line))
        refs.update(re.findall(r'"([^"]+\.(?:ttf|pcm|blend|inl))"', line))
        refs.update(re.findall(r'"(SE-03-[\w-]+\.png)"', line))
        if path.name == "VectraLab.cpp" and "Surface" in line and ("Setup(" in line or "Vectra::" in line):
            bindings.append(f"{n} " + line.strip().rstrip(";"))
    return [" | ".join(bindings), " | ".join(sorted(set(materials))),
            " | ".join(sorted(parameters)), " | ".join(sorted(refs))]


def describe(path, sha, surfaces, banks):
    name, stem = path.name, path.stem
    key = path.relative_to(ROOT).as_posix()
    studio = ("Silicon Envy", "Project work", "Internal record", "Project use", key)
    scans = ("Poly Haven and ambientCG", "CC0 1.0 scans and project processing",
             "No source credit required", "Commercial use and redistribution of scans",
             "Design/SurfaceAssets.csv | Tools/Materials/PackScans.py")
    if key == "Content/JulesBehavior/GarageDuty54.uasset":
        graph = path.read_bytes()
        required = (b"/Game/JulesBehavior/GarageDuty54", b"/Script/StateTreeModule",
                    b"/Script/Vectra.GarageSchema54", b"GarageTask54",
                    b"Garage.Staff.Available", b"Garage.Staff.Production",
                    b"Garage.Staff.Break", b"Garage.Staff.Review")
        if any(marker not in graph for marker in required):
            raise ValueError("Review Sam's garage StateTree against GarageDuty54::Bake")
        return ("StateTree", "Garage technician duties", *studio[:-1],
                "Source/Vectra/EmployeeDuty54.cpp | GarageDuty54::Bake")
    if key == "Content/JulesBehavior/Call.uasset":
        graph = path.read_bytes()
        required = (b"/Game/JulesBehavior/Call", b"/Script/StateTreeModule",
                    b"JulesCallSchema", b"JulesMicPosture",
                    b"NightDrive.Call.Listen", b"NightDrive.Call.Reply")
        if any(marker not in graph for marker in required):
            raise ValueError("Review the Jules StateTree against AuthorJulesTree")
        return ("StateTree", "Night Drive studio microphone", *studio[:-1],
                "Source/Vectra/JulesBehavior.cpp | AuthorJulesTree")
    if key == "Content/Founders/Sam50.sev":
        return ("Character mesh", "Sam at Garage 03", "Silicon Envy", "Project work", "Internal record", "Project use", "Tools/Blender/Sam50.py | Tools/Blender/VisitCast.py")
    if key.startswith("Content/Founders/") and path.suffix == ".sev":
        return ("Character mesh", "Remote workshop founder", "Silicon Envy", "Project work", "Internal record", "Project use", "Tools/Blender/VisitCast.py | Tools/Blender/Founders.py")
    if key.startswith("Source/"):
        category = "Project source"
        if "Playback" in name or "Check" in name:
            category = "Test source"
        if name in ("MonitorGeometry.inl", "GPUHardware.h", "ESDTray.h", "BenchToolMeshes.h", "WorkshopShapes.h", "InteriorJoinery.h"):
            category = "Model source"
        return (category, "Inspect indexed sites and references", *studio)
    if key.startswith("Saved/Overhaul/Sources/"):
        for item in surfaces:
            src = item["Source"]
            if stem == src or stem.startswith(src + "_"):
                if path.suffix == ".json":
                    return ("Source metadata", "Local evidence", item["Origin"], "Metadata",
                            "Retain locally", "Excluded from game", "Tools/Materials/GetScans.py")
                tiles = ", ".join(s["Tile"] for s in surfaces if s["Source"] == src)
                return ("Scan input", "Local input for slots " + tiles,
                        item["Artist"] + " | " + item["Origin"], item["License"], item["Attribution"],
                        item["Reuse"], "Design/SurfaceAssets.csv | Tools/Materials/GetScans.py")
    if key.startswith("Saved/Surface/"):
        return ("Atlas input", "Local import source", *(scans if stem.startswith("T_Envy") else studio))
    if key.startswith("Saved/Overhaul/Characters/"):
        return ("Character study", "Local Blender work outside Content", *studio)
    if key.startswith("Design/ArtDirection/"):
        return ("Concept", "Art direction reference", "Original project references", "Reference only",
                "Keep provenance", "Internal reference", "Design/ArtDirection/Direction.md")
    if key.startswith(("Tools/", "Config/", "Design/")):
        usage = "Authoring or reference"
        if name == "BenchToolGeometry.inl":
            usage = "Blender tool meshes included by BenchProps.inl"
        if name in ("BenchTools.py", "BenchTools.blend"):
            usage = "Workbench hand tools and material sections"
        if name == "FanGeometry.inl":
            usage = "Included by WorkshopMonitor.cpp"
        if name == "Sam50.py":
            usage = "Blender generator for Garage 03 technician"
        if name in ("Founders.py", "FounderPortrait.py", "PrototypeCarton.py"):
            usage = "Study only"
        return ("Production file", usage, *studio)
    if name == ".gitkeep":
        return ("Placeholder", "No art", *studio)
    if key in {f"Content/Identity/Customers/user{i}{suffix}.png" for i in range(8)
               for suffix in ("", "x1", "x3", "x1_mask", "x2_mask", "x3_mask")}:
        return ("Customer setup illustration", "Inbox, customer album and wall print", *studio[:-1],
                "Tools/Blender/CustomerRigs.py | Source/Vectra/IdentityResources.cpp")
    if key in {"Content/Identity/Parts/part_" + sku + ".png" for sku in ("gpu","heatsink","pcb","shroud","vram")} or key in {
            "Content/Identity/Pantry/good_" + sku + ".png" for sku in ("coffee","ramen","plant","catfood","pack")}:
        return ("Store illustration", "Circuit Supply" if "/Parts/" in key else "Cecil Pantry",
                "Existing AGY project art, author unverified", "Source and rights unverified",
                "Original license needed before distribution", "Internal review only",
                "Source/Vectra/IdentityResources.cpp | LoadCardArt")
    if "/Identity/Fonts/" in key:
        return ("Font or notice", "IdentityResources.cpp or license notice", "Adobe Source Code Pro",
                "SIL Open Font License 1.1", "Keep copyright and OFL text",
                "Bundle with license and respect reserved name", "Content/Identity/Fonts/OFL.txt")
    if "/Identity/Logo03/" in key or key in ("Build/Windows/Application.ico", "Content/Splash/Splash.png"):
        usage = {"SE-03-Icon.png": "HUD and brand", "SE-03-Horizontal.png": "Title",
                 "Application.ico": "Windows build", "Splash.png": "Startup composition"}.get(name, "Identity archive")
        return ("Brand", usage, "Owner supplied Logo 03 or studio derivative", "Project approval only",
                "No separate terms recorded", "Game identity only pending external release review",
                "Design/VisualIdentity.md | Content/Identity/Logo03/Readme.txt")
    if name == "Credits.txt" and "/WorkshopAudio/" in key:
        return ("Source credits", "Keep with workshop banks", *studio)
    if name in banks and "/WorkshopAudio/" in key:
        item = banks[name]
        if sha != item["master_sha256"]:
            raise ValueError("Bank differs from Design/AudioAssets.csv " + key)
        return ("Audio bank", item["usage"], item["creator"], item["rights"], item["attribution"],
                "Embedded game only" if name.startswith(("Airwaves", "Cast")) or name in ("Rooms.pcm", "Craft.pcm", "Rewards.pcm") else "Commercial use and redistribution", "Design/AudioAssets.csv " + item["id"] + " | " + item["evidence"])
    if key.startswith("Content/Vectra/Art/") and path.suffix == ".uasset":
        if stem == "M_Envy":
            graph = path.read_bytes().replace(b"\r\n", b"\n")
            shader = (ROOT / "Tools/Materials/Envy.ush").read_text(encoding="utf-8").strip().encode()
            if not shader or any(item not in graph for item in (shader, b"T_EnvyHome", b"T_EnvyWorks")):
                raise ValueError("Review M_Envy graph against current shader source and both texture references")
            return ("Material", "Surface in VectraLab.cpp using both Envy atlases", *studio)
        if stem in ("T_EnvyHome", "T_EnvyWorks"):
            return ("Atlas", "M_Envy slots " + ("0 to 3" if stem.endswith("Home") else "4 to 7"), *scans)
        if stem in ("M_Workshop", "M_Loft", "T_WorkshopMasks", "T_LoftFields"):
            return ("Legacy surface", "No current direct game reference found", *studio)
    return ("Review", "Unclassified", "Unverified", "Unknown", "Check origin",
            "Hold distribution", "Manual review required")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compare current snapshot without writing")
    opts = parser.parse_args()
    surfaces = table("SurfaceAssets.csv")
    banks = {row["filename"]: row for row in table("AudioAssets.csv") if row["collection"] == "WorkshopAudio"}
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, lineterminator="\n")
    writer.writerow(FIELDS)
    unknown = []
    paths = sorted(files(), key=lambda p: p.as_posix())
    for path in paths:
        key = path.relative_to(ROOT).as_posix()
        sha = digest(path)
        labels = describe(path, sha, surfaces, banks)
        if labels[0] == "Review":
            unknown.append(key)
        sites = inspect_source(path) if key.startswith(("Source/", "Config/")) else [""] * 4
        writer.writerow((key, path.stat().st_size, sha, *labels, *sites))
    data = stream.getvalue()
    if opts.check:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != data:
            print("Inventory differs from local files. Check changed source and optional scan caches.")
            return 1
    else:
        OUT.parent.mkdir(parents=True, exist_ok=True)
        OUT.write_bytes(data.encode("utf-8"))
    print(len(paths), "files indexed.", len(unknown), "to classify.")
    for key in unknown:
        print(key)
    return int(bool(unknown))


if __name__ == "__main__":
    sys.exit(main())
