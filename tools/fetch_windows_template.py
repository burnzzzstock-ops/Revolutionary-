"""Fetch official Godot export templates and extract Windows runtime only.

Keeps downloads inside the requested build directory. No global installation.
"""
from pathlib import Path
import argparse
import hashlib
import json
import urllib.request
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--version", default="4.7.2-stable")
parser.add_argument("--destination", required=True)
args = parser.parse_args()
destination = Path(args.destination).resolve()
destination.mkdir(parents=True, exist_ok=True)
request = urllib.request.Request(
    f"https://api.github.com/repos/godotengine/godot-builds/releases/tags/{args.version}",
    headers={"User-Agent": "Revolutionary-prototype-build"},
)
with urllib.request.urlopen(request, timeout=45) as response:
    release = json.load(response)
name = f"Godot_v{args.version}_export_templates.tpz"
asset = next(item for item in release["assets"] if item["name"] == name)
archive = destination / name
expected_size = int(asset["size"])
if not archive.exists() or archive.stat().st_size != expected_size:
    print(f"Downloading official template archive ({expected_size // 1024 // 1024} MiB)", flush=True)
    request = urllib.request.Request(asset["browser_download_url"], headers={"User-Agent": "Revolutionary-prototype-build"})
    with urllib.request.urlopen(request, timeout=90) as response, archive.open("wb") as output:
        downloaded = 0
        next_report = 128 * 1024 * 1024
        while chunk := response.read(4 * 1024 * 1024):
            output.write(chunk)
            downloaded += len(chunk)
            if downloaded >= next_report:
                print(f"Downloaded {downloaded // 1024 // 1024} MiB", flush=True)
                next_report += 128 * 1024 * 1024
    if archive.stat().st_size != expected_size:
        raise RuntimeError("Template archive length does not match GitHub release metadata")
digest = asset.get("digest")
if digest and digest.startswith("sha256:"):
    expected = digest.split(":", 1)[1]
    with archive.open("rb") as stream:
        actual = hashlib.file_digest(stream, "sha256").hexdigest()
    if actual != expected:
        raise RuntimeError("Official asset digest mismatch")
    print("Official SHA-256 verified", flush=True)
with zipfile.ZipFile(archive) as zipped:
    for name in ("windows_release_x86_64.exe", "windows_debug_x86_64.exe"):
        member = next(item for item in zipped.infolist() if item.filename.endswith("/" + name))
        target = destination / name
        with zipped.open(member) as source, target.open("wb") as output:
            while chunk := source.read(4 * 1024 * 1024):
                output.write(chunk)
        print(f"Extracted {target.name}: {target.stat().st_size} bytes", flush=True)
print("Windows templates ready", flush=True)
