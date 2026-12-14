from pathlib import Path
import json, struct, hashlib, shutil
base=Path(__file__).resolve().parent / 'build'
out=Path(__file__).resolve().parents[2] / 'prototype/assets/characters'
for p in base.glob('SK_*.glb'):
 d=p.read_bytes()
 n=struct.unpack_from('<I',d,12)[0]
 j=json.loads(d[20:20+n]); data=d[28+n:]

 views=j['bufferViews']; offsets=[]
 for img in j['images']:
    b=views[img['bufferView']]
    png=img['name']+'.png'
    content=data[b['byteOffset']:b['byteOffset']+b['byteLength']]
    assert content==(base/png).read_bytes()
    (out/png).write_bytes(content)
    offsets.append(img['bufferView'])
 del j['images'], j['textures']
 j.pop('samplers',None)
 j['materials'][0]={'name':'Wardrobe'}
 packed=bytearray(); remapped={}; kept=[]
 for i,b in enumerate(views):
    if i in offsets: continue
    v=b.get('byteOffset',0)
    b['byteOffset']=len(packed)
    packed+=data[v:v+b['byteLength']]
    packed+=bytes((-len(packed))%4)
    remapped[i]=len(kept)
    kept.append(b)
 j['bufferViews']=kept
 for a in j['accessors']:
    a['bufferView']=remapped[a['bufferView']]
 j['buffers'][0]['byteLength']=len(packed)
 head=json.dumps(j,separators=(',',':')).encode();head+=b' '*((-len(head))%4)
 new=struct.pack('<4sIIII',b'glTF',2,28+len(head)+len(packed),len(head),0x4e4f534a)+head+struct.pack('<I4s',len(packed),b'BIN\x00')+packed
 (out/p.name).write_bytes(new)
 print(p,len(new),hashlib.sha256(new).hexdigest())
