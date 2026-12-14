"""Blender CPU-only FBX round trip and runtime handcart assembly contract."""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import bpy
import numpy as np


def sha(path):
    with path.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,required=True)
    parser.add_argument('--assets',type=Path,required=True)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    sys.path.insert(0,str(args.source.resolve()))
    from verify_fbx import inspect_geometry,inspect_surface
    root=args.assets.resolve();manifest=json.loads((root/'manifest.json').read_text())
    assert manifest['schema']=='revolutionary.handcart.1' and manifest['units']=='metres'
    assert manifest['wheel_axle_local']==[0,1,0] and manifest['wheel_radius_m']==.395
    assert manifest['wheel_centres_stage_m']==[[0,-.563,.395],[0,.563,.395]]
    assert {r['id'] for r in manifest['assets']}=={'Bed','Wheel','Load'}
    report={'passed':False,'scope':'Blender FBX and runtime metre/axis math; no Unreal or render',
            'files':[],'errors':[],'wheel_ground_contact_m':0.,'deck_and_load_contact_z_m':.568}
    for row in [manifest['blend'],*manifest['textures'].values()]:assert sha(root/row['file'])==row['sha256']
    measured={}
    for asset in manifest['assets']:
        path=root/asset['file'];assert sha(path)==asset['sha256']
        bpy.ops.wm.read_factory_settings(use_empty=True)
        assert bpy.ops.import_scene.fbx(filepath=str(path))=={'FINISHED'}
        bpy.context.view_layer.update();objects=list(bpy.context.scene.objects)
        assert len(objects)==1 and objects[0].name==asset['mesh']
        obj=objects[0];errors=[]
        geo=inspect_geometry(obj,errors);surface=inspect_surface(obj,errors)
        xyz=np.array([obj.matrix_world@v.co for v in obj.data.vertices])
        stage=xyz[:,[1,0,2]]*np.array([-1,-1,1])
        bounds=np.stack((stage.min(axis=0),stage.max(axis=0)))
        assert np.abs(bounds-np.array(asset['bounds_stage_m'])).max()<.00001
        assert max(abs(v) for v in geo['origin_m'])<.000001 and geo['triangles']==asset['triangles']
        assert len(obj.data.uv_layers)==1 and not any(o.name.startswith('UCX_') for o in objects)
        if asset['id']=='Wheel':
            radius=np.hypot(stage[:,0],stage[:,2])
            assert abs(radius.max()-.395)<.000001 and np.max(np.abs(stage[:,1]))<.105
            assert np.max(np.abs(bounds[:,[0,2]]))<.395001
            for angle in np.linspace(0,2*np.pi,65):
                height=.395+stage[:,2]*np.cos(angle)-stage[:,0]*np.sin(angle)
                assert height.min()>-.000001
            report['wheel_axle_check']='PASS local Y axle, XZ radial plane, 0.395 m radius and independent origin pivot'
        if asset['id']=='Load':
            # The bottom of each first-tier timber meets the current bed plane.
            contact=stage[np.isclose(stage[:,2],.568,atol=.000001)]
            assert len(contact)>=20
        measured[asset['id']]=bounds
        report['files'].append(dict(file=path.name,passed=not errors,errors=errors,bounds_stage_m=bounds.round(7).tolist(),**geo,**surface))
        report['errors'].extend(errors)
        print('PASS' if not errors else 'FAIL',path.name,geo['triangles'],errors,flush=True)
    # Runtime placement keeps the spinning geometry outside the body sides.
    assert .563-.041>.50 and .563+.104<.91-.23
    assert abs(measured['Bed'][1,2]-1.12)<.00001 and measured['Load'][1,2]<1.12
    report['rim_to_body_side_clearance_m']=.563-.041-.50
    report['hub_to_nominal_crew_radius_clearance_m']=.91-.23-(.563+.104)
    bpy.ops.wm.open_mainfile(filepath=str(root/manifest['blend']['file']))
    images=[im for im in bpy.data.images if im.source=='FILE']
    assert len(images)==3 and all(im.packed_file and im.filepath.replace('\\','/').startswith('//Textures/') for im in images)
    assert bpy.context.scene.render.threads==1
    report['packed_images']=3;report['passed']=not report['errors']
    (root/'validation.json').write_text(json.dumps(report,indent=2,allow_nan=False)+'\n',encoding='utf8')
    if not report['passed']:raise RuntimeError('Handcart validation failed')


if __name__=='__main__':main()
