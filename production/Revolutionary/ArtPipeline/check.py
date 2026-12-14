"""Check Alder Brook outside Unreal. No arguments runs isolated tests."""
import argparse
import json
from pathlib import Path
import struct
import sys
import unittest
import zlib

from kit_rules import build_plan


def main():
    if len(sys.argv) == 1:
        import test_kit
        suite = unittest.defaultTestLoader.loadTestsFromModule(test_kit)
        return 0 if unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful() else 1
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="Blender kit manifest.json")
    parser.add_argument("--asset", action="append", default=[], help="Short ID. Repeat for a subset.")
    parser.add_argument("--kit-name", default="Kit", help="New folder under /Game/Revolutionary")
    parser.add_argument("--plan", type=Path, help="Write a reviewed import plan to a new JSON path")
    args = parser.parse_args()
    try:
        plan = build_plan(args.manifest, args.asset, args.kit_name)
        for item in plan["meshes"]:
            size = " x ".join(f"{v:.1f}" for v in item["size_cm"])
            counts = "/".join(str(lod["triangles"]) for lod in item["lods"])
            print(f"{item['id']:<20} {size} cm   {counts} triangles   {item['ucx_count']} UCX")
        print(f"Verified {len(plan['meshes'])} static mesh pairs and 3 atlases offline.")
        print("Blender round-trip report matched." if plan["blender_checked"]
              else "No Blender round-trip report found. Only offline checks ran.")
        if args.plan:
            with args.plan.open("x", encoding="utf-8") as file:
                json.dump(plan, file, indent=2, allow_nan=False)
                file.write("\n")
            print(f"Wrote {args.plan.resolve()}")
        return 0
    except (OSError, ValueError, IndexError, TypeError, KeyError, OverflowError, struct.error,
            zlib.error) as exc:
        print(f"Kit rejected. {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
