"""Reimport the Alder Brook kit into isolated scenes and verify the shipped data.

blender -b --factory-startup --python-exit-code 1 -P verify_fbx.py -- PATH
PATH is the kit directory containing manifest.json. Writes validation.json there.
This checks the Blender FBX round trip, not the Unreal importer or gameplay.
"""

import hashlib
import json
from pathlib import Path
import sys

import bpy
import numpy as np


MATERIAL = 'M_RV_AlderBrook'
METRE_TOL = .001
ATLAS_GRID = 6
CELL_PIXELS = 4096 / ATLAS_GRID
MIN_PADDING = 10


def values(collection, key, width, dtype=np.float32):
    dst = np.empty(len(collection)*width, dtype=dtype)
    collection.foreach_get(key, dst)
    return dst.reshape(-1, width)


def shells(points, triangles, cross, edges, errors):
    """Measure volume per connected shell so one inverted part cannot hide."""
    parent = np.arange(len(points))
    a, b = edges.T
    while True:
        u, v = parent[a], parent[b]
        if np.array_equal(u, v):
            break
        np.minimum.at(parent, np.maximum(u, v), np.minimum(u, v))
        while not np.array_equal(parent, parent[parent]):
            parent = parent[parent]
    _, labels = np.unique(parent[triangles[:, 0]], return_inverse=True)
    signed = np.einsum('ij,ij->i', points[triangles[:, 0]], cross)
    volumes = np.bincount(labels, weights=signed)/6
    bad = int((volumes <= 0).sum())
    if bad:
        errors.append(f'{bad} inward or zero-volume shells')
    return len(volumes)


def inspect_geometry(obj, errors, convex=False):
    """Inspect the world-space tessellation without altering the imported mesh."""
    mesh = obj.data
    mesh.calc_loop_triangles()
    if not len(mesh.loop_triangles):
        raise ValueError(f'{obj.name} has no triangles')
    matrix = np.array(obj.matrix_world, dtype=np.float64)
    p = values(mesh.vertices, 'co', 3) @ matrix[:3, :3].T + matrix[:3, 3]
    if not np.isfinite(p).all():
        raise ValueError(f'{obj.name} contains nonfinite coordinates')
    tri = values(mesh.loop_triangles, 'vertices', 3, np.int32)
    a, b, c = p[tri].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    length = np.linalg.norm(cross, axis=1)
    if (length <= 1e-12).any():
        errors.append(f'{int((length <= 1e-12).sum())} degenerate triangles')
    if np.unique(tri).size != len(p):
        errors.append('unreferenced vertices')
    if values(mesh.edges, 'is_loose', 1, np.bool_).any():
        errors.append('loose edges')

    # A closed, consistently wound shell has exactly one edge in each direction.
    edges = np.stack((tri.ravel(), np.roll(tri, -1, axis=1).ravel()), axis=1)
    src, dst = edges.astype(np.int64).T
    forward = np.sort(src*len(p) + dst)
    reverse = np.sort(dst*len(p) + src)
    if (np.diff(forward) == 0).any() or not np.array_equal(forward, reverse):
        errors.append('open, nonmanifold or misoriented edges')
    count = shells(p, tri, cross, edges, errors)
    if convex:
        # Every vertex must be on or inside each outward face plane.
        normals = cross/np.maximum(length[:, None], 1e-24)
        offsets = np.einsum('ij,ij->i', a, normals)
        if count != 1 or any((row @ p.T > off + .00002).any()
                             for row, off in zip(normals, offsets)):
            errors.append('UCX must be one convex solid')
    return {
        'triangles': len(tri),
        'vertices': len(p),
        'shells': count,
        'bounds_m': np.stack((p.min(axis=0), p.max(axis=0))).round(7).tolist(),
        'dimensions_m': np.ptp(p, axis=0).round(7).tolist(),
        'origin_m': matrix[:3, 3].round(7).tolist(),
    }


def inspect_surface(obj, errors):
    mesh = obj.data
    names = [slot.material.name if slot.material else None for slot in obj.material_slots]
    if names != [MATERIAL] or values(mesh.polygons, 'material_index', 1, np.int32).any():
        errors.append(f'expected only {MATERIAL}, found {names}')
    if not mesh.uv_layers:
        errors.append('missing UV0')
        return {}
    uv = values(mesh.uv_layers[0].uv, 'vector', 2).astype(np.float64)
    if len(uv) != len(mesh.loops) or not np.isfinite(uv).all():
        errors.append('invalid UV0 corner data')
        return {}
    if uv.min() < 0 or uv.max() > 1:
        errors.append('UV0 outside [0,1]')
    loops = values(mesh.loop_triangles, 'loops', 3, np.int32)
    a, b, c = uv[loops].transpose(1, 0, 2)
    d, e = b-a, c-a
    collapsed = int((np.abs(d[:, 0]*e[:, 1]-d[:, 1]*e[:, 0]) <= 1e-16).sum())
    if collapsed:
        errors.append(f'{collapsed} collapsed UV triangles')
    scaled = uv*ATLAS_GRID
    cells = np.floor(scaled)
    if (np.ptp(cells[loops], axis=1) > 0).any():
        errors.append('UV triangle crosses an atlas cell boundary')
    padding = float(np.abs(scaled-np.rint(scaled)).min()*CELL_PIXELS)
    if padding < MIN_PADDING-.001:
        errors.append(f'UV0 gutter below {MIN_PADDING} pixels')
    return {
        'materials': names,
        'uv0': {
            'corners': len(uv),
            'cells_used': len(np.unique(cells, axis=0)),
            'min_padding_px': round(padding, 4),
            'collapsed_triangles': collapsed,
        },
    }


def check_file(root, asset, lod, index, result):
    errors = result['errors']
    path = (root / lod['file']).resolve()
    if root not in path.parents or path.suffix.lower() != '.fbx':
        raise ValueError('expected an FBX inside the kit directory')
    result['sha256'] = hashlib.sha256(path.read_bytes()).hexdigest()
    if result['sha256'] != lod['sha256']:
        errors.append('FBX checksum differs from manifest')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if bpy.ops.import_scene.fbx(filepath=str(path)) != {'FINISHED'}:
        raise ValueError('FBX import cancelled')
    bpy.context.view_layer.update()
    objects = {obj.name: obj for obj in bpy.context.scene.objects}
    main = lod.get('mesh', asset['mesh'])
    expected = lod['collision']
    if (not index and not expected) or (index and expected):
        errors.append('expected UCX meshes only on LOD0')
    if len(expected) != len(set(expected)) or any(
            not name.startswith('UCX_'+main+'_') for name in expected):
        errors.append('invalid UCX manifest names')
    names = {main, *expected}
    if set(objects) != names:
        errors.append(f'missing {sorted(names-set(objects))}, unexpected {sorted(set(objects)-names)}')
    if any(obj.type != 'MESH' for obj in objects.values()):
        errors.append('unexpected non-mesh object')

    obj = objects[main]
    result['mesh'] = obj.name
    result.update(inspect_geometry(obj, errors))
    result.update(inspect_surface(obj, errors))
    if result['triangles'] != lod['triangles']:
        errors.append(f"expected {lod['triangles']} triangles")
    bounds = np.asarray(lod['bounds_m'], dtype=float)
    if bounds.shape != (2, 3) or not np.isfinite(bounds).all():
        raise ValueError('invalid manifest bounds')
    for key, target in [('bounds_m', bounds), ('dimensions_m', bounds[1]-bounds[0]),
                        ('origin_m', np.zeros(3))]:
        delta = float(np.abs(np.array(result[key])-target).max())
        if delta > METRE_TOL+1e-7:
            errors.append(f'{key} differs by {delta:.7g} m')
    result['collision'] = []
    for name in sorted(expected):
        if name in objects and objects[name].type == 'MESH':
            issues = []
            info = inspect_geometry(objects[name], issues, convex=True)
            result['collision'].append({'mesh': name, 'bounds_m': info['bounds_m']})
            errors.extend(f'{name} {issue}' for issue in issues)


def main():
    if not bpy.app.background:
        raise RuntimeError('Use background mode in a separate Blender process')
    if '--' not in sys.argv or len(sys.argv) != sys.argv.index('--')+2:
        raise ValueError('Expected -- PATH to the kit folder')
    root = Path(sys.argv[-1]).resolve()
    assets = json.loads((root/'manifest.json').read_text(encoding='utf-8-sig'))['assets']
    report = {
        'check': 'Blender default FBX reimport',
        'blender': bpy.app.version_string,
        'tolerance_m': METRE_TOL,
        'atlas_min_padding_px': MIN_PADDING,
        'assets': len(assets),
        'errors': [],
        'files': [],
    }
    seen = set()
    if not assets or len({item['id'] for item in assets}) != len(assets):
        report['errors'].append('empty manifest or duplicate IDs')
    for asset in sorted(assets, key=lambda a: a['id']):
        asset_id = asset['id']
        lods = asset['lods']
        if asset['mesh'] != 'SM_RV_'+asset_id:
            report['errors'].append(f'{asset_id} invalid mesh name')
        if len(lods) != 2 or lods[1]['triangles'] >= lods[0]['triangles']:
            report['errors'].append(f'{asset_id} expected two levels with fewer LOD1 triangles')
        for index, lod in enumerate(lods):
            relative = Path(lod['file']).as_posix()
            row = {'id': asset_id, 'lod': index, 'file': relative, 'errors': []}
            report['files'].append(row)
            if relative.casefold() in seen:
                row['errors'].append('duplicate FBX path')
            seen.add(relative.casefold())
            try:
                check_file(root, asset, lod, index, row)
            except Exception as exc:
                row['errors'].append(f'{type(exc).__name__} {exc}'.replace(str(root), '.'))
            row['passed'] = not row['errors']
            print('PASS' if row['passed'] else 'FAIL', relative, *row['errors'], flush=True)
    report['files_passed'] = sum(row['passed'] for row in report['files'])
    report['passed'] = not report['errors'] and report['files_passed'] == len(report['files'])
    (root/'validation.json').write_text(
        json.dumps(report, indent=2, sort_keys=True, allow_nan=False)+'\n', encoding='utf-8')
    if not report['passed']:
        raise RuntimeError('FBX verification failed. See validation.json')
    print(f"Passed {report['files_passed']} FBX files in Blender")


if __name__ == '__main__':
    main()
