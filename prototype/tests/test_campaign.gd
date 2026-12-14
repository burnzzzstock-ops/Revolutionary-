extends SceneTree

const Campaign = preload("res://scripts/campaign_state.gd")
var failures: int = 0
var assertions: int = 0


func _initialize() -> void:
	_test_start_and_construction()
	_test_recruitment()
	_test_supply_conservation_and_interruption()
	_test_save_validation()
	_test_timestep_and_losses()
	_test_party_identity_and_cap()
	_test_commission_and_support()
	_test_political_choices()
	_test_party_save_validation()
	print("Campaign tests: %d assertions, %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(condition: bool, message: String) -> void:
	assertions += 1
	if not condition:
		failures += 1
		push_error(message)


func _test_start_and_construction() -> void:
	var state = Campaign.new()
	for region in range(7):
		state.new_campaign(region)
		check(state.selected_region == region, "All seven starts are selectable")
		check(state.buildings.size() == 7 and state.officers.size() == 3, "Each start has a village and known officers")
	state.new_campaign(0)
	var before: Dictionary = state.resources.duplicate()
	check(state.place_building("farm", state.town_center + Vector3(65, 0, 25)), "An affordable farm can be built")
	check(is_equal_approx(state.resources["timber"], before["timber"] - 35.0), "Building spends timber")
	check(is_equal_approx(state.resources["funds"], before["funds"] - 20.0), "Building spends funds")
	check(not state.place_building("farm", state.town_center + Vector3(65, 0, 25)), "Overlapping building is rejected")
	before = state.resources.duplicate()
	check(not state.place_building("castle", state.town_center), "Unknown building rejected")
	check(state.resources == before, "Rejected construction cannot spend resources")
	state.resources["timber"] = 0.0
	check(not state.place_building("workshop", state.town_center + Vector3(90, 0, 10)), "Cannot build without materials")


func _test_recruitment() -> void:
	var state = Campaign.new()
	state.new_campaign(0)
	var workers: int = state.available_workers()
	var total_food: float = state.resources["food"] + state.army_supplies["food"]
	var total_ammo: float = state.resources["ammunition"] + state.army_supplies["ammunition"]
	check(state.recruit(12, "local"), "Local recruitment succeeds when supplied")
	check(state.available_workers() == workers - 12, "Local soldiers remove civilian labor")
	check(state.enlisted == 36 and state.local_enlisted == 36, "Local enlistment tracked")
	check(is_equal_approx(state.resources["food"] + state.army_supplies["food"], total_food), "Recruitment transfers issued food without duplication")
	check(is_equal_approx(state.resources["ammunition"] + state.army_supplies["ammunition"], total_ammo), "Recruitment transfers cartridges without duplication")
	workers = state.available_workers()
	check(state.recruit(6, "outside"), "Outside recruitment succeeds when funded")
	check(state.available_workers() == workers and state.outside_enlisted == 6, "Outside recruits preserve civilian workforce")
	var before: Dictionary = state.snapshot()
	check(not state.recruit(1000, "local"), "Cannot recruit unavailable people")
	check(state.enlisted == before["enlisted"] and state.resources == before["resources"], "Failed recruitment is financially atomic")
	check(not state.recruit(-3) and not state.recruit(1, "invented"), "Invalid recruitment inputs rejected")
	state.resources["arms"] = 0.0
	check(not state.recruit(1), "Every recruit requires a weapon")
	check(state.employed_workers() <= state.available_workers(), "Assigned workers never exceed labor pool")


func _test_supply_conservation_and_interruption() -> void:
	var state = Campaign.new()
	state.new_campaign(0)
	# Run only the transport ticks, keeping a real, staffed depot in the village.
	check(state.has_depot_crew(), "Transport starts with staffed wagons")
	state.army_supplies = {"food": 0.0, "ammunition": 0.0}
	var original_food: float = state.resources["food"]
	var original_ammo: float = state.resources["ammunition"]
	state._tick_routes()
	var route: Dictionary = state.supply_routes[0]
	check(route["status"] == "outbound", "Wagon leaves with real cargo")
	check(route["cargo"]["food"] == 12.0 and route["cargo"]["ammunition"] == 80.0, "Wagon carries finite food and cartridges")
	check(state.army_supplies["ammunition"] == 0.0, "Undelivered cargo is not accessible to the army")
	check(is_equal_approx(state.resources["food"] + route["cargo"]["food"], original_food), "Loading conserves food")
	check(state.set_route_interrupted("village_army", true), "Known route can be interrupted")
	for i in range(30): state._tick_routes()
	check(route["progress"] == 0.0 and state.army_supplies["food"] == 0.0, "Blocked wagon cannot progress or deliver")
	check(route["cargo"]["ammunition"] == 80.0, "Interrupted route retains its actual cargo")
	state.set_route_interrupted("village_army", false)
	for i in range(22): state._tick_routes()
	check(route["status"] == "returning", "Wagon delivers then returns")
	check(state.army_supplies["ammunition"] == 80.0, "Delivered powder becomes available")
	check(is_equal_approx(state.resources["food"] + state.army_supplies["food"] + route["cargo"]["food"], original_food), "Delivery conserves food")
	check(is_equal_approx(state.resources["ammunition"] + state.army_supplies["ammunition"] + route["cargo"]["ammunition"], original_ammo), "Delivery conserves ammunition")
	check(state.take_army_supplies("ammunition", 100.0) == 80.0 and state.army_supplies["ammunition"] == 0.0, "Army cannot spend more ammunition than it owns")
	check(not state.set_route_interrupted("missing", true), "Missing route does not modify another route")


func _test_save_validation() -> void:
	var original = Campaign.new()
	original.new_campaign(5)
	original.recruit(4)
	original.step(7.25)
	original.record_officer_wound("lieutenant", 33.0)
	original.set_route_interrupted("village_army", true)
	var encoded := JSON.stringify(original.snapshot())
	var loaded = Campaign.new()
	loaded.new_campaign(0)
	check(loaded.restore(JSON.parse_string(encoded)), "JSON save restores")
	check(_deep_equal(loaded.snapshot(), original.snapshot()), "Save/load roundtrip preserves complete state")
	var stable := JSON.stringify(loaded.snapshot())
	var invalid: Dictionary = original.snapshot()
	invalid["resources"]["food"] = -1.0
	check(not loaded.restore(invalid), "Negative-resource save rejected")
	check(JSON.stringify(loaded.snapshot()) == stable, "Invalid save leaves live state untouched")
	invalid = original.snapshot()
	invalid["enlisted"] += 1
	check(not loaded.restore(invalid), "Inconsistent military population rejected")
	invalid = original.snapshot()
	invalid["buildings"][0]["position"] = [0.0, 1.0]
	check(not loaded.restore(invalid), "Malformed coordinates rejected")
	invalid = original.snapshot()
	invalid["resources"]["timber"] = INF
	check(not loaded.restore(invalid), "Nonfinite resources rejected")
	invalid = original.snapshot()
	invalid["supply_routes"][0]["travel_time"] = 0.0
	check(not loaded.restore(invalid), "Zero-duration route rejected")
	invalid = original.snapshot()
	invalid["officers"][1]["id"] = "founder"
	check(not loaded.restore(invalid), "Duplicate officer identity rejected")
	invalid = original.snapshot()
	invalid["officers"].clear()
	check(not loaded.restore(invalid), "Required founder and subordinate identities cannot disappear from a save")
	invalid = original.snapshot()
	invalid["supply_routes"][0]["status"] = "returning"
	check(not loaded.restore(invalid), "Returning wagon cannot retain already delivered cargo")
	check(loaded.officers[1]["health"] == 67.0, "Officer wounds persist")


func _test_timestep_and_losses() -> void:
	var small = Campaign.new()
	var large = Campaign.new()
	small.new_campaign(2)
	large.new_campaign(2)
	for i in range(120):
		small.step(0.5)
	large.step(60.0)
	check(JSON.stringify(small.snapshot()) == JSON.stringify(large.snapshot()), "Economy and transport are independent of rendering timestep")
	var before: Dictionary = small.snapshot()
	small.step(-4.0)
	small.step(NAN)
	check(small.snapshot() == before, "Negative and nonfinite timesteps do not mutate state")
	small.report_battle_losses(5)
	check(small.population == 91 and small.local_enlisted == 19 and small.enlisted == 19, "Local losses affect the village and army persistently")
	check(small.available_workers() == 72, "Military casualties do not create new civilian workers")
	small.report_battle_losses(1000)
	check(small.enlisted == 0 and small.population == 72, "Losses are clamped to actual soldiers")


func _deep_equal(left: Variant, right: Variant) -> bool:
	# JSON may convert integral floats to integers and round insignificant precision.
	if (left is float or left is int) and (right is float or right is int):
		return is_equal_approx(float(left), float(right))
	if left is Dictionary and right is Dictionary:
		if left.size() != right.size():
			return false
		for key in left:
			if not right.has(key) or not _deep_equal(left[key], right[key]):
				return false
		return true
	if left is Array and right is Array:
		if left.size() != right.size():
			return false
		for index in range(left.size()):
			if not _deep_equal(left[index], right[index]):
				return false
		return true
	return left == right


func _test_party_identity_and_cap() -> void:
	var state = Campaign.new()
	state.new_campaign(0)
	check(state.party.size() == 24 and state.get_active_party().size() == 24, "Initial militia consists of actual named people")
	var identities: Dictionary = {}
	var names: Dictionary = {}
	for member in state.party:
		identities[member["id"]] = true
		names[member["name"]] = true
	check(identities.size() == 24 and names.size() == 24, "Every initial companion has a distinct ID and name")
	check(state.officers[1]["member_id"] == state.party[0]["id"] and state.officers[2]["member_id"] == state.party[1]["id"], "Field officer profiles reference real companion identities")
	check(state.officers[0]["member_id"] == "" and state.officers[0]["status"] == "headquarters", "Founder remains at headquarters outside the field-party cap")
	for key in state.resources: state.resources[key] = 10000.0
	check(state.recruit(76, "outside"), "Personal party can grow to exactly one hundred")
	check(state.enlisted == Campaign.PARTY_CAP and state.party.size() == 100, "Party cap counts all active field companions")
	var before: Dictionary = state.snapshot()
	check(not state.recruit(1, "outside"), "Recruitment above the personal party cap is rejected")
	check(state.resources == before["resources"] and state.party == before["party"], "Over-cap rejection creates no people and spends no resources")
	var member_id: String = state.party[5]["id"]
	check(state.apply_party_health(member_id, 41.0), "Exact companion wounds can be applied")
	check(state.find_party_member(member_id)["health"] == 41.0, "Wounds belong to the named companion")
	check(state.apply_party_health(member_id, 0.0), "Exact companion death can be applied")
	check(state.enlisted == 99 and state.find_party_member(member_id)["status"] == "fallen", "Fallen companion remains in history but leaves active party")
	check(not state.apply_party_health(member_id, 100.0), "A fallen person cannot be resurrected by a health update")
	check(state.recruit(1, "outside") and state.party.size() == 101, "Replacement recruit receives a new history rather than reusing the fallen person")


func _test_commission_and_support() -> void:
	var state = Campaign.new()
	state.new_campaign(0)
	var low_loyalty: String = ""
	for member in state.party:
		if float(member["loyalty"]) < Campaign.COMMISSION_LOYALTY:
			low_loyalty = member["id"]
			break
	var before_resources: Dictionary = state.resources.duplicate()
	check(not low_loyalty.is_empty() and not state.promote_commander(low_loyalty), "A commission requires sixty loyalty")
	check(state.resources == before_resources and state.enlisted == 24, "Refused commission leaves resources and people unchanged")
	var commander_id: String = state.officers[1]["member_id"]
	var workers: int = state.available_workers()
	var total_ammo: float = state.resources["ammunition"] + state.army_supplies["ammunition"]
	var total_food: float = state.resources["food"] + state.army_supplies["food"]
	check(state.promote_commander(commander_id, 6), "A loyal companion can take an independent command")
	var force: Dictionary = state.autonomous_forces[0]
	check(state.enlisted == 17 and force["strength"] == 7 and state.party.size() == 24, "Commission transfers a leader and six volunteers without cloning people")
	check(state.local_enlisted == 24 and state.available_workers() == workers, "Locals in an independent army still cost their village civilian labor")
	check(force["outside_player_control"] and force["commander_id"] == commander_id, "Commissioned general owns an explicitly autonomous command")
	check(state.officers[1]["status"] == "independent" and state.officers[1]["health"] == 100.0, "Departing core officer is unavailable but not falsely dead")
	check(is_equal_approx(state.resources["ammunition"] + state.army_supplies["ammunition"] + force["supplies"]["ammunition"], total_ammo), "Commission provisions transfer ammunition without fabrication")
	check(is_equal_approx(state.resources["food"] + state.army_supplies["food"] + force["supplies"]["food"], total_food), "Commission provisions transfer food without fabrication")
	check(not state.promote_commander(commander_id, 6), "An independent commander cannot be commissioned a second time")
	var replacement: Dictionary = state.get_active_party()[1]
	check(state.assign_officer_role(replacement["id"], "lieutenant"), "An active companion can fill the vacated field office")
	check(state.officers[1]["member_id"] == replacement["id"] and state.find_party_member(commander_id)["status"] == "independent", "Role replacement preserves the previous general's distinct history")
	var independent_id: String = force["member_ids"].back()
	check(state.apply_party_health(independent_id, 0.0), "Independent casualties update their real member record")
	check(force["strength"] == 6 and state.local_enlisted == 23 and state.population == 95, "Independent casualty updates strength and village population exactly once")
	state.apply_party_health(independent_id, 0.0)
	check(force["strength"] == 6 and state.population == 95, "Repeated casualty notification cannot double-count a death")
	check(state.set_force_support(force["id"], false), "Treasury support can be suspended")
	state.step(60.0)
	check(force["strength"] == 6 and not force["support_enabled"], "Suspended treasury support prevents paid autonomous recruitment")
	check(state.set_force_support(force["id"], true), "Treasury support can be restored")
	var personal_count: int = state.enlisted
	state.step(60.0)
	check(force["strength"] == 7 and state.outside_enlisted == 1 and state.enlisted == personal_count, "Supported general recruits an outside volunteer into its own force")
	check(not force["reports"].is_empty(), "Autonomous command produces persistent dispatch reports")
	var loaded = Campaign.new()
	check(loaded.restore(JSON.parse_string(JSON.stringify(state.snapshot()))), "Independent armies and replacement roles survive JSON save/load")
	check(loaded.autonomous_forces[0]["strength"] == 7 and loaded.enlisted == personal_count, "Loaded personal and independent forces remain separate")


func _test_political_choices() -> void:
	var harvest = Campaign.new()
	var levy = Campaign.new()
	var relief = Campaign.new()
	harvest.new_campaign(0)
	levy.new_campaign(0)
	relief.new_campaign(0)
	var original_loyalty: float = harvest.party[0]["loyalty"]
	check(harvest.council_action("protect_harvest"), "Council can fund harvest protection")
	check(levy.council_action("war_levy"), "Council can adopt a war levy")
	check(relief.council_action("provision_relief"), "Council can distribute relief")
	check(harvest.community_support == 70.0 and levy.community_support == 59.0 and relief.community_support == 74.0, "Policies have distinct persistent community consequences")
	check(harvest.resources["funds"] == 230.0 and levy.resources["funds"] == 310.0 and relief.resources["food"] == 160.0, "Political decisions actually change treasury and provisions")
	check(float(harvest.party[0]["loyalty"]) < original_loyalty and float(levy.party[0]["loyalty"]) > original_loyalty, "Ambitious lieutenant reacts differently to civilian protection and mobilization")
	var before_resources: Dictionary = relief.resources.duplicate()
	check(not relief.council_action("war_levy") and relief.resources == before_resources, "Council cooldown prevents instant policy spam")
	var loaded = Campaign.new()
	check(loaded.restore(JSON.parse_string(JSON.stringify(relief.snapshot()))), "Political loyalty and support persist in saves")
	check(loaded.community_support == 74.0 and loaded.council_cooldown == 30.0, "Loaded political consequences remain active")


func _test_party_save_validation() -> void:
	var state = Campaign.new()
	state.new_campaign(0)
	state.promote_commander(state.officers[1]["member_id"], 6)
	var loaded = Campaign.new()
	loaded.new_campaign(1)
	var stable := JSON.stringify(loaded.snapshot())
	var invalid: Dictionary = state.snapshot()
	invalid["party"][3]["id"] = invalid["party"][2]["id"]
	check(not loaded.restore(invalid), "Duplicate companion IDs are rejected")
	invalid = state.snapshot()
	invalid["autonomous_forces"][0]["outside_player_control"] = false
	check(not loaded.restore(invalid), "Saved independent force cannot become directly controlled")
	invalid = state.snapshot()
	invalid["party"][0]["status"] = "active"
	check(not loaded.restore(invalid), "Companion cannot appear in personal and independent forces simultaneously")
	invalid = state.snapshot()
	invalid["autonomous_forces"][0]["strength"] += 1
	check(not loaded.restore(invalid), "Autonomous strength must match actual living members")
	invalid = state.snapshot()
	invalid["autonomous_forces"][0]["member_ids"].append(invalid["autonomous_forces"][0]["member_ids"][0])
	check(not loaded.restore(invalid), "A member cannot be counted twice in one autonomous army")
	invalid = state.snapshot()
	invalid["version"] = 1
	check(not loaded.restore(invalid), "Older prototype saves without individual identity semantics are explicitly rejected")
	check(JSON.stringify(loaded.snapshot()) == stable, "All rejected party saves leave existing state untouched")
