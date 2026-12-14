"""Read-only woodland FBX/manifest/Unreal receipt checks; Python standard library only."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys

IDS = ("Oak", "Maple", "Pine", "Shrub", "Grass", "Reed", "Stone", "Greens")
DESTINATION = "/Game/Revolutionary/Landscape/Woodland"
SURFACES = {"M_RV_Pasture", "M_RV_Brook", "M_RV_Daybreak"}
FOLIAGE = {"M_RV_Spring", *("SM_RV_" + name for name in IDS)}
CAPS = dict(Oak=19500, Maple=19500, Pine=19500, Shrub=2200, Grass=125, Reed=1000, Stone=1000, Greens=2200)
FBX_MAGIC = b"Kaydara FBX Binary  \x00\x1a\x00"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def read_json(path):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            require(key not in result, f"Duplicate JSON key in {path.name}: {key}")
            result[key] = value
        return result

    def constant(value):
        raise ValueError(f"Non-finite JSON constant in {path.name}: {value}")

    with path.open("rb") as stream:
        raw = stream.read(1024 * 1024 + 1)
    require(0 < len(raw) <= 1024 * 1024, f"JSON size: {path.name}")
    data = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=unique, parse_constant=constant)
    require(isinstance(data, dict), f"Expected JSON object: {path.name}")
    return data


def finite(value, label):
    require(type(value) in (int, float) and math.isfinite(value), f"Finite number required: {label}")
    return float(value)


def positive_int(value, maximum, label):
    require(type(value) is int and 0 < value <= maximum, f"Invalid {label}: {value}")
    return value


def digest(value, label):
    require(isinstance(value, str) and re.fullmatch(r"[0-9a-f]{64}", value), f"Invalid SHA-256: {label}")
    return value


def exact_names(values, expected, label):
    require(isinstance(values, list) and all(isinstance(v, str) for v in values), f"Invalid list: {label}")
    require(len(values) == len(expected) and len(set(values)) == len(values) and set(values) == expected,
            f"Missing, duplicate or unexpected identity: {label}")


def receipt(data, action, objects):
    require(data.get("action") == action, f"Expected {action} receipt action")
    require(data.get("destination") == DESTINATION, f"Wrong {action} destination")
    exact_names(data.get("objects"), objects, action + " objects")
    require(isinstance(data.get("meshes"), list), f"Missing {action} mesh records")


def file_digest(path):
    before = path.stat()
    require(path.is_file() and 27 < before.st_size <= 64 * 1024 * 1024, f"Invalid FBX file size: {path.name}")
    result = hashlib.sha256()
    with path.open("rb") as stream:
        header = stream.read(27)
        require(header[:23] == FBX_MAGIC and struct.unpack_from("<I", header, 23)[0] in (7400, 7500),
                f"Expected supported binary FBX header: {path.name}")
        result.update(header)
        while chunk := stream.read(1024 * 1024):
            result.update(chunk)
    after = path.stat()
    require((before.st_size, before.st_mtime_ns) == (after.st_size, after.st_mtime_ns),
            f"FBX changed during inspection: {path.name}")
    return result.hexdigest()


def dimensions(row, name):
    bounds = row.get("bounds_m")
    require(isinstance(bounds, list) and len(bounds) == 3, f"Missing 3D bounds: {name}")
    values = []
    for axis, pair in enumerate(bounds):
        require(isinstance(pair, list) and len(pair) == 2, f"Invalid bounds axis: {name}/{axis}")
        low, high = (finite(v, f"{name}/bounds/{axis}") for v in pair)
        require(high > low, f"Empty or inverted bounds: {name}/{axis}")
        if axis == 2:
            require(abs(low) <= 0.0001, f"Base is not at ground level: {name}")
        values.append((high - low) * 100.0)
    return values


def validate(meshes, foliage, surfaces):
    """Validate read-only Paths; return a summary. Never starts Blender or Unreal."""
    manifest = read_json(meshes / "manifest.json")
    require(manifest.get("schema") == "revolutionary.woodland.1", "Unsupported woodland manifest schema")
    require(manifest.get("units") == "metres", "Manifest bounds must use metres")
    assets = manifest.get("assets")
    require(isinstance(assets, dict) and set(assets) == set(IDS), "Manifest must identify exactly the eight meshes")
    imported, ground = read_json(foliage), read_json(surfaces)
    receipt(imported, "Foliage", FOLIAGE)
    receipt(ground, "Surfaces", SURFACES)
    require(ground["meshes"] == [], "Surfaces receipt must not contain mesh records")
    rows = imported["meshes"]
    require(all(isinstance(row, dict) for row in rows), "Invalid foliage mesh record")
    exact_names([row.get("id") for row in rows], set(IDS), "Foliage mesh IDs")
    by_id = {row["id"]: row for row in rows}
    mappings = {"XYZ", "YXZ"}
    checked = []
    for name in IDS:
        source, target = assets[name], by_id[name]
        require(isinstance(source, dict), f"Invalid manifest record: {name}")
        triangles = positive_int(source.get("triangles"), CAPS[name], name + " triangle budget")
        positive_int(source.get("vertices"), triangles * 3, name + " vertex count")
        require(type(source.get("materials")) is int and source["materials"] == 1, f"Expected one material: {name}")
        require(source.get("color_attribute") == "Color" and source.get("color_domain") == "CORNER",
                f"Wrong face-corner color contract: {name}")
        require(finite(source.get("alpha"), name + "/alpha") == 1, f"Expected opaque alpha: {name}")
        require(source.get("uv") == "UVMap", f"Missing UV contract: {name}")
        require(source.get("winding") == "outward signed-volume-checked components", f"Missing winding check: {name}")
        require(source.get("fbx_roundtrip") == "PASS bounds/triangles/CORNER color/opaque alpha/UV/material",
                f"Missing completed FBX round-trip check: {name}")
        expected = digest(source.get("sha256"), name + " manifest")
        require(file_digest(meshes / (name + ".fbx")) == expected, f"FBX checksum mismatch: {name}")
        require(digest(target.get("sha256"), name + " receipt") == expected, f"Stale or misidentified receipt: {name}")
        require(type(target.get("triangles")) is int and target["triangles"] == triangles,
                f"Imported triangle count mismatch: {name}")
        wanted = dimensions(source, name)
        measured = target.get("dimensions_cm")
        require(isinstance(measured, list) and len(measured) == 3, f"Missing imported dimensions: {name}")
        actual = [finite(v, name + "/dimensions_cm") for v in measured]
        require(min(actual) > 0, f"Nonpositive imported dimension: {name}")
        matches = set()
        for mapping, order in (("XYZ", (0, 1, 2)), ("YXZ", (1, 0, 2))):
            if all(math.isclose(actual[i], wanted[order[i]], rel_tol=0.00001, abs_tol=0.1) for i in range(3)):
                matches.add(mapping)
        require(matches, f"Imported centimetre bounds mismatch: {name}")
        mappings &= matches
        require(mappings, "Mixed axis conventions across foliage records")
        checked.append(dict(id=name, triangles=triangles, dimensions_cm=actual, sha256=expected))
    return dict(meshes=checked, surface_objects=sorted(SURFACES), axis_mapping="/".join(sorted(mappings)))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--meshes", type=Path, required=True, help="FBX directory containing manifest.json")
    parser.add_argument("--foliage", type=Path, required=True, help="Foliage-*.json receipt")
    parser.add_argument("--surfaces", type=Path, required=True, help="Surfaces-*.json receipt")
    args = parser.parse_args(argv)
    try:
        result = validate(args.meshes, args.foliage, args.surfaces)
        for item in result["meshes"]:
            dims = " x ".join(f"{v:.4f}" for v in item["dimensions_cm"])
            print(f"PASS {item['id']} triangles={item['triangles']} dimensions_cm={dims}")
        print(f"WOODLAND_EXPORT_PASS meshes=8 surfaces=3 axis={result['axis_mapping']}")
        return 0
    except (OSError, ValueError, KeyError, TypeError, OverflowError, struct.error) as error:
        print("WOODLAND_EXPORT_REJECT", error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
