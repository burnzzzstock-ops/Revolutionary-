"""Original seated Alder Brook driver; Blender 4.5+, CPU background authoring.

Logical coordinates are wagon metres: +X forward, +Y right, +Z up. The editable
mesh uses the existing wagon's Blender coordinates (right,-forward,up); normal
kit FBX import converts it back to Unreal +X travel with scale one.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import random
import sys

import bpy
from mathutils import Vector

NAME = "SM_RV_Teamster"
ANCHORS = {"hand_left": [1.84, -.16, 1.98], "hand_right": [1.84, .16, 1.98],
           "seat_top": [1.49, 0, 1.5225], "boot_left": [1.92, -.14, .925],
           "boot_right": [1.92, .14, .925]}
SKIN = (0xba8060, 0xc08c68, 0xc38f6b, 0xb37c5d)
COAT = (0x62716a, 0x6c7970, 0x5b6962, 0x738074)
LINEN = (0xc3b795, 0xd6c7a7, 0xcbbd9d)
VEST = (0x927347, 0xa18352, 0x9b7a48)
LEATHER = (0x4e3c2c, 0x584331, 0x614b36)
WOOD = (0x92724e, 0xa17e55, 0x856346)


def linear(v):
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


class Model:
    def __init__(self):
        self.verts, self.faces, self.colors, self.smooth, self.groups = [], [], [], [], {}
        self.rng = random.Random(177509)

    def add(self, verts, faces, palette, group, smooth=False):
        verts = list(map(Vector, verts))
        offset = len(self.verts)
        origin = verts[0]
        volume = sum((verts[f[0]] - origin).dot((verts[f[1]] - origin).cross(verts[f[2]] - origin)) for f in faces)
        assert abs(volume) > 1e-14, group
        if volume < 0:
            faces = [tuple(reversed(f)) for f in faces]
        edges={}
        for face in faces:
            for a,b in zip(face,face[1:]+face[:1]):edges.setdefault(tuple(sorted((a,b))),[]).append((a,b))
        assert all(len(e)==2 and e[0]==tuple(reversed(e[1])) for e in edges.values()),("Closed outward-oriented edge pairs",group)
        self.verts.extend(tuple(v) for v in verts)
        self.groups.setdefault(group, []).extend(range(offset, len(self.verts)))
        for f in faces:
            a, b, c = [verts[i] for i in f]
            assert (b-a).cross(c-a).length_squared > 1e-20, group
            self.faces.append(tuple(offset+i for i in f))
            self.colors.append(self.rng.choice(palette))
            self.smooth.append(smooth)

    def rings(self, rings, palette, group, smooth=False):
        n = len(rings[0])
        verts = [v for ring in rings for v in ring]
        faces = []
        for k in range(len(rings)-1):
            for j in range(n):
                a, b = k*n+j, k*n+(j+1)%n
                faces.extend(((a,b,b+n),(a,b+n,a+n)))
        for k in (0,len(rings)-1):
            verts.append(sum((Vector(p) for p in rings[k]), Vector())/n)
            for j in range(n):
                a,b=k*n+j,k*n+(j+1)%n
                faces.append((b,a,len(verts)-1) if k==0 else (a,b,len(verts)-1))
        self.add(verts,faces,palette,group,smooth)

    def profile(self, rows, palette, group, segments=20, smooth=True):
        rings = []
        for x,y,z,rx,ry in rows:
            rings.append([(x+rx*math.cos(a*math.tau/segments),y+ry*math.sin(a*math.tau/segments),z) for a in range(segments)])
        self.rings(rings,palette,group,smooth)

    def oval(self, center, radius, palette, group, segments=20, levels=10):
        x,y,z = center
        rx,ry,rz = radius
        rows = []
        for k in range(levels+1):
            a = -.5*math.pi + math.pi*(.02+.96*k/levels)
            rows.append((x,y,z+rz*math.sin(a),max(.0001,rx*math.cos(a)),max(.0001,ry*math.cos(a))))
        self.profile(rows,palette,group,segments)

    def limb(self, points, widths, depths, palette, group, segments=16):
        p = list(map(Vector,points)); rings=[]
        for i,c in enumerate(p):
            axis = (p[min(i+1,len(p)-1)]-p[max(i-1,0)]).normalized()
            width = Vector((0,1,0)); width = (width-axis*width.dot(axis)).normalized()
            deep = axis.cross(width).normalized()
            rings.append([c+width*(math.cos(j*math.tau/segments)*widths[i])+deep*(math.sin(j*math.tau/segments)*depths[i]) for j in range(segments)])
        self.rings(rings,palette,group,True)

    def box(self, center, size, palette, group, bevel=.006):
        x,y,z=center; dx,dy,dz=[v*.5 for v in size]
        corners=[(-dx,-dy+bevel),(-dx+bevel,-dy),(dx-bevel,-dy),(dx,-dy+bevel),
                 (dx,dy-bevel),(dx-bevel,dy),(-dx+bevel,dy),(-dx,dy-bevel)]
        self.rings([[(x+a,y+b,z+c) for a,b in corners] for c in (-dz,dz)],palette,group)


def make():
    m=Model()
    # Seat lies beyond the original headboard and the loaded crate envelope.
    m.box((1.49,0,1.48),(.34,1.12,.085),WOOD,"Bench boards")
    m.box((1.86,0,.90),(.42,.50,.05),WOOD,"Footboard")
    for side in (-1,1):
        y=side*.24
        m.limb([(1.35,y,.86),(1.39,y,1.44)], [.032,.032],[.032,.032],WOOD,"Bench supports",8)
        m.limb([(1.36,y,1.38),(1.72,y,.84),(2.02,y,.875)], [.021]*3,[.021]*3,(0x50493e,),"Iron footboard braces",8)
        for x,z in ((1.40,1.483),(1.60,1.483),(1.72,.901),(2.0,.901)):
            m.oval((x,side*.19,z+.047),(.010,.010,.004),(0x55493a,),"Bench fasteners",8,4)
    # Breeches, knee folds and tall worn boots. Soles meet the footboard at .925 m.
    m.oval((1.48,0,1.63),(.145,.205,.105),VEST,"Breeches seat")
    for side in (-1,1):
        y=side*.14
        m.limb([(1.44,y,1.64),(1.65,y,1.60),(1.82,y,1.51)], [.115,.107,.091],[.12,.115,.085],VEST,"Breeches thighs",20)
        m.oval((1.825,y,1.515),(.092,.091,.085),VEST,"Bent knees",16,8)
        m.limb([(1.82,y,1.50),(1.85,y,1.34),(1.84,y,1.04)], [.079,.071,.057],[.080,.068,.06],LEATHER,"Boot shafts",20)
        m.limb([(1.82,y,1.40),(1.825,y,1.435)], [.084,.084],[.081,.081],(0x785e42,0x6a5039),"Boot cuffs",20)
        m.profile([(1.916,y,.925,.15,.057),(1.916,y,.951,.15,.060),(1.915,y,1.01,.143,.059),
                   (1.90,y,1.05,.11,.053)],LEATHER,"Boot toes and soles",24)
        m.box((1.815,y,.943),(.10,.11,.036),(0x352c24,),"Boot heels",.012)
        for z in (1.10,1.19):
            m.limb([(1.79,y-.037,z),(1.784,y+.037,z)], [.005,.005],[.005,.005],(0x9b7f57,),"Boot stitching",8)
        m.box((1.895,y+side*.052,1.085),(.027,.012,.024),(0xb79b61,),"Boot buckles",.002)
    # Slight forward lean, short work coat, inset waistcoat and linen neckcloth.
    m.profile([(1.47,0,1.62,.139,.21),(1.49,0,1.73,.142,.19),(1.52,0,1.90,.147,.195),
               (1.55,0,2.04,.135,.215),(1.56,0,2.10,.105,.185)],COAT,"Short work coat",28)
    m.profile([(1.615,0,1.69,.019,.115),(1.652,0,1.89,.022,.12),(1.663,0,2.06,.016,.105)],VEST,"Waistcoat",20)
    for side in (-1,1):
        m.limb([(1.645,side*.115,1.78),(1.675,side*.12,1.96),(1.653,side*.066,2.10)],
               [.028,.035,.027],[.014,.018,.014],(0x899181,0x7e8b7c),"Coat lapels",12)
        m.box((1.648,side*.137,1.765),(.017,.080,.033),(0x808b7c,),"Pocket welts",.004)
    for z in (1.73,1.79,1.85,1.91,1.97):
        x=1.65+(z-1.73)*.08
        m.oval((x+.021,0,z),(.009,.010,.010),(0xc4a566,0xaf8a4c),"Waistcoat buttons",10,5)
    m.profile([(1.58,0,2.085,.065,.065),(1.59,0,2.19,.060,.057)],SKIN,"Neck",20)
    m.profile([(1.585,0,2.09,.078,.078),(1.59,0,2.13,.077,.076)],LINEN,"Linen neckcloth",24)
    m.limb([(1.67,-.014,2.125),(1.69,-.008,2.05),(1.675,-.02,1.99)], [.025,.024,.016],[.014,.016,.011],LINEN,"Neckcloth knot and tails",12)
    # Elbows rest naturally forward; wrists converge on the agreed rein anchors.
    for side in (-1,1):
        shoulder=(1.55,side*.204,2.055); elbow=(1.65,side*.265,1.865)
        wrist=(1.802,side*.17,1.965)
        m.limb([shoulder,(1.605,side*.245,1.965),elbow], [.088,.082,.071],[.092,.085,.069],COAT,"Coat upper sleeves",20)
        m.limb([elbow,(1.72,side*.225,1.91),wrist],[.071,.066,.047],[.069,.062,.046],COAT,"Bent forearm sleeves",20)
        m.limb([(1.78,side*.185,1.949),wrist],[.052,.051],[.05,.048],LINEN,"Linen cuffs",20)
        m.oval((1.837,side*.16,1.983),(.052,.035,.033),SKIN,"Rein grip palms",18,8)
        for j in range(4):
            yy=side*.16+(j-1.5)*.014
            m.limb([(1.848,yy,2.004),(1.880,yy,1.991),(1.876,yy,1.97)], [.008]*3,[.008]*3,SKIN,"Curled fingers",10)
        m.limb([(1.817,side*.184,1.995),(1.85,side*.196,1.985),(1.863,side*.182,1.982)], [.011,.01,.008],[.010]*3,SKIN,"Thumbs",10)
    # Sculpted profile, cheek planes, inset eyes and individually shaped ears.
    m.profile([(1.596,0,2.164,.055,.052),(1.61,0,2.19,.077,.065),(1.62,0,2.245,.097,.079),
               (1.62,0,2.31,.10,.084),(1.609,0,2.37,.093,.083),(1.59,0,2.405,.073,.071)],SKIN,"Head",32)
    for side in (-1,1):
        m.oval((1.602,side*.087,2.275),(.026,.017,.043),SKIN,"Ears",14,8)
        m.oval((1.615,side*.098,2.274),(.011,.005,.024),(0x95654f,),"Ear folds",12,6)
        m.oval((1.709,side*.041,2.31),(.007,.018,.009),(0xcfc4a8,),"Eyes",16,6)
        m.oval((1.716,side*.041,2.31),(.003,.007,.006),(0x514333,),"Iris",12,6)
        m.limb([(1.706,side*.025,2.325),(1.705,side*.059,2.328)], [.005,.004],[.004,.004],(0x66513e,),"Eyebrows",10)
        m.limb([(1.716,side*.025,2.305),(1.712,side*.058,2.305)], [.003,.003],[.003,.003],SKIN,"Lower eyelids",8)
    m.limb([(1.708,0,2.32),(1.744,0,2.275),(1.744,0,2.266)], [.014,.019,.015],[.015,.017,.012],SKIN,"Nose",14)
    m.oval((1.717,0,2.229),(.011,.031,.007),(0x976c58,),"Mouth",16,5)
    m.oval((1.714,0,2.215),(.009,.033,.010),SKIN,"Lower lip and chin",16,6)
    # Chestnut hair, tied short at the nape, and a softly folded broad felt hat.
    hair=(0x514132,0x64503a,0x70593d)
    m.profile([(1.57,0,2.30,.081,.085),(1.575,0,2.40,.092,.090),(1.575,0,2.425,.072,.075)],hair,"Hair cap",28)
    for side in (-1,1):
        for k in range(5):
            m.limb([(1.52-k*.008,side*(.071-k*.008),2.365),(1.505-k*.008,side*(.076-k*.007),2.21)],
                   [.014,.01],[.012,.009],hair,"Hair locks",10)
    m.limb([(1.505,0,2.25),(1.46,0,2.19),(1.445,0,2.15)],[.025,.023,.016],[.024,.022,.014],hair,"Short tied queue",12)
    m.limb([(1.466,0,2.196),(1.46,0,2.18)],[.027,.026],[.026,.025],(0x494a3f,),"Hair tie",12)
    brim=[]
    for radius,z in ((.99,2.414),(1,2.431),(.59,2.452)):
        brim.append([(1.59+math.cos(a*math.tau/36)*.235*radius,
                      math.sin(a*math.tau/36)*.205*radius,
                      z+.026*math.cos(a*math.tau/36*3+.6)*radius) for a in range(36)])
    m.rings(brim,(0x48524b,0x535c50,0x424b44),"Folded felt brim",True)
    m.profile([(1.59,0,2.43,.125,.116),(1.58,0,2.51,.114,.104),(1.57,0,2.545,.092,.087)],
              (0x48524b,0x535c50),"Felt hat crown",32)
    m.profile([(1.589,0,2.449,.126,.116),(1.585,0,2.471,.123,.113)],(0x3e423a,),"Hat ribbon",32)
    return m


def stats(obj):
    mesh=obj.data;mesh.calc_loop_triangles()
    positions=[obj.matrix_world@v.co for v in mesh.vertices]
    assert all(math.isfinite(a) for v in positions for a in v)
    assert 1000 < len(mesh.loop_triangles) < 24000
    assert all(p.area>1e-12 and len(p.vertices)==3 for p in mesh.polygons)
    color=mesh.color_attributes.get("Color")
    assert color and color.domain=="CORNER" and len(color.data)==len(mesh.loops)
    assert all(abs(c.color[3]-1)<1e-6 and all(math.isfinite(v) and 0<=v<=1 for v in c.color) for c in color.data)
    assert len(mesh.materials)==1 and list(mesh.uv_layers.keys())==["UVMap","PigmentRG","PigmentB"]
    assert all(math.isfinite(v) and 0<=v<=1 for key in ("PigmentRG","PigmentB") for d in mesh.uv_layers[key].data for v in d.uv)
    bounds=[[min(v[i] for v in positions),max(v[i] for v in positions)] for i in range(3)]
    return dict(triangles=len(mesh.loop_triangles),vertices=len(mesh.vertices),bounds_blender_m=bounds,
                bounds_stage_m=[[-bounds[1][1],-bounds[1][0]],bounds[0],bounds[2]],
                materials=1,color="Color",color_domain="CORNER",alpha=1,uv="UVMap")


def main():
    parser=argparse.ArgumentParser();parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:]);out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    if any((out/f).exists() for f in (NAME+".fbx","Teamster.blend","manifest.json")):
        raise RuntimeError("Choose a fresh output directory; no assets are overwritten")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system="METRIC";bpy.context.scene.unit_settings.scale_length=1
    model=make();mesh=bpy.data.meshes.new(NAME)
    mesh.from_pydata([(y,-x,z) for x,y,z in model.verts],[],model.faces);mesh.update()
    obj=bpy.data.objects.new(NAME,mesh);bpy.context.collection.objects.link(obj)
    mesh.color_attributes.new(name="Color",type="FLOAT_COLOR",domain="CORNER")
    for key in ("UVMap","PigmentRG","PigmentB"):mesh.uv_layers.new(name=key)
    color=mesh.color_attributes["Color"];uv=mesh.uv_layers["UVMap"]
    pigment_rg=mesh.uv_layers["PigmentRG"];pigment_b=mesh.uv_layers["PigmentB"]
    for p,h,smooth in zip(mesh.polygons,model.colors,model.smooth):
        values=tuple(linear(((h>>shift)&255)/255) for shift in (16,8,0))+(1.,)
        p.use_smooth=smooth
        axes=[i for i in range(3) if i!=max(range(3),key=lambda k:abs(p.normal[k]))]
        for loop in p.loop_indices:
            color.data[loop].color=values;v=mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv=(v[axes[0]],v[axes[1]])
            pigment_rg.data[loop].uv=(values[0],values[1]);pigment_b.data[loop].uv=(values[2],0.)
    mesh.color_attributes.active_color=color;mesh.color_attributes.render_color_index=0
    for name,indices in model.groups.items():obj.vertex_groups.new(name=name).add(indices,1,"REPLACE")
    obj["purpose"]="Decorative seated driver and bench. No collision, rig or gameplay identity."
    obj["stage_hand_anchors_m"]=json.dumps(ANCHORS)
    mat=bpy.data.materials.new("M_RV_Teamster");mat.use_nodes=True;mesh.materials.append(mat)
    node=mat.node_tree.nodes.new("ShaderNodeVertexColor");node.layer_name="Color"
    principled=mat.node_tree.nodes.get("Principled BSDF");mat.node_tree.links.new(node.outputs["Color"],principled.inputs["Base Color"])
    principled.inputs["Roughness"].default_value=.82
    bpy.context.view_layer.objects.active=obj;obj.select_set(True)
    metadata=stats(obj)
    assert metadata["bounds_stage_m"][0][0]>1.2 and metadata["bounds_stage_m"][0][1]<2.15
    assert .80<=metadata["bounds_stage_m"][2][0]<.93 and 2.5<metadata["bounds_stage_m"][2][1]<2.6,metadata
    boots=[model.verts[i] for k,v in model.groups.items() if k.startswith("Boot") for i in v]
    assert max(abs(p[1]) for p in boots if p[0]>=1.88)<=.20001, "Forward boots must clear the team"
    path=out/(NAME+".fbx")
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={"MESH"},global_scale=1,
        apply_unit_scale=True,apply_scale_options="FBX_SCALE_NONE",axis_forward="-Y",axis_up="Z",
        mesh_smooth_type="FACE",use_tspace=True,bake_anim=False,add_leaf_bones=False,colors_type="SRGB",path_mode="STRIP")
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"Teamster.blend"))
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system="METRIC";bpy.context.scene.unit_settings.scale_length=1
    bpy.ops.import_scene.fbx(filepath=str(path),use_custom_normals=True,colors_type="SRGB")
    objects=[o for o in bpy.context.scene.objects if o.type=="MESH"];assert len(objects)==1
    imported=stats(objects[0]);assert imported["triangles"]==metadata["triangles"]
    assert max(abs(a-b) for p,q in zip(metadata["bounds_blender_m"],imported["bounds_blender_m"]) for a,b in zip(p,q))<.001
    manifest=dict(schema="revolutionary.teamster.1",asset=NAME,units="metres",stage_axes="+X forward, +Y right, +Z up",
                  blender_axes="+X right, -Y forward, +Z up",origin="wagon ground under bed center",
                  anchors_stage_m=ANCHORS,parts=list(model.groups),measurements=metadata,
                  fbx_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                  fbx_roundtrip="PASS bounds/triangles/UV/CORNER colors/opaque alpha/material",
                  color_backup={"channels":["UVMap","PigmentRG","PigmentB"],"space":"linear RGB","ue_decode":"float3(UV1.x, 1-UV1.y, UV2.x)",
                    "corner_rgb_sha256":hashlib.sha256(json.dumps([[round(linear(((h>>s)&255)/255),5) for s in (16,8,0)] for h in model.colors for _ in range(3)],separators=(",",":")).encode()).hexdigest()},
                  provenance="Original procedural geometry and palette; no external assets or textures")
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf8")
    print("TEAMSTER_PASS "+json.dumps(metadata))


if __name__=="__main__":main()
