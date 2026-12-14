"""Offline construction source and Unreal receipt checks using the original kit reader."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from fbx_probe import inspect_file
from kit_rules import read_json, local_file, require

MATERIAL = '/Game/Revolutionary/Kit/Atlas/M_RV_AlderBrook.M_RV_AlderBrook'
DWELLING = '/Game/Revolutionary/Kit/TimberDwelling/SM_TimberDwelling.SM_TimberDwelling'
IDS = ('Foundation', 'Frame')


def digest(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def bounds_cm(bounds):
    low, high = bounds
    return [[-100*high[1], -100*high[0], 100*low[2]],
            [-100*low[1], -100*low[0], 100*high[2]]]


def close_bounds(actual, expected, tolerance=.1):
    require(isinstance(actual, list) and len(actual) == 2, 'Expected minimum and maximum bounds')
    for row, target in zip(actual, expected):
        require(len(row) == 3 and all(type(v) in (int, float) and math.isfinite(v) for v in row), 'Nonfinite bounds')
        require(all(abs(a-b) <= tolerance for a, b in zip(row, target)), 'Bounds, axes or pivot differ')


def source_plan(root, kit_manifest):
    root = Path(root).resolve(strict=True)
    kit_manifest = Path(kit_manifest).resolve(strict=True)
    data = read_json(root/'manifest.json')
    require(data.get('schema') == 'revolutionary.homestead-construction.1', 'Wrong construction manifest')
    for key, expected in {'units':'m', 'up':'+Z', 'front':'-Y', 'cm_per_m':100,
                          'wall_footprint_m':[7.8,5.6], 'door_anchor_m':[0,-2.8,.436], 'material':'M_RV_AlderBrook'}.items():
        require(data.get(key) == expected, 'Construction contract differs at '+key)
    kit = read_json(kit_manifest)
    require(kit.get('schema') == 'revolutionary.alderbrook.1', 'Wrong original kit')
    dwelling = next(a for a in kit['assets'] if a['id'] == 'TimberDwelling')
    validation = read_json(root/'validation.json')
    require(validation.get('passed') is True and validation.get('errors') == [], 'Blender round trip did not pass')
    require(len(data['assets']) == 2 and {a['id'] for a in data['assets']} == set(IDS), 'Expected exactly two construction stages')
    rows = []
    for item in data['assets']:
        key = item['id']
        source = local_file(root, item['file'], '.fbx')
        require(item['file'] == f'SM_RV_TimberDwelling_{key}.fbx', 'Unexpected source identity')
        require(digest(source) == item['sha256'], 'Changed construction FBX')
        probe = inspect_file(source)
        require(probe['node'] == item['mesh'] and probe['triangles'] == item['triangles'], 'FBX identity or triangle count differs')
        require(probe['materials'] == ['M_RV_AlderBrook'] and probe['collision'] == [], 'Unexpected material or collision')
        close_bounds([probe['min_m'], probe['max_m']], item['bounds_m'], .00001)
        evidence = next(r for r in validation['files'] if r['file'] == item['file'])
        require(evidence['passed'] and not evidence['errors'] and evidence['triangles'] == item['triangles'], 'Stale Blender evidence')
        close_bounds(evidence['bounds_m'], item['bounds_m'], .001)
        low, high = item['bounds_m']
        final_low, final_high = dwelling['lods'][0]['bounds_m']
        require(all(a >= b-.015 for a,b in zip(low,final_low)) and all(a <= b+.015 for a,b in zip(high,final_high)), 'Stage leaves final house envelope')
        name = 'SM_TimberDwelling_'+key
        folder = '/Game/Revolutionary/Kit/TimberDwelling_'+key
        rows.append(dict(id=key, source=str(source), sha256=item['sha256'], triangles=item['triangles'],
                         name=name, folder=folder, object=f'{folder}/{name}.{name}', bounds_cm=bounds_cm(item['bounds_m'])))
    for key in ('BC','N_GL','ORM'):
        record = data['textures'][key]
        require(record['sha256'] == kit['textures'][key]['sha256'], 'Atlas differs from the finished house')
        require(digest(local_file(root,record['file'],'.png')) == record['sha256'], 'Changed construction atlas file')
    return dict(schema='revolutionary.homestead.plan.1', manifest_sha256=digest(root/'manifest.json'),
                kit_manifest_sha256=digest(kit_manifest), assets=rows, material=MATERIAL, dwelling=DWELLING,
                dwelling_bounds_cm=bounds_cm(dwelling['lods'][0]['bounds_m']), dwelling_triangles=dwelling['lods'][0]['triangles'],
                axis_mapping='100 * (-Y, -X, Z)', actor_scale=[1,1,1], entrance_local_cm=[280,0,43.6])


def check_receipt(plan, receipt, content=None):
    require(receipt.get('schema') == 'revolutionary.homestead.import.1' and receipt.get('action') in ('Import','Verify'), 'Wrong receipt')
    require(receipt['manifest_sha256'] == plan['manifest_sha256'] and receipt['kit_manifest_sha256'] == plan['kit_manifest_sha256'], 'Receipt source changed')
    require(receipt['engine'].startswith('5.9.') and receipt['material'] == MATERIAL and receipt['dwelling'] == DWELLING, 'Wrong engine or references')
    require(receipt['protected_content_unchanged'] is True and receipt['actor_scale'] == [1,1,1], 'Reference Content or actor scale changed')
    require(len(receipt['assets']) == 2 and {r['id'] for r in receipt['assets']} == set(IDS), 'Receipt stage identities differ')
    for expected in plan['assets']:
        actual = next(r for r in receipt['assets'] if r['id'] == expected['id'])
        for key in ('object','sha256','triangles'):
            require(actual[key] == expected[key], 'Receipt differs at '+key)
        require(actual['material'] == MATERIAL and actual['material_slots'] == 1 and actual['uv_channels'] == 1 and
                actual['simple_collision'] == 0 and actual['convex_collision'] == 0 and actual['lods'] == 1, 'Wrong imported mesh contract')
        close_bounds(actual['bounds_cm'], expected['bounds_cm'])
        package = expected['object'].split('.')[0].removeprefix('/Game/')+'.uasset'
        require(actual['package'] == package and len(actual['package_sha256']) == 64 and
                all(c in '0123456789abcdef' for c in actual['package_sha256']), 'Wrong saved package identity')
        if content is not None:
            path = Path(content)/actual['package']
            require(digest(path) == actual['package_sha256'], 'Staged package differs')
    return True


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--meshes', type=Path, required=True)
    parser.add_argument('--kit-manifest', type=Path, required=True)
    parser.add_argument('--receipt', type=Path)
    parser.add_argument('--content', type=Path)
    args = parser.parse_args()
    plan = source_plan(args.meshes, args.kit_manifest)
    if args.receipt:
        check_receipt(plan, read_json(args.receipt), args.content)
    print('PASS two homestead sources'+(' and verified Unreal receipt' if args.receipt else ''))
