"""CPU-only isolated FBX reimport and original-house alignment checks."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'src'))
from verify_fbx import inspect_geometry, inspect_surface


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--kit', type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    root = args.output.resolve()
    manifest = json.loads((root/'manifest.json').read_text(encoding='utf8'))
    original = json.loads((args.kit/'manifest.json').read_text(encoding='utf8'))
    house = next(a for a in original['assets'] if a['id'] == 'TimberDwelling')
    house_bounds = np.asarray(house['lods'][0]['bounds_m'])
    report = {'passed': False, 'blender': bpy.app.version_string, 'check': 'actual FBX reimport; no engine or rendering', 'files': [], 'errors': []}
    assert {a['id'] for a in manifest['assets']} == {'Foundation', 'Frame'}
    for record in [manifest['blend'], *manifest['textures'].values()]:
        assert sha(root/record['file']) == record['sha256'], record['file']
    for asset in manifest['assets']:
        errors = []
        path = root/asset['file']
        assert sha(path) == asset['sha256'], path.name
        bpy.ops.wm.read_factory_settings(use_empty=True)
        assert bpy.ops.import_scene.fbx(filepath=str(path)) == {'FINISHED'}
        bpy.context.view_layer.update()
        objects = list(bpy.context.scene.objects)
        assert len(objects) == 1 and objects[0].name == asset['mesh']
        obj = objects[0]
        geometry = inspect_geometry(obj, errors)
        surface = inspect_surface(obj, errors)
        delta = float(np.abs(np.asarray(geometry['bounds_m'])-asset['bounds_m']).max())
        if delta > .001 or max(abs(v) for v in geometry['origin_m']) > .0001:
            errors.append('bounds or grade-centred pivot mismatch')
        if geometry['triangles'] != asset['triangles']:
            errors.append('triangle count differs')
        bounds = np.asarray(geometry['bounds_m'])
        if np.any(bounds[0] < house_bounds[0]-.015) or np.any(bounds[1] > house_bounds[1]+.015):
            errors.append('construction geometry extends beyond the final house envelope')
        report['files'].append({'file': path.name, 'passed': not errors, 'errors': errors, 'roundtrip_max_error_m': delta, **geometry, **surface})
        report['errors'].extend(errors)
        print('PASS' if not errors else 'FAIL', path.name, geometry['triangles'], delta, errors, flush=True)
    bpy.ops.wm.open_mainfile(filepath=str(root/manifest['blend']['file']))
    if set(bpy.data.scenes.keys()) != {'Foundation', 'Frame'}:
        report['errors'].append('editable scene identities differ')
    report['editable_scenes'] = []
    for scene in bpy.data.scenes:
        meshes = [obj for obj in scene.objects if obj.type == 'MESH']
        if not meshes or scene.camera is None or scene.cycles.device != 'CPU' or scene.render.threads != 2:
            report['errors'].append('missing editable geometry, preview camera or CPU settings')
        if any(tuple(obj.location) != (0., 0., 0.) or tuple(obj.scale) != (1., 1., 1.) for obj in meshes):
            report['errors'].append('editable part origin or scale differs')
        report['editable_scenes'].append({'name': scene.name, 'mesh_groups': len(meshes), 'cpu_preview_threads': scene.render.threads})
    images = [im for im in bpy.data.images if im.source == 'FILE']
    if len(images) != 3 or any(not im.packed_file or not im.filepath.replace('\\', '/').startswith('//Textures/') for im in images):
        report['errors'].append('atlas is not packed with portable relative paths')
    report['packed_atlas_images'] = len(images)
    report['passed'] = not report['errors']
    (root/'validation.json').write_text(json.dumps(report, indent=2, allow_nan=False)+'\n', encoding='utf8')
    if not report['passed']:
        raise RuntimeError('Construction validation failed')


if __name__ == '__main__':
    main()
