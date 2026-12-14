"""Run from a source checkout. All mutation is in a fresh local scratch copy."""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import json
import shutil
import unittest
from rig_contract import validate, inspect_fbx


class Contract(unittest.TestCase):
    def test_original(self):
        result = validate(KIT)["files"]
        self.assertEqual(len(result), 14)
        self.assertGreater(result["SK_RV_Civilian.fbx"]["triangles"],result["SK_RV_Civilian_LOD1.fbx"]["triangles"])

    def test_invalid(self):
        with TemporaryDirectory(dir=SCRATCH) as folder:
            root = Path(folder)
            for filename in [*validate(KIT)["files"], "manifest.json", "validation.json"]:
                shutil.copyfile(KIT/filename, root/filename)
            for name, change in [
                ("scale", lambda d: d.update(cm_per_m=1)),
                ("orientation", lambda d: d.update(front="+X")),
                ("chain", lambda d: d["bones"][5].update(parent="root")),
                ("texture", lambda d: d["textures"].update(BC="../foreign.png")),
                ("mesh", lambda d: d["models"][2].update(triangles=20000)),
                ("civilian", lambda d: d.update(models=[m for m in d["models"] if m["name"]!="SK_RV_Civilian"])),
                ("missing adult", lambda d: d.update(models=[m for m in d["models"] if m["name"]!="SK_RV_EnochPike"])),
                ("missing reduced head", lambda d: d.update(models=[m for m in d["models"] if m["name"]!="SK_RV_ReubenFiske_LOD1"])),
                ("duplicated identity", lambda d: d["models"].append(d["models"][0])),
                ("skin", lambda d: d["models"][0].update(vertices=17)),
                ("timing", lambda d: d["actions"][0].update(frames=[1, 25])),
                ("rate", lambda d: d["locomotion"].update(walk_cm_s=100)),
                ("motion", lambda d: d["locomotion"].update(root_motion=True)),
                ("dye", lambda d: d["surface_grid_bottom_to_top"].reverse()),
            ]:
                with self.subTest(name=name):
                    doc = json.loads((KIT/"manifest.json").read_text())
                    change(doc)
                    (root/"manifest.json").write_text(json.dumps(doc))
                    with self.assertRaises(ValueError):
                        validate(root)
            shutil.copyfile(KIT/"manifest.json", root/"manifest.json")
            (root/"A_RV_Walk.fbx").write_bytes(b"bad")
            with self.assertRaisesRegex(ValueError,"checksum"):
                validate(root)

    def test_identity_and_bind(self):
        rows = {m["name"]:m for m in json.loads((KIT/"manifest.json").read_text())["models"]}
        name = "SK_RV_EnochPike"
        data = (KIT/(name+".fbx")).read_bytes()
        with self.assertRaisesRegex(ValueError,"identity"):
            inspect_fbx(data, "SK_RV_ReubenFiske", rows[name])
        altered = {}
        inspect_fbx(data, name, rows[name], altered)
        altered["head"] = (0.0,)*32
        with self.assertRaisesRegex(ValueError,"bind differs"):
            inspect_fbx(data, name, rows[name], altered)

    def test_swapped_clip(self):
        with self.assertRaisesRegex(ValueError,"time range"):
            inspect_fbx((KIT/"A_RV_Idle.fbx").read_bytes(), "A_RV_Walk", {})


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("kit", type=Path)
    parser.add_argument("scratch", type=Path)
    args = parser.parse_args()
    KIT, SCRATCH = args.kit, args.scratch
    SCRATCH.mkdir(exist_ok=True, parents=True)
    unittest.main(argv=["test_contract"],verbosity=2)
