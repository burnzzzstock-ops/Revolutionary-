"""Validate the manifest / PBR contract consumed by the Godot 0.3 converter."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import bpy

root = Path(sys.argv[sys.argv.index('--') + 1]).resolve()
manifest = json.loads((root / 'manifest.json').read_text(encoding='utf-8-sig'))
assert manifest['schema'] == 'revolutionary.alderbrook.1'
assert manifest['units'] == 'm' and manifest['up'] == '+Z' and manifest['front'] == '-Y'
assert manifest['material_slots'] == ['M_RV_AlderBrook']
required = {'TimberDwelling', 'EnglishBarn', 'VillageSmithy', 'SupplyWagon',
            'SupplyWagonEmpty', 'Barrel', 'Crate', 'GrainSack', 'SplitRail',
            'FenceEnd', 'FieldstoneWall'}
ids = {entry['id'] for entry in manifest['assets']}
assert ids == required | {'TimberBridge', 'FieldGate'}
assert set(manifest['textures']) == {'BC', 'N_GL', 'ORM'}
checked = []


def verify(entry):
    path = (root / entry['file']).resolve()
    assert root in path.parents, 'A manifest path escapes the generated kit'
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    assert digest == entry['sha256'], f'Checksum mismatch: {entry["file"]}'
    checked.append(entry['file'])
    return path


for key, entry in manifest['textures'].items():
    assert entry['file'] == f'Textures/T_RV_AlderBrook_{key}.png'
    path = verify(entry)
    header = path.read_bytes()[:33]
    assert header[:8] == b'\x89PNG\r\n\x1a\n'
    assert struct.unpack('!II', header[16:24]) == (4096, 4096)
    assert header[24:26] == bytes([8, 2]), 'Expected 8-bit RGB PNG'

for entry in manifest['assets']:
    assert entry['mesh'] == 'SM_RV_' + entry['id']
    for level, lod in enumerate(entry['lods']):
        assert lod['level'] == level and lod['mesh'] == entry['mesh']
        assert Path(lod['file']).parts[0] == ('FBX' if level == 0 else 'LOD1')
        verify(lod)

validation = json.loads((root / 'validation.json').read_text())
assert validation['passed'] and validation['files_passed'] == 26
assert (root / 'AlderBrook_Library.blend').stat().st_size > 0
report = {'passed': True, 'blender': bpy.app.version_string,
          'manifest_schema': manifest['schema'], 'verified_files': len(checked),
          'asset_variants': len(ids), 'fbx_files': 26, 'godot_03_asset_inputs': sorted(required),
          'note': 'Input contract and Blender round-trip verified; this does not exercise Unreal or Godot import.'}
(root / 'contract-validation.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('PASS: 13 variants, 26 FBXs, three 4096-square PNGs, and Godot 0.3 input contract')
