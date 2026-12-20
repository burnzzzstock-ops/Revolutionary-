"""Produce a bounded source manifest for repository publication or auditing."""
from pathlib import Path
import base64
import json

root = Path(__file__).resolve().parent.parent
allowed_roots = {"docs", "prototype", "tools", "art", "production"}
allowed_top = {".gitignore", "AGENTS.md", "README.md"}
excluded = {".git", ".godot", "work", "builds", "__pycache__"}
allowed_suffixes = {".md", ".gd", ".uid", ".json", ".godot", ".tscn", ".cfg", ".ps1", ".py", ".png", ".jpg", ".import", ".cpp", ".h", ".cs", ".uproject", ".ini", ".sav", ".mjs", ".ksy"}
allowed_suffixes.update({".glb", ".inl"})
files = []
for path in sorted(root.rglob("*")):
    if not path.is_file():
        continue
    relative = path.relative_to(root)
    if any(part in excluded for part in relative.parts) or any(part in {"Generated", "Binaries", "Intermediate", "Saved", "DerivedDataCache", "Local", "build"} for part in relative.parts):
        continue
    if relative.parts[:3] == ("prototype", "assets", "generated"):
        continue
    if relative.parts[0] not in allowed_roots and relative.as_posix() not in allowed_top:
        continue
    release_extra = relative.as_posix() in {
        "production/Revolutionary/Tools/Release/RUNTIME-NOTICES.txt",
        "production/Revolutionary/Tools/Release/Play 4K.cmd",
        "production/Revolutionary/Tools/Release/Play 4K Ultra.cmd",
        "production/Revolutionary/Tools/Release/Play 1440p.cmd",
        "production/Revolutionary/Tools/Release/Try The Long Watch.cmd",
        "production/Revolutionary/Tools/Release/Try Birch Road.cmd",
    }
    if not release_extra and path.suffix not in allowed_suffixes and path.name not in allowed_top and path.name not in {".gitignore", ".gitattributes"}:
        continue
    if path.stat().st_size > 2_000_000:
        raise ValueError(f"Source artifact is unexpectedly large: {relative}")
    binary = path.suffix in {".png", ".jpg", ".sav", ".glb"}
    files.append({
        "path": relative.as_posix(),
        "encoding": "base64" if binary else "utf-8",
        "content": base64.b64encode(path.read_bytes()).decode("ascii") if binary else path.read_text(encoding="utf-8-sig"),
    })
print(json.dumps(files, ensure_ascii=True))
