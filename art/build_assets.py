"""Portable, CPU-only generator. Requires Python 3.10+ and Blender 4.5 LTS."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys


def main():
    root = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--blender', default='blender', help='Executable name or path')
    parser.add_argument('--output', type=Path, default=root / 'build' / 'AlderBrook')
    parser.add_argument('--threads', type=int, default=4)
    parser.add_argument('--village', action='store_true', help='Also save the populated village .blend; never render')
    opts = parser.parse_args()
    executable = shutil.which(opts.blender)
    if executable is None:
        candidate = Path(opts.blender).expanduser()
        executable = str(candidate.resolve()) if candidate.is_file() else None
    if executable is None:
        parser.error('Blender was not found. Supply --blender or put Blender on PATH.')
    if opts.threads < 1:
        parser.error('--threads must be positive')
    output = opts.output.expanduser().resolve()
    if output.exists() and any(output.iterdir()):
        parser.error('Use an empty output folder to avoid mixing generated kits. Nothing was deleted.')
    output.mkdir(parents=True, exist_ok=True)
    environment = os.environ.copy()
    user_files = output / '.blender-user'
    environment['BLENDER_USER_RESOURCES'] = str(user_files)
    for suffix in ('CONFIG', 'SCRIPTS', 'EXTENSIONS', 'DATAFILES'):
        folder = user_files / suffix.lower()
        folder.mkdir(parents=True, exist_ok=True)
        environment['BLENDER_USER_' + suffix] = str(folder)
    environment['PYTHONDONTWRITEBYTECODE'] = '1'
    scripts = [('build.py', []), ('verify_fbx.py', []), ('verify_contract.py', [])]
    if opts.village:
        scripts.append(('village.py', ['--no-render']))
    for script, extra in scripts:
        command = [executable, '--background', '--factory-startup', '--threads', str(opts.threads),
                   '--python-exit-code', '2', '--python', str(root / 'src' / script), '--', str(output), *extra]
        print('Running', script, flush=True)
        subprocess.run(command, check=True, env=environment)
    print('Generated and verified:', output)


if __name__ == '__main__':
    try:
        main()
    except subprocess.CalledProcessError as exc:
        sys.exit(exc.returncode)
