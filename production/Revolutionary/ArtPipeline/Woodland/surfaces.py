"""Author the ground, brook and morning sky directly in the Unreal material editor."""

# Integer-grid noise in metre coordinates. All functions return linear RGB.
NOISE = """
struct FMeadow {
    float hash(float2 p) {
        float3 v = frac(p.xyx * float3(.1031,.1030,.0973));
        v += dot(v, v.yzx + 33.33);
        return frac((v.x+v.y)*v.z);
    }
    float n(float2 p) {
        float2 a=floor(p), b=frac(p);
        b=b*b*(3.-2.*b);
        return lerp(lerp(hash(a),hash(a+float2(1,0)),b.x),
                    lerp(hash(a+float2(0,1)),hash(a+1.),b.x),b.y);
    }
    float detail(float2 p) {
        return .55*n(p)+.28*n(2.34*p+16.)+.17*n(5.3*p-103.);
    }
};
FMeadow f;
"""

SOIL = NOISE + """
float2 p = (float2)Site.xy*.01;
float broad = f.detail(p*.14);
float tufts = f.detail(p*1.37);
float grain = f.n(p*15.);
float nearFade = 1.-smoothstep(.025,.12,length(fwidth(p)));
float straw = lerp(.5,f.n(p*float2(64.,35.)),nearFade);
float height = saturate(.34*broad+.42*tufts+.18*grain+.06*straw);
float3 meadow = lerp(float3(.041,.073,.021),float3(.195,.271,.072),smoothstep(.19,.85,height));
float dry = smoothstep(.43,.79,broad+.21*(tufts-.5));
meadow = lerp(meadow,float3(.27,.221,.09),dry*.64);
float shore = 1.-smoothstep(3.44,4.4,abs(p.x-38.)+.58*(tufts-.5));
float3 clay = lerp(float3(.16,.098,.052),float3(.426,.313,.185),saturate(.68*tufts+.32*broad));
float center = .15*sin(.28*p.x)+.065*sin(.72*p.x);
float across = abs(p.y-center);
float w = across + .62*(tufts-.5) + .31*(grain-.5);
// Broad clay turning spaces beyond the shop and house. Ease the grass edge
// into the wheel strip and let the existing field noise break up each curve.
float2 apronXY = p.x < 28. ? p-float2(2.2,2.1) : p-float2(53.8,-2.1);
float apron = length(apronXY*float2(.79,1.)) + .56*(tufts-.5) + .38*(grain-.5);
// Full-lap start/stop hoof envelope reaches apron radius 4.233 m. Include the hoof edge
// and worst positive grain/tuft offset (.47 m) inside the solid clay portion.
float road = max(1.-smoothstep(2.08,2.96,w),1.-smoothstep(4.85,5.85,apron));
float rut = 1.-smoothstep(.058,.168,abs(across-.812+.064*(grain-.5)));
float verge = smoothstep(1.82,2.66,w);
float scuff = 1.-smoothstep(.044,.195,min(abs(apron-2.16),abs(apron-2.97)));
clay *= 1.08-.32*rut-.23*verge-.16*scuff*verge;
clay = lerp(clay,meadow,.23*(1.-smoothstep(.12,.55,across))*smoothstep(.41,.71,tufts));
// Uneven road aggregate, the loose gravel shoulders and scuffed wheel beds.
float2 cell = p * float2(10.,14.);
float2 sampleAt = floor(cell);
float size = f.hash(sampleAt+39.);
float2 stone = frac(cell)-.5+.18*float2(f.hash(sampleAt)-.5,f.hash(sampleAt-16.)-.5);
float chips = (1.-smoothstep(.095,.204,length(stone))) * smoothstep(.54,.88,size);
float lip = smoothstep(-.08,.064,stone.y+.48*stone.x);
float sand = f.detail(float2(p.x*9.,p.y*32.));
clay *= 1. + (.33*(sand-.5) + chips*(lip-.54)*(1.+.85*verge) - rut*.13)*nearFade;
meadow *= 1. + .22*(f.detail(p*float2(16.,5.))-.5)*nearFade;
float3 earth = lerp(meadow,float3(.115,.090,.047),shore*(.67+.25*grain));
float along = abs(p.x-Approach.x-.155*sin(p.y*.67)-.085*sin(p.x));
float footpath = 1.-smoothstep(.59,1.34,along+.64*(tufts-.5)+.32*(grain-.5));
float ending = 1.-smoothstep(abs(Approach.y)-1.46,abs(Approach.y)-.05,abs(p.y));
earth = lerp(earth,clay*(.88-.10*along),saturate(footpath*ending*Approach.z));
earth = lerp(earth,clay,road);
return earth * (.59+.43*grain+.37*straw);
"""

WATER = NOISE + """
float2 p=(float2)Site.xy*.01;
float t=RiverTime*.48;
float a=f.n(float2(2.7*p.x,9.*p.y-1.68*t));
float b=f.n(float2(5.*p.x+sin(p.y*1.5),15.*p.y-2.*t));
float wave=.52*a+.48*b;
float edge=smoothstep(2.08,3.65,abs(p.x-38.)+.66*(wave-.5));
float glint=smoothstep(.77,.95,wave+.042*sin(p.y*16.-t));
float3 brook=lerp(float3(.030,.09,.100),float3(.124,.244,.272),wave);
brook=lerp(brook,float3(.116,.148,.071),edge*.85);
float fres=pow(1.-saturate(abs(ViewDir.z)),3.);
float eddy=f.n(float2(6.*p.x+a,19.*p.y-2.1*t-2.*b));
float white=smoothstep(.65,.91,.6*eddy+.4*wave)*smoothstep(.4,.8,edge);
float shade=1.-smoothstep(1.4,3.1,abs(p.x-38.)-a*.31);
brook=lerp(brook,brook*float3(.55,.82,.86),shade);
return lerp(brook,float3(.34,.48,.51),fres*.67)+glint*float3(.36,.395,.365)+white*.23;
"""

SKY = NOISE + """
float3 d=normalize(-(float3)ViewDir);
float high=saturate(d.z);
float3 sky=lerp(float3(.67,.75,.77),float3(.115,.306,.535),sqrt(saturate(high*1.65)));
float2 p=d.xy/(.18+high);
float cloud=f.detail(p*1.41)+.19*f.detail(p*7.26);
float shade=smoothstep(.52,.79,cloud)*smoothstep(.025,.28,high);
float3 color=lerp(sky,lerp(float3(.79,.81,.79),float3(1.28,1.17,.95),smoothstep(.43,.78,cloud)),shade*.90);
// Far ridge lines projected on the unit sky direction. Seamless across yaw.
float2 az=d.xy/max(length(d.xy),.001);
float upper=.058+.152*f.detail(az*3.9+8.)+.026*f.n(az*23.)+.005*f.n(az*148.);
float lower=.008+.147*f.detail(az*3.1+55.)+.014*f.n(az*34.)+.014*f.n(az*347.);
color=lerp(color,float3(.269,.372,.395),1.-smoothstep(upper-.003,upper+.003,d.z));
color=lerp(color,lerp(float3(.088,.156,.113),float3(.207,.259,.187),f.detail(az*22.+d.z*6.)),1.-smoothstep(lower-.002,lower+.002,d.z));
float sun=saturate(dot(d,normalize(float3(-.679,-.476,.559))));
return color+float3(1.,.78,.44)*(.52*pow(sun,17.)+2.9*pow(sun,330.)+16.*smoothstep(.9996,.9998,sun));
"""

def surface(ue, tools, folder, name, code, params, roughness=.9, unlit=False):
    editor=ue.MaterialEditingLibrary
    mat=tools.create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    if not mat: raise RuntimeError(name)
    if unlit:
        mat.set_editor_property('two_sided',True)
        mat.set_editor_property('shading_model',ue.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property('is_sky',True)
    shade=editor.create_material_expression(mat,ue.MaterialExpressionCustom,-360,0)
    shade.set_editor_property('code',code)
    shade.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs=[]
    for label,kind in params:
        inp=ue.CustomInput()
        inp.set_editor_property('input_name',label)
        inputs.append(inp)
    shade.set_editor_property('inputs',inputs)
    for i,(label,kind) in enumerate(params):
        value=editor.create_material_expression(mat,kind,-716,i*170)
        if label=='Approach':
            value.set_editor_property('parameter_name','Approach')
            value.set_editor_property('default_value',ue.LinearColor(0.,-2.,0.,0.))
        if not editor.connect_material_expressions(value,'',shade,label):raise RuntimeError(label)
    prop=ue.MaterialProperty
    if not editor.connect_material_property(shade,'',prop.MP_EMISSIVE_COLOR if unlit else prop.MP_BASE_COLOR):
        raise RuntimeError('Missing material output')
    if not unlit:
        node=editor.create_material_expression(mat,ue.MaterialExpressionConstant,-350,230)
        node.set_editor_property('r',roughness)
        if not editor.connect_material_property(node,'',prop.MP_ROUGHNESS):raise RuntimeError(name)
    editor.recompile_material(mat)
    return mat

def create(ue,tools,folder):
    site=('Site',ue.MaterialExpressionWorldPosition)
    view=('ViewDir',ue.MaterialExpressionCameraVectorWS)
    return [
        surface(ue,tools,folder,'M_RV_Pasture',SOIL,[site,('Approach',ue.MaterialExpressionVectorParameter)]),
        surface(ue,tools,folder,'M_RV_Brook',WATER,[site,view,('RiverTime',ue.MaterialExpressionTime)],.39),
        surface(ue,tools,folder,'M_RV_Daybreak',SKY,[view],unlit=True)
    ]
