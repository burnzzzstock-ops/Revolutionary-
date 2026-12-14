extends Node3D
## The same individual keeps their face and palette through recruitment changes,
## appointments and camera changes. Distant ranks stay on the batched renderer.
const Actor = preload("res://scripts/colonial_actor.gd")
const NEAR_METRES := 148.0
var figures := {}
var _points := {}
var _turns := {}
var _known := {}
var _keys: Array[String] = []
var _indices: Array[int] = []
var _game

func sync(host) -> void:
	_game = host
	_keys.clear()
	_indices.clear()
	_known.clear()
	var counters := [0,0]
	for i in range(host.battle.teams.size()):
		var team: int = host.battle.teams[i]
		var row: int = counters[team]
		_indices.append(row)
		counters[team] += 1
		var key: String = ("regular_%05d" % (row+1)) if team else host.battle_member_ids[i]
		_keys.append(key)
		if key.is_empty(): continue
		_known[key] = "british" if team else ("officer" if i<2 else "militia")
		if figures.has(key):
			figures[key].configure(_known[key],int(key.get_slice("_",1)))
	for key in figures.keys():
		if not _known.has(key):
			figures[key].queue_free()
			figures.erase(key)
	_points.clear()
	_turns.clear()

func show_units(dt: float) -> void:
	var battle = _game.battle
	if battle.positions.size() != _keys.size(): return
	var hostiles: bool = _game.battle_active or _game._retreat_active()
	var observer: Vector3 = _game.camera.position
	var facing := Vector3(43.0,0.0,-30.0).normalized() if _game.story != null and _game.battle_active else Vector3.FORWARD
	_game.soldiers[1].visible = hostiles
	for i in range(_keys.size()):
		var key: String = _keys[i]
		var enemy: int = battle.teams[i]
		var mm: MultiMesh = _game.soldiers[enemy].multimesh
		var slot: int = _indices[i]
		var living: bool = battle.health[i]>0
		var at: Vector3 = battle.positions[i]
		at.y = _game.landscape.height_at(at.x,at.z)
		var hidden: bool = key.is_empty() or (enemy==1 and not hostiles)
		if _game.first_person and (i==_game.officer_index or at.distance_squared_to(Vector3(observer.x,at.y,observer.z)) < 0.52):
			hidden = true
		var delta: Vector3 = at - _points.get(key,at)
		_points[key] = at
		delta.y = 0
		var travel := delta.length()
		var velocity := travel/dt if dt>0.0 and travel < 1.8 else 0.0
		var forward: Vector3 = _turns.get(key,-facing if enemy else facing)
		if velocity > 0.02:
			forward = delta / travel
		elif travel > 1.8:
			forward = -facing if enemy else facing
		_turns[key] = forward
		var near: bool = not hidden and at.distance_squared_to(observer) < NEAR_METRES * NEAR_METRES
		var actor = figures.get(key)
		if near and not actor:
			actor = Actor.new()
			actor.name = key
			add_child(actor)
			actor.configure(_known[key],int(key.get_slice("_",1)))
			figures[key] = actor
		if actor:
			actor.visible = near and actor.has_rig()
			if actor.visible:
				actor.position = at
				actor.rotation = Vector3.ZERO
				actor.face_direction(forward)
				if living:
					actor.animate(dt,velocity)
				else:
					actor.rotate_object_local(Vector3.RIGHT,PI*0.5)
					actor.position.y += 0.16
				hidden = true
		if hidden:
			mm.set_instance_transform(slot,Transform3D(Basis.IDENTITY.scaled(Vector3.ONE*0.001),at-Vector3.UP*5.0))
		else:
			var basis := Basis(Vector3.UP,atan2(-forward.x,-forward.z))
			if not living:
				basis = basis * Basis(Vector3.RIGHT,PI*0.5)
				at.y += 0.22
			mm.set_instance_transform(slot,Transform3D(basis,at))
