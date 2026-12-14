"""Alder Brook • print inventory from the delivered FBX meshes.

    blender -b --factory-startup -t 8 --python-exit-code 2 -P src/catalog.py -- KIT
Add --draft for a 900-pixel CPU proof next to src/. Nothing in the kit is
modified except Renders/Inventory.png in the final pass. Plate enlargements
are independent, with both wagons shown at the same scale.
"""
from pathlib import Path
import argparse
import json
from math import sin, cos, radians
import sys

import bpy
from mathutils import Matrix, Vector
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import surfaces


def args():
    parser = argparse.ArgumentParser()
    parser.add_argument('kit', type=Path)
    parser.add_argument('--draft', action='store_true')
    return parser.parse_args(sys.argv[sys.argv.index('--')+1:])


W, H = 2200, 1640
UNIT = .01
ALT = radians(23)
C, S = cos(ALT), sin(ALT)
RIGHT = Vector((1., 0., 0.))
UP = Vector((0., S, C))
BACK = Vector((0., -C, S))
ROT = Matrix((RIGHT, UP, BACK)).transposed()


def link(name, block):
    ob = bpy.data.objects.new(name, block)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def studio(draft):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 3 if draft else 8
    sc.cycles.use_denoising = True
    sc.cycles.use_adaptive_sampling = False
    sc.cycles.max_bounces = 3
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    sc.cycles.caustics_reflective = False
    sc.cycles.caustics_refractive = False
    sc.cycles.sample_clamp_indirect = 1.5
    sc.cycles.seed = 1775
    sc.cycles.filter_width = 1.4
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 4 if draft else 8
    sc.render.resolution_x = 900 if draft else W
    sc.render.resolution_y = round(sc.render.resolution_x*H/W)
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGB'
    sc.render.image_settings.color_depth = '8'
    sc.render.film_transparent = False
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.exposure = 0
    sc.world = bpy.data.worlds.new('Skylight')
    sc.world.use_nodes = True
    sky = sc.world.node_tree.nodes['Background']
    sky.inputs[0].default_value = (.79, .87, 1., 1.)
    sky.inputs[1].default_value = .74
    camera = link('Inventory', bpy.data.cameras.new('Plate'))
    camera.data.type = 'ORTHO'
    camera.data.ortho_scale = W*UNIT
    camera.location = BACK*50.
    camera.rotation_euler = ROT.to_euler()
    sc.camera = camera
    key = link('Softbox', bpy.data.lights.new('Softbox', 'SUN'))
    key.data.energy = 3.45
    key.data.angle = radians(32)
    key.data.color = (1., .917, .812)
    key.rotation_euler = Vector((.39,.48,-1.)).to_track_quat('-Z', 'Y').to_euler()
    bpy.ops.mesh.primitive_plane_add(size=120.)
    floor = bpy.context.object
    mat = bpy.data.materials.new('Warm paper')
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes['Principled BSDF']
    bsdf.inputs['Base Color'].default_value = (.59,.56,.515,1.)
    bsdf.inputs['Roughness'].default_value = 1.
    bsdf.inputs['Specular IOR Level'].default_value = .03
    floor.data.materials.append(mat)
    return sc


def unpack(kit):
    m = surfaces.material(kit/'Textures')
    entries = json.loads((kit/'manifest.json').read_text(encoding='utf-8-sig'))['assets']
    models = {}
    for item in entries:
        lod = item['lods'][0]
        source = (kit/lod['file']).resolve()
        if source.parent != kit/'FBX' or source.suffix.lower() != '.fbx':
            raise ValueError(f'Unexpected LOD0 path {source}')
        assert bpy.ops.import_scene.fbx(filepath=str(source),use_anim=False) == {'FINISHED'}
        for name in lod['collision']:
            assert name.startswith('UCX_')
            bpy.data.objects.remove(bpy.data.objects[name], do_unlink=True)
        ob = bpy.data.objects[lod['mesh']]
        assert ob.type == 'MESH' and len(ob.data.uv_layers)
        ob.data.materials.clear()
        ob.data.materials.append(m)
        ob.data.transform(ob.matrix_world)
        ob.matrix_world = Matrix.Identity(4)
        models[item['id']] = ob
    assert not any(ob.name.startswith('UCX_') for ob in bpy.context.scene.objects)
    return models


def points(ob):
    xyz = np.empty((len(ob.data.vertices),3), dtype=np.float32)
    ob.data.vertices.foreach_get('co',xyz.ravel())
    return xyz


class Layout:
    def __init__(self, models):
        self.models = models
        self.placed = set()
        self.bounds = []

    def pose(self, key, x, y, width, height, turn, *, close=False, size=None):
        if key not in self.models:
            raise ValueError(f'Missing catalog model {key}')
        ob = self.models[key]
        self.placed.add(key)
        parts = [(ob, Vector((0,0,0)))]
        if close:
            post = self.models['FenceEnd']
            if 'FenceEnd' in self.placed:
                post = link('Second end post',post.data)
            parts.append((post, Vector((3.,0,0))))
            self.placed.add('FenceEnd')
        spin = Matrix.Rotation(radians(turn),3,'Z')
        xyz = np.concatenate([points(o)+np.array(d) for o,d in parts]) @ np.array(spin).T
        xyz[:,2] -= xyz[:,2].min()
        projection = xyz @ np.array((RIGHT,UP)).T
        lo,hi = projection.min(axis=0), projection.max(axis=0)
        w,h = hi-lo
        scale = size if size is not None else min(width/w, height/h)
        dx,dy = (lo+hi)*.5*scale
        left = x-w*scale/2
        top = y-h*scale/2
        right = x+w*scale/2
        bottom = y+h*scale/2
        for other,l,t,r,b in self.bounds:
            assert right<l or left>r or bottom<t or top>b, (other,key)
        assert left>35 and right<W-35 and top>130 and bottom<H-45
        self.bounds.append((key,left,top,right,bottom))
        print('POSE', key, tuple(round(v) for v in (left,top,right,bottom)),flush=True)
        floor_z = min(points(o)[:,2].min() for o,d in parts)
        for o,d in parts:
            o.location = Vector((x-W*.5-dx, (H*.5-y-dy)/S, -floor_z*scale))*UNIT
            o.location += spin @ d * (scale*UNIT)
            o.rotation_euler = spin.to_euler()
            o.scale = (scale*UNIT,)*3
        return scale


def ink(name,color):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    tree = mat.node_tree
    node = tree.nodes.new('ShaderNodeEmission')
    node.inputs[0].default_value = (*color,1.)
    tree.links.new(node.outputs[0],tree.nodes['Material Output'].inputs['Surface'])
    mat.cycles.emission_sampling = 'NONE'
    return mat


def front(ob,mat,x,y):
    ob.location = (RIGHT*(x-W*.5)+UP*(H*.5-y))*UNIT+BACK*46.
    ob.rotation_euler = ROT.to_euler()
    ob.visible_shadow = ob.visible_diffuse = ob.visible_glossy = False
    ob.data.materials.append(mat)


def font(*names):
    for name in names:
        path = Path(name)
        if path.is_file():
            return bpy.data.fonts.load(str(path))
    return bpy.data.fonts['Bfont']


def lettering(layout):
    serif = bpy.data.fonts['Bfont']
    sans = bpy.data.fonts['Bfont']
    carbon = ink('Ink',(.035,.028,.022))
    russet = ink('Madder',(.232,.049,.021))

    def text(body,x,y,size,face=serif,align='CENTER',mat=carbon,spacing=1.):
        cu = bpy.data.curves.new(body,'FONT')
        cu.font = face
        cu.size = UNIT*size
        cu.body = body
        cu.space_character = spacing
        cu.align_x = align
        cu.align_y = 'CENTER'
        cu.resolution_u = 12
        ob = link(body,cu)
        front(ob,mat,x,y)

    text('Alder Brook',76,76,91,align='LEFT')
    text('REVOLUTIONARY',2124,46,40,sans,'RIGHT',russet,1.21)
    text('Village inventory',2124,94,44,serif,'RIGHT')
    bpy.ops.mesh.primitive_plane_add(size=1.)
    rule = bpy.context.object
    rule.scale = ((W-156)*UNIT,2.2*UNIT,1.)
    front(rule,russet,W*.5,142)
    names = {
        'TimberDwelling':'Timber dwelling', 'EnglishBarn':'English barn',
        'VillageSmithy':'Village smithy', 'TimberBridge':'Timber bridge',
        'SupplyWagon':'Supply wagon', 'SupplyWagonEmpty':'Empty wagon',
        'SplitRail':'Split rail & end post', 'FieldGate':'Field gate',
        'FieldstoneWall':'Fieldstone wall', 'Barrel':'Dry cask',
        'Crate':'Crate','GrainSack':'Grain sack'
    }
    for key,l,t,r,b in layout.bounds:
        center = (l+r)/2 - (45 if key.startswith('SupplyWagon') else 0)
        row = 0 if b<700 else 1 if b<1200 else 2
        label_y = (690,1190,1565)[row]
        assert b < label_y-27, (key,b)
        text(names[key],center,label_y,(46,46,40)[row])


def main():
    arg = args()
    kit = arg.kit.resolve()
    scene = studio(arg.draft)
    layout = Layout(unpack(kit))
    pose = layout.pose
    if 'TimberDwelling' in layout.models:
        pose('TimberDwelling',381,409,617,443,-27)
    elif not arg.draft:
        raise ValueError('Rebuild the kit with the dwelling before the final render.')
    pose('EnglishBarn',1095,407,673,433,-25)
    pose('VillageSmithy',1816,412,619,424,-27)
    pose('TimberBridge',430,945,715,368,58)
    scale = pose('SupplyWagon',1145,945,604,359,58)
    pose('SupplyWagonEmpty',1829,945,604,359,124,size=scale)
    pose('SplitRail',268,1386,383,211,23,close=True)
    pose('FieldGate',718,1382,380,212,23,close=True)
    pose('FieldstoneWall',1158,1389,364,209,-24)
    pose('Barrel',1495,1381,185,221,28)
    pose('Crate',1765,1392,256,186,-29)
    pose('GrainSack',2033,1382,162,209,22)
    assert set(layout.models) == layout.placed
    lettering(layout)
    scene.render.filepath = str(Path(__file__).resolve().parents[1]/'catalog-test.png'
                                if arg.draft else kit/'Renders'/'Inventory.png')
    assert bpy.ops.render.render(write_still=True) == {'FINISHED'}


if __name__ == '__main__':
    main()

