extends RefCounted
## Original village-politics content over an existing Campaign RefCounted.
## No scene, input, rendering, battle simulation, network, or file writes occur here.

const SAVE_VERSION := 1
const STAGES := ["bread", "muster", "dispatch", "crossing", "defense", "repairs", "departure", "complete"]
const EVENTS := ["flour_book", "forge_book", "return_fare", "last_cart", "span_account", "seven_places"]
const OWNERS := ["patriots", "british"]

var _campaign
var _pack: Dictionary = {}
var _events: Dictionary = {}
var _state: Dictionary = {}
var _content_hash := ""


func begin(campaign, pack: Dictionary, overlay_new_cast: bool = true) -> Dictionary:
	if not _state.is_empty(): return _failure("This mission already has a campaign history.")
	if not _valid_pack(pack): return _failure("Unsupported or malformed Return Fare content.")
	if campaign.selected_region != 0 or campaign.elapsed_seconds != 0.0 or campaign.party.size() != 24 or campaign.enlisted != 24:
		return _failure("Begin this opening immediately after a new Massachusetts campaign; never overlay a running save.")
	var candidate = _clone(campaign)
	if candidate == null: return _failure("The existing campaign could not be validated.")
	for profile in pack["companions"]:
		if candidate.find_party_member(str(profile["id"])).is_empty(): return _failure("The starting company does not contain the expected stable identities.")
	if overlay_new_cast:
		for profile in pack["companions"]:
			var member: Dictionary = candidate.find_party_member(str(profile["id"]))
			for key in ["name", "age", "trade", "trait", "role", "loyalty", "background", "motive", "flaw", "tension", "relationships", "voice"]:
				member[key] = profile[key].duplicate(true) if profile[key] is Array or profile[key] is Dictionary else profile[key]
			member["history"].append("Joined the Alder Brook company.")
		candidate.officers[0]["name"] = "Gen. " + str(pack["founder"]["name"])
		if not _sync_profiles(candidate): return _failure("The opening identities do not match the campaign schema.")
	var initial_ids: Array[String] = []
	for member in candidate.party: initial_ids.append(str(member["id"]))
	var next_state := {"stage_id": "bread", "resolved_choices": {}, "gates": {}, "encounter_outcome": "", "bridge_owner": "patriots", "village_owner": "patriots", "hold_remaining": 0.0, "inspection_required": false, "external_route_blocked": false, "initial_farms": _staffed_count(candidate, "farm", 3), "initial_member_ids": initial_ids, "food_grew": false, "first_delivery": {}, "wagon_returned": false, "commission_force_id": "", "request_status": {}, "camp_manifest": {}, "handoffs": [], "ledger_saved": false, "overlay_applied": overlay_new_cast, "last_receipt": ""}
	var route := _route(candidate, pack)
	if route.is_empty() or route["status"] != "loading" or float(route["progress"]) != 0.0:
		return _failure("The first wagon must still be at its village depot.")
	route["intact"] = false
	if not campaign.restore(candidate.snapshot()): return _failure("Opening transaction was rejected.")
	_bind(campaign, pack)
	_state = next_state
	return {"ok": true, "stage_id": "bread"}


func get_state() -> Dictionary:
	return _state.duplicate(true)


func event_view(event_id: String, context: Dictionary) -> Dictionary:
	if _state.is_empty() or not _events.has(event_id): return _failure("Unknown scene.")
	var event: Dictionary = _events[event_id]
	var reason := _event_block_reason(event_id, context)
	var present := _present_ids(_campaign, context)
	var speaker_id: String = event["speaker"]
	var speaker: Dictionary = _campaign.find_party_member(speaker_id)
	var available := present.has(speaker_id)
	var choices: Array[Dictionary] = []
	for choice in event["choices"]:
		var view: Dictionary = choice.duplicate(true)
		view["affordable"] = _can_pay(_campaign, str(choice["store"]), choice["cost"])
		view["requires_commander"] = choice["effect"] == "commission"
		choices.append(view)
	return {"ok": true, "id": event_id, "title": event["title"], "situation": event["situation"], "speaker_available": available, "speaker_id": speaker_id if available else "", "speaker_name": str(speaker.get("name", "")) if available else "", "line": event["line"] if available else "", "venue": event["venue"], "choices": choices, "resolved": _state["resolved_choices"].has(event_id), "current_stage": _state["stage_id"], "available": reason.is_empty(), "reason": reason}


func commander_preview(member_id: String) -> Dictionary:
	if _state.is_empty(): return _failure("No opening is active.")
	var candidate = _clone(_campaign)
	if candidate == null: return _failure("Campaign validation failed.")
	var leader: Dictionary = candidate.find_party_member(member_id)
	if leader.is_empty() or leader["status"] != "active" or float(leader["health"]) <= 0.0 or float(leader["loyalty"]) < 60.0:
		return _failure("Choose a living personal companion with at least 60 loyalty.")
	if not candidate.promote_commander(member_id, 6): return _failure("Seven personal companions and the commission supplies are required.")
	var force: Dictionary = candidate.autonomous_forces.back()
	var vacated: Array[String] = []
	for office in _campaign.officers:
		if str(office.get("member_id", "")) in force["member_ids"]: vacated.append(str(office["id"]))
	return {"ok": true, "member_ids": force["member_ids"].duplicate(), "vacated_offices": vacated, "cost": _pack["rules"]["commission"]["cost"].duplicate(), "outside_player_control": true}


func _event_block_reason(event_id: String, context: Dictionary) -> String:
	var event: Dictionary = _events[event_id]
	if _state["resolved_choices"].has(event_id): return "This scene has already been settled."
	if event["stage"] != _state["stage_id"]: return "This proposal belongs to another stage of the opening."
	if context.get("venue", "") != event["venue"] or not context.get("present_member_ids") is Array: return "Travel to the actual council or field meeting."
	if _state["village_owner"] != "patriots" or _campaign.city_occupied: return "The occupied village cannot settle this proposal."
	if event_id == "span_account" and _state["bridge_owner"] != "patriots": return "Recover the crossing before commissioning repairs."
	return ""


func choose(event_id: String, choice_id: String, context: Dictionary, commander_id: String = "") -> Dictionary:
	if _state.is_empty() or not _events.has(event_id): return _failure("Unknown scene.")
	if _state["resolved_choices"].has(event_id): return _failure("This scene has already been settled.")
	var event: Dictionary = _events[event_id]
	if event["stage"] != _state["stage_id"]: return _failure("This proposal belongs to another stage of the opening.")
	if context.get("venue", "") != event["venue"] or not context.get("present_member_ids") is Array:
		return _failure("Confirm the actual council or field location and present companions.")
	if _state["village_owner"] != "patriots" or _campaign.city_occupied: return _failure("The occupied village cannot settle this proposal.")
	if event_id == "span_account" and _state["bridge_owner"] != "patriots": return _failure("Recover the crossing before commissioning repairs.")
	var choice := _choice(event, choice_id)
	if choice.is_empty(): return _failure("Unknown choice.")
	if not _can_pay(_campaign, str(choice["store"]), choice["cost"]): return _failure("The named store cannot afford this proposal. Nothing has changed.")
	var present := _present_ids(_campaign, context)
	var candidate = _clone(_campaign)
	if candidate == null: return _failure("Campaign validation failed.")
	var next_state: Dictionary = _state.duplicate(true)
	var handoff: Dictionary = {}
	var force_id := ""
	if choice["effect"] == "commission":
		var leader: Dictionary = candidate.find_party_member(commander_id)
		if leader.is_empty() or leader["status"] != "active" or float(leader["health"]) <= 0.0 or float(leader["loyalty"]) < float(_pack["rules"]["commission"]["min_loyalty"]):
			return _failure("Choose a living personal companion with at least 60 loyalty before this decision.")
		if candidate.get_active_party().size() < 7: return _failure("The commission needs seven distinct living personal companions.")
		var resources_before: Dictionary = candidate.resources.duplicate(true)
		var offices_before: Array = candidate.officers.duplicate(true)
		if not candidate.promote_commander(commander_id, 6): return _failure("The existing campaign could not make this commission.")
		# promote_commander performs THE single event debit. Never pay the displayed cost again.
		for key in choice["cost"]:
			if not is_equal_approx(float(resources_before[key]) - float(candidate.resources[key]), float(choice["cost"][key])):
				return _failure("The engine commission cost differs from this content version.")
		var force: Dictionary = candidate.autonomous_forces.back()
		force_id = str(force["id"])
		var vacated: Array[String] = []
		for office in offices_before:
			if str(office.get("member_id", "")) in force["member_ids"]: vacated.append(str(office["id"]))
		handoff = {"id": "seven_places:" + force_id, "force_id": force_id, "commander_id": commander_id, "member_ids": force["member_ids"].duplicate(), "vacated_offices": vacated, "acknowledged": false}
		next_state["handoffs"].append(handoff)
		next_state["commission_force_id"] = force_id
	else:
		var inventory: Dictionary = candidate.resources if choice["store"] == "village" else candidate.army_supplies
		for key in choice["cost"]: inventory[key] = float(inventory[key]) - float(choice["cost"][key])
	var reactions: Array[Dictionary] = []
	for reaction in choice["loyalty"]:
		var member_id: String = reaction["target"]
		if not present.has(member_id): continue
		var member: Dictionary = candidate.find_party_member(member_id)
		var before := float(member["loyalty"])
		member["loyalty"] = clampf(before + float(reaction["delta"]), 0.0, 100.0)
		member["history"].append(str(event["title"]) + ": " + str(choice["receipt"]))
		reactions.append({"member_id": member_id, "before": before, "after": member["loyalty"]})
	candidate.community_support = clampf(candidate.community_support + float(choice["support"]), 0.0, 100.0)
	if not _sync_profiles(candidate): return _failure("The reaction transaction failed campaign validation.")
	if choice["effect"] == "hold_route": next_state["hold_remaining"] = float(choice["hold_seconds"])
	if choice["effect"] == "repair_route": next_state["inspection_required"] = false
	next_state["resolved_choices"][event_id] = {"choice_id": choice_id, "store": choice["store"], "cost": choice["cost"].duplicate(), "reactions": reactions, "force_id": force_id, "receipt": choice["receipt"], "at_seconds": candidate.elapsed_seconds}
	next_state["last_receipt"] = str(choice["receipt"])
	_set_gate(candidate, next_state)
	if not _campaign.restore(candidate.snapshot()): return _failure("The decision could not be committed.")
	_state = next_state
	_advance_stage()
	return {"ok": true, "event_id": event_id, "choice_id": choice_id, "receipt": choice["receipt"], "handoff": handoff.duplicate(true), "stage_id": _state["stage_id"]}


func tick(delta: float) -> void:
	if _state.is_empty() or not is_finite(delta) or delta <= 0.0: return
	# Small pieces let the real Campaign's fixed-second ticks stop and resume inside a long frame.
	var remaining := delta
	while remaining > 0.000001:
		var part := minf(remaining, 0.25)
		_set_gate(_campaign, _state)
		var route := _route(_campaign, _pack)
		var old_status: String = route["status"]
		var old_cargo: Dictionary = route["cargo"].duplicate()
		var old_food := float(_campaign.resources["food"])
		var previous_tick: float = _campaign.elapsed_seconds
		_campaign.step(part)
		if _campaign.city_occupied and _campaign.elapsed_seconds > previous_tick and not _state.camp_manifest.is_empty():
			var carried: Dictionary = _state.camp_manifest.goods
			if carried.has("food"):
				carried.food = maxf(0.0, float(carried.food) - _campaign.enlisted * 0.004)
		_state["hold_remaining"] = maxf(0.0, float(_state["hold_remaining"]) - part)
		if _staffed_count(_campaign, "farm", 3) > int(_state["initial_farms"]) and float(_campaign.resources["food"]) > old_food + 0.00001: _state["food_grew"] = true
		if old_status == "outbound" and route["status"] == "returning" and float(old_cargo["food"]) + float(old_cargo["ammunition"]) > 0.0 and _state["first_delivery"].is_empty():
			_state["first_delivery"] = {"cargo": old_cargo, "at_seconds": _campaign.elapsed_seconds}
		if old_status == "returning" and route["status"] == "loading" and not _state["first_delivery"].is_empty(): _state["wagon_returned"] = true
		_tick_requests(part)
		_advance_stage()
		remaining -= part
	_set_gate(_campaign, _state)


func set_route_blocked(blocked: bool) -> void:
	if _state.is_empty(): return
	_state["external_route_blocked"] = blocked
	_set_gate(_campaign, _state)


func record_encounter(bridge_owner: String, village_owner: String, camp_manifest: Dictionary = {}) -> Dictionary:
	if _state.is_empty() or _state["stage_id"] != "defense" or not _state["encounter_outcome"].is_empty(): return _failure("No unresolved opening encounter is waiting.")
	if bridge_owner not in OWNERS or village_owner not in OWNERS: return _failure("Unknown site owner.")
	var candidate = _clone(_campaign)
	var manifest: Dictionary = {}
	if village_owner == "british":
		var checked := _prepare_camp_manifest(candidate, camp_manifest)
		if not checked["ok"]: return checked
		manifest = checked["manifest"]
		for key in manifest["goods"]: candidate.army_supplies[key] = float(candidate.army_supplies[key]) - float(manifest["goods"][key])
	var next: Dictionary = _state.duplicate(true)
	next["bridge_owner"] = bridge_owner
	next["village_owner"] = village_owner
	next["encounter_outcome"] = "occupied" if village_owner == "british" else "withdrawn" if bridge_owner == "british" else "held"
	next["inspection_required"] = true
	next["camp_manifest"] = manifest
	candidate.city_occupied = village_owner == "british"
	_set_gate(candidate, next)
	if not _campaign.restore(candidate.snapshot()): return _failure("Encounter state could not be committed.")
	_state = next
	_advance_stage()
	return {"ok": true, "outcome": _state["encounter_outcome"], "stage_id": _state["stage_id"]}


func update_world_control(bridge_owner: String, village_owner: String) -> bool:
	if _state.is_empty() or bridge_owner not in OWNERS or village_owner not in OWNERS: return false
	_state["bridge_owner"] = bridge_owner
	_state["village_owner"] = village_owner
	_campaign.city_occupied = village_owner == "british"
	_set_gate(_campaign, _state)
	return true


func pending_handoffs() -> Array:
	var result: Array = []
	for handoff in _state.get("handoffs", []):
		if not handoff["acknowledged"]: result.append(handoff.duplicate(true))
	return result


func acknowledge_handoff(handoff_id: String) -> bool:
	for handoff in _state.get("handoffs", []):
		if handoff["id"] == handoff_id and not handoff["acknowledged"]:
			handoff["acknowledged"] = true
			return true
	return false


func request_general(force_id: String, delivery_seconds: float = 5.0) -> Dictionary:
	if _state.is_empty() or force_id.is_empty() or force_id != _state["commission_force_id"] or not is_finite(delivery_seconds) or delivery_seconds < 0.0:
		return _failure("No commissioned general is available for this letter.")
	if _state["request_status"].has(force_id): return _failure("This letter already has a record.")
	if not _general_available(_campaign, force_id): return _failure("The commissioned commander is no longer available.")
	_state["request_status"][force_id] = {"request_id": "home_road", "recipient_id": _force(_campaign, force_id)["commander_id"], "status": "pending", "remaining": delivery_seconds, "answer": "", "reply": "", "reason": ""}
	_tick_requests(0.0)
	return {"ok": true, "request": _state["request_status"][force_id].duplicate(true)}


func acknowledge_saved() -> bool:
	if _state.is_empty() or not _state["resolved_choices"].has("seven_places") or not pending_handoffs().is_empty(): return false
	_state["ledger_saved"] = true
	_advance_stage()
	return true


func snapshot(for_save: bool = false) -> Dictionary:
	if _state.is_empty(): return {}
	var mission: Dictionary = _state.duplicate(true)
	if for_save and mission["stage_id"] == "departure" and mission["resolved_choices"].has("seven_places") and pending_handoffs().is_empty():
		mission["ledger_saved"] = true
		mission["gates"]["departure"] = true
		mission["stage_id"] = "complete"
	return {"version": SAVE_VERSION, "pack_id": _pack["pack_id"], "content_hash": _content_hash, "campaign": _campaign.snapshot(), "mission": mission}


func restore(campaign, pack: Dictionary, payload: Dictionary) -> bool:
	if not _valid_pack(pack) or payload.get("version") != SAVE_VERSION or payload.get("pack_id") != pack["pack_id"] or payload.get("content_hash") != JSON.stringify(pack).sha256_text() or not payload.get("campaign") is Dictionary or not payload.get("mission") is Dictionary:
		return false
	var candidate = campaign.get_script().new()
	if not candidate.restore(payload["campaign"]): return false
	if not _valid_mission(payload["mission"], candidate, pack): return false
	if not campaign.restore(candidate.snapshot()): return false
	_bind(campaign, pack)
	_state = payload["mission"].duplicate(true)
	# 0.4 pending letters predate recipient tracking. That build has no independent
	# combat deaths, so its current commander is still the intended recipient.
	for force_id in _state["request_status"]:
		var request: Dictionary = _state["request_status"][force_id]
		if not request.has("recipient_id"): request["recipient_id"] = _force(_campaign, force_id)["commander_id"]
		if not request.has("reason"): request["reason"] = ""
	_set_gate(_campaign, _state)
	return true


func refresh_progress() -> void:
	# Re-evaluate after instantaneous actions without advancing the paused game clock.
	_advance_stage()


func _advance_stage() -> void:
	if _state.is_empty(): return
	var stage: String = _state["stage_id"]
	var passed := false
	match stage:
		"bread": passed = _state["resolved_choices"].has("flour_book") and _state["food_grew"] and _staffed_count(_campaign, "farm", 3) > int(_state["initial_farms"]) and _staffed_count(_campaign, "depot", 2) > 0
		"muster":
			var recruited: bool = _campaign.get_active_party().size() >= _campaign.PARTY_CAP
			for member in _campaign.get_active_party():
				if not str(member["id"]) in _state["initial_member_ids"]: recruited = true
			passed = _state["resolved_choices"].has("forge_book") and recruited and _two_field_officers(_campaign) and _staffed_count(_campaign, "depot", 2) > 0
		"dispatch": passed = _state["resolved_choices"].has("return_fare") and not _state["first_delivery"].is_empty()
		"crossing": passed = _state["resolved_choices"].has("last_cart") and _state["wagon_returned"] and float(_state["hold_remaining"]) <= 0.0
		"defense": passed = not _state["encounter_outcome"].is_empty()
		"repairs": passed = _state["resolved_choices"].has("span_account") and _state["bridge_owner"] == "patriots" and _state["village_owner"] == "patriots" and not _state["inspection_required"]
		"departure": passed = _state["resolved_choices"].has("seven_places") and _state["ledger_saved"] and pending_handoffs().is_empty()
	if passed:
		_state["gates"][stage] = true
		_state["stage_id"] = STAGES[STAGES.find(stage) + 1]
	_set_gate(_campaign, _state)


func _set_gate(campaign, state: Dictionary) -> void:
	var route := _route(campaign, _pack)
	if route.is_empty(): return
	var awaiting_cart: bool = state["stage_id"] == "crossing" and not state["resolved_choices"].has("last_cart")
	route["intact"] = state["resolved_choices"].has("return_fare") and state["stage_id"] != "defense" and not awaiting_cart and float(state["hold_remaining"]) <= 0.0 and not state["inspection_required"] and not state["external_route_blocked"] and state["bridge_owner"] == "patriots" and state["village_owner"] == "patriots" and not campaign.city_occupied and _staffed_count(campaign, "depot", 2) > 0


func _tick_requests(delta: float) -> void:
	for force_id in _state.get("request_status", {}):
		var request: Dictionary = _state["request_status"][force_id]
		if request["status"] != "pending": continue
		request["remaining"] = maxf(0.0, float(request["remaining"]) - delta)
		if float(request["remaining"]) > 0.0: continue
		if not _general_available(_campaign, force_id, str(request["recipient_id"])):
			request["status"] = "undeliverable"
			request["reason"] = "The commissioned commander is no longer available."
			continue
		var force := _force(_campaign, force_id)
		var answer := "decline"
		if not force.is_empty():
			if float(force["supplies"]["food"]) < int(force["strength"]) * 2.0: answer = "defer"
			elif str(force["stance"]).replace(" ", "_") == "guarding_roads": answer = "accept"
		for variant in _pack["rules"]["commission"]["request"]["answers"]:
			if variant["id"] == answer: request["reply"] = variant["reply"]
		request["answer"] = answer
		request["status"] = "answered"


func _prepare_camp_manifest(candidate, supplied: Dictionary) -> Dictionary:
	if not supplied.get("member_ids") is Array or not supplied.get("goods") is Dictionary or not supplied.get("location") is Array or supplied["location"].size() != 3:
		return _failure("Occupation requires the actual escaped people, army-carried goods, and camp location.")
	var seen: Dictionary = {}
	for member_id in supplied["member_ids"]:
		if not member_id is String or seen.has(member_id): return _failure("Camp identities must be distinct.")
		var member: Dictionary = candidate.find_party_member(member_id)
		if member.is_empty() or member["status"] != "active" or float(member["health"]) <= 0.0: return _failure("Only living personal companions can be recorded as escaped.")
		seen[member_id] = true
	for key in supplied["goods"]:
		if key not in ["food", "ammunition"] or not _nonnegative(supplied["goods"][key]) or float(supplied["goods"][key]) > float(candidate.army_supplies[key]): return _failure("The camp cannot receive goods that did not escape from company stores.")
	for coordinate in supplied["location"]:
		if not _number(coordinate) or not is_finite(float(coordinate)): return _failure("Camp location is invalid.")
	return {"ok": true, "manifest": {"member_ids": supplied["member_ids"].duplicate(), "goods": supplied["goods"].duplicate(), "location": supplied["location"].duplicate(), "source": "army", "recorded_at": candidate.elapsed_seconds}}


func _bind(campaign, pack: Dictionary) -> void:
	_campaign = campaign
	_pack = pack.duplicate(true)
	_content_hash = JSON.stringify(pack).sha256_text()
	_events.clear()
	for event in _pack["events"]: _events[event["id"]] = event


func _clone(campaign):
	var clone = campaign.get_script().new()
	return clone if clone.restore(campaign.snapshot()) else null


func _sync_profiles(campaign) -> bool:
	for office in campaign.officers:
		var member_id: String = office.get("member_id", "")
		if member_id.is_empty(): continue
		var member: Dictionary = campaign.find_party_member(member_id)
		if member.is_empty(): return false
		office["name"] = ("Lt. " if office["role"] == "lieutenant" else "Sgt. ") + str(member["name"])
		for key in ["health", "loyalty", "status", "age"]: office[key] = member[key]
	for force in campaign.autonomous_forces:
		var total := 0.0
		var count := 0
		for member_id in force["member_ids"]:
			var member: Dictionary = campaign.find_party_member(str(member_id))
			if member["status"] == "independent" and float(member["health"]) > 0.0:
				total += float(member["loyalty"])
				count += 1
		force["loyalty"] = total / count if count > 0 else 0.0
	return campaign.restore(campaign.snapshot())


func _present_ids(campaign, context: Dictionary) -> Dictionary:
	var present: Dictionary = {}
	if not context.get("present_member_ids") is Array: return present
	for member_id in context["present_member_ids"]:
		if not member_id is String: continue
		var member: Dictionary = campaign.find_party_member(member_id)
		if not member.is_empty() and member["status"] == "active" and float(member["health"]) > 0.0: present[member_id] = true
	return present


func _can_pay(campaign, store: String, cost: Dictionary) -> bool:
	var inventory: Dictionary = campaign.resources if store == "village" else campaign.army_supplies
	for key in cost:
		if not inventory.has(key) or float(inventory[key]) < float(cost[key]): return false
	return true


func _choice(event: Dictionary, choice_id: String) -> Dictionary:
	for choice in event["choices"]:
		if choice["id"] == choice_id: return choice
	return {}


func _route(campaign, pack: Dictionary) -> Dictionary:
	var route_id: String = pack.get("mission", {}).get("route_id", "village_army")
	for route in campaign.supply_routes:
		if route["id"] == route_id: return route
	return {}


func _force(campaign, force_id: String) -> Dictionary:
	for force in campaign.autonomous_forces:
		if force["id"] == force_id: return force
	return {}


func _general_available(campaign, force_id: String, recipient_id: String = "") -> bool:
	var force := _force(campaign, force_id)
	if force.is_empty(): return false
	var id: String = str(force["commander_id"]) if recipient_id.is_empty() else recipient_id
	if str(force["commander_id"]) != id: return false
	var commander: Dictionary = campaign.find_party_member(id)
	return not commander.is_empty() and commander["status"] == "independent" and float(commander["health"]) > 0.0


func _staffed_count(campaign, kind: String, workers: int) -> int:
	var total := 0
	for building in campaign.buildings:
		if building["kind"] == kind and int(building["workers"]) >= workers: total += 1
	return total


func _two_field_officers(campaign) -> bool:
	var ids: Dictionary = {}
	for office in campaign.officers:
		if office["role"] not in ["lieutenant", "sergeant"]: continue
		var member: Dictionary = campaign.find_party_member(str(office["member_id"]))
		if member.is_empty() or member["status"] != "active" or float(member["health"]) <= 0.0 or ids.has(member["id"]): return false
		ids[member["id"]] = true
	return ids.size() == 2


func _valid_pack(pack: Dictionary) -> bool:
	if pack.get("pack_id") != "alder_brook" or not pack.get("events") is Array or pack["events"].size() != 6 or not pack.get("companions") is Array or not pack.get("rules") is Dictionary or not pack.get("mission") is Dictionary: return false
	if not pack.get("founder") is Dictionary or not pack["founder"].get("name") is String or pack["mission"].get("route_id") != "village_army": return false
	var profile_ids: Dictionary = {}
	for profile in pack["companions"]:
		if not profile is Dictionary or not profile.get("id") is String or profile_ids.has(profile["id"]): return false
		profile_ids[profile["id"]] = true
		for key in ["name", "trade", "trait", "role", "background", "motive", "flaw", "tension", "voice"]:
			if not profile.get(key) is String: return false
		if not _nonnegative(profile.get("loyalty")) or float(profile["loyalty"]) > 100.0 or not _nonnegative(profile.get("age")) or not profile.get("relationships") is Array: return false
	var commission = pack["rules"].get("commission")
	if not commission is Dictionary or commission.get("min_loyalty") != 60.0 or commission.get("volunteers") != 6.0 or not commission.get("request") is Dictionary: return false
	var request: Dictionary = commission["request"]
	if request.get("id") != "home_road" or not request.get("answers") is Array or request["answers"].size() != 3: return false
	var answer_ids: Dictionary = {}
	for answer in request["answers"]:
		if not answer is Dictionary or answer.get("id") not in ["accept", "defer", "decline"] or answer_ids.has(answer["id"]) or not answer.get("reply") is String: return false
		answer_ids[answer["id"]] = true
	var seen: Dictionary = {}
	var event_stages := {"flour_book": "bread", "forge_book": "muster", "return_fare": "dispatch", "last_cart": "crossing", "span_account": "repairs", "seven_places": "departure"}
	for event in pack["events"]:
		if not event is Dictionary or event.get("id") not in EVENTS or seen.has(event["id"]) or event.get("stage") != event_stages[event["id"]] or event.get("once") != true or not event.get("choices") is Array or event["choices"].size() != 2: return false
		seen[event["id"]] = true
		for key in ["title", "speaker", "line", "situation", "venue"]:
			if not event.get(key) is String: return false
		if not profile_ids.has(event["speaker"]) or event["venue"] != ("field" if event["id"] == "last_cart" else "council"): return false
		var choices: Dictionary = {}
		for choice in event["choices"]:
			if not choice is Dictionary or not choice.get("id") is String or choices.has(choice["id"]) or not choice.get("cost") is Dictionary or not choice.get("loyalty") is Array: return false
			choices[choice["id"]] = true
			if not choice.get("label") is String or not choice.get("receipt") is String: return false
			if choice.get("store") not in ["village", "army"] or choice.get("effect") not in ["spend", "hold_route", "repair_route", "commission"] or not _number(choice.get("support")) or not _nonnegative(choice.get("hold_seconds")): return false
			for key in choice["cost"]:
				if key not in ["food", "timber", "funds", "arms", "ammunition"] or not _nonnegative(choice["cost"][key]): return false
				if choice["store"] == "army" and key not in ["food", "ammunition"]: return false
			for reaction in choice["loyalty"]:
				if not reaction is Dictionary or not reaction.get("target") is String or not profile_ids.has(reaction["target"]) or not _number(reaction.get("delta")): return false
	return pack["rules"].get("commission", {}).get("cost") == {"funds": 57.0, "food": 28.0, "ammunition": 42.0}


func _valid_mission(state: Dictionary, campaign, pack: Dictionary) -> bool:
	for key in ["stage_id", "encounter_outcome", "bridge_owner", "village_owner", "commission_force_id", "last_receipt"]:
		if not state.get(key) is String: return false
	if state["stage_id"] not in STAGES or state["bridge_owner"] not in OWNERS or state["village_owner"] not in OWNERS or state["encounter_outcome"] not in ["", "held", "withdrawn", "occupied"]: return false
	if campaign.city_occupied != (state["village_owner"] == "british") or _route(campaign, pack).is_empty(): return false
	for key in ["inspection_required", "external_route_blocked", "food_grew", "wagon_returned", "ledger_saved", "overlay_applied"]:
		if not state.get(key) is bool: return false
	if not _nonnegative(state.get("hold_remaining")) or float(state["hold_remaining"]) > 12.0 or not _nonnegative(state.get("initial_farms")): return false
	for key in ["resolved_choices", "gates", "first_delivery", "request_status", "camp_manifest"]:
		if not state.get(key) is Dictionary: return false
	if not state.get("initial_member_ids") is Array or not state.get("handoffs") is Array: return false
	if state["initial_member_ids"].size() != 24 or float(state["initial_farms"]) != floorf(float(state["initial_farms"])): return false
	var initial_seen: Dictionary = {}
	for member_id in state["initial_member_ids"]:
		if not member_id is String or initial_seen.has(member_id) or campaign.find_party_member(member_id).is_empty(): return false
		initial_seen[member_id] = true
	var stages_before := STAGES.find(str(state["stage_id"]))
	if stages_before >= STAGES.find("muster") and not state["food_grew"]: return false
	if stages_before >= STAGES.find("crossing") and state["first_delivery"].is_empty(): return false
	if stages_before >= STAGES.find("defense") and not state["wagon_returned"]: return false
	if stages_before < STAGES.find("repairs") and not state["encounter_outcome"].is_empty(): return false
	if not state["first_delivery"].is_empty():
		var delivery: Dictionary = state["first_delivery"]
		if not delivery.get("cargo") is Dictionary or not _nonnegative(delivery.get("at_seconds")) or float(delivery["at_seconds"]) > campaign.elapsed_seconds: return false
		if delivery["cargo"].size() != 2 or not _nonnegative(delivery["cargo"].get("food")) or not _nonnegative(delivery["cargo"].get("ammunition")) or float(delivery["cargo"]["food"]) + float(delivery["cargo"]["ammunition"]) <= 0.0: return false
	for i in range(stages_before):
		if state["gates"].get(STAGES[i]) != true: return false
	for stage in state["gates"]:
		if stage not in STAGES or state["gates"][stage] != true or STAGES.find(stage) >= stages_before: return false
	var lookup: Dictionary = {}
	for event in pack["events"]: lookup[event["id"]] = event
	for event_id in state["resolved_choices"]:
		if not lookup.has(event_id): return false
		var record = state["resolved_choices"][event_id]
		if not record is Dictionary or not record.get("choice_id") is String: return false
		var chosen := _choice(lookup[event_id], record["choice_id"])
		if chosen.is_empty() or STAGES.find(str(lookup[event_id]["stage"])) > stages_before or record.get("store") != chosen["store"] or record.get("cost") != chosen["cost"] or record.get("receipt") != chosen["receipt"] or not record.get("force_id") is String or not _nonnegative(record.get("at_seconds")) or float(record["at_seconds"]) > campaign.elapsed_seconds or not record.get("reactions") is Array: return false
		if chosen["effect"] != "commission" and not record["force_id"].is_empty(): return false
		var reacted: Dictionary = {}
		for reaction in record["reactions"]:
			if not reaction is Dictionary or not reaction.get("member_id") is String or campaign.find_party_member(reaction["member_id"]).is_empty() or not _nonnegative(reaction.get("before")) or not _nonnegative(reaction.get("after")) or float(reaction["before"]) > 100 or float(reaction["after"]) > 100: return false
			if reacted.has(reaction["member_id"]): return false
			reacted[reaction["member_id"]] = true
			var reaction_matches := false
			for expected in chosen["loyalty"]:
				if expected["target"] == reaction["member_id"] and is_equal_approx(clampf(float(reaction["before"]) + float(expected["delta"]), 0.0, 100.0), float(reaction["after"])): reaction_matches = true
			if not reaction_matches: return false
	for event_id in lookup:
		if event_id == "span_account" and state.has("recovery_repair"): continue
		if STAGES.find(str(lookup[event_id]["stage"])) < stages_before and not state["resolved_choices"].has(event_id): return false
	if state.has("recovery_repair"):
		if state["recovery_repair"] not in ["reopen_the_span","mend_roofs_first"] or state["stage_id"] not in ["departure","complete"]: return false
		if state["resolved_choices"].has("span_account") or state["encounter_outcome"] not in ["withdrawn","occupied"] or state["inspection_required"]: return false
		if state["bridge_owner"] != "patriots" or state["village_owner"] != "patriots": return false
	if stages_before >= STAGES.find("repairs") and state["encounter_outcome"].is_empty(): return false
	var commissioned: bool = state["resolved_choices"].get("seven_places", {}).get("choice_id", "") == "separate_roll"
	if commissioned:
		if state["commission_force_id"].is_empty() or _force(campaign, state["commission_force_id"]).is_empty() or state["resolved_choices"]["seven_places"]["force_id"] != state["commission_force_id"] or state["handoffs"].size() != 1: return false
	elif not state["commission_force_id"].is_empty() or not state["handoffs"].is_empty() or not state["request_status"].is_empty(): return false
	if float(state["hold_remaining"]) > 0.0 and (state["stage_id"] != "crossing" or state["resolved_choices"].get("last_cart", {}).get("choice_id", "") != "cart_passage"): return false
	if state["ledger_saved"] and not state["resolved_choices"].has("seven_places"): return false
	if state["stage_id"] == "complete" and not state["ledger_saved"]: return false
	var handoff_ids: Dictionary = {}
	for handoff in state["handoffs"]:
		if not handoff is Dictionary or not handoff.get("id") is String or handoff_ids.has(handoff["id"]) or not handoff.get("acknowledged") is bool or not handoff.get("member_ids") is Array or not handoff.get("vacated_offices") is Array or _force(campaign, str(handoff.get("force_id", ""))).is_empty(): return false
		handoff_ids[handoff["id"]] = true
		var force := _force(campaign, handoff["force_id"])
		if handoff["id"] != "seven_places:" + str(state["commission_force_id"]) or handoff["force_id"] != state["commission_force_id"] or handoff["member_ids"].size() != 7: return false
		if handoff.has("commander_id") and (not handoff["commander_id"] is String or handoff["commander_id"] not in handoff["member_ids"]): return false
		if state["stage_id"] == "complete" and not handoff["acknowledged"]: return false
		var transferred: Dictionary = {}
		for member_id in handoff["member_ids"]:
			if not member_id is String or transferred.has(member_id) or not member_id in force["member_ids"]: return false
			transferred[member_id] = true
		for office_id in handoff["vacated_offices"]:
			if office_id not in ["lieutenant", "sergeant"]: return false
	for force_id in state["request_status"]:
		var request = state["request_status"][force_id]
		if force_id != state["commission_force_id"] or not request is Dictionary or request.get("request_id") != "home_road" or request.get("status") not in ["pending", "answered", "undeliverable"] or not _nonnegative(request.get("remaining")) or request.get("answer") not in ["", "accept", "defer", "decline"] or not request.get("reply") is String or not request.get("reason", "") is String: return false
		if request.has("recipient_id") and (not request["recipient_id"] is String or request["recipient_id"] not in _force(campaign, force_id)["member_ids"]): return false
		if request["status"] == "pending" and (float(request["remaining"]) <= 0.0 or not request["answer"].is_empty() or not request["reply"].is_empty()): return false
		if request["status"] == "undeliverable" and (float(request["remaining"]) != 0.0 or not request["answer"].is_empty() or not request["reply"].is_empty() or request.get("reason") != "The commissioned commander is no longer available."): return false
		if request["status"] != "undeliverable" and not request.get("reason", "").is_empty(): return false
		if request["status"] == "answered":
			if float(request["remaining"]) != 0.0 or request["answer"].is_empty(): return false
			var reply_matches := false
			for answer in pack["rules"]["commission"]["request"]["answers"]:
				if answer["id"] == request["answer"] and answer["reply"] == request["reply"]: reply_matches = true
			if not reply_matches: return false
	if not state["camp_manifest"].is_empty():
		var manifest: Dictionary = state["camp_manifest"]
		if state["encounter_outcome"] != "occupied" or manifest.get("source") != "army" or not manifest.get("member_ids") is Array or not manifest.get("goods") is Dictionary or not manifest.get("location") is Array or manifest["location"].size() != 3 or not _nonnegative(manifest.get("recorded_at")) or float(manifest["recorded_at"]) > campaign.elapsed_seconds: return false
		var escaped: Dictionary = {}
		for member_id in manifest["member_ids"]:
			if not member_id is String or escaped.has(member_id) or campaign.find_party_member(member_id).is_empty(): return false
			escaped[member_id] = true
		for key in manifest["goods"]:
			if key not in ["food", "ammunition"] or not _nonnegative(manifest["goods"][key]): return false
		for coordinate in manifest["location"]:
			if not _number(coordinate): return false
	elif state["encounter_outcome"] == "occupied": return false
	return true


static func _failure(reason: String) -> Dictionary:
	return {"ok": false, "reason": reason}


static func _number(value: Variant) -> bool:
	return (value is int or value is float) and is_finite(float(value))


static func _nonnegative(value: Variant) -> bool:
	return _number(value) and float(value) >= 0.0

# The relief committee uses the same accounts as the opening. Never debit the wagon here.
func spend_carried(cost: Dictionary) -> bool:
	if _state.get("stage_id") != "repairs" or _state.get("bridge_owner") != "british": return false
	var pocket: Dictionary = _state.camp_manifest.goods if _campaign.city_occupied else _campaign.army_supplies
	for key in cost:
		if key not in ["food","ammunition"] or not _nonnegative(cost[key]) or pocket.get(key,0) < cost[key]: return false
	for key in cost: pocket[key] = float(pocket.get(key,0)) - float(cost[key])
	return true

func retake_sites() -> bool:
	if _state.get("stage_id") != "repairs" or _state.get("bridge_owner") != "british" or _campaign.enlisted < 1: return false
	if _campaign.city_occupied:
		var goods: Dictionary = _state.camp_manifest.goods
		for key in goods:
			_campaign.army_supplies[key] += goods[key]
			goods[key] = 0.0
	return update_world_control("patriots","patriots")

func recovery_repair(choice_id: String, hold_seconds: float) -> bool:
	if _state.get("stage_id") != "repairs" or _state.get("bridge_owner") != "patriots" or _campaign.city_occupied: return false
	if _state.encounter_outcome not in ["withdrawn","occupied"] or not _state.inspection_required: return false
	if choice_id not in ["reopen_the_span","mend_roofs_first"] or hold_seconds != (16.0 if choice_id == "mend_roofs_first" else 0.0): return false
	_state.recovery_repair = choice_id
	_state.inspection_required = false
	_state.gates.repairs = true
	_state.stage_id = "departure"
	set_route_blocked(hold_seconds > 0)
	return true
