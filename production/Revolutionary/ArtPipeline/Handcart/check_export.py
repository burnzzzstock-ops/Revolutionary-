"""Offline checks for the three handcart FBXs and optional UE receipt."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

MATERIAL='/Game/Revolutionary/Kit/Atlas/M_RV_AlderBrook.M_RV_AlderBrook'
IDS=('Bed','Wheel','Load')

def require(ok,why):
    if not ok:raise ValueError(why)

def sha(path):
    with Path(path).open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()

def close(actual,expected,tolerance=.0001):
    require(len(actual)==len(expected)==2 and all(len(row)==3 for row in actual+expected),'Wrong bounds shape')
    require(all(abs(a-b)<=tolerance for row,wanted in zip(actual,expected) for a,b in zip(row,wanted)),'Wrong bounds, pivot, axes or scale')

def plan(root,pipeline,kit_manifest):
    root=Path(root).resolve(strict=True)
    sys.path.insert(0,str(Path(pipeline).resolve(strict=True)))
    from fbx_probe import inspect_file
    data=json.loads((root/'manifest.json').read_text())
    kit=json.loads(Path(kit_manifest).read_text())
    report=json.loads((root/'validation.json').read_text())
    require(data['schema']=='revolutionary.handcart.1' and data['units']=='metres' and report['passed'] and not report['errors'],'Unverified handcart sources')
    require(data['wheel_radius_m']==.395 and data['wheel_axle_local']==[0,1,0] and
        data['wheel_centres_stage_m']==[[0,-.563,.395],[0,.563,.395]],'Wheel assembly contract differs')
    require(len(data['assets'])==3 and {r['id'] for r in data['assets']}==set(IDS),'Expected Bed, Wheel and Load')
    rows=[]
    for row in data['assets']:
        key=row['id'];path=root/f'SM_RV_Handcart_{key}.fbx'
        require(row['file']==path.name and row['pivot_stage_m']==[0,0,0] and sha(path)==row['sha256'],'Changed FBX or pivot')
        source=inspect_file(path)
        require(source['node']==row['mesh'] and source['triangles']==row['triangles'] and
                source['materials']==['M_RV_AlderBrook'] and not source['collision'],'FBX mesh contract differs')
        low,high=source['min_m'],source['max_m']
        stage=[[-high[1],-high[0],low[2]],[-low[1],-low[0],high[2]]]
        close(stage,row['bounds_stage_m'],.00001)
        verified=next(r for r in report['files'] if r['file']==path.name)
        require(verified['passed'] and verified['triangles']==row['triangles'],'Stale Blender evidence')
        close(verified['bounds_stage_m'],stage,.00001)
        if key=='Wheel':close(stage,[[-.395,-.104,-.395],[.395,.104,.395]],.00001)
        name='SM_Handcart_'+key;folder='/Game/Revolutionary/Kit/Handcart_'+key
        rows.append(dict(id=key,source=str(path),sha256=row['sha256'],triangles=row['triangles'],name=name,folder=folder,
                         object=f'{folder}/{name}.{name}',bounds_cm=[[v*100 for v in point] for point in stage]))
    for key in ('BC','N_GL','ORM'):
        record=data['textures'][key]
        require(record['sha256']==kit['textures'][key]['sha256'] and sha(root/record['file'])==record['sha256'],'Atlas differs')
    return dict(manifest_sha256=sha(root/'manifest.json'),kit_manifest_sha256=sha(kit_manifest),material=MATERIAL,assets=rows,
                wheel_centres_cm=[[0,-56.3,39.5],[0,56.3,39.5]],wheel_radius_cm=39.5,wheel_axle=[0,1,0],actor_scale=[1,1,1])

def verify_receipt(expected,receipt,content=None):
    require(receipt['schema']=='revolutionary.handcart.import.1' and receipt['action'] in ('Import','Verify') and
            receipt['engine'].startswith('5.9.') and receipt['protected_content_unchanged'],'Wrong Unreal receipt')
    require(receipt['manifest_sha256']==expected['manifest_sha256'] and receipt['kit_manifest_sha256']==expected['kit_manifest_sha256'],'Receipt sources differ')
    require(all(receipt[k]==expected[k] for k in ('wheel_centres_cm','wheel_radius_cm','wheel_axle','actor_scale')),'Receipt assembly contract differs')
    require(len(receipt['assets'])==3 and {r['id'] for r in receipt['assets']}==set(IDS),'Wrong receipt mesh identities')
    for item in expected['assets']:
        row=next(r for r in receipt['assets'] if r['id']==item['id'])
        require(all(row[k]==item[k] for k in ('object','triangles','sha256')),'Receipt mesh differs')
        require(row['material']==MATERIAL and row['uv_channels']==1 and row['lods']==1 and
                row['simple_collision']==row['convex_collision']==0,'Wrong material, UV or collision')
        close(row['bounds_cm'],item['bounds_cm'],.01)
        package=item['object'].split('.')[0].removeprefix('/Game/')+'.uasset'
        require(row['package']==package,'Wrong package path')
        if content:require(sha(Path(content)/package)==row['package_sha256'],'Changed saved package')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--assets',type=Path,required=True);parser.add_argument('--pipeline',type=Path,required=True)
    parser.add_argument('--kit-manifest',type=Path,required=True);parser.add_argument('--receipt',type=Path)
    parser.add_argument('--content',type=Path)
    args=parser.parse_args();expected=plan(args.assets,args.pipeline,args.kit_manifest)
    if args.receipt:verify_receipt(expected,json.loads(args.receipt.read_text()),args.content)
    print('PASS three original handcart sources'+(' and Unreal receipt' if args.receipt else ''))
