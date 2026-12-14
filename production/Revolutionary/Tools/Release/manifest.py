"""Portable SHA-256 inventory of a release tree or selected Unreal source roots."""
import argparse
import hashlib
import json
from pathlib import Path
import stat
import sys

ROOTS = {"Campaign", "Config", "Source", "Content", "Build", "Plugins", "ArtPipeline", "Tests",
         "Tools", "Preview", "Shaders", "Platforms", "Schemas"}
GENERATED = {"Binaries", "DerivedDataCache", "Intermediate", "Saved", "__pycache__", ".git", ".vs"}
# UE writes these two order traces during editor/cooker startup. Other Build
# files and every Config file remain source inputs and must match exactly.
GENERATED_SOURCE_FILES = {
    "build/windows/fileopenorder/cookeropenorder.log",
    "build/windows/fileopenorder/editoropenorder.log",
}


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def inventory(root, mode):
    root = root.resolve(strict=True)
    rows = []
    seen = set()

    def visit(directory):
        for path in sorted(directory.iterdir(), key=lambda p: p.name):
            if mode == "source":
                if directory == root and path.name not in ROOTS and path.suffix != ".uproject":
                    continue
                if path.name in GENERATED or path in (root / "Preview/Generated", root / "Tests/build"):
                    continue
                if path.relative_to(root).as_posix().casefold() in GENERATED_SOURCE_FILES:
                    continue
            info = path.lstat()
            if path.is_symlink() or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                raise ValueError(f"Link or reparse point: {path}")
            rel = path.relative_to(root).as_posix()
            if rel.casefold() in seen:
                raise ValueError(f"Case collision: {rel}")
            seen.add(rel.casefold())
            if path.is_dir():
                visit(path)
            elif path.is_file():
                if path.suffix.lower() in {".pfx", ".pem", ".key", ".p12", ".keystore"} or path.name == ".env":
                    raise ValueError(f"Keep private configuration outside release inputs: {rel}")
                if mode == "source" and path.suffix.lower() in {
                        ".uasset", ".umap", ".ubulk", ".uexp", ".fbx", ".wav", ".png", ".jpg", ".jpeg"}:
                    with path.open("rb") as stream:
                        if not info.st_size or stream.read(64).startswith(b"version https://git-lfs.github.com/spec/"):
                            raise ValueError(f"Empty asset or LFS placeholder: {rel}")
                digest = sha(path)
                after = path.stat()
                if (info.st_size, info.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
                    raise ValueError(f"Changed during hashing: {rel}")
                rows.append(dict(path=rel, bytes=info.st_size, sha256=digest))
            else:
                raise ValueError(f"Unsupported input: {path}")
    visit(root)
    if not rows:
        raise ValueError("No files to inventory")
    return {"schema": 1, "mode": mode, "files": rows}


def write_json(dest, data):
    with dest.open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(data, stream, sort_keys=True, indent=2, allow_nan=False)
        stream.write("\n")


def create(root, dest, mode):
    if dest.resolve().is_relative_to(root.resolve()):
        raise ValueError("Manifest must live outside input tree")
    data = inventory(root, mode)
    write_json(dest, data)
    print(f"{len(data['files'])} {mode} files | SHA256 {sha(dest)} | {dest}")
    return data


def verify(root, dest, mode, pin=None):
    if pin and sha(dest) != pin.lower():
        raise ValueError(f"Manifest SHA256 mismatch: {dest}")
    expected = json.loads(dest.read_text(encoding="utf-8"))
    actual = inventory(root, mode)
    if expected != actual:
        old = {row["path"]: row for row in expected["files"]}
        new = {row["path"]: row for row in actual["files"]}
        changes = sorted(p for p in old.keys() | new.keys() if old.get(p) != new.get(p))
        raise ValueError(f"Inventory mismatch: {changes[:10] or 'schema, mode or ordering'}")
    print(f"Verified {len(actual['files'])} {mode} files | {dest}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["create", "verify"])
    parser.add_argument("root", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--mode", choices=["source", "artifact"], default="artifact")
    parser.add_argument("--pin", help="Expected manifest SHA256 from a trusted record")
    args = parser.parse_args()
    try:
        if args.action == "create":
            create(args.root, args.manifest, args.mode)
        else:
            verify(args.root, args.manifest, args.mode, args.pin)
    except (OSError, ValueError, KeyError, TypeError) as error:
        sys.exit(f"ERROR: {error}")
