extends SceneTree

const Campaign = preload("res://scripts/campaign_state.gd")
const Story = preload("res://scripts/return_fare.gd")
const Recovery = preload("res://scripts/recovery_state.gd")
var base_pack: Dictionary
var pack: Dictionary
var assertions := 0
var failures := 0


func _initialize() -> void:
	base_pack = JSON.parse_string(FileAccess.get_file_as_string("res://data/campaign.json"))
	pack = JSON.parse_string(FileAccess.get_file_as_string("res://data/recovery.json"))
	_test_withdrawal()
	_test_occupation_and_all_choices()
	_test_exhausted_camp()
	_test_absence_and_single_worker()
	_test_save_validation()
	print("Recovery: %d assertions; %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(ok: bool, message: String) -> void:
	assertions += 1
	if not ok:
		failures += 1
		push_error(message)


func ids(campaign) -> Array[String]:
	var result: Array[String] = []
	for person in campaign.get_active_party(): result.append(person["id"])
	return result


func context(campaign, venue: String = "council") -> Dictionary:
	return {"venue": venue, "present_member_ids": ids(campaign)}


func setup(occupied: bool = false, food: float = 30.0, ammunition: float = 100.0, workers: int = 25) -> Array:
	var c = Campaign.new()
	c.new_campaign(0)
	var story = Story.new()
	check(story.begin(c, base_pack)["ok"], "Bind actual opening")
	check(c.place_building("farm", c.town_center + Vector3(65, 0, 25)), "Build actual farm")
	check(story.choose("flour_book", "sealed_tally", context(c))["ok"], "Pay opening flour")
	story.tick(1.0)
	check(c.recruit(1, "local"), "Actual muster")
	check(story.choose("forge_book", "cash_wage", context(c))["ok"], "Pay forge")
	check(story.choose("return_fare", "both_fares", context(c))["ok"], "Pay return fare")
	story.tick(23.0)
	check(story.choose("last_cart", "walking_party", context(c, "field"))["ok"], "Resolve actual field choice")
	story.tick(23.0)
	check(story.get_state()["stage_id"] == "defense", "Actual wagon cycle reaches encounter")
	var manifest: Dictionary = {}
	if occupied:
		var escaped := ids(c)
		escaped.resize(mini(escaped.size(), workers))
		manifest = {"member_ids": escaped, "goods": {"food": food, "ammunition": ammunition}, "location": [10.0, 0.0, 20.0]}
	check(story.record_encounter("british", "british" if occupied else "patriots", manifest)["ok"], "Record real loss outcome and camp transfer")
	var recovery = Recovery.new()
	check(recovery.begin(c, story, pack)["ok"], "Bind recovery to recorded loss")
	return [c, story, recovery]


func choose(pair: Array, choice_id: String) -> Dictionary:
	var recovery = pair[2]
	var event: Dictionary = recovery.current_event()
	if not event["ok"]: return event
	recovery.set_context(event["venue"], ids(pair[0]))
	return recovery.choose(choice_id)


func all_snapshot(pair: Array) -> Dictionary:
	return {"story": pair[1].snapshot(), "recovery": pair[2].snapshot()}


func reload_pair(pair: Array) -> Array:
	var payload: Dictionary = JSON.parse_string(JSON.stringify(all_snapshot(pair)))
	var c = Campaign.new()
	var story = Story.new()
	var recovery = Recovery.new()
	check(story.restore(c, base_pack, payload["story"]), "Restore actual joint Campaign and Story")
	check(recovery.restore(c, story, pack, payload["recovery"]), "Restore recovery ledger against real parent")
	return [c, story, recovery]


func _test_withdrawal() -> void:
	var pair := setup()
	var c = pair[0]
	var story = pair[1]
	var r = pair[2]
	var before: Dictionary = all_snapshot(pair)
	check(not r.begin(c, story, pack)["ok"] and all_snapshot(pair) == before, "Recovery cannot restart and reset history")
	check(not r.recover_sites(), "Cannot claim retake before recovery obligations")
	check(not r.choose("grain_for_the_team")["ok"] and all_snapshot(pair) == before, "Actual venue required")
	var village: Dictionary = c.resources.duplicate()
	var wagon: Dictionary = c.supply_routes[0].duplicate(true)
	var army: Dictionary = c.army_supplies.duplicate()
	check(choose(pair, "grain_for_the_team")["ok"], "Withdrawal team ration paid")
	check(c.army_supplies["food"] == army["food"] - 6.0 and c.resources == village and c.supply_routes[0] == wagon, "Withdrawal debits only carried army food")
	before = all_snapshot(pair)
	check(not choose(pair, "grain_for_the_team")["ok"] and all_snapshot(pair) == before, "Prior choice cannot replay against next dilemma")
	check(choose(pair, "guide_the_stragglers")["ok"] and r.get_state()["phase_id"] == "retake", "Two withdrawal dilemmas unlock actual retake attempt")
	var elapsed: float = c.elapsed_seconds
	before = c.snapshot()
	r.tick(100.0)
	check(c.snapshot() == before and c.elapsed_seconds == elapsed, "Recovery tick never advances Campaign or manufactures supplies")
	check(r.recover_sites(), "Real victory callback retakes sites")
	army = c.army_supplies.duplicate()
	check(not r.recover_sites() and c.army_supplies == army, "Retake is once only")
	check(not c.city_occupied and story.get_state()["inspection_required"] and not c.supply_routes[0]["intact"], "Victory preserves inspection closure")
	check(choose(pair, "open_the_bin")["ok"], "Returned village bin can fund household relief")
	village = c.resources.duplicate()
	check(choose(pair, "reopen_the_span")["ok"], "Recovery repair replaces original repair choice")
	check(c.resources["timber"] == village["timber"] - 28.0 and c.resources["funds"] == village["funds"] - 14.0, "Repair costs charged exactly once")
	check(story.get_state()["stage_id"] == "departure" and r.get_state()["phase_id"] == "complete" and c.supply_routes[0]["intact"], "Completed recovery returns to genuine departure and wagon route")
	before = all_snapshot(pair)
	check(not story.choose("span_account", "fresh_boards", context(c))["ok"] and all_snapshot(pair) == before, "Original repair cannot charge again")
	check(not r.choose("reopen_the_span")["ok"] and all_snapshot(pair) == before, "Recovery repair cannot replay")
	pair = reload_pair(pair)
	check(pair[2].get_state()["phase_id"] == "complete", "Completed recovery survives full save")


func _test_occupation_and_all_choices() -> void:
	for second in [false, true]:
		var pair := setup(true)
		var c = pair[0]
		var story = pair[1]
		var r = pair[2]
		var village: Dictionary = c.resources.duplicate()
		var army: Dictionary = c.army_supplies.duplicate()
		var cargo: Dictionary = c.supply_routes[0]["cargo"].duplicate()
		var camp_before: Dictionary = story.get_state()["camp_manifest"]["goods"].duplicate()
		check(choose(pair, "screen_the_bend" if second else "grain_for_the_team")["ok"], "Occupied withdrawal first branch executes")
		check(choose(pair, "hold_the_fork_watch" if second else "guide_the_stragglers")["ok"], "Occupied withdrawal second branch executes")
		check(r.get_state()["phase_id"] == "winter_camp", "Occupation adds real camp phase")
		check(choose(pair, "watch_measure" if second else "equal_kettle")["ok"], "Camp ration branch executes")
		check(choose(pair, "escort_in_exchange" if second else "share_the_sack")["ok"], "Camp reciprocity branch executes")
		check(c.resources == village and c.army_supplies == army and c.supply_routes[0]["cargo"] == cargo, "All four pre-retake choices debit exclusive camp ledger; town, army and wagon unchanged")
		var camp_after: Dictionary = story.get_state()["camp_manifest"]["goods"].duplicate()
		check(camp_after["food"] == camp_before["food"] - (10.0 if second else 28.0), "Exact carried food costs conserved")
		check(camp_after["ammunition"] == camp_before["ammunition"] - (100.0 if second else 12.0), "Exact carried ammunition costs conserved")
		pair = reload_pair(pair)
		c = pair[0]
		story = pair[1]
		r = pair[2]
		check(r.recover_sites(), "Actual occupied-village retake callback succeeds")
		check(is_equal_approx(c.army_supplies["food"], army["food"] + camp_after["food"]) and is_equal_approx(c.army_supplies["ammunition"], army["ammunition"] + camp_after["ammunition"]), "Only surviving camp goods return to army once")
		check(story.get_state()["camp_manifest"]["goods"]["food"] == 0.0 and _same(c.resources, village), "Returned camp ledger is cleared without village grant")
		check(choose(pair, "audited_issue" if second else "open_the_bin")["ok"], "Returned household branch executes")
		check(choose(pair, "mend_roofs_first" if second else "reopen_the_span")["ok"], "Returned repair branch executes")
		if second:
			check(r.get_state()["hold_remaining"] == 16.0 and not c.supply_routes[0]["intact"], "Roof work creates actual 16-second route hold")
			r.tick(6.0)
			pair = reload_pair(pair)
			c = pair[0]
			story = pair[1]
			r = pair[2]
			check(r.get_state()["hold_remaining"] == 10.0, "Remaining roof hold persists")
			var before: Dictionary = all_snapshot(pair)
			r.tick(0.0)
			check(all_snapshot(pair) == before, "Pause freezes hold")
			r.tick(10.0)
			check(r.get_state()["hold_remaining"] == 0.0 and c.supply_routes[0]["intact"], "Hold expiry reopens genuinely recovered repaired route")
			check(c.resources == before["story"]["campaign"]["resources"], "Hold timer does not secretly tick economy")


func _test_exhausted_camp() -> void:
	var pair := setup(true, 0.0, 0.0)
	var c = pair[0]
	var story = pair[1]
	var r = pair[2]
	var support: float = c.community_support
	var goods: Dictionary = all_snapshot(pair)
	check(choose(pair, "leave_unmet")["ok"] and choose(pair, "leave_unmet")["ok"], "Empty carried withdrawal records two explicit unmet obligations")
	check(c.community_support == support and c.resources == goods["story"]["campaign"]["resources"] and c.army_supplies == goods["story"]["campaign"]["army_supplies"], "Unmet obligations give no goods or positive rewards")
	var before: Dictionary = all_snapshot(pair)
	check(not choose(pair, "leave_unmet")["ok"] and all_snapshot(pair) == before, "Camp cannot bypass its work requirement")
	for n in 2:
		var wounds: Dictionary = {}
		for person in c.party: wounds[person["id"]] = person["health"]
		check(r.current_event()["can_shift"], "Exhausted camp exposes labor alternative")
		check(r.start_shift()["ok"] and r.get_busy_member_ids().size() == 3, "Three real camp identities are reserved for work")
		before = all_snapshot(pair)
		check(not r.start_shift()["ok"] and not choose(pair, "equal_kettle")["ok"] and all_snapshot(pair) == before, "Concurrent shift and proposal cannot spend twice")
		r.tick(45.0)
		pair = reload_pair(pair)
		c = pair[0]
		story = pair[1]
		r = pair[2]
		check(r.get_state()["shift"]["remaining"] == 45.0 and r.get_busy_member_ids().size() == 3, "Shift assignments and remaining work survive save")
		before = all_snapshot(pair)
		r.tick(0.0)
		check(all_snapshot(pair) == before, "Tactical pause freezes camp labor")
		r.tick(44.0)
		check(not r.get_state()["shift"].is_empty(), "Shift cannot complete early")
		r.tick(1.0)
		check(r.get_state()["shift"].is_empty() and r.get_busy_member_ids().is_empty(), "Exact completed shift releases workers")
		check(_same(c.resources, goods["story"]["campaign"]["resources"]) and _same(c.army_supplies, goods["story"]["campaign"]["army_supplies"]) and story.get_state()["camp_manifest"]["goods"] == {"food": 0.0, "ammunition": 0.0}, "Camp work creates no resources or village access")
		for person in c.party: check(person["health"] == wounds[person["id"]], "Labor preserves individual wounds")
	check(r.get_state()["phase_id"] == "retake" and r.get_state()["shift_uses"].size() == 2, "Two distinct exhausted dilemmas require two completed shifts")
	check(not r.start_shift()["ok"] and c.city_occupied and not c.supply_routes[0]["intact"], "Labor never retakes village or restores road")
	check(r.recover_sites(), "Only real victory callback ends occupation")


func _test_absence_and_single_worker() -> void:
	var pair := setup()
	var c = pair[0]
	var r = pair[2]
	var present := ids(c)
	present.erase("patriot_00008")
	r.set_context("field", present)
	var loyalty: float = c.find_party_member("patriot_00008")["loyalty"]
	var view: Dictionary = r.current_event()
	check(not view["speaker_available"] and view["line"].is_empty(), "Absent recovery speaker has situation only")
	check(r.choose("grain_for_the_team")["ok"] and c.find_party_member("patriot_00008")["loyalty"] == loyalty, "Absent recovery companion receives no loyalty change")
	pair = setup(true, 1.0, 0.0, 1)
	c = pair[0]
	var story = pair[1]
	r = pair[2]
	check(choose(pair, "leave_unmet")["ok"] and choose(pair, "leave_unmet")["ok"], "Single exhausted survivor keeps unmet withdrawal history")
	check(r.start_shift()["ok"] and r.get_busy_member_ids().size() == 1, "One genuine survivor can perform fallback work")
	check(story.get_state()["camp_manifest"]["goods"]["food"] == 0.0, "Shift consumes only the one remaining carried ration")
	var before: Dictionary = all_snapshot(pair)
	r.tick(-1.0)
	check(all_snapshot(pair) == before, "Invalid timestep cannot rewind a shift")
	r.tick(90.0)
	check(not r.get_state()["last_receipt"].begins_with("Three"), "One-person work does not claim three workers")
	check(c.enlisted == 25, "Camp labor never creates or removes soldiers")


func _test_save_validation() -> void:
	var pair := setup(true, 0.0, 0.0)
	var c = pair[0]
	var story = pair[1]
	var r = pair[2]
	check(choose(pair, "leave_unmet")["ok"] and choose(pair, "leave_unmet")["ok"] and r.start_shift()["ok"], "Validation fixture starts actual shift")
	r.tick(30.0)
	var before: Dictionary = all_snapshot(pair)
	var bad: Dictionary = r.snapshot()
	bad["state"]["shift"]["remaining"] = -1.0
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Invalid remaining time rejects atomically")
	bad = r.snapshot()
	bad["state"]["shift"]["member_ids"] = ["invented"]
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Invented camp labor rejects atomically")
	bad = r.snapshot()
	bad["state"]["resolved_choices"].erase("chalked_manifest")
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Missing prior record cannot reopen a choice")
	bad = r.snapshot()
	bad["state"]["recovered_sites"] = true
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Forged victory cannot unlock occupied village")
	bad = r.snapshot()
	bad["state"]["shift_uses"] = {}
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Cannot erase a consumed once-only labor assignment")
	bad = r.snapshot()
	bad["content_hash"] = "changed"
	check(not r.restore(c, story, pack, bad) and all_snapshot(pair) == before, "Mismatched content cannot reset obligations")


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
