extends SceneTree

const Clearance = preload("res://scripts/site_clearance.gd")
const Campaign = preload("res://scripts/campaign_state.gd")
const Life = preload("res://scripts/village_life.gd")
var assertions := 0
var failures := 0


func _initialize() -> void:
	var c = Campaign.new()
	for region in range(7):
		c.new_campaign(region)
		var before: Dictionary = c.snapshot()
		var center: Vector3 = c.town_center
		check(not _assess(c, "house", center + Vector3(-41, 0, -4))["ok"], "Regression: house cannot occupy farm worker slots 0:1 and 0:2")
		check(not _assess(c, "house", center + Vector3(33.81, 0, -24.1))["ok"], "Regression: house cannot transect the loaded delivery route")
		var route: Dictionary = c.supply_routes[0]
		var a: Vector3 = c.array_to_vector(route.from_position)
		var b: Vector3 = c.array_to_vector(route.to_position)
		check(not _assess(c, "house", a.lerp(b, 0.67))["ok"], "Bridge placement is rejected by full footprint")
		check(_assess(c, "farm", center + Vector3(-32, 0, 54))["ok"], "Proven chapter construction lot remains usable in every starting region")
		for offset in [Vector3(-50, 0, 65), Vector3(0, 0, 65), Vector3(50, 0, 65)]:
			check(_assess(c, "workshop", center + offset)["ok"], "Audited legal workshop lots remain usable")
		check(not _assess(c, "farm", center + Vector3(65, 0, 25))["ok"], "A new farm's western field cannot overlap the original lumber yard")
		check(c.snapshot() == before, "Placement preview cannot spend resources or mutate existing geometry")
	_test_route_frame()
	_test_footprint_and_worker_paths()
	_test_bad_inputs()
	_test_real_routes_and_replacement_lots()
	print("Site clearance: %d assertions; %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(ok: bool, message: String) -> void:
	assertions += 1
	if not ok:
		failures += 1
		push_error(message)


func _assess(campaign, kind: String, at: Vector3) -> Dictionary:
	return Clearance.assess(kind, at, campaign.buildings, campaign.supply_routes, campaign.town_center)


func _test_route_frame() -> void:
	for yaw in [0.0, PI * 0.25, PI * 0.5, PI]:
		var forward := Basis(Vector3.UP, yaw) * Vector3.RIGHT
		var across := Vector3(-forward.z, 0, forward.x)
		var from := Vector3(100, 0, -200)
		var to := from + forward * 52.4
		var routes: Array = [{"from_position": [from.x, 0.0, from.z], "to_position": [to.x, 0.0, to.z]}]
		for distance in [6.0, 16.5, 27.0]:
			for side in [-3.0, 3.5, 10.0]:
				check(not Clearance.assess("house", from + forward * distance + across * side, [], routes, Vector3.ZERO)["ok"], "Both right-hand turning envelopes remain clear at arbitrary route yaw")
		for distance in [39.0, 47.5, 56.0]:
			for side in [-6.0, 0.0, 6.0]:
				check(not Clearance.assess("house", from + forward * distance + across * side, [], routes, Vector3.ZERO)["ok"], "Tuned destination turning envelope remains clear at arbitrary route yaw")
		check(not Clearance.assess("house", from + forward * 33 + across * 6.0, [], routes, Vector3.ZERO)["ok"], "House edge overlaps straight road even when its center misses the centerline")
		check(Clearance.assess("house", from + forward * 33 + across * 26.0, [], routes, Vector3.ZERO)["ok"], "Clear land beyond the delivery envelopes remains buildable")


func _test_footprint_and_worker_paths() -> void:
	var sites: Array = [{"kind": "house", "position": [0.0, 0.0, 0.0], "workers": 0, "yaw": 0.0}]
	check(not Clearance.assess("house", Vector3(12, 0, 0), sites, [], Vector3(0, 0, -20))["ok"], "Existing-house clearance uses edge overlap rather than old nine-metre center spacing")
	check(Clearance.assess("house", Vector3(30, 0, 0), sites, [], Vector3(0, 0, -20))["ok"], "Separated house footprints remain valid")
	check(not Clearance.assess("house", Vector3(0, 0, -13), sites, [], Vector3(0, 0, -50))["ok"], "Existing village access road remains clear")
	var path: Array = [{"id": "worker:fixture", "route": [[-20.0, 0.0, 10.0], [0.0, 0.0, 10.0], [20.0, 0.0, 20.0]]}]
	check(not Clearance.assess("house", Vector3(0, 0, 16), [], [], Vector3.ZERO, path)["ok"], "Full candidate edge cannot cover an actual worker path")
	check(Clearance.assess("house", Vector3(0, 0, 32), [], [], Vector3.ZERO, path)["ok"], "Open ground beside a worker path remains usable")
	var farm: Array = [{"kind": "farm", "position": [0.0, 0.0, 0.0], "workers": 0, "yaw": PI * 0.5}]
	var field := Basis(Vector3.UP, PI * 0.5) * Vector3(-19, 0, 0)
	check(not Clearance.assess("house", field, farm, [], Vector3(30, 0, -30))["ok"], "Rotated farm field is protected even with no currently assigned workers")
	var access := Basis(Vector3.UP, PI * 0.5) * Vector3(-17.7, 0, 14.6)
	check(not Clearance.assess("house", access, farm, [], Vector3(30, 0, -30))["ok"], "Unstaffed farm retains its future worker access corridor")
	check(not Clearance.assess("farm", Vector3(19, 0, 0), sites, [], Vector3(0, 0, -20))["ok"], "Candidate compound field must clear existing building footprint")


func _test_bad_inputs() -> void:
	check(not Clearance.assess("castle", Vector3.ZERO, [], [], Vector3.ZERO)["ok"], "Unknown footprint rejected")
	check(not Clearance.assess("house", Vector3(NAN, 0, 0), [], [], Vector3.ZERO)["ok"], "Non-finite position rejected")
	check(not Clearance.assess("house", Vector3.ZERO, [{"kind": "house", "position": [0, 0]}], [], Vector3.ZERO)["ok"], "Malformed existing layout rejected safely")
	check(not Clearance.assess("house", Vector3.ZERO, [], [{"from_position": [0, 0, 0], "to_position": [0, 0, 0]}], Vector3.ZERO)["ok"], "Zero-length route is rejected safely")
	check(not Clearance.assess("house", Vector3.ZERO, [], [], Vector3.ZERO, [{"route": [[0, 0, INF]]}])["ok"], "Non-finite worker route rejected safely")


func _test_real_routes_and_replacement_lots() -> void:
	var c = Campaign.new()
	c.new_campaign(0)
	var life = Life.new()
	root.add_child(life)
	life.configure(c, func(_x: float, _z: float) -> float: return 5.0)
	var workers: Array = life.get_state()["workers"]
	check(Clearance.assess("farm", c.town_center + Vector3(-32, 0, 54), c.buildings, c.supply_routes, c.town_center, workers)["ok"], "Proven story farm also clears every real live-worker route")
	check(not Clearance.assess("house", c.town_center + Vector3(-41, 0, -4), c.buildings, c.supply_routes, c.town_center, workers)["ok"], "Regression is blocked with actual worker-route data")
	for offset in [Vector3(-50, 0, 65), Vector3(0, 0, 65), Vector3(50, 0, 65)]:
		check(c.place_building("workshop", c.town_center + offset), "Recreate three legal workshops")
	life.tick(0.0, c)
	workers = life.get_state()["workers"]
	check(Clearance.assess("farm", c.town_center + Vector3(-32, 0, 100), c.buildings, c.supply_routes, c.town_center, workers)["ok"], "Workshop recovery has a verified non-overlapping farm lot")
	c.new_campaign(0)
	check(c.place_building("farm", c.town_center + Vector3(-32, 0, 54)), "Normal dispatch farm fixture exists")
	life.configure(c, func(_x: float, _z: float) -> float: return 5.0)
	workers = life.get_state()["workers"]
	check(Clearance.assess("house", c.town_center + Vector3(0, 0, 65), c.buildings, c.supply_routes, c.town_center, workers)["ok"], "Housing recovery has a verified non-overlapping household lot")
	life.free()
