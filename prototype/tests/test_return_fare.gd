extends SceneTree

const Campaign = preload("res://scripts/campaign_state.gd")
const Opening = preload("res://scripts/return_fare.gd")
var assertions := 0
var failures := 0
var pack: Dictionary


func _initialize() -> void:
	pack = JSON.parse_string(FileAccess.get_file_as_string("res://data/campaign.json"))
	_test_opening_and_atomic_choices()
	_test_real_route_and_save()
	_test_commission_and_letter()
	_test_absence_and_threshold()
	_test_outcomes_and_camp()
	_test_restore_rejection()
	_test_other_branches_and_full_muster()
	_test_letter_delivery_conditions()
	print("Return Fare: %d assertions; %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(condition: bool, message: String) -> void:
	assertions += 1
	if not condition:
		failures += 1
		push_error(message)


func fresh() -> Array:
	var campaign = Campaign.new()
	campaign.new_campaign(0)
	var opening = Opening.new()
	check(opening.begin(campaign, pack)["ok"], "Opening binds to actual new campaign")
	return [campaign, opening]


func context(campaign, venue: String = "council", omit: Array = []) -> Dictionary:
	var ids: Array[String] = []
	for member in campaign.get_active_party():
		if member["id"] not in omit: ids.append(member["id"])
	return {"venue": venue, "present_member_ids": ids}


func crossing() -> Array:
	var pair := fresh()
	var c = pair[0]
	var o = pair[1]
	check(c.place_building("farm", c.town_center + Vector3(65, 0, 25)), "Build third farm with actual timber and funds")
	check(o.choose("flour_book", "sealed_tally", context(c))["ok"], "Resolve flour ledger")
	o.tick(1.0)
	check(o.get_state()["stage_id"] == "muster", "Food growth and staffed third farm satisfy bread gate")
	check(c.recruit(1, "local"), "Actual local recruitment answers muster")
	check(o.choose("forge_book", "cash_wage", context(c))["ok"], "Resolve forge wages")
	check(o.get_state()["stage_id"] == "dispatch", "Muster requires real recruit and distinct officers")
	check(o.choose("return_fare", "both_fares", context(c))["ok"], "Pay return fare once")
	o.tick(23.0)
	check(o.get_state()["stage_id"] == "crossing", "First genuine wagon delivery unlocks crossing")
	check(not o.get_state()["first_delivery"].is_empty(), "Delivery records real cargo")
	return pair


func defense(cart: String = "walking_party") -> Array:
	var pair := crossing()
	var c = pair[0]
	var o = pair[1]
	check(o.choose("last_cart", cart, context(c, "field"))["ok"], "Resolve field meeting")
	o.tick(35.0)
	check(o.get_state()["stage_id"] == "defense", "Actual empty wagon return reaches defense")
	check(not c.supply_routes[0]["intact"], "No automatic convoy enters unresolved battle")
	return pair


func departure() -> Array:
	var pair := defense()
	var c = pair[0]
	var o = pair[1]
	check(o.record_encounter("patriots", "patriots")["ok"], "Actual held outcome is recorded")
	check(o.get_state()["stage_id"] == "repairs", "Encounter unlocks inspection")
	check(o.choose("span_account", "fresh_boards", context(c))["ok"], "Actual repair supplies unlock departure")
	check(o.get_state()["stage_id"] == "departure", "Repair stage completed")
	return pair


func _test_opening_and_atomic_choices() -> void:
	var pair := fresh()
	var c = pair[0]
	var o = pair[1]
	check(c.party.size() == 24 and c.enlisted == 24, "Cast enriches existing people, never appends them")
	check(c.find_party_member("patriot_00001")["name"] == "Nathaniel Mercer", "Stable lieutenant identity receives authored background")
	check(c.find_party_member("patriot_00012").has("motive"), "Companions retain their authored motives")
	var before: Dictionary = o.snapshot()
	check(not o.begin(c, pack)["ok"] and o.snapshot() == before, "Begin is once only and cannot reset ledger")
	check(not o.choose("forge_book", "cash_wage", context(c))["ok"], "Future decision unavailable")
	check(not o.choose("flour_book", "invented", context(c))["ok"], "Unknown option rejected")
	check(not o.choose("flour_book", "sealed_tally", context(c, "field"))["ok"], "Council requires real venue")
	check(o.snapshot() == before, "Invalid choices leave campaign and history unchanged")
	c.resources["food"] = 0.0
	before = o.snapshot()
	check(not o.event_view("flour_book", context(c))["choices"][0]["affordable"], "UI shows named inventory shortfall")
	check(not o.choose("flour_book", "sealed_tally", context(c))["ok"] and o.snapshot() == before, "Unaffordable choice is atomic")
	c.resources["food"] = 200.0
	var food: float = c.resources["food"]
	var loyalty: float = c.find_party_member("patriot_00005")["loyalty"]
	check(o.choose("flour_book", "sealed_tally", context(c))["ok"], "Affordable choice succeeds")
	check(c.resources["food"] == food - 24.0, "Exactly one village food debit")
	check(c.find_party_member("patriot_00005")["loyalty"] == loyalty + 6.0, "Present speaker reacts")
	before = o.snapshot()
	check(not o.choose("flour_book", "two_witnesses", context(c))["ok"] and o.snapshot() == before, "Alternate choice cannot replay a settled event")
	check(not o.event_view("flour_book", context(c))["available"], "Settled event unavailable to UI")
	var other = Campaign.new()
	other.new_campaign(1)
	check(not Opening.new().begin(other, pack)["ok"], "Opening cannot overlay another regional start")
	other.new_campaign(0)
	other.step(1.0)
	check(not Opening.new().begin(other, pack)["ok"], "Opening cannot reset running campaign")


func _test_real_route_and_save() -> void:
	var pair := fresh()
	var c = pair[0]
	var o = pair[1]
	o.tick(25.0)
	check(c.supply_routes[0]["status"] == "loading" and c.supply_routes[0]["cargo"]["food"] == 0.0, "Unpaid first wagon cannot depart")
	pair = crossing()
	c = pair[0]
	o = pair[1]
	var route_before: Dictionary = c.supply_routes[0].duplicate(true)
	o.tick(8.0)
	check(c.supply_routes[0]["progress"] == route_before["progress"], "Unresolved field meeting holds returning wagon")
	var food: float = c.resources["food"]
	var ammo: float = c.resources["ammunition"]
	var army_food: float = c.army_supplies["food"]
	check(o.choose("last_cart", "walking_party", context(c, "field"))["ok"], "Walking party pays its own company provision store")
	check(c.army_supplies["food"] == army_food - 10.0 and c.resources["food"] == food and c.resources["ammunition"] == ammo, "Army choice does not spend village goods")
	pair = crossing()
	c = pair[0]
	o = pair[1]
	check(o.choose("last_cart", "cart_passage", context(c, "field"))["ok"], "Cart passage starts timed hold")
	o.tick(4.0)
	check(is_equal_approx(o.get_state()["hold_remaining"], 8.0), "Hold consumes simulated time")
	var before: Dictionary = o.snapshot()
	o.tick(0.0)
	check(o.snapshot() == before, "Pause never advances cart or economy")
	var restored_c = Campaign.new()
	var restored_o = Opening.new()
	var decoded: Dictionary = JSON.parse_string(JSON.stringify(before))
	check(restored_o.restore(restored_c, pack, decoded), "Aggregate save round trips through JSON during hold")
	check(_same(restored_o.snapshot(), before), "Round trip preserves all campaign and decision values")
	restored_o.set_route_blocked(true)
	var progress: float = restored_c.supply_routes[0]["progress"]
	restored_o.tick(12.0)
	check(restored_o.get_state()["hold_remaining"] == 0.0 and not restored_c.supply_routes[0]["intact"] and restored_c.supply_routes[0]["progress"] == progress, "Timer expiry cannot clear a separate route interruption")
	restored_o.set_route_blocked(false)
	restored_o.tick(22.0)
	check(restored_o.get_state()["stage_id"] == "defense", "Cleared interruption lets actual wagon finish")


func _test_commission_and_letter() -> void:
	var pair := departure()
	var c = pair[0]
	var o = pair[1]
	var before: Dictionary = o.snapshot()
	var preview: Dictionary = o.commander_preview("patriot_00002")
	check(preview["ok"] and preview["member_ids"].size() == 7 and preview["vacated_offices"].has("sergeant"), "Preview uses actual seven-person commission and vacancy")
	check(o.snapshot() == before, "Preview never changes resources or people")
	var resources: Dictionary = c.resources.duplicate()
	var workforce: int = c.available_workers()
	var count: int = c.enlisted
	var result: Dictionary = o.choose("seven_places", "separate_roll", context(c), "patriot_00002")
	check(result["ok"], "Commission resolves with existing native campaign API")
	for key in {"funds": 57.0, "food": 28.0, "ammunition": 42.0}:
		check(c.resources[key] == resources[key] - {"funds": 57.0, "food": 28.0, "ammunition": 42.0}[key], "Commission pays %s once only" % key)
	check(c.enlisted == count - 7 and c.available_workers() == workforce, "Seven identities transfer without restoring civilian labor")
	check(c.autonomous_forces.size() == 1 and c.autonomous_forces[0]["outside_player_control"], "Commission creates one autonomous force")
	check(c.find_party_member("patriot_00002")["status"] == "independent", "Commissioned sergeant remains alive with stable identity")
	check(c.find_party_member("patriot_00002")["loyalty"] == 94.0, "Presence is captured before transfer, so departing speaker still reacts once")
	check(not o.event_view("seven_places", {"venue": "council", "present_member_ids": ["patriot_00002"]})["speaker_available"], "Independent commander cannot be impersonated at personal company meeting")
	check(o.pending_handoffs().size() == 1, "Main receives exactly one roster/ammunition handoff")
	check(not o.acknowledge_saved(), "Unapplied roster handoff prevents completion")
	before = o.snapshot()
	check(not o.choose("seven_places", "separate_roll", context(c), "patriot_00002")["ok"] and o.snapshot() == before, "No duplicate commission or debit")
	check(o.acknowledge_handoff(result["handoff"]["id"]), "Main acknowledges actual roster transfer")
	check(not o.acknowledge_handoff(result["handoff"]["id"]), "Handoff is once only")
	var force_id: String = c.autonomous_forces[0]["id"]
	c.autonomous_forces[0]["stance"] = "guarding roads"
	resources = c.resources.duplicate()
	check(o.request_general(force_id, 0.0)["ok"], "One letter reaches the commissioned general")
	check(o.get_state()["request_status"][force_id]["answer"] == "accept", "Supplied road guard accepts its compatible request")
	check(c.resources == resources and c.autonomous_forces[0]["stance"] == "guarding roads", "Letter does not purchase goods or issue a command")
	check(not o.request_general(force_id)["ok"], "Request cannot replay")
	var saved: Dictionary = o.snapshot(true)
	check(saved["mission"]["stage_id"] == "complete" and o.get_state()["stage_id"] == "departure", "Prospective saved state commits only after file succeeds")
	check(o.acknowledge_saved() and o.get_state()["stage_id"] == "complete", "Successful ledger persistence completes mission")
	var restored_c = Campaign.new()
	var restored_o = Opening.new()
	check(restored_o.restore(restored_c, pack, JSON.parse_string(JSON.stringify(saved))), "Completed save preserves commissioned force and letter")
	check(restored_c.autonomous_forces.size() == 1 and restored_c.enlisted == count - 7, "Loading cannot duplicate detached people")


func _test_absence_and_threshold() -> void:
	var pair := fresh()
	var c = pair[0]
	var o = pair[1]
	var absent: Dictionary = context(c, "council", ["patriot_00005"])
	var view: Dictionary = o.event_view("flour_book", absent)
	check(not view["speaker_available"] and view["line"].is_empty() and not view["situation"].is_empty(), "Absent speaker cannot deliver dialogue; situation remains")
	var loyalty: float = c.find_party_member("patriot_00005")["loyalty"]
	check(o.choose("flour_book", "sealed_tally", absent)["ok"] and c.find_party_member("patriot_00005")["loyalty"] == loyalty, "Absent person receives no reaction")
	pair = fresh()
	c = pair[0]
	o = pair[1]
	check(c.apply_party_health("patriot_00005", 0.0), "Actual casualty recorded")
	view = o.event_view("flour_book", {"venue": "council", "present_member_ids": ["patriot_00005"]})
	check(not view["speaker_available"], "Even forged presence cannot make fallen speaker talk")
	pair = departure()
	c = pair[0]
	o = pair[1]
	c.find_party_member("patriot_00001")["loyalty"] = 59.0
	c.officers[1]["loyalty"] = 59.0
	var before: Dictionary = o.snapshot()
	check(not o.choose("seven_places", "separate_roll", context(c), "patriot_00001")["ok"] and o.snapshot() == before, "Choice reaction cannot boost an ineligible candidate through commission threshold")
	check(o.choose("seven_places", "common_table", context(c))["ok"] and c.autonomous_forces.is_empty(), "Keeping the common table creates no force")
	check(o.pending_handoffs().is_empty() and o.acknowledge_saved(), "Noncommission path completes without fake transfer")


func _test_outcomes_and_camp() -> void:
	var pair := defense()
	var c = pair[0]
	var o = pair[1]
	var resources: Dictionary = c.resources.duplicate()
	check(o.record_encounter("british", "patriots")["ok"], "Withdrawal records enemy bridge without inventing losses")
	check(not o.choose("span_account", "fresh_boards", context(c))["ok"] and c.resources == resources, "Cannot buy repairs across enemy crossing")
	o.tick(2.0)
	check(not c.supply_routes[0]["intact"], "British crossing blocks supply after timer and defeat")
	check(o.update_world_control("patriots", "patriots"), "Real recapture callback updates ownership")
	check(o.choose("span_account", "salvage_crew", context(c))["ok"], "Actual salvage costs reopen recovered route")
	pair = defense()
	c = pair[0]
	o = pair[1]
	var before: Dictionary = o.snapshot()
	check(not o.record_encounter("british", "british", {"member_ids": ["patriot_00001"], "goods": {"food": 99999.0}, "location": [1, 0, 2]})["ok"] and o.snapshot() == before, "Camp cannot conjure goods")
	var army_food: float = c.army_supplies["food"]
	resources = c.resources.duplicate()
	check(o.record_encounter("british", "british", {"member_ids": ["patriot_00001", "patriot_00002"], "goods": {"food": 10.0, "ammunition": 20.0}, "location": [10.0, 0.0, 20.0]})["ok"], "Actual escaped people and carried goods form camp")
	check(c.city_occupied and c.resources == resources and c.army_supplies["food"] == army_food - 10.0 and o.get_state()["camp_manifest"]["goods"]["food"] == 10.0, "Occupation seals village inventory and transfers carried food once")
	before = o.snapshot()
	check(not o.record_encounter("patriots", "patriots")["ok"] and o.snapshot() == before, "Encounter outcome cannot replay")
	var restored_c = Campaign.new()
	var restored_o = Opening.new()
	check(restored_o.restore(restored_c, pack, JSON.parse_string(JSON.stringify(before))), "Occupied camp save restores sealed inventory and manifest")


func _test_restore_rejection() -> void:
	var pair := departure()
	var c = pair[0]
	var o = pair[1]
	var before: Dictionary = o.snapshot()
	var invalid: Dictionary = before.duplicate(true)
	invalid["mission"]["hold_remaining"] = -1.0
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Invalid negative hold restore is atomic")
	invalid = before.duplicate(true)
	invalid["campaign"]["resources"]["food"] = -1.0
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Underlying campaign validation is preserved")
	invalid = before.duplicate(true)
	invalid["mission"]["resolved_choices"].erase("flour_book")
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Cannot erase history to replay an earlier cost")
	invalid = before.duplicate(true)
	invalid["content_hash"] = "wrong"
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Content version mismatch rejects without overwrite")
	invalid = before.duplicate(true)
	invalid["mission"]["resolved_choices"]["flour_book"]["reactions"][0]["after"] = 99.0
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Reaction ledger cannot contain an impossible historical delta")
	invalid = before.duplicate(true)
	invalid["mission"]["initial_member_ids"] = ["invented"]
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Opening identities cannot be replaced on load")
	invalid = before.duplicate(true)
	invalid["mission"]["first_delivery"] = {}
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "Later stages require genuine delivery history")
	var bad_pack: Dictionary = pack.duplicate(true)
	bad_pack["companions"][0].erase("voice")
	check(not o.restore(c, bad_pack, before) and o.snapshot() == before, "Malformed cast data is rejected without an indexing error")


func _test_other_branches_and_full_muster() -> void:
	var pair := fresh()
	var c = pair[0]
	var o = pair[1]
	check(c.place_building("farm", c.town_center + Vector3(65, 0, 25)), "Alternative branch builds genuine farm")
	check(o.choose("flour_book", "two_witnesses", context(c))["ok"], "Two witnesses is an executable alternative")
	o.tick(1.0)
	# Funding is supplied only by this capacity fixture, never by the helper.
	c.resources["funds"] = 2000.0
	c.resources["food"] = 500.0
	c.resources["arms"] = 100.0
	check(c.recruit(76, "outside") and c.enlisted == 100, "Capacity fixture uses actual recruiting for every new identity")
	var count: int = c.party.size()
	check(o.choose("forge_book", "board_wage", context(c))["ok"], "Board wages use the second real forge cost")
	check(o.get_state()["stage_id"] == "dispatch" and c.party.size() == count, "Full muster receives credit without creating a 101st person")
	check(o.choose("return_fare", "fodder_terms", context(c))["ok"], "Fodder contract executes its actual food cost")
	o.tick(23.0)
	check(o.choose("last_cart", "cart_passage", context(c, "field"))["ok"], "Alternative cart choice executes")
	o.tick(34.0)
	check(o.record_encounter("patriots", "patriots")["ok"], "Alternative branch records encounter")
	check(o.choose("span_account", "salvage_crew", context(c))["ok"], "Salvage repair executes alternative labor costs")
	check(o.choose("seven_places", "common_table", context(c))["ok"], "Common table executes without independent army")
	check(o.get_state()["resolved_choices"].size() == 6 and o.acknowledge_saved(), "All six alternative choices reach a saved conclusion")


func _test_letter_delivery_conditions() -> void:
	var pair := departure()
	var c = pair[0]
	var o = pair[1]
	check(o.choose("seven_places", "separate_roll", context(c), "patriot_00002")["ok"], "Letter fixture commissions existing people")
	var baseline: Dictionary = o.snapshot()
	var force_id: String = c.autonomous_forces[0]["id"]
	for expectation in ["defer", "decline"]:
		check(o.restore(c, pack, baseline), "Letter branch restores the same real commission")
		c.autonomous_forces[0]["stance"] = "guarding roads" if expectation == "defer" else "seeking recruits"
		c.autonomous_forces[0]["supplies"]["food"] = 0.0 if expectation == "defer" else 28.0
		check(o.request_general(force_id, 1.0)["ok"], "Letter starts in transit")
		var pending: Dictionary = o.snapshot()
		check(o.restore(c, pack, JSON.parse_string(JSON.stringify(pending))), "Pending letter survives save and load")
		o.tick(1.0)
		check(o.get_state()["request_status"][force_id]["answer"] == expectation, "Reply uses actual resources and autonomous stance at delivery: " + expectation)
	check(o.restore(c, pack, baseline), "Casualty letter restores baseline")
	check(o.request_general(force_id, 1.0)["ok"], "Letter leaves before casualty")
	check(c.apply_party_health("patriot_00002", 0.0), "Commissioned commander can truly fall")
	o.tick(1.0)
	var request: Dictionary = o.get_state()["request_status"][force_id]
	check(request["status"] == "undeliverable" and request["reply"].is_empty(), "Dead commander never supplies invented dialogue")
	check(o.restore(c, pack, JSON.parse_string(JSON.stringify(o.snapshot()))), "Undeliverable letter and fallen commander save together")
	check(o.restore(c, pack, baseline), "Fresh casualty case restores baseline")
	check(c.apply_party_health("patriot_00002", 0.0), "Commander falls before sending")
	check(o.request_general(force_id)["ok"] and o.get_state()["request_status"][force_id]["recipient_id"] != "patriot_00002", "New letter identifies the legitimate living successor, never the fallen general")
	check(o.restore(c, pack, baseline), "Handoff corruption case restores baseline")
	var before: Dictionary = o.snapshot()
	var invalid: Dictionary = before.duplicate(true)
	invalid["mission"]["handoffs"] = []
	check(not o.restore(c, pack, invalid) and o.snapshot() == before, "A commission cannot load with its transfer obligation erased")
	check(o.request_general(force_id)["ok"], "Compatibility fixture starts pending letter")
	var legacy: Dictionary = o.snapshot()
	legacy["mission"]["request_status"][force_id].erase("recipient_id")
	legacy["mission"]["request_status"][force_id].erase("reason")
	check(o.restore(c, pack, legacy) and o.get_state()["request_status"][force_id]["recipient_id"] == "patriot_00002", "0.4 letter save gains stable recipient without replaying choice")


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
