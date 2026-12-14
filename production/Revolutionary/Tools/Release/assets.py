"""Read-only Alder Brook release checks. Does not start Blender or Unreal."""
import argparse
import json
from pathlib import Path
import re
import struct
import sys
import zlib

from manifest import sha, write_json


def check(condition, message):
    if not condition:
        raise ValueError(message)


def read(path):
    def unique(pairs):
        data = dict(pairs)
        check(len(data) == len(pairs), f"Duplicate key: {path}")
        return data
    return json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique)


def local(root, rel):
    path = (root / rel).resolve(strict=True)
    check(path.is_relative_to(root) and path.is_file() and path.stat().st_size > 0,
          f"Missing, empty or external asset: {rel}")
    return path


def png(path):
    with path.open("rb") as stream:
        check(stream.read(8) == b"\x89PNG\r\n\x1a\n", f"Bad PNG header: {path}")
        dimensions, payload = None, 0
        while True:
            length, kind = struct.unpack(">I4s", stream.read(8))
            check(length <= 64 * 1024**2, f"Oversized PNG chunk: {path}")
            data = stream.read(length)
            check(len(data) == length and stream.read(4) == struct.pack(">I", zlib.crc32(kind + data)),
                  f"PNG checksum failure: {path}")
            if not dimensions:
                check(kind == b"IHDR" and length == 13, f"Missing PNG header: {path}")
                dimensions = list(struct.unpack(">II", data[:8]))
                check(min(dimensions) > 0, f"Invalid PNG dimensions: {path}")
            if kind == b"IDAT":
                payload += length
            if kind == b"IEND":
                check(length == 0 and payload and not stream.read(1), f"Bad PNG end: {path}")
                return dimensions


def validate(root, textures_only=False, receipt=None, project=None):
    root = root.resolve(strict=True)
    textures = {}
    for channel in ("BC", "N_GL", "ORM"):
        path = local(root, f"Textures/T_RV_AlderBrook_{channel}.png")
        textures[channel] = dict(size=png(path), sha256=sha(path))
    check(all(t["size"] == [4096, 4096] for t in textures.values()), "Expected 4096 x 4096 atlases")
    result = dict(textures=textures, scope="PNG structure and CRC only")
    if textures_only:
        check(receipt is None, "Receipt requires full asset checks")
        return result
    manifest = local(root, "manifest.json")
    data = read(manifest)
    check(data["schema"] == "revolutionary.alderbrook.1" and data["units"] == "m"
          and data["cm_per_m"] == 100 and data["front"] == "-Y" and data["up"] == "+Z",
          "Unexpected Alder Brook schema, scale or axes")
    for channel, item in textures.items():
        check(data["textures"][channel] == dict(file=f"Textures/T_RV_AlderBrook_{channel}.png",
                                                sha256=item["sha256"]),
              f"Stale atlas entry: {channel}")
    items = data["assets"]
    check(isinstance(items, list), "Expected mesh list")
    report = read(local(root, "validation.json"))
    rows = report["files"]
    check(items and report["passed"] is True and not report["errors"] and
          len(items) == report["assets"] and len(rows) == 2 * len(items) == report["files_passed"],
          "Incomplete or failed Blender report")
    traces = {(row["id"], row["lod"]): row for row in rows}
    expected, files = {}, {}
    for item in items:
        uid = item["id"]
        check(re.fullmatch(r"[a-zA-Z][a-zA-Z0-9_]*", uid) and uid.casefold() not in expected,
              f"Invalid or duplicate mesh ID: {uid}")
        check(item["mesh"] == "SM_RV_" + uid and item["material_slots"] == ["M_RV_AlderBrook"]
              and item["front"] == "-Y" and item["pivot"].strip(), f"Missing mesh metadata: {uid}")
        expected[uid.casefold()] = item
        high, low = item["lods"]
        check(high["triangles"] > low["triangles"] > 0 and high["collision"] and
              not low["collision"], f"LOD or collision mismatch: {uid}")
        for index, lod in enumerate((high, low)):
            row = traces[uid, index]
            rel = Path(lod["file"]).as_posix()
            path = local(root, rel)
            check(path.suffix.lower() == ".fbx" and rel.casefold() not in files and
                  row["passed"] is True and not row["errors"] and row["file"] == rel and
                  row["triangles"] == lod["triangles"] and
                  sorted(c["mesh"] for c in row["collision"]) == sorted(lod["collision"]) and
                  lod["level"] == index and row["sha256"] == lod["sha256"] == sha(path),
                  f"Stale or invalid Blender verification: {rel}")
            files[rel.casefold()] = row["sha256"]
    result.update(scope="Blender report and exports", manifest_sha256=sha(manifest),
                  validation_sha256=sha(root / "validation.json"), assets=len(items), files=files)
    if receipt:
        evidence = read(receipt)
        check(evidence["manifest_sha256"] == result["manifest_sha256"] and evidence["engine"]
              and evidence["assets"], "Kit receipt is stale or empty")
        imported = []
        atlas = None
        for row in evidence["assets"]:
            uid = row["id"]
            item = expected[uid.casefold()]
            check(uid == item["id"] and uid not in imported and
                  len(row["triangles"]) == 2 and 0 < row["triangles"][1] < row["triangles"][0] and
                  all(abs(count - lod["triangles"]) <= lod["triangles"] * .01
                      for count, lod in zip(row["triangles"], item["lods"])) and
                  row["convex"] == len(item["lods"][0]["collision"]),
                  f"Unexpected Unreal mesh receipt: {uid}")
            for field in ("object", "material"):
                package, sep, obj = row[field].partition(".")
                suffix = f"/{uid}/SM_{uid}" if field == "object" else "/Atlas/M_RV_AlderBrook"
                check(re.fullmatch(r"/Game/Revolutionary/[a-zA-Z0-9_]+" + suffix, package) and sep and
                      obj == package.split("/")[-1], f"Bad Unreal path: {package}")
                local((project / "Content").resolve(), package[6:] + ".uasset")
                folder = package.split("/")[3]
                atlas = atlas or folder
                check(folder == atlas, "Receipt mixes multiple kit destinations")
            imported.append(uid)
        result.update(scope="Blender report, exports and Unreal receipt subset",
                      imported=imported, destination=atlas, receipt_sha256=sha(receipt),
                      engine=evidence["engine"])
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kit", type=Path)
    parser.add_argument("--textures-only", action="store_true")
    parser.add_argument("--receipt", type=Path)
    parser.add_argument("--project-dir", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if bool(args.receipt) != bool(args.project_dir):
        parser.error("Use --receipt and --project-dir together")
    try:
        report = validate(args.kit, args.textures_only, args.receipt, args.project_dir)
        if args.report:
            write_json(args.report, report)
        print("PASS", report["scope"], "| 3 textures |", len(report.get("files", {})), "FBX")
    except (OSError, ValueError, KeyError, TypeError, struct.error) as error:
        sys.exit(f"ERROR: {error}")
