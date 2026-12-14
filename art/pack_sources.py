"""Make a small deterministic source archive; generated assets are never included."""
import argparse
from pathlib import Path
import zipfile

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, default=Path('alder-brook-source.zip'))
args = parser.parse_args()
files = [root / name for name in ('.gitignore', 'README.md', 'VALIDATION.md',
         'build_assets.py', 'pack_sources.py', 'source-provenance.json')]
files += sorted((root / 'src').glob('*.py'))
files += sorted((root / 'evidence').glob('*.json'))
assert files and all(path.is_file() for path in files)
assert all(path.stat().st_size < 256_000 for path in files), 'A source file is unexpectedly large'
args.output.parent.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(args.output, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
    for path in sorted(files):
        name = 'alder-brook-source/' + path.relative_to(root).as_posix()
        info = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o100644 << 16
        archive.writestr(info, path.read_bytes(), compresslevel=9)
with zipfile.ZipFile(args.output) as archive:
    assert archive.testzip() is None
    assert len(archive.namelist()) == len(files)
print(f'Packed {len(files)} source/report files; {args.output.stat().st_size:,} bytes')
