"""Validate delivered skeletal assets with Blender 4.5.17. Pass the package directory after --."""
from pathlib import Path
import bpy,sys,json,hashlib,struct
from mathutils import Vector
root=Path(sys.argv[-1]).resolve()
manifest=json.loads((root/'manifest.json').read_text())
report=dict(blender=bpy.app.version_string,assets={},sha256={},unreal='not tested')
bones={r['name']:r['parent'] for r in manifest['bones']}
def record(f):
    report['sha256'][f.name]=hashlib.sha256(f.read_bytes()).hexdigest()
def only(kind):
    o,=[o for o in bpy.context.scene.objects if o.type==kind]
    return o
assert {m['name'] for m in manifest['models']}=={'SK_RV_'+role+lod for role in ('Officer','Civilian','Militiaman','EnochPike','ReubenFiske') for lod in ('','_LOD1')}
rest=None
for filename in [m['fbx'] for m in manifest['models']+manifest['actions']]+[m['name']+'.glb' for m in manifest['models'] if not m['name'].endswith('_LOD1')]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    filepath=root/filename
    record(filepath)
    result=report['assets'][filename]={}
    print('VERIFY',filename)
    if filename.endswith('.fbx'):
        bpy.ops.import_scene.fbx(filepath=str(filepath),anim_offset=0)
    else:
        with filepath.open('rb') as fp:
            header=fp.read(20); data=json.loads(fp.read(struct.unpack('<I',header[12:16])[0]))
        result['actions']=[ac['name'] for ac in data['animations']]
        result['embedded_textures']=len(data['images'])
        print(result)
        assert set(result['actions'])=={Path(ac['fbx']).stem for ac in manifest['actions']}
        assert all('bufferView' in i for i in data['images']) and len(data['images'])==2
        assert len(data['skins'][0]['joints'])==22
        assert len(data["meshes"])==1; bpy.ops.import_scene.gltf(filepath=str(filepath),bone_heuristic="BLENDER",disable_bone_shape=True)
    arm=only('ARMATURE')
    assert {b.name:b.parent.name if b.parent else None for b in arm.data.bones}==bones
    result['bones']=len(bones)
    if filename.startswith('SK'):
        print([(o.name,o.type) for o in bpy.context.scene.objects]);mesh=only('MESH');me=mesh.data
        # Only compare within the FBX import convention. GLB bone axes differ.
        if filename.endswith('.fbx'):
            matrices={b.name:tuple(tuple(row) for row in b.matrix_local) for b in arm.data.bones}
            if rest is None:rest=matrices
            assert matrices==rest,filename
            assert mesh.name==filepath.stem,(mesh.name,filename)
        assert mesh.find_armature()==arm
        assert len(me.materials)==1 and me.materials[0].name=='M_RV_Militia'
        assert len(me.uv_layers)==1 and all(0<=min(d.uv) and max(d.uv)<=1 for d in me.uv_layers[0].data)
        assert all(0<len(v.groups)<=2 and abs(sum(g.weight for g in v.groups)-1)<.001 for v in me.vertices)
        pts=[mesh.matrix_world@v.co for v in me.vertices]
        result['triangles']=len(me.loop_triangles)
        result['dimensions_m']=[max(c)-min(c) for c in zip(*pts)]
        print(result)
        src=next(row for row in manifest['models'] if row['name']==filepath.stem)
        assert result['triangles']==src['triangles']
        assert abs(min(p.z for p in pts))<.001
        assert max(abs(x-y) for x,y in zip(result['dimensions_m'],src['dimensions_m']))<.001
    else:
        ac=arm.animation_data.action
        start,end=map(int,ac.frame_range)
        result['range']=[start,end]
        src=next(row for row in manifest['actions'] if row['fbx']==filename)
        sample=[]
        for f in [start,(start+(end-start)//4 if 'Idle' in filename else (start+end)//2),end]:
            bpy.context.scene.frame_set(f)
            sample.append([list(arm.matrix_world@arm.pose.bones[n].head) for n in ['foot_l','hand_l','head']])
        print(result)
        assert end-start==src['frames'][1]-1
        assert all(1.4<p[2][2]<1.6 and .087<p[0][2]<.091 for p in sample)
        if 'Walk' in filename:
            travel=(Vector(sample[1][0])-Vector(sample[0][0])).length
            assert abs(travel-.48)<.001
            result['ankle_travel_m']=travel
        if 'ReloadReady' in filename:assert sample[0][1][2]>1.1
        if 'Idle' in filename:assert (Vector(sample[0][1])-Vector(sample[1][1])).length>.001
for t in manifest['textures'].values():record(root/t)
src=root/'AlderBrook_Militia.blend';record(src)
bpy.ops.wm.open_mainfile(filepath=str(src))
assert len(bpy.data.actions)==3 and len(only('ARMATURE').data.bones)==22
assert len([i for i in bpy.data.images if i.packed_file])==2
assert {m.name for m in bpy.context.scene.objects if m.type=='MESH'}=={m['name'] for m in manifest['models']}
# Named civilian variants must keep every non-head vertex attached to the same
# bones as the default outfit. Check both density levels in the editable rig.
def body(m):
    def record(v):
        weights=tuple(sorted((m.vertex_groups[g.group].name,g.weight) for g in v.groups))
        return tuple(v.co),weights
    return sorted(record(v) for v in m.data.vertices
                  if not any(m.vertex_groups[g.group].name=='head' for g in v.groups))
for suffix in ('','_LOD1'):
    ref=body(bpy.data.objects['SK_RV_Civilian'+suffix])
    for name in ('EnochPike','ReubenFiske'):
        assert body(bpy.data.objects['SK_RV_'+name+suffix])==ref,(name,suffix)
report['result']='PASS'
(root/'validation.json').write_text(json.dumps(report,indent=2))
print('PASS',len(report['assets']),'reimports plus blend')
