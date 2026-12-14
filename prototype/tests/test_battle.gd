extends SceneTree

const Battle = preload("res://scripts/battle_sim.gd")
var failures: Array[String] = []


func _init() -> void:
	call_deferred("_run")


func check(condition: bool, message: String) -> void:
	if not condition:
		failures.append(message)
		push_error(message)


func _run() -> void:
	var sim = Battle.new()
	sim.setup(128, Vector3.ZERO)
	check(sim.positions.size() == 256, "Both armies must be created")
	check(sim.get_team_alive(0) == 128 and sim.get_team_alive(1) == 128, "Initial alive counts")
	var before: Dictionary = sim.snapshot()
	sim.step(0.0)
	check(sim.snapshot() == before, "Paused step must preserve all state")
	sim.damage_soldier(130, 100.0)
	sim.damage_soldier(130, 100.0)
	check(sim.get_team_alive(1) == 127, "Repeated damage must not count one casualty twice")
	check(sim.health[130] == 0.0, "Fatal damage must persist")
	sim.damage_soldier(-1, 500.0)
	sim.damage_soldier(9999, 500.0)
	check(sim.get_team_alive(0) == 128, "Invalid damage indices must not change casualties")

	sim.controlled_index = 0
	sim.cooldowns[0] = 0.0
	var previous_ammo: int = sim.ammo[0]
	check(sim.fire_player(0, -1), "Ready controlled officer can fire a miss")
	check(sim.ammo[0] == previous_ammo - 1, "Missing still consumes ammunition")
	check(not sim.fire_player(0, 129), "Cannot fire again before reloading")
	check(sim.cooldowns[0] == sim.reload_seconds, "Shot starts the real reload clock")
	var old_position: Vector3 = sim.positions[0]
	var other_old_position: Vector3 = sim.positions[1]
	sim.issue_move(0, Vector3(80.0, 0.0, 20.0))
	sim.step(0.25)
	check(sim.positions[0] == old_position, "Controlled officer must not be moved by AI")
	check(sim.cooldowns[0] < sim.reload_seconds, "Controlled officer reload keeps ticking")
	check(sim.positions[1] != other_old_position, "Uncontrolled soldiers obey movement orders")
	sim.controlled_index = 1
	sim.controlled_index = 0
	check(sim.ammo[0] == previous_ammo - 1, "Possession changes must not replenish ammo")
	sim.cooldowns[0] = 0.0
	sim.ammo[0] = 0
	check(not sim.fire_player(0, 129), "Empty weapon cannot fire")

	# Round-trip through actual JSON to exercise the save representation.
	var restored = Battle.new()
	var payload: Dictionary = JSON.parse_string(JSON.stringify(sim.snapshot()))
	check(restored.restore(payload), "JSON round-trip must restore")
	check(restored.ammo == sim.ammo and restored.health == sim.health, "Save preserves health and ammo")
	check(restored.get_team_alive(1) == sim.get_team_alive(1), "Save preserves casualties")
	for frame in range(80):
		sim.step(0.05)
		restored.step(0.05)
	check(restored.health == sim.health and restored.ammo == sim.ammo, "Reloaded seeded simulation must continue identically")
	check(restored.positions == sim.positions and restored.rng_state == sim.rng_state, "Reloaded movement and RNG must match")
	var saved_count: int = restored.positions.size()
	check(not restored.restore({"version": 1, "positions": [[0, 0, 0]], "teams": []}), "Malformed save must be rejected")
	check(restored.positions.size() == saved_count, "Rejected save leaves existing state intact")
	var valid_state: Dictionary = restored.snapshot()
	var invalid_numeric: Dictionary = restored.snapshot()
	invalid_numeric["health"][0] = NAN
	check(not restored.restore(invalid_numeric), "NaN health must be rejected")
	invalid_numeric = restored.snapshot()
	invalid_numeric["ammo"][0] = -1
	check(not restored.restore(invalid_numeric), "Negative ammunition must be rejected")
	invalid_numeric = restored.snapshot()
	invalid_numeric["rng_state"] = 0
	check(not restored.restore(invalid_numeric), "Invalid RNG state must be rejected")
	invalid_numeric = restored.snapshot()
	invalid_numeric["reload_seconds"] = 0
	check(not restored.restore(invalid_numeric), "Nonpositive reload must be rejected")
	var invalid_cache: Dictionary = restored.snapshot()
	invalid_cache["live_members"][0][0] = 999999
	check(not restored.restore(invalid_cache), "Out-of-range cached soldier index must be rejected")
	invalid_cache = restored.snapshot()
	invalid_cache["formation_targets"][0] = 999999
	check(not restored.restore(invalid_cache), "Out-of-range cached formation must be rejected")
	invalid_cache = restored.snapshot()
	invalid_cache["live_members"][0].append(invalid_cache["live_members"][0][0])
	check(not restored.restore(invalid_cache), "Duplicate cached soldier must be rejected")
	check(restored.snapshot() == valid_state, "Every rejected payload must leave all state unchanged")
	var old_count: int = restored.get_team_alive(0)
	for soldier in range(restored.health.size()):
		if restored.teams[soldier] == 0 and restored.health[soldier] > 0.0:
			restored.health[soldier] = 0.0
			break
	restored.rebuild_caches()
	check(restored.get_team_alive(0) == old_count - 1, "Public cache rebuild reflects deliberate roster edits")

	var ammunition_test = Battle.new()
	ammunition_test.setup(1, Vector3.ZERO)
	ammunition_test.engagement_range = 0.0
	ammunition_test.cooldowns.fill(0.0)
	for frame in range(100):
		ammunition_test.step(0.1)
	check(ammunition_test.shots_fired == 0, "Out-of-range targets must not consume rounds")
	ammunition_test.engagement_range = 200.0
	ammunition_test.ammo.fill(1)
	for frame in range(400):
		ammunition_test.step(0.1)
	check(ammunition_test.shots_fired <= 2, "Finite ammunition bounds total shots")
	for rounds in ammunition_test.ammo:
		check(rounds >= 0, "Ammunition must never become negative")

	var empty = Battle.new()
	empty.setup(0, Vector3.ZERO)
	empty.step(1.0)
	check(empty.get_nearest_enemy(Vector3.ZERO, 0) == -1, "Empty battle has no target")
	var large = Battle.new()
	var army_origin := Vector3(10.0, 5.0, 20.0)
	large.setup(7500, army_origin)
	var patriot_front := -INF
	var british_front := INF
	for soldier in range(large.positions.size()):
		if large.teams[soldier] == 0:
			patriot_front = maxf(patriot_front, large.positions[soldier].z)
		else:
			british_front = minf(british_front, large.positions[soldier].z)
	check(large.positions.size() == 15000, "Scale layout creates all 15,000 soldiers")
	check(patriot_front < british_front, "Opposing army depth ranks must not overlap at 15,000 soldiers")
	check(is_equal_approx(british_front - patriot_front, 82.0), "Both army fronts preserve the intended starting separation")
	if failures.is_empty():
		print("PASS: battle state, pause, casualties, officer possession, ammo, movement, and JSON continuation")
		quit(0)
	else:
		print("FAIL: %d battle checks" % failures.size())
		quit(1)
