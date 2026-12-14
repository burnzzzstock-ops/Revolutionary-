"""Read-only Teamster manifest, binary FBX and Unreal receipt audit; stdlib only."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys
import zlib

NAME = "SM_RV_Teamster"
MATERIAL = "M_RV_Teamster"
TARGET = "/Game/Revolutionary/Characters/Teamster"
ANCHORS = {"hand_left": [1.84, -.16, 1.98], "hand_right": [1.84, .16, 1.98],
           "seat_top": [1.49, 0, 1.5225], "boot_left": [1.92, -.14, .925],
           "boot_right": [1.92, .14, .925]}


def insist(ok, message):
    if not ok:
        raise ValueError(message)


def number(value):
    insist(type(value) in (int, float) and math.isfinite(value), "Expected finite number")
    return float(value)


def bounds(value, label):
    insist(isinstance(value, list) and len(value) == 3, label + " requires three axes")
    result = []
    for pair in value:
        insist(isinstance(pair, list) and len(pair) == 2, label + " requires min/max pairs")
        low, high = map(number, pair)
        insist(low < high, label + " has empty or inverted bounds")
        result.append([low, high])
    return result


def same_bounds(actual, expected, tolerance, label):
    insist(all(abs(a-b) <= tolerance for p, q in zip(actual, expected) for a, b in zip(p, q)), label)


def anchors(value, label):
    insist(isinstance(value, dict) and set(value) == set(ANCHORS), label + " anchor identities")
    for name, expected in ANCHORS.items():
        point = value[name]
        insist(isinstance(point, list) and len(point) == 3, label + " anchor vector")
        insist(all(abs(number(v)-want) < 1e-9 for v, want in zip(point, expected)), label + " anchor " + name)


def read_json(path):
    def pairs(items):
        data = {}
        for key, value in items:
            insist(key not in data, "Duplicate JSON key: " + key)
            data[key] = value
        return data
    def constant(value):
        raise ValueError("Non-finite JSON constant: " + value)
    with path.open("rb") as stream:
        raw = stream.read(65537)
    insist(0 < len(raw) <= 65536, "JSON size exceeds contract")
    result = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=pairs, parse_constant=constant)
    insist(isinstance(result, dict), "Expected JSON object")
    return result


class FBX:
    """Restricted binary reader for this flat, single-mesh Blender export."""
    def __init__(self, data):
        insist(27 < len(data) <= 16*1024*1024 and data[:23] == b"Kaydara FBX Binary  \x00\x1a\x00", "Expected bounded binary FBX")
        version, = struct.unpack_from("<I", data, 23)
        insist(version in (7400, 7500), "Unsupported FBX version")
        self.data = data
        self.header = struct.Struct("<IIIB" if version == 7400 else "<QQQB")
        self.root = (0, 0, 27, len(data))

    def children(self, parent, name):
        pos, end = parent[2:]
        while pos+self.header.size <= end:
            stop, count, size, length = self.header.unpack_from(self.data, pos)
            if stop == 0:
                break
            pos += self.header.size
            insist(pos+length+size <= stop <= end and count <= 100000, "Malformed FBX node range")
            key = self.data[pos:pos+length]
            pos += length
            if key == name:
                yield (pos, count, pos+size, stop)
            pos = stop

    def one(self, parent, name):
        nodes = list(self.children(parent, name))
        insist(len(nodes) == 1, "Expected one FBX record: " + repr(name))
        return nodes[0]

    def values(self, node):
        pos, count, end, _ = node
        result = []
        for _ in range(count):
            insist(pos < end, "Truncated FBX property")
            kind = chr(self.data[pos]); pos += 1
            if kind in "SR":
                insist(pos+4 <= end, "Truncated FBX string")
                size, = struct.unpack_from("<I", self.data, pos); pos += 4
                insist(pos+size <= end, "Oversized FBX string")
                result.append(self.data[pos:pos+size]); pos += size
            elif kind in "diflbc":
                insist(pos+12 <= end, "Truncated FBX array")
                n, compressed, size = struct.unpack_from("<III", self.data, pos); pos += 12
                insist(0 < n <= 2000000 and compressed in (0, 1) and pos+size <= end, "Unsupported FBX array")
                code = {"l": "q", "b": "B", "c": "B"}.get(kind, kind)
                fmt = "<"+str(n)+code; expected = struct.calcsize(fmt)
                chunk = self.data[pos:pos+size]; pos += size
                if compressed:
                    inflate = zlib.decompressobj()
                    chunk = inflate.decompress(chunk, expected+1)
                    insist(inflate.eof and not inflate.unused_data and not inflate.unconsumed_tail, "Invalid compressed FBX array")
                insist(len(chunk) == expected, "FBX array length mismatch")
                result.append(struct.unpack(fmt, chunk))
            else:
                code = {"Y": "h", "C": "?", "I": "i", "F": "f", "D": "d", "L": "q"}.get(kind)
                insist(code, "Unknown FBX property type")
                size = struct.calcsize("<"+code)
                insist(pos+size <= end, "Truncated FBX scalar")
                result.append(struct.unpack_from("<"+code, self.data, pos)[0]); pos += size
        insist(pos == end, "Unexpected FBX property bytes")
        return result

    def array(self, node, key):
        values = self.values(self.one(node, key))
        insist(len(values) == 1 and isinstance(values[0], tuple), "Expected FBX array")
        return values[0]

    def settings(self, node):
        result = {}
        for row in self.children(self.one(node, b"Properties70"), b"P"):
            value = self.values(row)
            insist(len(value) >= 5 and value[0] not in result, "Duplicate or malformed FBX setting")
            result[value[0]] = value[4:]
        return result


def measure_fbx(raw):
    f = FBX(raw)
    meta = f.settings(f.one(f.root, b"GlobalSettings"))
    objects = f.one(f.root, b"Objects")
    model = f.one(objects, b"Model"); geometry = f.one(objects, b"Geometry")
    mid, name, kind = f.values(model)
    gid, gname, gkind = f.values(geometry)
    insist(kind == gkind == b"Mesh" and name.split(b"\0")[0] == gname.split(b"\0")[0] == NAME.encode(), "FBX mesh identity")
    material = f.values(f.one(objects, b"Material"))
    insist(material[1].split(b"\0")[0] == MATERIAL.encode(), "FBX material identity")
    links = [f.values(n) for n in f.children(f.one(f.root, b"Connections"), b"C")]
    insist([b"OO", mid, 0] in links and [b"OO", gid, mid] in links and [b"OO", material[0], mid] in links, "FBX must be one flat root mesh")
    props = f.settings(model)
    for key in (b"Lcl Translation", b"PreRotation", b"PostRotation", b"RotationPivot", b"ScalingPivot", b"RotationOrder", b"GeometricTranslation", b"GeometricRotation"):
        insist(all(abs(number(v)) < 1e-6 for v in props.get(key, [0])), "Unsupported FBX pivot/transform")
    insist(all(abs(number(v)-1) < 1e-6 for v in props.get(b"GeometricScaling", [1, 1, 1])), "Unsupported geometric scaling")
    scale = props.get(b"Lcl Scaling", [1, 1, 1]); rotation = props.get(b"Lcl Rotation", [0, 0, 0])
    insist(len(scale) == len(rotation) == 3 and all(number(v) > 0 for v in scale), "FBX model scale")
    theta = [math.radians(number(v)) for v in rotation]; c, s = [math.cos(v) for v in theta], [math.sin(v) for v in theta]
    axes = [meta[a+b"Axis"][0] for a in (b"Coord", b"Front", b"Up")]
    signs = [meta[a+b"AxisSign"][0] for a in (b"Coord", b"Front", b"Up")]; signs[1] *= -1
    unit = number(meta[b"UnitScaleFactor"][0])/100
    insist(sorted(axes) == [0, 1, 2] and all(v in (-1, 1) for v in signs) and unit > 0, "FBX axes or units")
    vertices = f.array(geometry, b"Vertices")
    insist(len(vertices) >= 9 and len(vertices)%3 == 0 and all(math.isfinite(v) for v in vertices), "FBX vertices")
    low, high = [math.inf]*3, [-math.inf]*3
    for i in range(0, len(vertices), 3):
        x, y, z = [vertices[i+j]*scale[j] for j in range(3)]
        y, z = y*c[0]-z*s[0], y*s[0]+z*c[0]
        x, z = x*c[1]+z*s[1], -x*s[1]+z*c[1]
        x, y = x*c[2]-y*s[2], x*s[2]+y*c[2]
        point = [(x, y, z)[axis]*signs[j]*unit for j, axis in enumerate(axes)]
        for j, v in enumerate(point):
            insist(math.isfinite(v), "FBX transformed coordinate")
            low[j], high[j] = min(low[j], v), max(high[j], v)
    indices = f.array(geometry, b"PolygonVertexIndex")
    insist(len(indices)%3 == 0 and all((v < 0) == (i%3 == 2) and 0 <= (~v if v < 0 else v) < len(vertices)//3 for i, v in enumerate(indices)), "Expected valid triangular FBX indices")
    colors = f.one(geometry, b"LayerElementColor")
    insist(f.values(f.one(colors, b"Name")) == [b"Color"] and f.values(f.one(colors, b"MappingInformationType")) == [b"ByPolygonVertex"], "FBX face-corner color identity")
    rgba = f.array(colors, b"Colors")
    insist(len(rgba)%4 == 0 and all(math.isfinite(v) and 0 <= v <= 1 for v in rgba) and all(abs(v-1) < 1e-6 for v in rgba[3::4]), "FBX opaque color data")
    insist(f.values(f.one(colors, b"ReferenceInformationType")) == [b"IndexToDirect"], "FBX color reference type")
    color_indices = f.array(colors, b"ColorIndex")
    insist(len(color_indices) == len(indices) and all(type(i) is int and 0 <= i < len(rgba)//4 for i in color_indices), "FBX corner color indices")
    layers = list(f.children(geometry, b"LayerElementUV"))
    insist(len(layers) in (1, 3), "Expected original UVs and optional two pigment channels")
    uv = layers[0]
    uv_values = f.array(uv, b"UV"); uv_indices = f.array(uv, b"UVIndex")
    insist(f.values(f.one(uv, b"Name")) == [b"UVMap"] and len(uv_values)%2 == 0 and all(math.isfinite(v) for v in uv_values), "FBX UV data")
    insist(len(uv_indices) == len(indices) and all(type(i) is int and 0 <= i < len(uv_values)//2 for i in uv_indices), "FBX UV indices")
    pigment_hash = None
    if len(layers) == 3:
        streams = []
        for channel, name in ((1, b"PigmentRG"), (2, b"PigmentB")):
            layer = layers[channel]
            insist(f.values(layer) == [channel] and f.values(f.one(layer, b"Name")) == [name], "Pigment UV identity/order")
            data = f.array(layer, b"UV"); refs = f.array(layer, b"UVIndex")
            insist(len(data)%2 == 0 and all(math.isfinite(v) and 0 <= v <= 1 for v in data), "Pigment UV values")
            insist(len(refs) == len(indices) and all(type(i) is int and 0 <= i < len(data)//2 for i in refs), "Pigment UV indices")
            streams.append([(data[i*2], data[i*2+1]) for i in refs])
        insist(all(abs(v[1]) < 1e-9 for v in streams[1]), "Blue UV padding")
        rgb = [[round(rg[0], 5), round(rg[1], 5), round(b[0], 5)] for rg, b in zip(*streams)]
        pigment_hash = hashlib.sha256(json.dumps(rgb, separators=(",", ":")).encode()).hexdigest()
    return dict(vertices=len(vertices)//3, triangles=len(indices)//3, bounds=[[a, b] for a, b in zip(low, high)],
                uv_channels=len(layers), pigment_hash=pigment_hash)


def validate(meshes, receipt_path=None):
    manifest = read_json(meshes/"manifest.json"); receipt = read_json(receipt_path) if receipt_path else None
    insist(manifest.get("schema") == "revolutionary.teamster.1" and manifest.get("asset") == NAME and manifest.get("units") == "metres", "Manifest identity/schema/units")
    insist(manifest.get("stage_axes") == "+X forward, +Y right, +Z up" and manifest.get("blender_axes") == "+X right, -Y forward, +Z up" and manifest.get("origin") == "wagon ground under bed center", "Manifest axis/pivot contract")
    insist(manifest.get("fbx_roundtrip") == "PASS bounds/triangles/UV/CORNER colors/opaque alpha/material", "Missing Blender round-trip record")
    anchors(manifest.get("anchors_stage_m"), "Manifest")
    meta = manifest["measurements"]
    insist(type(meta.get("triangles")) is int and 1000 < meta["triangles"] < 24000 and type(meta.get("vertices")) is int and 0 < meta["vertices"] <= 3*meta["triangles"], "Manifest geometry counts")
    insist(type(meta.get("materials")) is int and meta["materials"] == 1 and meta.get("color") == "Color" and meta.get("color_domain") == "CORNER" and number(meta.get("alpha")) == 1 and meta.get("uv") == "UVMap", "Manifest material/color/UV contract")
    source_bounds = bounds(meta.get("bounds_blender_m"), "Blender")
    stage_bounds = bounds(meta.get("bounds_stage_m"), "Stage")
    converted = [[-source_bounds[1][1], -source_bounds[1][0]], source_bounds[0], source_bounds[2]]
    same_bounds(stage_bounds, converted, .000001, "Manifest Blender/stage conversion mismatch")
    expected_hash = manifest.get("fbx_sha256")
    insist(isinstance(expected_hash, str) and re.fullmatch(r"[0-9a-f]{64}", expected_hash), "Manifest SHA-256")
    path = meshes/(NAME+".fbx"); before = path.stat()
    insist(path.is_file() and 27 < before.st_size <= 16*1024*1024, "FBX file size")
    raw = path.read_bytes(); after = path.stat()
    insist((before.st_size, before.st_mtime_ns) == (after.st_size, after.st_mtime_ns), "FBX changed during audit")
    insist(hashlib.sha256(raw).hexdigest() == expected_hash, "FBX checksum mismatch")
    measured = measure_fbx(raw)
    insist(measured["triangles"] == meta["triangles"] and measured["vertices"] == meta["vertices"], "FBX geometry count mismatch")
    same_bounds(measured["bounds"], source_bounds, .001, "FBX geometry bounds mismatch")
    backup = manifest.get("color_backup")
    if backup is not None:
        insist(isinstance(backup, dict) and backup.get("channels") == ["UVMap", "PigmentRG", "PigmentB"] and backup.get("space") == "linear RGB" and backup.get("ue_decode") == "float3(UV1.x, 1-UV1.y, UV2.x)", "Color backup contract")
        insist(measured["uv_channels"] == 3 and measured["pigment_hash"] == backup.get("corner_rgb_sha256"), "Actual FBX pigment UV values differ from authored colors")
    else:
        insist(measured["uv_channels"] == 1, "Unrecorded pigment channels")
    if receipt is None:
        return dict(asset=NAME, triangles=meta["triangles"], vertices=meta["vertices"], sha256=expected_hash,
                    uv_channels=measured["uv_channels"], pigment_hash=measured["pigment_hash"], receipt="not checked")
    insist(receipt.get("schema") == "revolutionary.teamster.import.1" and receipt.get("action") == "Teamster" and receipt.get("destination") == TARGET, "Receipt identity/schema/destination")
    names = receipt.get("objects")
    insist(isinstance(names, list) and len(names) == 2 and all(isinstance(n, str) for n in names) and set(names) == {NAME, MATERIAL}, "Receipt exact asset identities")
    insist(isinstance(receipt.get("engine"), str) and re.fullmatch(r"5\.(8|9)\.[0-9]+(?:[-+].+)?", receipt["engine"]), "Receipt engine version")
    insist(receipt.get("sha256") == expected_hash, "Stale or wrong receipt hash")
    insist(type(receipt.get("triangles")) is int and receipt["triangles"] == meta["triangles"], "Receipt triangle count")
    insist(type(receipt.get("materials")) is int and receipt["materials"] == 1 and type(receipt.get("simple_collision")) is int and receipt["simple_collision"] == 0, "Receipt material/collision contract")
    anchors(receipt.get("anchors_stage_m"), "Receipt")
    if backup is not None:
        insist(type(receipt.get("uv_channels")) is int and receipt["uv_channels"] == 3 and receipt.get("color_backup") == backup, "Receipt pigment channel contract")
    imported = bounds(receipt.get("bounds_cm"), "Receipt centimetres")
    same_bounds(imported, [[v*100 for v in pair] for pair in stage_bounds], .1, "Imported bounds, scale or pivot mismatch")
    return dict(asset=NAME, triangles=meta["triangles"], vertices=meta["vertices"], sha256=expected_hash, bounds_cm=imported)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--meshes", type=Path, required=True, help="Directory containing manifest.json and SM_RV_Teamster.fbx")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--receipt", type=Path, help="Unreal Teamster import receipt JSON")
    mode.add_argument("--source-only", action="store_true", help="Verify actual export without claiming an Unreal import")
    args = parser.parse_args(argv)
    try:
        result = validate(args.meshes, args.receipt)
        print(("TEAMSTER_SOURCE_PASS " if args.source_only else "TEAMSTER_EXPORT_PASS ")+json.dumps(result, sort_keys=True))
        return 0
    except (OSError, ValueError, TypeError, KeyError, IndexError, OverflowError, RecursionError, struct.error, zlib.error) as error:
        print("TEAMSTER_EXPORT_REJECT", error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
