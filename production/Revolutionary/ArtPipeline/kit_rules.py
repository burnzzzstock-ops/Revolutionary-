"""Import policy shared by the offline check and the Unreal Editor entry point."""
import hashlib
import json
import math
from pathlib import Path
import re
from fbx_probe import inspect_file


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def unique_keys(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, f"Duplicate JSON key {key!r}")
        result[key] = value
    return result


def read_json(path):
    require(path.is_file() and path.stat().st_size <= 8_388_608,
            f"Missing or oversized JSON file {path}")
    data = json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_keys)
    require(isinstance(data, dict), "Expected a JSON object")
    return data


def digest(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()


def safe_name(word):
    require(isinstance(word, str) and re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{0,55}", word),
            f"Invalid asset or kit name {word!r}")
    require(not re.fullmatch(r"CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9]", word, re.I),
            f"Reserved Windows device name {word!r}")
    return word


def local_file(root, name, extension):
    require(isinstance(name, str) and name and ":" not in name, f"Invalid export path {name!r}")
    spec = Path(name.replace("\\", "/"))
    require(not spec.anchor and ".." not in spec.parts, f"Expected relative export path {name!r}")
    path = (root / spec).resolve(strict=True)
    require(path.is_relative_to(root) and path.is_file() and path.suffix.lower() == extension,
            f"Expected a {extension} export inside {root}, got {name}")
    require(0 < path.stat().st_size <= 256 * 1024 * 1024, f"Empty or oversized export {name}")
    return path


def xyz(vector, positive=False):
    require(isinstance(vector, (list, tuple)) and len(vector) == 3 and
            all(type(v) in (int, float) and math.isfinite(v) and
                (not positive or v > 0) for v in vector), f"Invalid 3D vector {vector}")
    return [float(v) for v in vector]


def check_measurement(label, actual, expected, cm_tolerance=1.0):
    a, b = xyz(actual), xyz(expected)
    require(all(math.isclose(x, y, abs_tol=cm_tolerance, rel_tol=0.002)
                for x, y in zip(a, b)),
            f"{label} in cm {a} differs from {b}. Check units, axes and pivot.")


def make_destination(kit_name, short_id):
    leaf = "SM_" + safe_name(short_id)
    folder = f"/Game/Revolutionary/{safe_name(kit_name)}/{short_id}"
    return {"folder": folder, "name": leaf, "object": f"{folder}/{leaf}.{leaf}"}


def assert_vacant(entries, exists):
    """Check every destination before mutating anything in the project."""
    seen = set()
    for entry in entries:
        folder = entry["folder"]
        require(folder.casefold() not in seen, f"Duplicate destination {folder}")
        require(not exists(folder), f"Destination already in use {folder}. Choose another --kit-name.")
        seen.add(folder.casefold())
    require(seen, "No assets selected")


SLOT = "M_RV_AlderBrook"


def texture_record(root, kind):
    import struct
    import zlib
    path = local_file(root, f"Textures/T_RV_AlderBrook_{kind}.png", ".png")
    # Verify decoded size and CRCs in bounded chunks, without holding a 4K array.
    raw_size = (4096 * 3 + 1) * 4096
    inflater = zlib.decompressobj()
    with path.open("rb") as file:
        require(file.read(8) == b"\x89PNG\r\n\x1a\n", f"Invalid PNG {path}")
        have_header = have_data = False
        while True:
            size, tag = struct.unpack(">I4s", file.read(8))
            require(size < 64 * 1024 * 1024, "PNG chunk exceeds kit budget")
            payload = file.read(size)
            crc, = struct.unpack(">I", file.read(4))
            require(len(payload) == size and zlib.crc32(payload, zlib.crc32(tag)) == crc,
                    f"Bad PNG checksum {path}")
            if tag == b"IHDR":
                require(not have_header and struct.unpack(">IIBBBBB", payload) ==
                        (4096, 4096, 8, 2, 0, 0, 0), f"Expected a 4096 x 4096 RGB atlas: {path}")
                have_header = True
            elif tag == b"IDAT":
                require(have_header, "PNG image before header")
                have_data = True
                while payload:
                    raw_size -= len(inflater.decompress(payload, min(1024 * 1024, raw_size + 1)))
                    require(raw_size >= 0 and not inflater.unused_data, "Unexpected PNG payload")
                    payload = inflater.unconsumed_tail
            elif tag == b"IEND":
                require(have_header and have_data and inflater.eof and raw_size == 0 and
                        size == 0 and not file.read(1), f"Malformed PNG {path}")
                break
    return {"source": str(path), "sha256": digest(path)}


def to_centimetres(bounds):
    require(len(bounds) == 2, "Expected minimum and maximum corners")
    lo, hi = map(xyz, bounds)
    dx, dy, dz = xyz([b - a for a, b in zip(lo, hi)], positive=True)
    cx, cy, cz = [(b + a) / 2 for a, b in zip(lo, hi)]
    # Signed point transform for -Y forward, +Z up. Never scale the actor again.
    return ([round(n * 100, 4) for n in (dy, dx, dz)],
            [round(n * 100, 4) for n in (-cy, -cx, cz)])


def mesh_record(root, asset, kit_name, report):
    uid = safe_name(asset["id"])
    require(uid.casefold() != "atlas" and asset["mesh"] == "SM_RV_" + uid, f"Invalid mesh ID {uid}")
    require(len(asset["lods"]) == 2, f"{uid} needs two LOD files")
    require(asset["front"] == "-Y" and asset["material_slots"] == [SLOT]
            and isinstance(asset["pivot"], str) and asset["pivot"].strip(),
            f"{uid} requires a documented -Y front, pivot and one atlas slot")
    details = []
    for n, lod in enumerate(asset["lods"]):
        path = local_file(root, lod["file"], ".fbx")
        sha = digest(path)
        require(lod["level"] == n and sha == lod["sha256"], f"{uid} LOD{n} level or hash mismatch")
        result = inspect_file(path)
        require(result["node"] == lod.get("mesh", asset["mesh"]), f"{uid} mismatched FBX mesh node")
        require(result["materials"] == [SLOT], f"{uid} expected {SLOT}, got {result['materials']}")
        require(result["triangles"] == lod["triangles"], f"{uid} triangle count mismatch")
        require(result["collision"] == sorted(lod["collision"]) and
                bool(result["collision"]) == (n == 0), f"{uid} LOD{n} UCX mismatch")
        for key, measured, target in zip(("min", "max"), (result["min_m"], result["max_m"]),
                                        lod["bounds_m"]):
            require(all(math.isclose(x, y, abs_tol=.001) for x, y in zip(xyz(measured), xyz(target))),
                    f"{uid} LOD{n} {key} in metres {measured} differs from {target}")
        size, center = to_centimetres(lod["bounds_m"])
        if n == 0:
            size_cm, center_cm = size, center
            dx, dy, dz = xyz(asset["dimensions_m"], positive=True)
            x, y, z = xyz(asset["pivot_offset_to_center_m"])
            check_measurement(uid + " declared size", size, [100*dy, 100*dx, 100*dz], .001)
            check_measurement(uid + " pivot", center, [-100*y, -100*x, 100*z], .001)
        if report is not None:
            row = report.get((uid, n))
            require(row and row["passed"] is True and row["sha256"] == sha,
                    f"{uid} LOD{n} failed or changed after Blender validation")
        details.append(dict(source=str(path), sha256=sha, triangles=result["triangles"]))
    require(details[0]["triangles"] > details[1]["triangles"], f"{uid} LOD1 is not simpler")
    return {**make_destination(kit_name, uid), "id": uid, "lods": details,
            "size_cm": size_cm, "center_cm": center_cm,
            "ucx_count": len(asset["lods"][0]["collision"]), "slot": SLOT,
            "pivot": asset["pivot"]}


def build_plan(manifest, selected=(), kit_name="Kit"):
    path = Path(manifest).resolve(strict=True)
    root = path.parent
    data = read_json(path)
    expected = {"schema": "revolutionary.alderbrook.1", "kit": "AlderBrook", "units": "m",
                "front": "-Y", "up": "+Z", "cm_per_m": 100, "material_slots": [SLOT],
                "surface_grid_size": [6, 6]}
    for key, value in expected.items():
        require(data[key] == value, f"Expected {key} = {value}")
    assets = data["assets"]
    require(isinstance(assets, list) and assets, "Empty asset list")
    ids = [safe_name(asset["id"]) for asset in assets]
    require(len(set(i.casefold() for i in ids)) == len(ids), "Duplicate mesh ID")
    require(len(set(selected)) == len(selected) and set(selected).issubset(ids),
            f"Duplicate or unknown selection. Available IDs: {', '.join(ids)}")
    report_path = root / "validation.json"
    report = None
    if report_path.exists():
        verification = read_json(report_path)
        report = {(f["id"], f["lod"]): f for f in verification["files"]}
        require(verification.get("passed") is True or selected, "Blender validation failed")
    rows = [mesh_record(root, asset, kit_name, report) for asset in assets
            if not selected or asset["id"] in selected]
    assert_vacant(rows, lambda _: False)
    textures = {k: texture_record(root, k) for k in ("BC", "N_GL", "ORM")}
    for kind, texture in textures.items():
        record = data["textures"][kind]
        require(local_file(root, record["file"], ".png") == Path(texture["source"]) and
                record["sha256"] == texture["sha256"], f"Atlas {kind} path or hash mismatch")
    return dict(schema=1, manifest=str(path), manifest_sha256=digest(path),
                blender_checked=report is not None, kit=kit_name,
                atlas_folder="/Game/Revolutionary/" + safe_name(kit_name) + "/Atlas",
                textures=textures, meshes=rows)


def checked_plan(path):
    """Rebuild from trusted input paths so no destination is taken verbatim from a plan."""
    given = read_json(path)
    manifest = Path(given["manifest"])
    require(manifest.is_absolute() and manifest.is_file(), "Plan references missing manifest")
    rebuilt = build_plan(manifest, [row["id"] for row in given["meshes"]], given["kit"])
    require(rebuilt == given, "Edited or stale plan. Generate and review a new file.")
    return rebuilt

