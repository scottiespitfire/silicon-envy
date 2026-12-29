"""Read-only UE capability, garage content and route preflight. No editor process."""
import argparse
import json
import re
import struct
from pathlib import Path


def require(condition, detail):
    if not condition:
        raise ValueError(detail)


def read(path):
    return path.read_text(encoding="utf-8-sig")


def check_bank(payload):
    magic, height, build, sections = struct.unpack_from("<IffI", payload)
    require(magic == 0x31564553 and .9 < height < 1.1 and .8 < build < 1.2 and
            1 <= sections <= 128, "Technician header")
    cursor = 16
    triangles = 0
    joints = set()
    for _ in range(sections):
        joint, kind, _, _, _, n, m = struct.unpack_from("<BBBBBII", payload, cursor)
        require(joint < 8 and kind <= 5 and 0 < n <= 65535 and 0 < m <= 500000 and
                not m % 3, "Technician section")
        joints.add(joint)
        cursor += 13 + n * 9
        require(cursor + m * 2 <= len(payload), "Truncated technician geometry")
        require(max(struct.unpack_from(f"<{m}H", payload, cursor)) < n, "Invalid triangle")
        cursor += m * 2
        triangles += m // 3
    require(cursor == len(payload) and len(joints) == 8, "Geometry coverage")
    return triangles


def preflight(project, engine):
    game = json.loads(read(project / "Vectra.uproject"))
    version = json.loads(read(engine / "Build/Build.version"))
    require(game["EngineAssociation"] == f"{version['MajorVersion']}.{version['MinorVersion']}",
            "Different Engine association")
    print("Unreal", game["EngineAssociation"], "CL", version["Changelist"])
    cfg = read(project / "Config/DefaultGame.ini")
    src = project / "Source/Vectra"
    all_source = "\n".join(read(f) for f in src.glob("*") if f.suffix in {".h", ".cpp", ".inl"})
    content = project / "Content"
    require('DirectoriesToAlwaysStageAsUFS=(Path="Founders")' in cfg, "Founders UFS missing")
    for mesh in ("Sam50", "Cast3"):
        payload = (content / "Founders" / f"{mesh}.sev").read_bytes()
        print(mesh, len(payload), "bytes,", check_bank(payload), "triangles")
        for changed in (payload[:-1], payload+b"x", bytes(4)+payload[4:]):
            try:
                check_bank(changed)
            except (ValueError, struct.error):
                continue
            raise ValueError("Bad bank accepted")

    runtime = engine / "Source/Runtime"
    static = read(runtime / "Engine/Classes/Engine/StaticMesh.h")
    require("GetNaniteSettings" in static and "FMetalwork" in read(src / "GarageShell44.inl"),
            "Nanite or garage shell interface changed")
    packages = list(content.rglob("*.uasset"))
    candidates = [p for p in packages if b"StaticMesh\x00" in p.read_bytes()]
    print("Nanite preflight, static mesh name candidates", len(candidates), "of", len(packages),
          "project asset packages. Confirm class in Asset Registry before conversion.")
    require((runtime / "Engine/Public/WorldPartition/WorldPartitionStreamingSource.h").is_file(),
            "Missing World Partition source interface")
    default = re.search(r"(?m)^GameDefaultMap=(.+)$", read(project / "Config/DefaultEngine.ini"))
    require(default, "Missing entry map setting")
    print("World Partition preflight, default map", default[1], "project maps",
          len(list(content.rglob("*.umap"))))

    plugin = engine / "Plugins/PCG"
    pcg = json.loads(read(plugin / "PCG.uplugin"))
    require(any(m["Name"] == "PCG" and m["Type"] == "Runtime" for m in pcg["Modules"])
            and (plugin / "Source/PCG/Public/PCGGraph.h").is_file(), "PCG descriptor")
    # Reject candidate scatter points in and near the garage entry corridor.
    # This is a placement-mask fixture only. It does not execute a PCG graph.
    route = read(src / "GarageRoute49.h")
    def scalar(name):
        return float(re.search(r"\b"+name+r"=(-?\d+\.?\d*)", route)[1])
    center, mouth, yard = map(scalar, ("CenterY", "Mouth", "Yard"))
    points = [(yard+dx, center+dy) for dx in range(0, 301, 10) for dy in range(-250, 251, 10)]
    allowed = [p for p in points if abs(p[1]-center) > mouth + 65]
    require(allowed and len(allowed) < len(points) and all(abs(y-center) > mouth+65
            for _, y in allowed), "Garage scatter mask")
    print("PCG preflight, enabled by default", pcg.get("EnabledByDefault"),
          "excluded corridor samples", len(points)-len(allowed), "of", len(points))
    require((runtime / "MassEntity/Public/MassEntityManager.h").is_file(), "Mass Entity interface")
    mg = json.loads(read(engine / "Plugins/Runtime/MassGameplay/MassGameplay.uplugin"))
    print("MassEntity core header available. MassGameplay experimental",
          mg.get("IsExperimentalVersion"), "Mass processor references",
          len(re.findall(r"\bUMassProcessor\b", all_source)))
    print("These are CPU content and interface checks only. No feature timings.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("engine", type=Path, help="Path to the installed Engine directory")
    preflight(Path.cwd(), parser.parse_args().engine)
