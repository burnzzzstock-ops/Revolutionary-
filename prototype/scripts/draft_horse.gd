extends Node3D
## One reusable rig on both sides of the central pole. The parent owns motion.
const MODEL := "res://assets/characters/DraftHorse.glb"
const HALF_TRACK := 0.555
const LEAD := 2.960
const STRIDE := 1.46
var _players: Array[AnimationPlayer] = []
var _walking := false
var _terrain: Node
var _team: Array[Node3D] = []
var _yoke: Node3D

func configure(wagon: Node3D = null, landscape: Node = null) -> bool:
	if wagon != null and get_parent() == null:
		wagon.add_child(self)
	if wagon != null and get_parent() != wagon:
		return false
	_terrain = landscape
	if not _players.is_empty():
		return true
	if not ResourceLoader.exists(MODEL):
		return false
	var packed := load(MODEL) as PackedScene
	if packed == null:
		return false
	name = "DraftTeam"
	for sign_x in [-1.0, 1.0]:
		var horse := packed.instantiate() as Node3D
		horse.name = "Near" if sign_x < 0 else "Off"
		horse.position = Vector3(HALF_TRACK * float(sign_x), 0, LEAD)
		# The GLB stores the bay coat and leather tones in vertex colours.
		for part in horse.find_children("*","MeshInstance3D",true,false):
			for surface in part.mesh.get_surface_count():
				var mat := part.mesh.surface_get_material(surface) as StandardMaterial3D
				if mat != null:
					mat.vertex_color_use_as_albedo = true
					mat.vertex_color_is_srgb = true
					mat.roughness = maxf(mat.roughness,0.51)
		add_child(horse)
		_team.append(horse)
		var player := horse.find_child("AnimationPlayer", true, false) as AnimationPlayer
		if player == null or not player.has_animation("Idle") or not player.has_animation("Walk"):
			push_error("DraftHorse requires Idle and Walk clips")
			for part in _team:
				part.queue_free()
			_team.clear()
			_players.clear()
			return false
		player.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
		for clip in [&"Idle", &"Walk"]:
			player.get_animation(clip).loop_mode = Animation.LOOP_LINEAR
		player.play(&"Idle")
		player.advance(0.0 if sign_x < 0 else 1.05)
		_players.append(player)
	_yoke = Node3D.new()
	_yoke.name = "NeckYoke"
	add_child(_yoke)
	_yoke.position = Vector3(0, .815, LEAD + .895)
	_bar(_yoke, Vector3.ZERO, Vector3(1.34,.054,.055), Color("734328"))
	_bar(_yoke, Vector3(0,-.014,-.11), Vector3(.069,.065,.274), Color("413833"))
	for sign_x in [-1.0,1.0]:
		_bar(_yoke, Vector3(float(sign_x)*HALF_TRACK,0,0), Vector3(.137,.065,.069), Color("b9864b"))
		_bar(self, Vector3(float(sign_x)*HALF_TRACK,.664,1.606), Vector3(.085,.115,.115), Color("50362a"))
	return true

func _bar(parent: Node3D, at: Vector3, size: Vector3, color: Color) -> void:
	var part := MeshInstance3D.new()
	var box := BoxMesh.new()
	box.size = size
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = .64
	box.material = mat
	part.mesh = box
	part.position = at
	parent.add_child(part)

func animate(delta: float, speed: float) -> void:
	if _players.is_empty() or delta <= 0.0:
		return
	var moving := absf(speed) > .035
	for i in _players.size():
		var player := _players[i]
		if moving != _walking:
			player.play(&"Walk" if moving else &"Idle", .16)
			if i == 1:
				player.seek(.47 if moving else .91, true)
		player.advance(delta * (clampf(absf(speed) / STRIDE, .22, 2.4) if moving else 1.0))
	_walking = moving
	if is_instance_valid(_terrain) and _terrain.has_method("height_at") and is_inside_tree():
		var base := global_position
		var ground := float(_terrain.call("height_at", base.x, base.z))
		for horse in _team:
			var loc := horse.global_position
			var front := loc + global_basis.z * .62
			var back := loc - global_basis.z * .62
			var h1 := float(_terrain.call("height_at", front.x, front.z))
			var h2 := float(_terrain.call("height_at", back.x, back.z))
			horse.position.y = clampf((h1+h2)*.5-ground,-.55,.55)
			horse.rotation.x = clampf(-atan2(h1-h2,1.24),-.21,.21)
		_yoke.position.y = .815 + (_team[0].position.y + _team[1].position.y)*.5
		_yoke.rotation.z = atan2(_team[1].position.y-_team[0].position.y,HALF_TRACK*2.0)
