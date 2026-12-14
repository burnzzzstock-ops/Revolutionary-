extends SceneTree

const Campaign = preload("res://scripts/campaign_state.gd")
const Life = preload("res://scripts/village_life.gd")
var assertions := 0
var failures := 0


func _initialize() -> void:
	_run.call_deferred()


func check(ok: bool, message: String) -> void:
	assertions += 1
	if not ok:
		failures += 1
		push_error(message)


func height_at(x: float, z: float) -> float:
	return 5.0 + sin(x * 0.015) * 0.7 + cos(z * 0.025) * 0.4


func _run() -> void:
	var campaign = Campaign.new()
	campaign.new_campaign(0)
	var life = Life.new()
	root.add_child(life)
	var before: Dictionary = campaign.snapshot()
	life.configure(campaign, height_at)
	var state: Dictionary = life.get_state()
	check(state["visible_workers"] == campaign.employed_workers(), "Exactly one visible civilian represents each assigned initial workplace slot")
	check(state["assigned_workers"] == 16, "No decorative population inflates real initial staffing")
	check(campaign.snapshot() == before, "Configuring civilians never creates goods or changes the campaign")
	var seen: Dictionary = {}
	var carrying := 0
	var working := 0
	for worker in state["workers"]:
		check(not seen.has(worker["id"]), "Assignment identity is unique")
		seen[worker["id"]] = true
		check(worker["slot"] < campaign.buildings[worker["building_index"]]["workers"], "Every visual has an actual assigned job")
		check(is_equal_approx(worker["position"][1], height_at(worker["position"][0], worker["position"][2])), "Feet follow sampled terrain")
		check(worker["has_rig"], "Original animated civilian rig is loaded")
		check(worker["route"].size() >= 2, "Each staffed site has a route to its village store")
		if worker["carrying"]: carrying += 1
		if worker["phase"] == "work": working += 1
	check(carrying > 0 and working > 0, "Varied assignment clocks show both hauling and workplace activity")
	before = campaign.snapshot()
	var paused: Dictionary = life.get_state()
	life.tick(0.0, campaign)
	check(life.get_state() == paused and campaign.snapshot() == before, "Pause preserves poses, positions and resources")
	life.tick(1.0, campaign)
	check(life.get_state() == paused, "Presentation cannot advance worker routes without actual campaign time")
	campaign.step(0.25)
	life.tick(0.25, campaign)
	var moved: Dictionary = life.get_state()
	check(moved["clock"] == 0.25 and moved != paused, "Fractional saved campaign time drives smooth movement")
	for i in moved["workers"].size():
		var a := Vector3(paused["workers"][i]["position"][0], 0, paused["workers"][i]["position"][2])
		var b := Vector3(moved["workers"][i]["position"][0], 0, moved["workers"][i]["position"][2])
		check(a.distance_to(b) < 0.5, "Normal frame movement is bounded by walking speed")
	var saved: Dictionary = JSON.parse_string(JSON.stringify(campaign.snapshot()))
	var loaded = Campaign.new()
	check(loaded.restore(saved), "Real campaign save restores")
	var life_loaded = Life.new()
	root.add_child(life_loaded)
	life_loaded.configure(loaded, height_at)
	check(_same(life_loaded.get_state(), moved), "Save/load reconstructs all assignment positions, carrying flags and phases without new save fields")
	var village_stores: Dictionary = campaign.resources.duplicate()
	var army_stores: Dictionary = campaign.army_supplies.duplicate()
	campaign.city_occupied = true
	life.tick(0.0, campaign)
	check(not life.visible and life.get_state()["visible_workers"] == 0, "Occupation halts visible friendly economic activity")
	for worker in life.get_state()["workers"]: check(worker["phase"] == "sheltered" and not worker["carrying"], "Occupied workers never appear to deliver goods")
	check(campaign.resources == village_stores and campaign.army_supplies == army_stores, "Occupation visualization cannot unseal or merge stores")
	campaign.city_occupied = false
	life.tick(0.0, campaign)
	check(life.visible and life.get_state()["visible_workers"] == 16, "Actual recapture restores assigned workforce visibility")
	campaign.buildings[0]["workers"] = 1
	life.tick(0.0, campaign)
	check(life.get_state()["visible_workers"] == 14, "In-place labor controls remove precisely the unassigned jobs")
	campaign.resources["arms"] = 100.0
	campaign.resources["ammunition"] = 2000.0
	campaign.resources["food"] = 500.0
	campaign.resources["funds"] = 1000.0
	check(campaign.recruit(66, "local"), "Recruitment fixture uses actual local enlistment")
	life.tick(0.0, campaign)
	check(life.get_state()["visible_workers"] == campaign.employed_workers() and life.get_state()["visible_workers"] == 6, "Recruitment drains real workforce and visuals follow the resulting staffing")
	campaign.new_campaign(0)
	life.configure(campaign, height_at)
	check(campaign.place_building("farm", campaign.town_center + Vector3(65, 0, 25)), "Construction fixture creates actual staffed farm")
	life.tick(0.0, campaign)
	check(life.get_state()["visible_workers"] == campaign.employed_workers() and life.get_state()["visible_workers"] == 19, "New staffed building immediately gains only its real workers")
	campaign.resources["timber"] = 0.0
	life.tick(0.0, campaign)
	for worker in life.get_state()["workers"]:
		if worker["kind"] == "workshop": check(worker["phase"] == "idle" and not worker["carrying"], "Input-starved workshop cannot appear to produce or deliver")
	_test_yaw_and_routes()
	life.free()
	life_loaded.free()
	print("Village life: %d assertions; %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func _test_yaw_and_routes() -> void:
	var campaign = Campaign.new()
	campaign.new_campaign(0)
	# Isolated geometry checks the building transform contract, not random scenery.
	var test_buildings: Array[Dictionary] = [
		{"kind": "workshop", "position": [0.0, 0.0, 0.0], "workers": 1},
		{"kind": "depot", "position": [40.0, 0.0, 0.0], "workers": 2},
		{"kind": "house", "position": [20.0, 0.0, 9.0], "workers": 0},
	]
	campaign.buildings = test_buildings
	campaign.town_center = Vector3(0, 0, -50)
	var life = Life.new()
	root.add_child(life)
	life.configure(campaign, height_at)
	var state: Dictionary = life.get_state()
	var route: Array = state["workers"][0]["route"]
	check(route.size() > 2, "Path bends around an intervening house and its fenced yard")
	for i in range(1, route.size()):
		for fraction in [0.25, 0.5, 0.75]:
			var point := Vector3(route[i - 1][0], 0, route[i - 1][2]).lerp(Vector3(route[i][0], 0, route[i][2]), fraction)
			check(not (absf(point.x - 20.0) < 6.5 and absf(point.z - 9.0) < 7.0), "Hauling route avoids the actual house footprint")
	life.configure(campaign, height_at, {0: PI * 0.5})
	state = life.get_state()
	route = state["workers"][0]["route"]
	var expected := Basis(Vector3.UP, PI * 0.5) * Vector3(-2.8, 0, 8.5)
	check(is_equal_approx(route[0][0], expected.x) and is_equal_approx(route[0][2], expected.z), "Worker anchor rotates with the building art yaw")
	life.free()


func _same(a: Variant, b: Variant) -> bool:
	if (a is int or a is float) and (b is int or b is float): return is_equal_approx(float(a), float(b))
	if a is Dictionary and b is Dictionary:
		if a.size() != b.size(): return false
		for key in a:
			if not b.has(key) or not _same(a[key], b[key]): return false
		return true
	if a is Array and b is Array:
		if a.size() != b.size(): return false
		for i in a.size():
			if not _same(a[i], b[i]): return false
		return true
	return a == b
