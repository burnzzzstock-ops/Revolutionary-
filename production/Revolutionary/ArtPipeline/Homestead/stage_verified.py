"""Copy exactly two separately verified packages without replacing Content."""
import argparse
import json
from pathlib import Path
import shutil

from check import source_plan, check_receipt, digest, read_json, require


def snapshot(root):
    return {p.relative_to(root).as_posix():digest(p) for p in sorted(root.rglob('*')) if p.is_file()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--meshes', type=Path, required=True)
    parser.add_argument('--kit-manifest', type=Path, required=True)
    parser.add_argument('--receipt', type=Path, required=True)
    parser.add_argument('--from-content', type=Path, required=True)
    parser.add_argument('--to-content', type=Path, required=True)
    parser.add_argument('--evidence', type=Path, required=True)
    args = parser.parse_args()
    source, target = args.from_content.resolve(strict=True), args.to_content.resolve(strict=True)
    require(source != target and source not in target.parents and target not in source.parents, 'Separate Content trees are required')
    require(not args.evidence.exists() and args.evidence.parent.is_dir(), 'Evidence file must be fresh')
    plan = source_plan(args.meshes,args.kit_manifest)
    receipt = read_json(args.receipt)
    require(receipt['action'] == 'Verify', 'Require the separate editor verification receipt')
    check_receipt(plan,receipt,source)
    expected = {r['package']:r['package_sha256'] for r in receipt['assets']}
    before = snapshot(target)
    for name,sha in receipt['protected_content_sha256'].items():
        if name not in expected:
            require(before.get(name) == sha, 'Existing Content differs from the verified project copy')
    for name in expected:
        destination = target/name
        require(destination.is_relative_to(target) and not destination.parent.exists(), 'Stage destination must be vacant')
    for name,sha in expected.items():
        destination = target/name
        destination.parent.mkdir(parents=True,exist_ok=False)
        with (source/name).open('rb') as incoming, destination.open('xb') as outgoing:
            shutil.copyfileobj(incoming,outgoing)
        require(digest(destination) == sha, 'Copied package hash differs')
    after = snapshot(target)
    require(set(after)-set(before) == set(expected) and all(after.get(k) == v for k,v in before.items()), 'Unexpected Content change')
    result = dict(schema='revolutionary.homestead.staged.1',verified_receipt_sha256=digest(args.receipt),
                  existing_files_unchanged=len(before),packages=expected)
    with args.evidence.open('x',encoding='utf8') as stream:
        json.dump(result,stream,indent=2)
    print('PASS staged only the two verified construction meshes and preserved all existing Content')


if __name__ == '__main__':
    main()
