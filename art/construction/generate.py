"""Original future homestead construction stages; Blender background, CPU only."""
import argparse
import hashlib
import json
from math import pi
from pathlib import Path
from random import Random
import shutil
import sys

import bpy
from mathutils import Vector

SOURCE = Path(__file__).resolve().parents[1] / 'src'
sys.path.insert(0, str(SOURCE))
import dwelling
import surfaces
from timber import Builder


class OpenFoundation(Builder):
    """Keep dwelling.py's exact exterior stone courses and entrance steps."""
    def box(self, center, size, mat, rot=(0, 0, 0), bevel=0):
        if tuple(size) in ((7.78, 5.52, .41), (7.87, 5.65, .11)):
            # Replace the final exterior asset's hidden solid core with a ring.
            width, depth, height = size
            thickness = .29 if mat == 'stoneDark' else .23
            x, y, z = center
            for sign in (-1, 1):
                super().box((x, y+sign*(depth-thickness)/2, z), (width, thickness, height), mat, bevel=.006)
                super().box((x+sign*(width-thickness)/2, y, z), (thickness, depth-2*thickness, height), mat, bevel=.006)
            return
        super().box(center, size, mat, rot, bevel)


def foundation():
    original = OpenFoundation(0)
    dwelling.house(original)
    g = Builder(0)
    g.parts = {'Original fieldstone and sill': original.parts['Fieldstone and sill']}
    g.group('Underfloor beams and bridged joists')
    for x in (-2.5, 0, 2.5):
        g.box((x, 0, .20), (.24, 5.10, .25), 'oakDark', bevel=.008)
    for j in range(12):
        y = -2.48 + j*.45
        g.box((0, y, .343), (7.36, .115, .135), 'oak', bevel=.005)
        for x in (-2.48, .04, 2.56):
            if j < 11:
                g.beam((x-.14, y+.06, .385), (x+.14, y+.39, .29), .045, .055, 'oakLight', .003)
    g.group('Partial laid floor')
    for i in range(8):
        g.box((-2.67+i*.225, 0, .432), (.216, 5.08, .055), ('pine', 'oakLight', 'aged')[i % 3], bevel=.003)
    g.group('Stacked seasoned boards and spacers')
    for layer in range(4):
        z = .51 + layer*.086
        for j in range(5):
            g.box((1.9, .85+j*.22, z), (2.85+(j % 2)*.12, .205, .054), ('pine', 'oakLight', 'aged')[j % 3], bevel=.004)
        if layer < 3:
            for x in (.85, 2.95):
                g.box((x, 1.30, z+.042), (.065, 1.18, .03), 'oakDark', bevel=.002)
    g.group('Pegs and ironwork waiting on the floor')
    for i in range(7):
        x = -2.83+i*.075
        g.cyl((x, -1.15, .49), (x, -.91, .49), .017, 'oakLight', 8, .012)
    for i in range(3):
        g.box((-1.75, .35+i*.14, .476), (.41, .075, .018), 'iron', bevel=.003)
    return g


def frame():
    g = foundation()
    g.group('Raised bents and continuous wall plates')
    for y in (-2.70, 2.70):
        g.box((0, y, 2.985), (7.82, .24, .25), 'oakDark', bevel=.009)
        for x in (-3.78, -1.36, 1.36, 3.78):
            g.box((x, y, 1.66), (.235, .235, 2.50), 'oak', bevel=.009)
            # Projecting tenon and bearing shoulder above the joint.
            g.box((x, y, 3.135), (.11, .12, .09), 'oakLight', bevel=.004)
            g.box((x, y, 2.81), (.285, .25, .075), 'oakDark', bevel=.005)
            for z in (2.76, 2.96):
                g.cyl((x, y-.143, z), (x, y+.143, z), .023, 'oakLight', 10, .02)
            direction = 1 if x < 0 else -1
            g.beam((x, y, 2.22), (x+direction*.65, y, 2.89), .105, .12, 'oak', .006)
    for x in (-3.78, 3.78):
        g.box((x, 0, 2.985), (.24, 5.42, .25), 'oakDark', bevel=.009)
        for y in (-1.75, 1.75):
            g.box((x, y, 1.66), (.145, .145, 2.50), 'oakLight', bevel=.005)
            sign = 1 if y < 0 else -1
            g.beam((x, y, 2.20), (x, y+sign*.7, 2.91), .095, .11, 'oak', .005)
    g.group('Door and window rough openings')
    for x in (-.66, .66):
        g.box((x, -2.70, 1.47), (.14, .16, 2.09), 'oakLight', bevel=.005)
    g.box((0, -2.70, 2.60), (1.46, .20, .17), 'oak', bevel=.006)
    for y in (-2.70, 2.70):
        for x in (-2.24, 2.24):
            for dx in (-.56, .56):
                g.box((x+dx, y, 1.67), (.105, .15, 2.48), 'oak', bevel=.005)
            for z in (1.07, 2.59):
                g.box((x, y, z), (1.22, .18, .13), 'oakLight', bevel=.004)
    g.group('Tied roof structure and collar beams')
    g.box((0, 0, 5.49), (8.10, .145, .19), 'oakDark', bevel=.007)
    for i in range(11):
        x = -3.95 + i*.79
        for sign in (-1, 1):
            g.beam((x, sign*3.075, 2.98), (x, 0, 5.49), .11, .16, 'oakLight' if i % 3 else 'oak', .006)
        if i in (0, 2, 5, 8, 10):
            g.box((x, 0, 3.115), (.17, 5.52, .17), 'oak', bevel=.006)
            g.box((x, 0, 4.37), (.12, 2.68, .115), 'oakDark', bevel=.004)
        if i in (0, 5, 10):
            g.box((x, 0, 4.31), (.15, .16, 2.26), 'oak', bevel=.006)
    # Purlins connect every rafter, with the same slope as the final house roof.
    for sign in (-1, 1):
        for y in (1.06, 2.06):
            z = 5.49-y*(2.51/3.075)-.075
            g.box((0, sign*y, z), (8.08, .15, .16), 'oakDark', bevel=.006)
    g.group('Forged straps and pegged scarf accents')
    for y in (-2.70, 2.70):
        for x in (-3.78, -1.36, 1.36, 3.78):
            outside = y + (.133 if y > 0 else -.133)
            g.box((x, outside, 2.98), (.38, .025, .055), 'iron', bevel=.003)
            for dx in (-.145, .145):
                g.cyl((x+dx, outside-.024, 2.98), (x+dx, outside+.024, 2.98), .014, 'iron', 8)
    g.group('Temporary rising braces')
    for sign in (-1, 1):
        g.beam((sign*2.72, 2.35, .46), (sign*3.78, 2.70, 2.58), .09, .13, 'aged', .004)
    return g


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def scene_setup(scene):
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 24
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 2
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 1100
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new(scene.name+' World')
    scene.world.use_nodes = True
    scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.22, .28, .32, 1)
    scene.world.node_tree.nodes['Background'].inputs[1].default_value = .5
    camera = bpy.data.objects.new('Preview camera', bpy.data.cameras.new('Preview camera'))
    scene.collection.objects.link(camera)
    camera.location = (12, -15, 10)
    camera.rotation_euler = (Vector((0, 0, 2.1))-camera.location).to_track_quat('-Z', 'Y').to_euler()
    camera.data.type = 'ORTHO'
    camera.data.ortho_scale = 13.2
    scene.camera = camera
    for name, pos, energy, size in [('Soft daylight', (2, -6, 11), 1800, 7), ('Warm rim', (-6, 5, 7), 1200, 6)]:
        light = bpy.data.lights.new(name, 'AREA')
        light.energy = energy
        light.shape = 'DISK'
        light.size = size
        obj = bpy.data.objects.new(name, light)
        scene.collection.objects.link(obj)
        obj.location = pos
        obj.rotation_euler = (Vector((0, 0, 1.5))-obj.location).to_track_quat('-Z', 'Y').to_euler()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--kit', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    root, kit = args.output.resolve(), args.kit.resolve()
    if root.exists() and any(root.iterdir()):
        raise ValueError('Use an empty output directory; existing assets are never overwritten')
    root.mkdir(parents=True, exist_ok=True)
    textures = root/'Textures'
    textures.mkdir()
    kit_data = json.loads((kit/'manifest.json').read_text(encoding='utf8'))
    texture_records = {}
    for key in ('BC', 'N_GL', 'ORM'):
        record = kit_data['textures'][key]
        source = kit/record['file']
        if sha(source) != record['sha256']:
            raise ValueError('Atlas differs from its original manifest')
        target = textures/source.name
        shutil.copyfile(source, target)
        texture_records[key] = {'file': 'Textures/'+source.name, 'sha256': sha(target)}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    material = surfaces.material(textures)
    result = {'schema': 'revolutionary.homestead-construction.1', 'status': 'future development assets; not integrated',
              'units': 'm', 'up': '+Z', 'front': '-Y', 'cm_per_m': 100, 'pivot': 'wall footprint centre at grade',
              'wall_footprint_m': [7.8, 5.6], 'door_anchor_m': [0, -2.8, .436],
              'material': surfaces.NAME, 'textures': texture_records, 'assets': [],
              'source_hashes': {p.name: sha(p) for p in [Path(__file__), SOURCE/'dwelling.py', SOURCE/'timber.py', SOURCE/'crossing.py', SOURCE/'surfaces.py']},
              'provenance': 'Original project procedural geometry; original Alder Brook atlas reused unchanged. No third-party mesh or image data.',
              'validation_scope': 'CPU Blender FBX round trip; Unreal import, gameplay, collision and navigation not integrated.'}
    for index, (key, maker) in enumerate((('Foundation', foundation), ('Frame', frame))):
        scene = bpy.context.scene if not index else bpy.data.scenes.new('Frame')
        scene.name = key
        bpy.context.window.scene = scene
        scene_setup(scene)
        col = bpy.data.collections.new(key+' | Editable parts')
        scene.collection.children.link(col)
        g = maker()
        merged = g.merged()
        name = 'SM_RV_TimberDwelling_'+key
        export = merged.make(name, scene.collection, material)
        bpy.ops.object.select_all(action='DESELECT')
        export.select_set(True)
        bpy.context.view_layer.objects.active = export
        path = root/(name+'.fbx')
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'MESH'}, global_scale=1,
            apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', axis_forward='-Y', axis_up='Z',
            use_triangles=True, bake_anim=False, path_mode='RELATIVE', mesh_smooth_type='FACE')
        bounds = [[round(op(v), 7) for v in zip(*merged.verts)] for op in (min, max)]
        result['assets'].append({'id': key, 'mesh': name, 'file': path.name, 'sha256': sha(path),
             'bounds_m': bounds, 'triangles': sum(len(f)-2 for f in merged.faces),
             'editable_groups': [p for p, b in g.parts.items() if b.faces], 'collision': []})
        bpy.data.objects.remove(export, do_unlink=True)
        for part, batch in g.parts.items():
            if batch.faces:
                batch.make(key+' | '+part, col, material)
        print('BUILT', name, result['assets'][-1]['triangles'], bounds, flush=True)
    bpy.ops.file.pack_all()
    for image in bpy.data.images:
        if image.source == 'FILE':
            image.filepath = '//Textures/'+Path(image.filepath).name
    blend = root/'HomesteadConstruction.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend), compress=True)
    result['blend'] = {'file': blend.name, 'sha256': sha(blend)}
    (root/'manifest.json').write_text(json.dumps(result, indent=2, allow_nan=False)+'\n', encoding='utf8')


if __name__ == '__main__':
    main()
