extends RefCounted
## Data-only prototype battle model. No node/physics body is allocated per soldier.
## Distant engagement is a probabilistic abstraction, not full musket ballistics.
## Reload reference: https://home.nps.gov/articles/000/black-powder-weapons-of-the-southern-campaign.htm

const FORMATION_SIZE := 128
const MAX_HEALTH := 100.0
const TARGET_REFRESH_SECONDS := 0.5

var positions := PackedVector3Array()
var targets := PackedVector3Array()
var teams := PackedInt32Array()
var health := PackedFloat32Array()
var cooldowns := PackedFloat32Array()
var morale := PackedFloat32Array()
var ammo := PackedInt32Array()
var formation_ids := PackedInt32Array()
var controlled_index: int = -1
var reload_seconds: float = 18.0
var engagement_range: float = 110.0
var movement_speed: float = 2.1
var elapsed: float = 0.0
var shots_fired: int = 0
var rng_state: int = 14711

var _alive_counts := PackedInt32Array([0, 0])
var _formation_members: Array[PackedInt32Array] = []
var _live_members: Array[PackedInt32Array] = []
var _formation_centers := PackedVector3Array()
var _formation_teams := PackedInt32Array()
var _formation_targets := PackedInt32Array()
var _refresh_remaining: float = 0.0


func setup(count_per_side: int, center: Vector3) -> void:
	count_per_side = maxi(0, count_per_side)
	var total := count_per_side * 2
	positions.resize(total)
	targets.resize(total)
	teams.resize(total)
	health.resize(total)
	cooldowns.resize(total)
	morale.resize(total)
	ammo.resize(total)
	formation_ids.resize(total)
	controlled_index = -1
	elapsed = 0.0
	shots_fired = 0
	rng_state = 14711
	var groups_across := mini(8, maxi(1, ceili(float(count_per_side) / FORMATION_SIZE)))
	for index in range(total):
		var team := 0 if index < count_per_side else 1
		var local_index := index % count_per_side
		var group := local_index / FORMATION_SIZE
		var slot := local_index % FORMATION_SIZE
		var column := slot % 32
		var row := slot / 32
		var group_column := group % groups_across
		var group_depth := group / groups_across
		var x := (float(group_column) - float(groups_across - 1) * 0.5) * 43.0 + (float(column) - 15.5) * 1.2
		# Each army's depth extends away from its opposing front, even at 15k+.
		var depth := float(group_depth) * 14.0 + float(row) * 1.4
		var z := 18.0 - depth if team == 0 else 100.0 + depth
		positions[index] = center + Vector3(x, 0.0, z)
		targets[index] = positions[index]
		teams[index] = team
		health[index] = MAX_HEALTH
		cooldowns[index] = _random_float() * reload_seconds
		morale[index] = 100.0
		ammo[index] = 12
	_rebuild_formations()
	_refresh_targets()
	_refresh_remaining = TARGET_REFRESH_SECONDS


func step(delta: float) -> void:
	if delta <= 0.0 or not is_finite(delta) or positions.is_empty():
		return
	elapsed += delta
	_refresh_remaining -= delta
	if _refresh_remaining <= 0.0:
		_refresh_targets()
		_refresh_remaining = TARGET_REFRESH_SECONDS
	var range_squared := engagement_range * engagement_range
	for index in range(positions.size()):
		if health[index] <= 0.0:
			continue
		cooldowns[index] = maxf(0.0, cooldowns[index] - delta)
		if index == controlled_index:
			continue
		var remaining := positions[index].distance_squared_to(targets[index])
		if remaining > 0.01:
			positions[index] = positions[index].move_toward(targets[index], movement_speed * delta)
		# This first abstraction requires troops to settle before firing.
		if remaining > 4.0 or cooldowns[index] > 0.0 or ammo[index] <= 0:
			continue
		var target_index := _pick_target(formation_ids[index])
		if target_index < 0:
			continue
		var distance_squared := positions[index].distance_squared_to(positions[target_index])
		if distance_squared > range_squared:
			continue
		ammo[index] -= 1
		shots_fired += 1
		cooldowns[index] = reload_seconds
		var distance := sqrt(distance_squared)
		var hit_chance := clampf(0.55 - distance * 0.0035, 0.08, 0.50)
		hit_chance *= clampf(morale[index] / 100.0, 0.25, 1.0)
		if _random_float() < hit_chance:
			damage_soldier(target_index, 85.0 + _random_float() * 35.0)


func issue_move(team: int, destination: Vector3) -> void:
	if team < 0 or team > 1:
		return
	var origin := Vector3.ZERO
	var count := 0
	for index in range(positions.size()):
		if teams[index] == team and health[index] > 0.0:
			origin += positions[index]
			count += 1
	if count == 0:
		return
	origin /= float(count)
	var offset := destination - origin
	for index in range(positions.size()):
		if teams[index] == team and health[index] > 0.0:
			targets[index] = positions[index] + offset


func damage_soldier(index: int, amount: float) -> void:
	if index < 0 or index >= health.size() or amount <= 0.0 or not is_finite(amount):
		return
	if health[index] <= 0.0:
		return
	health[index] = maxf(0.0, health[index] - amount)
	morale[index] = maxf(0.0, morale[index] - amount * 0.22)
	if health[index] <= 0.0:
		_alive_counts[teams[index]] -= 1


func fire_player(index: int, target_index: int = -1) -> bool:
	if index != controlled_index or index < 0 or index >= health.size():
		return false
	if health[index] <= 0.0 or cooldowns[index] > 0.0 or ammo[index] <= 0:
		return false
	ammo[index] -= 1
	cooldowns[index] = reload_seconds
	shots_fired += 1
	# A miss still consumes a round. No hit occurs through this helper outside range.
	if target_index >= 0 and target_index < health.size() and teams[target_index] != teams[index]:
		if positions[index].distance_squared_to(positions[target_index]) <= engagement_range * engagement_range:
			damage_soldier(target_index, 100.0)
	return true


func get_team_alive(team: int) -> int:
	return _alive_counts[team] if team >= 0 and team < 2 else 0


func get_nearest_enemy(position: Vector3, team: int) -> int:
	# Intended for occasional officer targeting, never called once per AI soldier.
	var nearest := -1
	var best_distance := INF
	for index in range(positions.size()):
		if teams[index] == team or health[index] <= 0.0:
			continue
		var distance := position.distance_squared_to(positions[index])
		if distance < best_distance:
			best_distance = distance
			nearest = index
	return nearest


func snapshot() -> Dictionary:
	var packed_positions: Array = []
	var packed_targets: Array = []
	for position in positions:
		packed_positions.append([position.x, position.y, position.z])
	for target in targets:
		packed_targets.append([target.x, target.y, target.z])
	return {
		"version": 1,
		"positions": packed_positions,
		"targets": packed_targets,
		"teams": Array(teams),
		"health": Array(health),
		"cooldowns": Array(cooldowns),
		"morale": Array(morale),
		"ammo": Array(ammo),
		"controlled_index": controlled_index,
		"elapsed": elapsed,
		"shots_fired": shots_fired,
		"rng_state": rng_state,
		"reload_seconds": reload_seconds,
		"engagement_range": engagement_range,
		"movement_speed": movement_speed,
		"refresh_remaining": _refresh_remaining,
		"formation_targets": Array(_formation_targets),
		"live_members": _snapshot_live_members(),
	}


func restore(data: Dictionary) -> bool:
	# Validate the entire payload before changing authoritative state.
	if not _validate_snapshot(data):
		return false
	var count: int = data["positions"].size()
	positions.resize(count)
	targets.resize(count)
	for index in range(count):
		var position: Array = data["positions"][index]
		var target: Array = data["targets"][index]
		positions[index] = Vector3(float(position[0]), float(position[1]), float(position[2]))
		targets[index] = Vector3(float(target[0]), float(target[1]), float(target[2]))
	teams = PackedInt32Array(data["teams"])
	health = PackedFloat32Array(data["health"])
	cooldowns = PackedFloat32Array(data["cooldowns"])
	morale = PackedFloat32Array(data["morale"])
	ammo = PackedInt32Array(data["ammo"])
	controlled_index = int(data.get("controlled_index", -1))
	if controlled_index >= count:
		controlled_index = -1
	elapsed = float(data.get("elapsed", 0.0))
	shots_fired = int(data.get("shots_fired", 0))
	rng_state = int(data.get("rng_state", 14711))
	reload_seconds = float(data.get("reload_seconds", 18.0))
	engagement_range = float(data.get("engagement_range", 110.0))
	movement_speed = float(data.get("movement_speed", 2.1))
	_rebuild_formations()
	_refresh_targets()
	_refresh_remaining = float(data.get("refresh_remaining", TARGET_REFRESH_SECONDS))
	# Preserve the target cache too: a reload must not alter the next seeded shot.
	if data.get("formation_targets") is Array and data["formation_targets"].size() == _formation_targets.size():
		_formation_targets = PackedInt32Array(data["formation_targets"])
	if data.get("live_members") is Array and data["live_members"].size() == _live_members.size():
		for group in range(_live_members.size()):
			_live_members[group] = PackedInt32Array(data["live_members"][group])
	return true


func rebuild_caches() -> void:
	# Call after a deliberate roster edit. Keep every public soldier array aligned.
	_rebuild_formations()
	_refresh_targets()
	_refresh_remaining = TARGET_REFRESH_SECONDS


func _validate_snapshot(data: Dictionary) -> bool:
	if data.get("version") != 1 or not data.get("positions") is Array:
		return false
	var count: int = data["positions"].size()
	for key in ["targets", "teams", "health", "cooldowns", "morale", "ammo"]:
		if not data.get(key) is Array or data[key].size() != count:
			return false
	var team_counts := PackedInt32Array([0, 0])
	for index in range(count):
		for key in ["positions", "targets"]:
			if not data[key][index] is Array or data[key][index].size() != 3:
				return false
			for component in data[key][index]:
				if not _valid_number(component, -1.0e30, 1.0e30):
					return false
		if not _valid_number(data["teams"][index], 0.0, 1.0, true):
			return false
		team_counts[int(data["teams"][index])] += 1
		if not _valid_number(data["health"][index], 0.0, MAX_HEALTH):
			return false
		if not _valid_number(data["cooldowns"][index], 0.0, 1.0e8):
			return false
		if not _valid_number(data["morale"][index], 0.0, 100.0):
			return false
		if not _valid_number(data["ammo"][index], 0.0, 2147483647.0, true):
			return false
	if not _valid_number(data.get("controlled_index", -1), -1.0, float(count - 1), true):
		return false
	if not _valid_number(data.get("elapsed", 0.0), 0.0, 1.0e20):
		return false
	if not _valid_number(data.get("shots_fired", 0), 0.0, 9007199254740991.0, true):
		return false
	if not _valid_number(data.get("rng_state", 14711), 1.0, 2147483646.0, true):
		return false
	if not _valid_number(data.get("reload_seconds", 18.0), 0.001, 3600.0):
		return false
	if not _valid_number(data.get("engagement_range", 110.0), 0.0, 1000000.0):
		return false
	if not _valid_number(data.get("movement_speed", 2.1), 0.0, 1000.0):
		return false
	if not _valid_number(data.get("refresh_remaining", TARGET_REFRESH_SECONDS), 0.0, TARGET_REFRESH_SECONDS):
		return false
	if not data.has("formation_targets") and not data.has("live_members"):
		return true
	var friendly_groups := ceili(float(team_counts[0]) / FORMATION_SIZE)
	var group_count := friendly_groups + ceili(float(team_counts[1]) / FORMATION_SIZE)
	if not data.get("formation_targets") is Array or data["formation_targets"].size() != group_count:
		return false
	if not data.get("live_members") is Array or data["live_members"].size() != group_count:
		return false
	var expected_groups := PackedInt32Array()
	expected_groups.resize(count)
	var team_offsets := PackedInt32Array([0, 0])
	for index in range(count):
		var team := int(data["teams"][index])
		expected_groups[index] = team_offsets[team] / FORMATION_SIZE + (0 if team == 0 else friendly_groups)
		team_offsets[team] += 1
	var seen := PackedByteArray()
	seen.resize(count)
	for group in range(group_count):
		var target = data["formation_targets"][group]
		if not _valid_number(target, -1.0, float(group_count - 1), true):
			return false
		if int(target) >= 0 and (group < friendly_groups) == (int(target) < friendly_groups):
			return false
		if not data["live_members"][group] is Array:
			return false
		for member in data["live_members"][group]:
			if not _valid_number(member, 0.0, float(count - 1), true):
				return false
			var index := int(member)
			if expected_groups[index] != group or seen[index] != 0:
				return false
			seen[index] = 1
	for index in range(count):
		if float(data["health"][index]) > 0.0 and seen[index] != 1:
			return false
	return true


func _valid_number(value: Variant, minimum: float, maximum: float, integral: bool = false) -> bool:
	if not (value is int or value is float):
		return false
	var number := float(value)
	if not is_finite(number) or number < minimum or number > maximum:
		return false
	return not integral or number == floor(number)


func _rebuild_formations() -> void:
	_formation_members.clear()
	_live_members.clear()
	_formation_teams.clear()
	formation_ids.resize(positions.size())
	_alive_counts = PackedInt32Array([0, 0])
	for team in range(2):
		var members := PackedInt32Array()
		for index in range(positions.size()):
			if teams[index] != team:
				continue
			if health[index] > 0.0:
				_alive_counts[team] += 1
			formation_ids[index] = _formation_members.size()
			members.append(index)
			if members.size() == FORMATION_SIZE:
				_formation_members.append(members)
				_formation_teams.append(team)
				members = PackedInt32Array()
		if not members.is_empty():
			_formation_members.append(members)
			_formation_teams.append(team)
	_formation_centers.resize(_formation_members.size())
	_formation_targets.resize(_formation_members.size())
	_live_members.resize(_formation_members.size())


func _refresh_targets() -> void:
	for group in range(_formation_members.size()):
		var center := Vector3.ZERO
		var living := PackedInt32Array()
		for index in _formation_members[group]:
			if health[index] > 0.0:
				living.append(index)
				center += positions[index]
		_live_members[group] = living
		_formation_centers[group] = center / float(living.size()) if not living.is_empty() else Vector3.ZERO
	for group in range(_formation_members.size()):
		_formation_targets[group] = -1
		if _live_members[group].is_empty():
			continue
		var best_distance := INF
		for other in range(_formation_members.size()):
			if _formation_teams[group] == _formation_teams[other] or _live_members[other].is_empty():
				continue
			var distance := _formation_centers[group].distance_squared_to(_formation_centers[other])
			if distance < best_distance:
				best_distance = distance
				_formation_targets[group] = other


func _pick_target(group: int) -> int:
	var enemy_group := _formation_targets[group]
	if enemy_group < 0:
		return -1
	var living: PackedInt32Array = _live_members[enemy_group]
	if living.is_empty():
		return -1
	var start := int(_random_float() * living.size()) % living.size()
	for offset in range(mini(8, living.size())):
		var index := living[(start + offset) % living.size()]
		if health[index] > 0.0:
			return index
	return -1


func _snapshot_live_members() -> Array:
	var result: Array = []
	for members in _live_members:
		result.append(Array(members))
	return result


func _random_float() -> float:
	rng_state = (rng_state * 48271) % 2147483647
	return float(rng_state) / 2147483647.0
