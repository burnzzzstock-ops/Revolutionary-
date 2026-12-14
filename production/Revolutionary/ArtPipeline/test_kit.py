"""Small synthetic Blender-style records exercise the full offline path without the editor."""
import copy
from functools import cache
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
import zlib

from kit_rules import (SLOT, assert_vacant, build_plan, checked_plan, check_measurement, digest,
                       local_file, make_destination, read_json, safe_name, to_centimetres)


def fbx(path, detailed=True, unit=100, bad_uv=False, material=SLOT):
    """Two triangles in LOD0, one in LOD1, one material, optional UCX hull."""
    data = bytearray(b"Kaydara FBX Binary  \0\x1a\0" + struct.pack("<I", 7400))
    def prop(val):
        if isinstance(val, str):
            return b"S" + struct.pack("<I", len(val)) + val.encode("ascii")
        if isinstance(val, tuple):
            code = "d" if val[0] == "d" else "i"
            chunk = zlib.compress(struct.pack(f"<{len(val)-1}{code}", *val[1:]))
            return code.encode() + struct.pack("<III", len(val)-1, 1, len(chunk)) + chunk
        return b"I" + struct.pack("<i", val)

    def emit(name, fields=(), children=()):
        pos = len(data)
        values = b"".join(map(prop, fields))
        data.extend(bytes(13) + name.encode() + values)
        for child in children:
            emit(*child)
        struct.pack_into("<IIIB", data, pos, len(data), len(fields), len(values), len(name))

    axes = dict(UpAxis=2, FrontAxis=1, CoordAxis=0, UpAxisSign=1, FrontAxisSign=-1,
                CoordAxisSign=1, UnitScaleFactor=unit)
    props = [("P", (k, "", "", "", v)) for k, v in axes.items()]
    emit("GlobalSettings", (), [("Properties70", (), props)])
    verts = ("Vertices", (("d", -1,-3,0, 1,-3,1, -1,1,0, 1,1,1),))
    faces = ("i", 0,1,-3, 1,3,-3) if detailed else ("i", 0,1,-3)
    mesh = "SM_RV_SupplyWagon"
    nodes = [
        ("Model", (10, mesh, "Mesh"), [("Properties70",)]),
        ("Material", (30, material, "")),
        ("Geometry", (20, mesh, "Mesh"),
            [verts, ("PolygonVertexIndex", (faces,)),
             ("LayerElementUV", (), [("UV", (("d", .1,.1,.2,.1,.2, 2.0 if bad_uv else .2),))])])]
    links = [(10, 0), (20, 10), (30, 10)]
    if detailed:
        hull = "UCX_" + mesh + "_00"
        nodes.extend([("Model", (11, hull, "Mesh")), ("Geometry", (21, hull, "Mesh"), [verts])])
        links.extend([(11, 0), (21, 11)])
    emit("Objects", (), nodes)
    emit("Connections", (), [("C", ("OO", *link)) for link in links])
    path.write_bytes(data)


@cache
def flat_png():
    def chunk(k, raw):
        return struct.pack(">I", len(raw)) + k + raw + struct.pack(">I", zlib.crc32(k + raw))
    header = struct.pack(">IIBBBBB", 4096, 4096, 8, 2, 0, 0, 0)
    compressor = zlib.compressobj(1)
    row = bytes(1 + 4096 * 3)
    blocks = b"".join(compressor.compress(row) for _ in range(4096)) + compressor.flush()
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", blocks) + chunk(b"IEND", b""))


def fixture(root):
    png = flat_png()
    (root / "Textures").mkdir()
    textures = {}
    for code in ("BC", "ORM", "N_GL"):
        p = root / "Textures" / f"T_RV_AlderBrook_{code}.png"
        p.write_bytes(png)
        textures[code] = dict(file=p.relative_to(root).as_posix(), sha256=digest(p))
    lods = []
    for i in (0, 1):
        p = root / f"lod{i}.fbx"
        fbx(p, not i)
        lods.append(dict(file=p.name, sha256=digest(p), level=i, triangles=2-i,
                         bounds_m=[[-1,-3,0], [1,1,1]],
                         collision=[] if i else ["UCX_SM_RV_SupplyWagon_00"]))
    item = dict(id="SupplyWagon", mesh="SM_RV_SupplyWagon", front="-Y", pivot="ground",
                dimensions_m=[2,4,1], pivot_offset_to_center_m=[0,-1,.5],
                material_slots=[SLOT], lods=lods)
    return dict(schema="revolutionary.alderbrook.1", kit="AlderBrook", units="m", up="+Z",
                front="-Y", cm_per_m=100, material_slots=[SLOT], surface_grid_size=[6,6],
                textures=textures, assets=[item])


class KitTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory(dir=Path(__file__).parent)
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.manifest = self.root / "manifest.json"
        self.data = fixture(self.root)
        self.write_manifest()

    def write_manifest(self):
        self.manifest.write_text(json.dumps(self.data), encoding="utf-8")

    def test_plan_replay_and_edits(self):
        plan = build_plan(self.manifest)
        item = plan["meshes"][0]
        self.assertEqual(item["size_cm"], [400, 200, 100])
        self.assertEqual(item["center_cm"], [100, 0, 50])
        self.assertEqual(item["ucx_count"], 1)
        self.assertEqual(item["object"], "/Game/Revolutionary/Kit/SupplyWagon/SM_SupplyWagon.SM_SupplyWagon")
        path = self.root / "plan.json"
        path.write_text(json.dumps(plan))
        self.assertEqual(checked_plan(path), plan)
        item["folder"] = "/Game/Unrelated"
        path.write_text(json.dumps(plan))
        with self.assertRaises(ValueError):
            checked_plan(path)

    def test_data_corruption(self):
        (self.root / "lod0.fbx").write_bytes(b"broken")
        with self.assertRaisesRegex(ValueError, "hash"):
            build_plan(self.manifest)

    def test_mesh_fields_are_measured(self):
        for kwargs in [dict(unit=1), dict(bad_uv=True), dict(material="Other")]:
            with self.subTest(kwargs):
                path = self.root / "lod0.fbx"
                fbx(path, **kwargs)
                self.data["assets"][0]["lods"][0]["sha256"] = digest(path)
                self.write_manifest()
                with self.assertRaises(ValueError):
                    build_plan(self.manifest)

    def test_contract_mismatches(self):
        for keys, changed in [(("front",), "+Y"), (("cm_per_m",), 1),
                              (("assets", 0, "pivot_offset_to_center_m"), [0,0,0]),
                              (("assets", 0, "lods", 0, "collision"), []),
                              (("assets", 0, "lods", 1, "triangles"), 999)]:
            with self.subTest(keys):
                altered = copy.deepcopy(self.data)
                obj = altered
                for key in keys[:-1]:
                    obj = obj[key]
                obj[keys[-1]] = changed
                self.manifest.write_text(json.dumps(altered))
                with self.assertRaises(ValueError):
                    build_plan(self.manifest)

    def test_stale_blender_result(self):
        (self.root / "validation.json").write_text('{"passed":true,"files":[]}')
        with self.assertRaisesRegex(ValueError, "Blender validation"):
            build_plan(self.manifest)

    def test_texture_integrity(self):
        path = self.root / self.data["textures"]["BC"]["file"]
        path.write_bytes(path.read_bytes()[:-1] + b"X")
        with self.assertRaisesRegex(ValueError, "PNG"):
            build_plan(self.manifest)

    def test_duplicate_ids_and_duplicate_json_keys(self):
        self.data["assets"] *= 2
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            build_plan(self.manifest)
        self.manifest.write_text('{"a":1,"a":2}')
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            read_json(self.manifest)

    def test_names_and_paths(self):
        for word in ("..", "a/b", "A:B", "CON", "aux", "Hive.Mouse", " "):
            with self.assertRaises(ValueError):
                safe_name(word)
        for word in ("../oops.fbx", "D:\\file.fbx", "/etc/file.fbx", "lod0.fbx:stream"):
            with self.assertRaises(ValueError):
                local_file(self.root, word, ".fbx")
        with self.assertRaises(ValueError):
            build_plan(self.manifest, ["Unknown"])

    def test_destinations_checked_before_writes(self):
        rows = [make_destination("Kit", x) for x in ("Barrel", "Crate")]
        with self.assertRaisesRegex(ValueError, "already in use"):
            assert_vacant(rows, lambda s: s.endswith("/Crate"))
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            assert_vacant(rows * 2, lambda s: False)

    def test_axis_permutation_and_postimport_checks(self):
        dims, center = to_centimetres([[-2,-5,-1], [1,5,1]])
        self.assertEqual(dims, [1000,300,200])
        self.assertEqual(center, [0,50,0])
        check_measurement("size", [1000.02,300,200], dims)
        for bad in ([10,3,2], [300,1000,200], [100000,30000,20000], [float("nan"),3,2]):
            with self.assertRaises(ValueError):
                check_measurement("size", bad, dims)

