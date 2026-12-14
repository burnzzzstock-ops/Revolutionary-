extends Node3D
## Presentation of existing assigned labor. Never spends, transfers, or creates goods.
## Placement uses the saved Campaign clock, so no additional save payload is needed.

const ACTOR_PATH := "res://scripts/colonial_actor.gd"
const MAX_VISIBLE_WORKERS := 128
const PRODUCTIVE := ["farm", "lumber", "workshop", "depot"]
const HALF_SIZE := {"farm": Vector2(5.0, 6.0), "lumber": Vector2(5.3, 4.6), "workshop": Vector2(5.3, 6.7), "depot": Vector2(6.6, 7.5), "house": Vector2(6.5, 7.0)}

var _height_at: Callable
var _yaws: Dictionary = {}
var _workers: Dictionary = {}
var _sites: Array[Dictionary] = []
var _obstacles: Array[Dictionary] = []
var _navigation := AStar2D.new()
var _corner_ids: Array[int] = []
var _layout_signature := ""
var _staff_signature := ""
var _actor_script: Script
var _clock := 0.0
var _assigned := 0
var _occupied := false
var _depot_index := -1
var _town_center := Vector3.ZERO
var _cargo_materials: Dictionary = {}


func configure(campaign, height_at: Callable, building_yaws: Dictionary = {}) -> void:
	_clear_workers()
	_height_at = height_at
	_yaws = building_yaws.duplicate()
	_layout_signature = ""
	_staff_signature = ""
	if ResourceLoader.exists(ACTOR_PATH): _actor_script = load(ACTOR_PATH) as Script
	tick(0.0, campaign)


func tick(sim_delta: float, campaign) -> void:
	if not is_finite(sim_delta) or sim_delta < 0.0: return
	_clock = float(campaign.elapsed_seconds) + float(campaign.get("_tick_remainder"))
	_occupied = bool(campaign.city_occupied)
	_sync(campaign)
	visible = not _occupied
	if _occupied: return
	for worker in _workers.values(): _update_worker(worker, campaign, sim_delta)


func get_state() -> Dictionary:
	var records: Array[Dictionary] = []
	for worker in _workers.values():
		records.append({"id": worker["id"], "building_index": worker["building_index"], "slot": worker["slot"], "kind": worker["kind"], "phase": "sheltered" if _occupied else worker.get("phase", "idle"), "carrying": false if _occupied else worker.get("carrying", false), "position": _vector_array(worker["actor"].position), "route": _route_arrays(worker["route"]), "has_rig": worker["actor"].has_rig() if worker["actor"].has_method("has_rig") else false})
	return {"clock": _clock, "occupied": _occupied, "assigned_workers": _assigned, "visible_workers": 0 if _occupied else _workers.size(), "visual_limit": MAX_VISIBLE_WORKERS, "workers": records}


func snapshot() -> Dictionary:
	# Diagnostic only: save Campaign instead. configure + tick(0) recreates placement.
	return get_state()


func _sync(campaign) -> void:
	var geometry: Array = []
	var staffing: Array = []
	_assigned = 0
	for i in campaign.buildings.size():
		var building: Dictionary = campaign.buildings[i]
		geometry.append([building["kind"], building["position"], _yaw(i, building)])
		staffing.append(int(building["workers"]))
		_assigned += int(building["workers"])
	var layout := JSON.stringify(geometry)
	var staff := JSON.stringify(staffing)
	if layout == _layout_signature and staff == _staff_signature: return
	var layout_changed := layout != _layout_signature
	_layout_signature = layout
	_staff_signature = staff
	_town_center = campaign.town_center
	if layout_changed: _build_layout(campaign)
	var expected: Dictionary = {}
	var count := 0
	for i in campaign.buildings.size():
		var building: Dictionary = campaign.buildings[i]
		if building["kind"] not in PRODUCTIVE: continue
		for slot in maxi(0, int(building["workers"])):
			if count >= MAX_VISIBLE_WORKERS: break
			count += 1
			var id := "%d:%d" % [i, slot]
			expected[id] = true
			if not _workers.has(id): _workers[id] = _make_worker(i, slot, building)
			elif layout_changed: _set_route(_workers[id])
	for id in _workers.keys():
		if not expected.has(id):
			var actor: Node3D = _workers[id]["actor"]
			remove_child(actor)
			actor.queue_free()
			_workers.erase(id)


func _build_layout(campaign) -> void:
	_sites.clear()
	_obstacles.clear()
	_depot_index = -1
	for i in campaign.buildings.size():
		var building: Dictionary = campaign.buildings[i]
		var site := {"kind": str(building["kind"]), "position": Vector3(float(building["position"][0]), 0.0, float(building["position"][2])), "yaw": _yaw(i, building)}
		_sites.append(site)
		var half: Vector2 = HALF_SIZE.get(site["kind"], Vector2(6, 7))
		_obstacles.append({"position": site["position"], "yaw": site["yaw"], "half": half})
		if site["kind"] == "farm":
			_obstacles.append({"position": _local(site, Vector3(-19, 0, 0)), "yaw": site["yaw"], "half": Vector2(11.6, 13.1)})
		if site["kind"] == "depot" and _depot_index < 0: _depot_index = i
	_obstacles.append({"position": _town_center + Vector3(-5, 0, 3), "yaw": 0.0, "half": Vector2(1.4, 1.4)})
	_navigation.clear()
	_corner_ids.clear()
	for obstacle in _obstacles:
		var half: Vector2 = obstacle["half"] + Vector2.ONE * 1.1
		for corner in [Vector3(-half.x, 0, -half.y), Vector3(half.x, 0, -half.y), Vector3(half.x, 0, half.y), Vector3(-half.x, 0, half.y)]:
			var point := _local(obstacle, corner)
			if _inside_any(point): continue
			var id := _navigation.get_point_count()
			_navigation.add_point(id, Vector2(point.x, point.z))
			_corner_ids.append(id)
	for a in _corner_ids.size():
		for b in range(a + 1, _corner_ids.size()):
			var p := _navigation.get_point_position(_corner_ids[a])
			var q := _navigation.get_point_position(_corner_ids[b])
			if _line_clear(Vector3(p.x, 0, p.y), Vector3(q.x, 0, q.y)):
				_navigation.connect_points(_corner_ids[a], _corner_ids[b])


func _make_worker(index: int, slot: int, building: Dictionary) -> Dictionary:
	var actor: Node3D
	if _actor_script != null:
		actor = _actor_script.new()
	else:
		actor = Node3D.new()
		var fallback := MeshInstance3D.new()
		var mesh := CapsuleMesh.new()
		mesh.radius = 0.23
		mesh.height = 1.65
		fallback.mesh = mesh
		fallback.position.y = 0.825
		actor.add_child(fallback)
	actor.name = "Civilian_%d_%d" % [index, slot]
	add_child(actor)
	var identity := index * 17 + slot * 31 + 1775
	if actor.has_method("configure"): actor.configure("civilian", identity)
	var cargo := _make_cargo(str(building["kind"]))
	actor.add_child(cargo)
	var worker := {"id": "%d:%d" % [index, slot], "building_index": index, "slot": slot, "kind": str(building["kind"]), "identity": identity, "actor": actor, "cargo": cargo, "route": [], "length": 0.0, "phase": "idle", "carrying": false, "animation_started": false}
	_set_route(worker)
	return worker


func _set_route(worker: Dictionary) -> void:
	var site: Dictionary = _sites[worker["building_index"]]
	var slot := int(worker["slot"])
	var prefix: Array[Vector3] = []
	match worker["kind"]:
		"farm":
			var row := -10.0 - 3.8 * (slot % 5)
			prefix = [_local(site, Vector3(row, 0, 3.0 + (slot % 3) * 2.7)), _local(site, Vector3(row, 0, 14.6)), _local(site, Vector3(-4.0, 0, 14.6)), _local(site, Vector3(-1.8 + slot * 1.2, 0, 8.2))]
		"lumber": prefix = [_local(site, Vector3(-2.8 + (slot % 4) * 1.8, 0, 6.5))]
		"workshop": prefix = [_local(site, Vector3(-2.8 + (slot % 4) * 1.8, 0, 8.5))]
		"depot": prefix = [_local(site, Vector3(-3.8 + (slot % 3) * 1.5, 0, 9.1))]
	var work: Vector3 = prefix[0]
	worker["work"] = _ground(work)
	var destination := work
	if _depot_index >= 0:
		var depot: Dictionary = _sites[_depot_index]
		destination = _local(depot, Vector3(1.8 + (int(worker["identity"]) % 3) * 0.75, 0, 9.2 + (slot % 2) * 0.7))
	if worker["kind"] == "depot": destination = _local(site, Vector3(3.5, 0, 9.5 + slot * 0.5))
	var connecting := _path_between(prefix.back(), destination)
	if connecting.size() < 2:
		worker["route"] = [work]
		worker["length"] = 0.0
		return
	prefix.remove_at(prefix.size() - 1)
	prefix.append_array(connecting)
	# Farm row legs intentionally enter a working field; only public-path corners round.
	worker["route"] = prefix
	worker["length"] = _path_length(prefix)


func _update_worker(worker: Dictionary, campaign, delta: float) -> void:
	var site: Dictionary = _sites[worker["building_index"]]
	var actor: Node3D = worker["actor"]
	var route: Array = worker["route"]
	var length := float(worker["length"])
	var seed := int(worker["identity"])
	var speed := 1.13 + float(seed % 7) * 0.045
	var work_time := 10.0 + float(seed % 6)
	var idle_time := 3.2 + float(seed % 4) * 0.4
	var walk_time := length / speed
	var cycle := work_time + walk_time * 2.0 + 2.4 + idle_time
	var phase_clock := fposmod(_clock + float(seed % 97) * 1.91, cycle)
	var at: Vector3 = worker["work"]
	var direction := Basis(Vector3.UP, float(site["yaw"])) * Vector3.FORWARD
	var moving := 0.0
	var phase := "idle"
	var carrying := false
	var active: bool = length > 0.0 and _depot_index >= 0
	if worker["kind"] == "workshop":
		var staff := float(campaign.buildings[worker["building_index"]]["workers"])
		active = active and float(campaign.resources["timber"]) >= staff * 0.08 and float(campaign.resources["funds"]) >= staff * 0.018
	if worker["kind"] == "depot": active = active and float(campaign.resources["food"]) + float(campaign.resources["ammunition"]) > 0.0
	if active:
		if phase_clock < work_time:
			phase = "work"
		elif phase_clock < work_time + walk_time:
			phase = "carry"
			carrying = true
			moving = speed
			var sampled := _sample(route, (phase_clock - work_time) * speed)
			at = sampled[0]
			direction = sampled[1]
		elif phase_clock < work_time + walk_time + 2.4:
			phase = "unload"
			carrying = true
			at = route.back()
		elif phase_clock < work_time + walk_time * 2.0 + 2.4:
			phase = "return"
			moving = speed
			var distance := length - (phase_clock - work_time - walk_time - 2.4) * speed
			var sampled := _sample(route, distance)
			at = sampled[0]
			direction = -sampled[1]
	actor.position = _ground(at)
	if actor.has_method("face_direction"): actor.face_direction(direction)
	else: actor.rotation.y = atan2(-direction.x, -direction.z)
	if actor.has_method("set_activity"): actor.set_activity("carry" if carrying else "work" if phase == "work" else "idle")
	if actor.has_method("animate"):
		actor.animate(delta if worker["animation_started"] else fposmod(_clock, 60.0) + float(seed % 7), moving)
	worker["animation_started"] = true
	worker["cargo"].visible = carrying
	worker["phase"] = phase
	worker["carrying"] = carrying


func _path_between(start: Vector3, finish: Vector3) -> Array[Vector3]:
	if start.distance_squared_to(finish) < 0.01: return [start]
	if _line_clear(start, finish): return [start, finish]
	if _inside_any(start) or _inside_any(finish): return [start]
	var start_id := 1000000
	var end_id := 1000001
	_navigation.add_point(start_id, Vector2(start.x, start.z))
	_navigation.add_point(end_id, Vector2(finish.x, finish.z))
	for id in _corner_ids:
		var p := _navigation.get_point_position(id)
		var corner := Vector3(p.x, 0, p.y)
		if _line_clear(start, corner): _navigation.connect_points(start_id, id)
		if _line_clear(finish, corner): _navigation.connect_points(end_id, id)
	var found := _navigation.get_point_path(start_id, end_id)
	_navigation.remove_point(start_id)
	_navigation.remove_point(end_id)
	var raw: Array[Vector3] = []
	for point in found: raw.append(Vector3(point.x, 0, point.y))
	if raw.is_empty(): return [start]
	return _round_corners(raw)


func _round_corners(raw: Array[Vector3]) -> Array[Vector3]:
	if raw.size() < 3: return raw
	var rounded: Array[Vector3] = [raw[0]]
	for i in range(1, raw.size() - 1):
		var corner := raw[i]
		var amount := minf(1.0, minf(corner.distance_to(raw[i - 1]), corner.distance_to(raw[i + 1])) * 0.23)
		var before := corner.move_toward(raw[i - 1], amount)
		var after := corner.move_toward(raw[i + 1], amount)
		var curve: Array[Vector3] = [before]
		for j in range(1, 7):
			var t := float(j) / 6.0
			curve.append(before.lerp(corner, t).lerp(corner.lerp(after, t), t))
		var safe := true
		for j in range(1, curve.size()):
			if not _line_clear(curve[j - 1], curve[j]): safe = false
		if safe: rounded.append_array(curve)
		else: rounded.append(corner)
	rounded.append(raw.back())
	return rounded


func _line_clear(a: Vector3, b: Vector3) -> bool:
	for obstacle in _obstacles:
		var rotation := Basis(Vector3.UP, -float(obstacle["yaw"]))
		var first: Vector3 = rotation * (a - obstacle["position"])
		var last: Vector3 = rotation * (b - obstacle["position"])
		var half: Vector2 = obstacle["half"] + Vector2.ONE * 0.22
		var low := 0.0
		var high := 1.0
		var hits := true
		for axis in 2:
			var origin := first.x if axis == 0 else first.z
			var distance := (last.x - first.x) if axis == 0 else (last.z - first.z)
			var extent := half.x if axis == 0 else half.y
			if absf(distance) < 0.00001:
				if absf(origin) >= extent: hits = false; break
			else:
				var near := (-extent - origin) / distance
				var far := (extent - origin) / distance
				if near > far:
					var swap := near
					near = far
					far = swap
				low = maxf(low, near)
				high = minf(high, far)
				if low >= high: hits = false; break
		if hits and high > 0.00001 and low < 0.99999: return false
	return true


func _inside_any(point: Vector3) -> bool:
	for obstacle in _obstacles:
		var local: Vector3 = Basis(Vector3.UP, -float(obstacle["yaw"])) * (point - obstacle["position"])
		var half: Vector2 = obstacle["half"] + Vector2.ONE * 0.22
		if absf(local.x) < half.x and absf(local.z) < half.y: return true
	return false


func _sample(route: Array, distance: float) -> Array:
	var remaining := maxf(0.0, distance)
	for i in range(1, route.size()):
		var direction: Vector3 = route[i] - route[i - 1]
		var length := direction.length()
		if remaining <= length: return [route[i - 1].lerp(route[i], remaining / maxf(0.00001, length)), direction.normalized()]
		remaining -= length
	return [route.back(), (route.back() - route[route.size() - 2]).normalized()]


func _path_length(route: Array) -> float:
	var length := 0.0
	for i in range(1, route.size()): length += route[i - 1].distance_to(route[i])
	return length


func _make_cargo(kind: String) -> MeshInstance3D:
	var cargo := MeshInstance3D.new()
	cargo.name = "CarriedProduction"
	cargo.position = Vector3(0, 0.95, -0.38)
	if not _cargo_materials.has(kind):
		var material := StandardMaterial3D.new()
		material.albedo_color = Color("b7a272") if kind == "farm" else Color("68513b") if kind == "lumber" else Color("9c7950")
		material.roughness = 0.9
		_cargo_materials[kind] = material
	if kind == "farm":
		var sack := SphereMesh.new()
		sack.radius = 0.22
		sack.height = 0.45
		sack.radial_segments = 8
		sack.rings = 4
		cargo.mesh = sack
		cargo.scale = Vector3(1.0, 0.8, 0.85)
	elif kind == "lumber":
		var timber := CylinderMesh.new()
		timber.top_radius = 0.09
		timber.bottom_radius = 0.11
		timber.height = 0.95
		timber.radial_segments = 6
		cargo.mesh = timber
		cargo.rotation.z = PI * 0.5
	else:
		var crate := BoxMesh.new()
		crate.size = Vector3(0.43, 0.32, 0.35)
		cargo.mesh = crate
	cargo.material_override = _cargo_materials[kind]
	cargo.visible = false
	return cargo


func _yaw(index: int, building: Dictionary) -> float:
	return float(_yaws.get(index, _yaws.get(str(index), building.get("yaw", 0.0))))


func _local(site: Dictionary, point: Vector3) -> Vector3:
	return site["position"] + Basis(Vector3.UP, float(site["yaw"])) * point


func _ground(point: Vector3) -> Vector3:
	var grounded := point
	grounded.y = float(_height_at.call(point.x, point.z)) if _height_at.is_valid() else point.y
	return grounded


func _clear_workers() -> void:
	for worker in _workers.values():
		var actor: Node3D = worker["actor"]
		remove_child(actor)
		actor.queue_free()
	_workers.clear()


static func _vector_array(point: Vector3) -> Array:
	return [point.x, point.y, point.z]


static func _route_arrays(route: Array) -> Array:
	var result: Array = []
	for point in route: result.append(_vector_array(point))
	return result
