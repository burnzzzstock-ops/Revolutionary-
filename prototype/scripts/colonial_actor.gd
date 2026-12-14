extends Node3D
## Ground pivot, metres, local -Z forward. No physics or automatic animation.
## The caller owns movement and passes simulation seconds to animate().

const FOLDER := "res://assets/characters/"
const IDLE := &"A_RV_Idle"
const WALK := &"A_RV_Walk"
const STRIDE_METRES := 0.96
const COATS := {
	"officer": ["203f68","254775","274260","244677"],
	"militia": ["465a6f","395775","495862","63503a"],
	"british": ["a6372c","a73529","992f29","ac3d31"],
	"civilian": ["856039","577350","8c7351","67513c"]
}
const SKIN := ["c68461","875337","dea77c","ad6e4c","704531","cd9067"]
const VEST := ["dad0ae","b8ac89","c6b08c","afa887"]
# Blender's 4x4 atlas is numbered from the lower left. Recolour only cloth
# and skin tiles, retaining the original weave, face details and ORM maps.
const SHADER_CODE := """
shader_type spatial;
uniform sampler2D fabric : source_color, filter_linear_mipmap, repeat_disable;
uniform sampler2D orm : filter_linear_mipmap, repeat_disable;
uniform vec3 coat_mul;
uniform vec3 skin_mul;
uniform vec3 vest_mul;
void fragment() {
	vec3 bc = texture(fabric, UV).rgb;
	vec3 mask = texture(orm, UV).rgb;
	int tile = int(UV.x * 4.0) + int((1.0 - UV.y) * 4.0) * 4;
	if (tile == 0 || tile == 1) bc *= coat_mul;
	else if (tile == 8 || tile == 9) bc *= skin_mul;
	else if (tile == 14) bc *= vest_mul;
	ALBEDO = clamp(bc, vec3(0.0), vec3(1.0));
	ROUGHNESS = mask.g;
	METALLIC = mask.b;
	AO = mask.r;
}
"""
static var _cloth_shader: Shader
static var _materials := {}
var _model: Node3D
var _rig: Skeleton3D
var _player: AnimationPlayer
var _phase := 0.0
var _seconds := 0.0
var _clip: StringName
var _activity := "idle"
var _role := ""
var _identity := 0

func configure(kind: String, identity: int = 0) -> void:
	var role := kind if COATS.has(kind) else "militia"
	if role == _role and identity == _identity: return
	if _model != null: _model.free()
	_role = role
	_identity = identity
	_clip = &""
	_activity = "idle"
	_seconds = 0.0
	_phase = fposmod(posmod(identity,100003) * 0.61803398875,1.0)
	var formal := role in ["officer","british"]
	var file := FOLDER + ("SK_RV_Officer.glb" if formal else "SK_RV_Militiaman.glb")
	var cloth := Color(COATS[role][posmod(identity,4)])
	if ResourceLoader.exists(file) and ResourceLoader.exists(FOLDER+"T_RV_Militia_BC.png") and ResourceLoader.exists(FOLDER+"T_RV_Militia_ORM.png"):
		var scene := load(file) as PackedScene
		if scene != null:
			_model = scene.instantiate() as Node3D
			_rig = _model.get_node_or_null("Armature/Skeleton3D") as Skeleton3D
			_player = _model.get_node_or_null("AnimationPlayer") as AnimationPlayer
			if _rig and _player and _player.has_animation(IDLE) and _player.has_animation(WALK):
				_player.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
				_model.rotation.y = PI
				var mesh := _rig.get_child(0) as MeshInstance3D
				mesh.material_override = _wardrobe(cloth,formal)
				mesh.extra_cull_margin = 0.45
				add_child(_model)
				if is_inside_tree(): _sample(IDLE)
				return
			_model.free()
	# Offline checkouts without imported models retain a visible colour marker.
	_rig = null
	_player = null
	var marker := MeshInstance3D.new()
	var capsule := CapsuleMesh.new()
	capsule.radius = 0.31
	capsule.height = 1.8
	marker.mesh = capsule
	marker.position.y = 0.9
	var plain := StandardMaterial3D.new()
	plain.albedo_color = cloth
	marker.material_override = plain
	_model = marker
	add_child(marker)

func _ready() -> void:
	if has_rig() and _clip == &"": _sample(IDLE)

func has_rig() -> bool:
	return is_instance_valid(_rig) and is_instance_valid(_player)

func _wardrobe(cloth: Color, formal: bool) -> Material:
	var variant := posmod(_identity,24)
	var key := _role + str(variant)
	if _materials.has(key): return _materials[key]
	if _cloth_shader == null:
		_cloth_shader = Shader.new()
		_cloth_shader.code = SHADER_CODE
	var mat := ShaderMaterial.new()
	mat.shader = _cloth_shader
	mat.set_shader_parameter("fabric",load(FOLDER+"T_RV_Militia_BC.png"))
	mat.set_shader_parameter("orm",load(FOLDER+"T_RV_Militia_ORM.png"))
	mat.set_shader_parameter("coat_mul",_ratio(cloth,Color("324b61" if formal else "714633")))
	mat.set_shader_parameter("skin_mul",_ratio(Color(SKIN[(variant * 5 + variant / 4) % SKIN.size()]),Color("c68461")))
	mat.set_shader_parameter("vest_mul",_ratio(Color(VEST[variant % 4]),Color("405749")))
	_materials[key] = mat
	return mat

func _ratio(target: Color, base: Color) -> Vector3:
	if RenderingServer.get_current_rendering_method() != "gl_compatibility":
		target = target.srgb_to_linear()
		base = base.srgb_to_linear()
	return Vector3(target.r/base.r,target.g/base.g,target.b/base.b)

func face_direction(direction: Vector3) -> void:
	var flat := Vector3(direction.x,0.0,direction.z)
	if not flat.is_finite() or flat.length_squared() < 0.000001: return
	if is_inside_tree(): global_rotation = Vector3(0.0,atan2(-flat.x,-flat.z),0.0)
	else: rotation.y = atan2(-flat.x,-flat.z)

func set_activity(activity: String) -> void:
	if activity not in ["idle","carry","work"] or activity == _activity: return
	_activity = activity
	if has_rig() and is_inside_tree():
		_rig.reset_bone_poses()
		_sample(_clip)

func animate(delta: float, speed: float = 0.0) -> void:
	if not has_rig() or not is_inside_tree() or delta <= 0.0 or not is_finite(delta) or not is_finite(speed): return
	var moving := absf(speed) > 0.04
	var next := WALK if moving else IDLE
	var rate := clampf(absf(speed)/STRIDE_METRES,0.18,2.2) if moving else 1.0
	_seconds += delta
	_phase = fposmod(_phase + delta * rate / _duration(next),1.0)
	_sample(next)

# Source clips start on Blender frame 1. Exclude the leading empty
# interval while retaining the duplicate endpoint as an interpolation key.
func _duration(clip: StringName) -> float:
	return 1.0 if clip == WALK else 3.0

func _sample(clip: StringName) -> void:
	if clip != _clip:
		_player.play(clip)
		_clip = clip
	var start := maxf(0.0,_player.get_animation(clip).length-_duration(clip))
	_player.seek(start + _phase * _duration(clip),true)
	if _activity == "idle": return
	# Preserve animated legs. The authored skeleton faces +Z before the
	# model's half turn. Rotate upper limbs relative to their rest frames.
	var work := _activity == "work"
	var reach := 0.5 + 0.5 * sin(TAU * (_seconds * 0.65 + posmod(_identity,7) / 7.0))
	if work:
		var spine := _rig.find_bone("spine_01")
		_rig.set_bone_pose_rotation(spine,Quaternion(Vector3.RIGHT,0.10+reach*0.16))
	for side in ["_l","_r"]:
		var sign_x := 1.0 if side == "_l" else -1.0
		var swing := reach if side == "_l" else 1.0-reach
		var elbow_z := 0.11 + 0.14*swing if work else 0.079
		_point_arm("upperarm"+side, Vector3(0.04*sign_x,-0.25,elbow_z))
		_point_arm("lowerarm"+side, Vector3(-0.04*sign_x,-0.16 if work else -0.114,0.27))

func _point_arm(bone_name: String, direction: Vector3) -> void:
	var bone := _rig.find_bone(bone_name)
	var parent := _rig.get_bone_parent(bone)
	var reference := _rig.get_bone_global_rest(bone).basis
	var parent_rotation := _rig.get_bone_global_pose(parent).basis.get_rotation_quaternion()
	var target := Quaternion(reference.y.normalized(),direction.normalized()) * reference.get_rotation_quaternion()
	_rig.set_bone_pose_rotation(bone,parent_rotation.inverse()*target)
