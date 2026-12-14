extends RefCounted
## Pure XZ placement checks matching the current village kit and delivery lanes.
## No terrain sampling, resource spending, scene nodes, or campaign mutations.

const KINDS := ["house", "farm", "lumber", "workshop", "depot"]
const BUILDING_GAP := 0.30
const WALK_HALF_WIDTH := 0.65
const ROAD_HALF_WIDTH := 1.70
const DELIVERY_HALF_WIDTH := 2.0


static func assess(kind: String, at: Vector3, buildings: Array, routes: Array, town_center: Vector3, worker_paths: Array = [], yaw: float = 0.0) -> Dictionary:
	if kind not in KINDS or not at.is_finite() or not town_center.is_finite() or not is_finite(yaw): return _blocked("invalid", "Choose a valid building and position.")
	var proposed := _footprints(kind, at, yaw)
	var forbidden: Array[Dictionary] = []
	for i in buildings.size():
		var building = buildings[i]
		if not building is Dictionary or building.get("kind") not in KINDS or not _valid_point(building.get("position")): return _blocked("invalid", "The existing building layout is invalid.")
		var p := _point(building["position"])
		var angle = building.get("yaw", 0.0)
		if not _number(angle): return _blocked("invalid", "The existing building orientation is invalid.")
		for footprint in _footprints(str(building["kind"]), p, float(angle)):
			footprint["id"] = "building:%d:%s" % [i, footprint["tag"]]
			forbidden.append(footprint)
		var door := p + Basis(Vector3.UP, float(angle)) * Vector3(0, 0, 3.6)
		forbidden.append(_segment(town_center, door, ROAD_HALF_WIDTH, "village_road", "road:%d" % i))
	for i in routes.size():
		var route = routes[i]
		if not route is Dictionary or not _valid_point(route.get("from_position")) or not _valid_point(route.get("to_position")): return _blocked("invalid", "The delivery route is invalid.")
		var a := _point(route["from_position"])
		var b := _point(route["to_position"])
		var forward := Vector3(b.x - a.x, 0, b.z - a.z)
		var length := forward.length()
		if length < 0.01: return _blocked("invalid", "The delivery route needs distinct endpoints.")
		forward /= length
		var across := Vector3(-forward.z, 0, forward.x)
		# Home-side and far-side right-hand turns, in the route's origin frame.
		var depot_turn: Vector3 = a + forward * 16.5 + across * 3.5
		forbidden.append(_oriented(depot_turn, Vector2(forward.x, forward.z), Vector2(across.x, across.z), Vector2(10.5, 6.5), "wagon_turn", "depot_turn:%d" % i))
		var far_turn: Vector3 = a + forward * 47.5
		forbidden.append(_oriented(far_turn, Vector2(forward.x, forward.z), Vector2(across.x, across.z), Vector2(8.5, 6.0), "wagon_turn", "destination_turn:%d" % i))
		var start := a + forward * minf(10.5, length)
		forbidden.append(_segment(start, b, DELIVERY_HALF_WIDTH, "delivery_road", "delivery:%d" % i))
		# The timber bridge is 3.4 x 10 m, centered at 67% of the route.
		var crossing := a.lerp(b, 0.67)
		forbidden.append(_oriented(crossing, Vector2(forward.x, forward.z), Vector2(across.x, across.z), Vector2(5.5, 2.0), "crossing", "crossing:%d" % i))
	for i in worker_paths.size():
		var record = worker_paths[i]
		var points = record.get("route", []) if record is Dictionary else record
		if not points is Array and not points is PackedVector3Array: return _blocked("invalid", "A worker route is invalid.")
		for j in points.size():
			if not _valid_point(points[j]): return _blocked("invalid", "A worker route contains an invalid position.")
			if j == 0:
				forbidden.append(_segment(_point(points[j]), _point(points[j]), WALK_HALF_WIDTH, "worker_path", "worker:%d" % i))
			else:
				forbidden.append(_segment(_point(points[j - 1]), _point(points[j]), WALK_HALF_WIDTH, "worker_path", "worker:%d" % i))
	for candidate in proposed:
		for obstacle in forbidden:
			if _overlaps(candidate, obstacle):
				var tag: String = obstacle["tag"]
				var reason := "Leave clear space around the existing buildings and work yards."
				if tag in ["field", "farm_access", "worker_path"]: reason = "Keep the fields and workers' paths clear."
				elif tag == "wagon_turn": reason = "Keep the wagon and draft team's turning space clear."
				elif tag in ["village_road", "delivery_road"]: reason = "Keep the road and delivery lane clear."
				elif tag == "crossing": reason = "Keep the bridge and its approaches clear."
				return _blocked(str(obstacle.get("id", tag)), reason)
	return {"ok": true, "reason": "", "blocker": ""}


static func _footprints(kind: String, at: Vector3, yaw: float) -> Array[Dictionary]:
	var result: Array[Dictionary] = []
	match kind:
		"house":
			result.append(_rect(at, yaw, Vector2.ZERO, Vector2(6.3, 6.8), "building"))
		"farm":
			# Imported EnglishBarn is 11.722 m wide; the procedural barn is deeper.
			result.append(_rect(at, yaw, Vector2.ZERO, Vector2(6.2, 5.8), "building"))
			result.append(_rect(at, yaw, Vector2(-19, 0), Vector2(12.4, 13.3), "field"))
			# Preserve the southern exit used by every farm slot even when unstaffed.
			result.append(_rect(at, yaw, Vector2(-17.7, 14.6), Vector2(13.7, WALK_HALF_WIDTH), "farm_access"))
			var a := at + Basis(Vector3.UP, yaw) * Vector3(-4, 0, 14.6)
			var b := at + Basis(Vector3.UP, yaw) * Vector3(0.6, 0, 8.2)
			result.append(_segment(a, b, WALK_HALF_WIDTH, "farm_access", "farm_access"))
		"lumber":
			result.append(_rect(at, yaw, Vector2.ZERO, Vector2(4.7, 4.1), "building"))
			result.append(_rect(at, yaw, Vector2(-5.7, -1), Vector2(3.0, 4.2), "work_yard"))
			result.append(_rect(at, yaw, Vector2(0, 5.8), Vector2(4.3, 1.5), "work_yard"))
		"workshop":
			result.append(_rect(at, yaw, Vector2.ZERO, Vector2(5.2, 4.8), "building"))
			result.append(_rect(at, yaw, Vector2(0, 6.4), Vector2(3.8, 2.8), "work_yard"))
		"depot":
			result.append(_rect(at, yaw, Vector2.ZERO, Vector2(6.6, 5.7), "building"))
			result.append(_rect(at, yaw, Vector2(0, 7.3), Vector2(7.4, 3.0), "work_yard"))
			result.append(_rect(at, yaw, Vector2(9, 2), Vector2(2.0, 4.3), "work_yard"))
	return result


static func _rect(at: Vector3, yaw: float, offset: Vector2, half: Vector2, tag: String) -> Dictionary:
	var x := Vector2(cos(yaw), -sin(yaw))
	var z := Vector2(sin(yaw), cos(yaw))
	var center := Vector2(at.x, at.z) + x * offset.x + z * offset.y
	return {"center": center, "x": x, "z": z, "half": half + Vector2.ONE * BUILDING_GAP, "tag": tag}


static func _oriented(at: Vector3, x: Vector2, z: Vector2, half: Vector2, tag: String, id: String) -> Dictionary:
	return {"center": Vector2(at.x, at.z), "x": x, "z": z, "half": half, "tag": tag, "id": id}


static func _segment(a: Vector3, b: Vector3, width: float, tag: String, id: String) -> Dictionary:
	var delta := Vector2(b.x - a.x, b.z - a.z)
	var length := delta.length()
	var x := delta / length if length > 0.00001 else Vector2.RIGHT
	return _oriented(a.lerp(b, 0.5), x, Vector2(-x.y, x.x), Vector2(length * 0.5 + width, width), tag, id)


static func _overlaps(a: Dictionary, b: Dictionary) -> bool:
	var difference: Vector2 = b["center"] - a["center"]
	for axis in [a["x"], a["z"], b["x"], b["z"]]:
		var radius_a: float = absf(axis.dot(a["x"])) * a["half"].x + absf(axis.dot(a["z"])) * a["half"].y
		var radius_b: float = absf(axis.dot(b["x"])) * b["half"].x + absf(axis.dot(b["z"])) * b["half"].y
		if absf(difference.dot(axis)) > radius_a + radius_b: return false
	return true


static func _valid_point(value: Variant) -> bool:
	if value is Vector3: return value.is_finite()
	if not value is Array or value.size() != 3: return false
	for coordinate in value:
		if not _number(coordinate): return false
	return true


static func _point(value: Variant) -> Vector3:
	return value if value is Vector3 else Vector3(float(value[0]), float(value[1]), float(value[2]))


static func _number(value: Variant) -> bool:
	return (value is int or value is float) and is_finite(float(value))


static func _blocked(blocker: String, reason: String) -> Dictionary:
	return {"ok": false, "reason": reason, "blocker": blocker}
