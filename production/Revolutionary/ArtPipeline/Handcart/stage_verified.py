"""Copy only three verified handcart packages without replacing existing Content."""
import argparse
import json
from pathlib import Path
import shutil

from check_export import plan, verify_receipt, sha, require


def snapshot(root):
    return {p.relative_to(root).as_posix(): sha(p)
            for p in sorted(root.rglob('*')) if p.is_file()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--assets', type=Path, required=True)
    parser.add_argument('--pipeline', type=Path, default=Path(__file__).resolve().parent.parent)
    parser.add_argument('--kit-manifest', type=Path, required=True)
    parser.add_argument('--receipt', type=Path, required=True)
    parser.add_argument('--from-content', type=Path, required=True)
    parser.add_argument('--to-content', type=Path, required=True)
    parser.add_argument('--evidence', type=Path, required=True)
    args = parser.parse_args()
    source, target = args.from_content.resolve(strict=True), args.to_content.resolve(strict=True)
    require(source != target and source not in target.parents and target not in source.parents,
            'Separate Content trees are required')
    require(not args.evidence.exists() and args.evidence.parent.is_dir(), 'Evidence file must be fresh')
    expected = plan(args.assets, args.pipeline, args.kit_manifest)
    receipt = json.loads(args.receipt.read_text(encoding='utf8'))
    require(receipt['action'] == 'Verify', 'Require a separate editor verification receipt')
    verify_receipt(expected, receipt, source)
    packages = {r['package']: r['package_sha256'] for r in receipt['assets']}
    before = snapshot(target)
    protected = {k: v for k, v in receipt['protected_content_sha256'].items() if k not in packages}
    require(before == protected, 'Receiving Content differs from the verified project copy')
    for name in packages:
        destination = target / name
        require(destination.is_relative_to(target) and not destination.parent.exists(),
                'Stage destination must be vacant')
    for name, digest in packages.items():
        destination = target / name
        destination.parent.mkdir(parents=True, exist_ok=False)
        with (source / name).open('rb') as incoming, destination.open('xb') as outgoing:
            shutil.copyfileobj(incoming, outgoing)
        require(sha(destination) == digest, 'Copied package hash differs')
    after = snapshot(target)
    require(set(after) - set(before) == set(packages)
            and all(after.get(k) == v for k, v in before.items()), 'Unexpected Content change')
    result = dict(schema='revolutionary.handcart.staged.1',
                  verified_receipt_sha256=sha(args.receipt),
                  existing_files_unchanged=len(before), packages=packages)
    with args.evidence.open('x', encoding='utf8') as stream:
        json.dump(result, stream, indent=2)
    print('PASS staged only three handcart meshes and preserved all existing Content')


if __name__ == '__main__':
    main()
