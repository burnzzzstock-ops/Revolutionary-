extends SceneTree
## Real inspector actions and story recovery regressions. Run in an isolated copy.

const Campaign = preload("res://scripts/campaign_state.gd")
var game
var assertions := 0
var failures := 0
var folder := ProjectSettings.globalize_path("res://../work/workforce-%d" % OS.get_process_id())


func _initialize() -> void:
	_run.call_deferred()


func check(ok: bool, message: String) -> void:
	assertions += 1
	if not ok:
		failures += 1
		push_error(message)


func _run() -> void:
	DirAccess.make_dir_recursive_absolute(folder)
	_test_domain_limits_and_retention()
	_test_domain_depot_and_housing()
	game = load("res://main.tscn").instantiate()
	root.add_child(game)
	await process_frame
	game.set_process(false)
	game.save_path = folder.path_join("slot.json")
	_test_live_book()
	_test_workshop_soft_lock()
	_test_loaded_wagon_soft_lock()
	_test_occupation_and_shifts()
	game.queue_free()
	await process_frame
	print("Workforce: %d assertions; %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func _test_domain_limits_and_retention() -> void:
	var c = Campaign.new()
	c.new_campaign(0)
	check(c.employed_workers() == 16 and c.staffing_target(3) == 4, "Baseline job capacities remain intact")
	var before: Dictionary = c.snapshot()
	for request in [[-1, 1], [999, 1], [3, -1], [3, 5], [4, 1], [4, 0]]:
		check(not c.set_staffing(request[0], request[1]) and c.snapshot() == before, "Invalid index, overfill, negative and residential staffing are atomic")
	check(c.set_staffing(3, 2), "Workshop staffing accepts a valid target")
	check(c.staffing_target(3) == 2 and c.buildings[3].workers == 2 and c.employed_workers() == 14, "Target changes actual assigned workers immediately")
	check(is_equal_approx(c.site_flow(3).timber, -0.16) and is_equal_approx(c.site_flow(3).ammunition, 0.24), "Production display uses actual assigned staff")
	check(c.set_staffing(3, 0) and c.site_flow(3).arms == 0.0, "Closing workshop halts its output and inputs")
	check(c.place_building("farm", c.town_center + Vector3(65, 0, 25)), "Normal construction after staffing change succeeds")
	check(c.staffing_target(3) == 0 and c.buildings[3].workers == 0, "Construction retains existing manual staffing")
	check(c.recruit(1, "local") and c.staffing_target(3) == 0 and c.buildings[3].workers == 0, "Recruitment retains existing manual staffing")
	var file := FileAccess.open(folder.path_join("domain.json"), FileAccess.WRITE)
	file.store_string(JSON.stringify(c.snapshot()))
	file.close()
	var disk: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(folder.path_join("domain.json")))
	var restored = Campaign.new()
	check(restored.restore(disk) and restored.staffing_target(3) == 0 and restored.buildings[3].workers == 0, "Manual staffing survives actual disk serialization")
	before = restored.snapshot()
	var bad: Dictionary = disk.duplicate(true)
	bad.buildings[3].staff_limit = 5.0
	check(not restored.restore(bad) and restored.snapshot() == before, "Save cannot overfill workplace target")
	bad = disk.duplicate(true)
	bad.buildings[3].workers = 1.0
	check(not restored.restore(bad) and restored.snapshot() == before, "Save cannot assign workers above manual target")
	bad = disk.duplicate(true)
	bad.buildings[3].staff_limit = 1.5
	check(not restored.restore(bad) and restored.snapshot() == before, "Fractional saved worker target is rejected")
	check(restored.set_staffing(3, 4) and not restored.buildings[3].has("staff_limit"), "Filling normal capacity restores the canonical default")
	restored.city_occupied = true
	before = restored.snapshot()
	check(not restored.set_staffing(3, 0) and restored.snapshot() == before and restored.site_flow(3).is_empty(), "Occupation blocks staffing changes and reports no production")
	for rate in [30, 60]:
		c.new_campaign(0)
		for frame in rate: c.step(1.0 / rate)
		check(c.elapsed_seconds == 1.0 and c.get("_tick_remainder") < 1.0, "Fractional frame rate settles a whole economic tick")
		check(restored.restore(JSON.parse_string(JSON.stringify(c.snapshot()))), "Frame-rate remainder remains valid after JSON")


func _test_domain_depot_and_housing() -> void:
	var c = Campaign.new()
	c.new_campaign(0)
	check(c.set_staffing(6, 1), "Depot can lose one crew member")
	c.step(1.0)
	check(not c.has_depot_crew() and c.supply_routes[0].status == "loading" and c.supply_routes[0].cargo.food == 0.0, "One-handed depot cannot load phantom cargo")
	check(c.set_staffing(6, 2), "Actual two-person crew can be restored")
	c.step(8.0)
	check(c.supply_routes[0].status == "outbound" and c.supply_routes[0].progress > 0.0, "Restored crew loads and advances a real wagon")
	var route: Dictionary = c.supply_routes[0].duplicate(true)
	check(c.set_staffing(6, 0), "Loaded convoy can lose depot crew")
	c.step(40.0)
	check(c.supply_routes[0] == route, "Paused convoy retains cargo, direction and progress exactly")
	check(c.set_staffing(3, 0) and c.set_staffing(6, 2), "Labor controls can resume depot while workshop is closed")
	var ammo := _domain_ammunition(c)
	c.step(22.0)
	check(c.supply_routes[0].status == "returning" and c.supply_routes[0].cargo.ammunition == 0.0, "Resumed wagon delivers its existing cargo")
	check(is_equal_approx(_domain_ammunition(c), ammo), "Depot resume cannot create or lose cartridges")
	var population: int = c.population
	var available: int = c.available_workers()
	var resources: Dictionary = c.resources.duplicate()
	check(c.place_building("house", c.town_center + Vector3(65, 0, 25)), "House construction succeeds through real campaign rules")
	check(c.population == population + 4 and c.available_workers() == available + 4 and c.buildings.back().workers == 0, "House adds four civilians and never invents employed residential jobs")
	for key in c.BUILDING_TYPES.house.cost:
		check(is_equal_approx(c.resources[key], resources[key] - c.BUILDING_TYPES.house.cost[key]), "Housing charges actual " + key + " exactly once")
	resources = c.resources.duplicate()
	check(not c.place_building("house", c.town_center + Vector3(65, 0, 25)) and c.population == population + 4 and c.resources == resources, "Rejected overlapping house creates no free population")


func _start(story := false) -> void:
	game._start_campaign(0, story)
	game.journal.hide()
	game.party_panel.hide()
	game.map_panel.hide()
	game.paused = false


func _adjust(index: int, delta: int) -> void:
	game.journal.hide()
	game.party_panel.hide()
	game.map_panel.hide()
	game.book.open(index)
	check(game.book.visible and game.book.index == index, "Open the actual management page for property %d" % index)
	game.book._adjust(delta)
	check(game.life.get_state().visible_workers == game.campaign.employed_workers(), "Management action refreshes the visible workforce in the same tick")


func _place(kind: String, offset: Vector3) -> void:
	game.book.close()
	game.journal.hide()
	game.selected_building = kind
	var position: Vector3 = game.campaign.town_center + offset
	position.y = game.landscape.height_at(position.x, position.z)
	var count: int = game.campaign.buildings.size()
	game._place_building(position)
	check(game.campaign.buildings.size() == count + 1, "Actual scene places a " + kind + " on tested dry ground")


func _answer(event_id: String, choice_id: String) -> void:
	game.book.close()
	game.journal.redraw()
	game._answer(event_id, choice_id)
	check(game.story.get_state().resolved_choices.has(event_id), "Actual journal settles " + event_id)
	game.journal.hide()


func _advance(seconds: int) -> void:
	game.journal.hide()
	for tick in seconds:
		if game.story != null: game._story_tick(1.0)
		else: game.campaign.step(1.0)
	game.life.tick(0.0, game.campaign)
	game._refresh_hud()


func _test_live_book() -> void:
	_start()
	var funds: Dictionary = game.campaign.resources.duplicate()
	_adjust(3, -2)
	check(game.campaign.buildings[3].workers == 2 and game.campaign.staffing_target(3) == 2, "Book decrement changes the live campaign")
	check(game.book.seats.text.contains("2 of 4") and game.book.report.text.contains("-9.60 timber"), "Book reports changed staff and real minute-rate consumption")
	check(game.campaign.resources == funds, "Staff reassignment itself charges no invented resources")
	_adjust(3, 100)
	check(game.campaign.buildings[3].workers == 4 and game.campaign.staffing_target(3) == 4, "Fill posts clamps to physical workplace capacity")
	_adjust(3, 100)
	check(game.campaign.buildings[3].workers == 4 and game.book.assign.disabled, "Repeated fill never overfills a workplace")
	_adjust(3, -100)
	check(game.campaign.buildings[3].workers == 0 and game.book.remove.disabled, "Book clamps removal at zero")
	var clock: float = game.campaign.elapsed_seconds
	for frame in 10: game._process(0.1)
	check(game.book.visible and game.campaign.elapsed_seconds == clock + 1.0, "Management remains live while the workbook is open")
	game.paused = true
	var before: Dictionary = game.campaign.snapshot()
	for frame in 10: game._process(0.1)
	check(game.campaign.snapshot() == before, "Explicit pause freezes the economy even with management open")
	game.paused = false
	check(game._save_game(), "Real scene save writes staffing limits")
	_adjust(3, 100)
	check(game._load_game() and game.campaign.staffing_target(3) == 0 and game.campaign.buildings[3].workers == 0, "Real scene reload restores intentionally empty posts")
	check(game.life.get_state().visible_workers == game.campaign.employed_workers(), "Loaded roster shows saved staffing immediately")
	game.book.open(4)
	check(game.book.visible and game.book.seats.text == "Residential", "Residential page describes housing without false job slots")
	before = game.campaign.snapshot()
	game.book._adjust(100)
	check(game.campaign.snapshot() == before, "Residential fill cannot invent workers")


func _test_workshop_soft_lock() -> void:
	_start(true)
	_answer("flour_book", "sealed_tally")
	for offset in [Vector3(-50, 0, 65), Vector3(0, 0, 65), Vector3(50, 0, 65)]: _place("workshop", offset)
	_advance(300)
	check(game.story.get_state().stage_id == "bread" and game.campaign.resources.timber < 25.0, "Reproduce audited three-workshop construction trap")
	check(game._save_game(), "Save genuinely depleted workshop economy")
	game.campaign.resources.timber = 1000.0
	check(game._load_game() and game.campaign.resources.timber < 25.0, "Reload preserves the depleted state rather than granting recovery resources")
	for index in [3, 7, 8, 9]: _adjust(index, -100)
	check(game.campaign.site_flow(2).timber > 0.0 and game.campaign.site_flow(3).timber == 0.0, "Close all consuming workshops while timber yard remains productive")
	_advance(80)
	check(game.campaign.resources.timber >= 35.0, "Actual timber production rebuilds the required farm budget from depletion")
	_place("farm", Vector3(-32, 0, 100))
	_advance(1)
	check(game.story.get_state().stage_id == "muster", "Staffed farm and genuine food growth escape the story soft lock")
	check(game._save_game(), "Save recovered village")
	_adjust(3, 100)
	check(game._load_game(), "Recovered village loads")
	for index in [3, 7, 8, 9]: check(game.campaign.staffing_target(index) == 0 and game.campaign.buildings[index].workers == 0, "Each closed workshop retains its saved target")


func _dispatch() -> void:
	_start(true)
	_answer("flour_book", "sealed_tally")
	_place("farm", Vector3(-32, 0, 54))
	_advance(1)
	_answer("forge_book", "cash_wage")
	game._journal_recruit("local")
	game.journal.hide()
	check(game.campaign.enlisted == 25 and game.story.get_state().stage_id == "dispatch", "Normal scene muster reaches dispatch")
	_answer("return_fare", "both_fares")


func _test_loaded_wagon_soft_lock() -> void:
	_dispatch()
	_advance(10)
	check(game.campaign.supply_routes[0].status == "outbound", "Audited wagon is already loaded and outbound")
	for recruit in 56: game._recruit("local")
	check(game.campaign.enlisted == 81 and game.campaign.available_workers() == 15 and game.campaign.buildings[6].workers == 1, "Normal recruiting reproduces the one-hand depot at 81 soldiers")
	var cargo: Dictionary = game.campaign.supply_routes[0].cargo.duplicate()
	var progress: float = game.campaign.supply_routes[0].progress
	check(cargo.food == 12.0 and cargo.ammunition == 80.0, "The stranded wagon holds real original supplies")
	check(game._save_game() and game._load_game(), "Loaded stalled convoy survives actual scene disk round trip")
	for priority in 3:
		game._toggle_route()
		_advance(60)
	check(is_equal_approx(game.campaign.supply_routes[0].progress, progress) and game.campaign.supply_routes[0].cargo == cargo, "Priority cycling never moves uncrewed convoy or discards its cargo")
	_adjust(6, 100)
	check(game.campaign.buildings[6].workers == 1 and game.campaign.employed_workers() == 15, "Fill target cannot overdraw a fully assigned civilian pool")
	_adjust(3, -1)
	check(game.campaign.buildings[3].workers == 3 and game.campaign.buildings[6].workers == 2 and game.campaign.has_depot_crew(), "Releasing one discretionary smith immediately restores the depot crew")
	check(game.campaign.supply_routes[0].intact and game.campaign.supply_routes[0].cargo == cargo and is_equal_approx(game.campaign.supply_routes[0].progress, progress), "Book refresh reopens the same route without reloading it")
	_adjust(3, -100)
	var ammunition := _all_ammunition()
	var total_food := _all_food()
	var farm_workers := 0
	for building in game.campaign.buildings:
		if building.kind == "farm": farm_workers += int(building.workers)
	var rate: float = farm_workers * 0.22 - game.campaign.available_workers() * 0.003 - game.campaign.enlisted * 0.004
	var elapsed := 0
	while game.story.get_state().stage_id == "dispatch" and elapsed < 23:
		_advance(1)
		elapsed += 1
	check(game.story.get_state().stage_id == "crossing", "Recovered actual convoy delivery unlocks the next story stage")
	check(game.story.get_state().first_delivery.cargo == cargo and game.campaign.supply_routes[0].cargo.ammunition == 0.0, "Delivery records exactly the originally stranded load")
	check(is_equal_approx(_all_ammunition(), ammunition), "Restaffing and delivery conserve every cartridge across village, wagon, reserve and soldiers")
	check(is_equal_approx(_all_food(), total_food + rate * elapsed), "Food transfer conserves stores after accounting for actual production and upkeep")
	# Reload the genuinely stalled generation to check housing as a second real recovery path.
	check(game._load_game() and game.campaign.buildings[6].workers == 1, "Restore original stranded generation for independent housing recovery")
	var population: int = game.campaign.population
	_place("house", Vector3(0, 0, 65))
	check(game.campaign.population == population + 4 and game.campaign.available_workers() == 19 and game.campaign.buildings[6].workers == 2, "A paid house brings enough real civilians to reopen the depot")
	check(game.campaign.supply_routes[0].cargo == cargo, "Housing recovery preserves already loaded cargo")
	_advance(14)
	check(game.story.get_state().stage_id == "crossing", "Housing recovery also completes the first real delivery")


func _test_occupation_and_shifts() -> void:
	_dispatch()
	_advance(23)
	_answer("last_cart", "walking_party")
	_advance(22)
	check(game.story.get_state().stage_id == "defense", "Occupation fixture reaches the actual defense stage")
	_adjust(3, -2)
	game.book.close()
	# A shortage fixture issues the real remaining army stores before evacuation.
	game.campaign.take_army_supplies("food", game.campaign.army_supplies.food)
	game.campaign.take_army_supplies("ammunition", game.campaign.army_supplies.ammunition)
	game._evacuate()
	check(game.campaign.city_occupied and game.recovery != null, "Actual evacuation enters the occupied recovery branch")
	var staff: Array = game.campaign.buildings.duplicate(true)
	var resources: Dictionary = game.campaign.resources.duplicate()
	var wagon: Dictionary = game.campaign.supply_routes[0].duplicate(true)
	game.journal.hide()
	game.book.open(3)
	check(not game.book.visible and not game.campaign.set_staffing(3, 0), "Occupied village cannot be managed through UI or domain bypass")
	game.book._adjust(-100)
	check(game.campaign.buildings == staff, "Hidden workbook cannot overwrite retained staffing during occupation")
	game._recovery_choice("leave_unmet")
	game._recovery_choice("leave_unmet")
	check(game.recovery.get_state().phase_id == "winter_camp", "Short withdrawal records obligations before camp labor")
	game._begin_shift()
	check(game.recovery.get_busy_member_ids().size() == 3, "Camp fallback reserves three actual surviving companions")
	_advance(45)
	check(game.recovery.get_state().shift.remaining == 45.0, "Camp labor uses the actual shared simulation clock")
	check(game._save_game() and game._load_game(), "Mid-shift scene save restores occupation and staffing")
	check(game.recovery.get_busy_member_ids().size() == 3 and game.recovery.get_state().shift.remaining == 45.0, "Same worker identities remain occupied after loading")
	check(game.campaign.staffing_target(3) == 2 and game.campaign.buildings[3].workers == 2, "Sealed town retains pre-occupation staffing target")
	game.paused = true
	game.journal.hide()
	var remaining: float = game.recovery.get_state().shift.remaining
	for frame in 10: game._process(0.1)
	check(game.recovery.get_state().shift.remaining == remaining, "Pause freezes reserved camp labor")
	game.paused = false
	_advance(45)
	check(game.recovery.get_busy_member_ids().is_empty() and game.recovery.get_state().resolved_choices.sailcloth_ledger.mode == "shift", "Completed work releases the same people and credits the dilemma once")
	check(_same(game.campaign.resources, resources) and _same(game.campaign.supply_routes[0], wagon), "Camp shift never consumes sealed village stores or stranded cargo")
	check(game.campaign.city_occupied and not game.life.visible and game.life.get_state().visible_workers == 0, "Camp labor does not restart occupied village production visuals")


func _domain_ammunition(campaign) -> float:
	var total: float = campaign.resources.ammunition + campaign.army_supplies.ammunition
	for route in campaign.supply_routes: total += float(route.cargo.ammunition)
	return total


func _all_ammunition() -> float:
	var total := _domain_ammunition(game.campaign)
	for rounds in game.battle.ammo: total += int(rounds)
	return total


func _all_food() -> float:
	var total: float = game.campaign.resources.food + game.campaign.army_supplies.food
	for route in game.campaign.supply_routes: total += float(route.cargo.food)
	return total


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
