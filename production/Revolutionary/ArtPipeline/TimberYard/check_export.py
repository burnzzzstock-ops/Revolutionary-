"""Offline audit of both timber-yard states, the atlas and optional UE receipt."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from fbx_probe import inspect_file
sys.path.pop(0)
MATERIAL='M_RV_TimberYard'
TEXTURES=['T_RV_TimberYard_BC','T_RV_TimberYard_ORM']
ASSETS=['SM_RV_YardFrame','SM_RV_TimberYard']
OBJECTS=[*TEXTURES,MATERIAL,*ASSETS]
TARGET='/Game/Revolutionary/TimberYard'
FOOTINGS=[[x,y] for x in (-2.95,2.95) for y in (-1.08,1.08)]

def require(ok,error):
    if not ok:raise ValueError(error)

def sha(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()

def close(a,b,eps=.1):
    require(len(a)==len(b)==2,'Invalid box')
    for aa,bb in zip(a,b):
        require(len(aa)==len(bb)==3 and all(math.isfinite(x) and abs(x-y)<eps for x,y in zip(aa,bb)),f'Bounds changed {a} vs {b}')

def expected_box(low,high):
    return [[-100*high[1],-100*high[0],100*low[2]],[-100*low[1],-100*low[0],100*high[2]]]

def plan(root):
    root=Path(root).resolve(strict=True)
    manifest=root/'manifest.json'
    doc=json.loads(manifest.read_text(encoding='utf-8-sig'))
    require(doc['schema']=='revolutionary.timberyard.1' and doc['material']==MATERIAL and
            doc['units']=='m' and doc['feet_xy']==FOOTINGS and doc['ue_cm']=='100*(-y,-x,z)' and
            set(doc['assets'])==set(ASSETS),'Wrong timber yard contract')
    require(doc['blend_sha256']==sha(root/'TimberYard.blend'),'Edited Blender source')
    for name in TEXTURES:
        p=root/(name+'.png'); raw=p.read_bytes()
        require(raw.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack('!II',raw[16:24])==(2048,2048)
                and sha(p)==doc['textures'][p.name],name+' texture mismatch')
    for name,hulls in zip(ASSETS,(4,8)):
        rows=doc['assets'][name]
        require(len(rows)==2 and 0<rows[1]['triangles']<rows[0]['triangles']<35000,'Unexpected LOD budget')
        for lod,row in enumerate(rows):
            f=root/(name+('_LOD1' if lod else '')+'.fbx')
            require(row['roundtrip'] is True and row['file']==f.name and f.stat().st_size<16000000
                    and row['sha256']==sha(f),f.name+' checksum or round trip')
            probe=inspect_file(f)
            require(probe['node']==name and probe['materials']==[MATERIAL] and probe['triangles']==row['triangles']
                    and len(probe['collision'])==row['hulls']==(0 if lod else hulls),f.name+' mesh mismatch')
            close([probe['min_m'],probe['max_m']],row['bounds_m'],.00001)
            row['bounds_cm']=expected_box(*row['bounds_m'])
            lo,hi=row['bounds_cm']
            require(-416<lo[0]<-340 and 340<hi[0]<416 and -346<lo[1]<-180 and 180<hi[1]<346
                    and -4<lo[2]<=0 and 330<hi[2]<360,'Wrong units or placement')
        close(rows[0]['bounds_cm'],rows[1]['bounds_cm'])
    doc['manifest_sha256']=sha(manifest)
    return doc

def check_meshes(doc,receipt):
    require(receipt['schema']=='revolutionary.timberyard.import.1' and receipt['action'] in ('Import','Verify') and
            receipt['destination']==TARGET and receipt['objects']==OBJECTS and receipt['manifest_sha256']==doc['manifest_sha256']
            and receipt['engine'].startswith('5.9.'),'Stale import receipt')

    for name in ASSETS:
        a=receipt['meshes'][name];rows=doc['assets'][name]
        require(a['object']==f'{TARGET}/{name}.{name}' and a['material']==MATERIAL and a['convex']==rows[0]['hulls']
                and len(a['triangles'])==len(a['uv_channels'])==2 and min(a['uv_channels'])>=1,'Wrong imported mesh')
        for t,row in zip(a['triangles'],rows):
            require(abs(t-row['triangles'])<=.01*row['triangles'],'Imported triangle count')
        close(a['bounds_cm'],rows[0]['bounds_cm'])

def check_receipt(doc,receipt):
    check_meshes(doc,receipt)
    require(set(receipt['packages'])==set(OBJECTS) and all(len(s)==64 for s in receipt['packages'].values()),'Package inventory')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--meshes',type=Path,required=True)
    p.add_argument('--receipt',type=Path)
    args=p.parse_args()
    data=plan(args.meshes)
    for label,rows in data['assets'].items():
        print(label,[r['triangles'] for r in rows],rows[0]['hulls'],'hulls',rows[0]['bounds_cm'],'cm')
    if args.receipt:check_receipt(data,json.loads(args.receipt.read_text(encoding='utf-8-sig')))
    print('TIMBER_YARD_CHECK_PASS','with receipt' if args.receipt else 'offline only')
