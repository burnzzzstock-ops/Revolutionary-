extends RefCounted
## Recovery history and labor timers. Campaign/ReturnFare retain every real store.

const SAVE_VERSION := 1
const PHASES := ["withdrawal", "winter_camp", "retake", "return_home", "complete"]
const ORDER := {"withdrawal": ["chalked_manifest", "lanterns_at_the_fork"], "winter_camp": ["sailcloth_ledger", "borrowed_kettle"], "return_home": ["mill_notches", "quiet_shavings"]}

var _campaign
var _story
var _pack: Dictionary = {}
var _events: Dictionary = {}
var _state: Dictionary = {}
var _hash := ""
var _context: Dictionary = {"venue": "", "present_member_ids": []}


func begin(campaign, story, pack: Dictionary) -> Dictionary:
	if not _state.is_empty(): return _failure("This recovery already has a history.")
	if not _valid_pack(pack): return _failure("Unsupported recovery content.")
	var parent: Dictionary = story.get_state()
	if parent.get("stage_id") != "repairs" or parent.get("encounter_outcome") not in ["withdrawn", "occupied"] or parent.get("bridge_owner") != "british" or not parent.get("inspection_required", false): return _failure("Record the actual lost crossing before beginning recovery.")
	if campaign.city_occupied != (parent["encounter_outcome"] == "occupied"): return _failure("Occupation and recovery records disagree.")
	if campaign.city_occupied and (not parent.get("camp_manifest") is Dictionary or not parent["camp_manifest"].get("goods") is Dictionary): return _failure("Record the goods and people that actually reached camp.")
	_bind(campaign, story, pack)
	_state = {"phase_id": "withdrawal", "event_id": ORDER.withdrawal[0], "entry_outcome": parent["encounter_outcome"], "resolved_choices": {}, "shift": {}, "shift_uses": {}, "hold_remaining": 0.0, "recovered_sites": false, "elapsed_seconds": 0.0, "last_receipt": ""}
	return {"ok": true, "phase_id": "withdrawal"}


func get_state() -> Dictionary:
	return _state.duplicate(true)


func set_context(venue: String, present_member_ids: Array) -> void:
	_context = {"venue": venue, "present_member_ids": present_member_ids.duplicate()}


func current_event() -> Dictionary:
	if _state.is_empty() or _state["event_id"].is_empty(): return _failure("No recovery proposal is waiting.")
	var event: Dictionary = _events[_state["event_id"]]
	var present := _present_ids()
	var speaker_available: bool = present.has(event["speaker_id"])
	var speaker: Dictionary = _campaign.find_party_member(str(event["speaker_id"]))
	var choices: Array[Dictionary] = []
	for choice in event["choices"]:
		var item: Dictionary = choice.duplicate(true)
		item["affordable"] = _can_pay(str(choice["store"]), choice["cost"])
		choices.append(item)
	var unmet: bool = _state["phase_id"] == "withdrawal" and _both_unaffordable(event)
	if unmet: choices.append({"id": "leave_unmet", "label": "Record the unmet obligation and continue the withdrawal", "store": "army", "cost": {}, "affordable": true, "support": 0, "loyalty": [], "effect": "spend", "hold_seconds": 0})
	var reason := _block_reason(event)
	return {"ok": true, "id": event["id"], "title": event["title"], "venue": event["venue"], "speaker_id": event["speaker_id"] if speaker_available else "", "speaker_available": speaker_available, "speaker_name": speaker.get("name", "") if speaker_available else "", "line": event["line"] if speaker_available else "", "situation": event["situation"] if speaker_available else event["situation_fallback"], "choices": choices, "available": reason.is_empty(), "reason": reason, "can_shift": _can_start_shift(), "shift": _state["shift"].duplicate(true)}


func choose(choice_id: String) -> Dictionary:
	if _state.is_empty() or _state["event_id"].is_empty(): return _failure("No recovery proposal is waiting.")
	var event: Dictionary = _events[_state["event_id"]]
	var reason := _block_reason(event)
	if not reason.is_empty(): return _failure(reason)
	if choice_id == "leave_unmet":
		if _state["phase_id"] != "withdrawal" or not _both_unaffordable(event): return _failure("An unmet obligation is available only when neither withdrawal proposal can be funded.")
		_record(event["id"], {"choice_id": choice_id, "mode": "unmet", "store": "army", "cost": {}, "support": 0.0, "reactions": [], "receipt": "Neither proposal can be supplied. The company records the obligation as unmet.", "at_seconds": _state["elapsed_seconds"]})
		return {"ok": true, "event_id": event["id"], "choice_id": choice_id, "phase_id": _state["phase_id"], "receipt": _state["last_receipt"]}
	var choice := _choice(event, choice_id)
	if choice.is_empty(): return _failure("Unknown recovery choice.")
	if not _can_pay(choice["store"], choice["cost"]): return _failure("The named carried or village store cannot afford this choice. Nothing changed.")
	var result := _commit(choice["store"], choice["cost"], float(choice["support"]), choice["loyalty"], _present_ids(), choice["receipt"])
	if not result["ok"]: return result
	if event["id"] == "quiet_shavings":
		# _block_reason checks every precondition of this synchronous native call.
		if not _story.recovery_repair(choice_id, float(choice["hold_seconds"])): return _failure("The paid recovery repair could not be recorded.")
		_state["hold_remaining"] = float(choice["hold_seconds"])
	_record(event["id"], {"choice_id": choice_id, "mode": "choice", "store": choice["store"], "cost": choice["cost"].duplicate(), "support": choice["support"], "reactions": result["reactions"], "receipt": choice["receipt"], "at_seconds": _state["elapsed_seconds"]})
	return {"ok": true, "event_id": event["id"], "choice_id": choice_id, "phase_id": _state["phase_id"], "receipt": _state["last_receipt"]}


func start_shift() -> Dictionary:
	if not _can_start_shift(): return _failure("A camp shift requires an unaffordable camp proposal, an unused shift, and living camp hands.")
	var workers := _camp_workers()
	workers.resize(mini(workers.size(), 3))
	var cost := {"food": minf(2.0, float(_carried().get("food", 0.0)))}
	if not _story.spend_carried(cost): return _failure("The carried camp kettle could not be issued.")
	var present := _present_ids()
	_state["shift"] = {"event_id": _state["event_id"], "member_ids": workers, "present_ids": present.keys(), "remaining": 90.0, "cost": cost, "started_at": _state["elapsed_seconds"]}
	_state["shift_uses"][_state["event_id"]] = true
	return {"ok": true, "member_ids": workers.duplicate(), "remaining": 90.0}


func get_busy_member_ids() -> Array[String]:
	var result: Array[String] = []
	for member_id in _state.get("shift", {}).get("member_ids", []):
		var member: Dictionary = _campaign.find_party_member(str(member_id))
		if not member.is_empty() and member["status"] == "active" and float(member["health"]) > 0.0: result.append(member_id)
	return result


func tick(delta: float) -> void:
	if _state.is_empty() or not is_finite(delta) or delta <= 0.0 or not is_finite(float(_state["elapsed_seconds"]) + delta): return
	_state["elapsed_seconds"] = float(_state["elapsed_seconds"]) + delta
	if float(_state["hold_remaining"]) > 0.0:
		_state["hold_remaining"] = maxf(0.0, float(_state["hold_remaining"]) - delta)
		if _state["hold_remaining"] == 0.0: _story.set_route_blocked(false)
	if not _state["shift"].is_empty() and not get_busy_member_ids().is_empty():
		_state["shift"]["remaining"] = maxf(0.0, float(_state["shift"]["remaining"]) - delta)
		if _state["shift"]["remaining"] == 0.0: _finish_shift()


func recover_sites() -> bool:
	if _state.is_empty() or _state["phase_id"] != "retake" or _state["recovered_sites"] or not _state["shift"].is_empty(): return false
	if not _story.retake_sites(): return false
	_state["recovered_sites"] = true
	_state["phase_id"] = "return_home"
	_state["event_id"] = ORDER.return_home[0]
	return true


func snapshot() -> Dictionary:
	if _state.is_empty(): return {}
	return {"version": SAVE_VERSION, "pack_id": _pack["pack_id"], "content_hash": _hash, "state": _state.duplicate(true)}


func restore(campaign, story, pack: Dictionary, payload: Dictionary) -> bool:
	if not _valid_pack(pack) or payload.get("version") != SAVE_VERSION or payload.get("pack_id") != pack["pack_id"] or payload.get("content_hash") != JSON.stringify(pack).sha256_text() or not payload.get("state") is Dictionary: return false
	if not _valid_state(campaign, story, pack, payload["state"]): return false
	_bind(campaign, story, pack)
	_state = payload["state"].duplicate(true)
	_context = {"venue": "", "present_member_ids": []}
	return true


func _record(event_id: String, record: Dictionary) -> void:
	_state["resolved_choices"][event_id] = record
	_state["last_receipt"] = record["receipt"]
	var phase: String = _state["phase_id"]
	for next_id in ORDER[phase]:
		if not _state["resolved_choices"].has(next_id):
			_state["event_id"] = next_id
			return
	if phase == "withdrawal" and _state["entry_outcome"] == "occupied":
		_state["phase_id"] = "winter_camp"
		_state["event_id"] = ORDER.winter_camp[0]
	else:
		_state["phase_id"] = "complete" if phase == "return_home" else "retake"
		_state["event_id"] = ""


func _finish_shift() -> void:
	var shift: Dictionary = _state["shift"]
	var fallback: Dictionary = _pack["exhaustion_fallback"]
	var present: Dictionary = {}
	for member_id in shift["present_ids"]:
		if member_id in _camp_workers(): present[member_id] = true
	var receipt: String = fallback["receipt"] if shift["member_ids"].size() == 3 else "Camp hands complete the shift. Camp holds; town stays shut."
	var result := _commit("army", {}, float(fallback["support"]), fallback["loyalty"], present, receipt)
	if not result["ok"]: return
	var record := {"choice_id": fallback["id"], "mode": "shift", "store": "army", "cost": shift["cost"].duplicate(), "support": fallback["support"], "reactions": result["reactions"], "receipt": receipt, "at_seconds": _state["elapsed_seconds"], "member_ids": shift["member_ids"].duplicate(), "started_at": shift["started_at"]}
	var event_id: String = shift["event_id"]
	_state["shift"] = {}
	_record(event_id, record)


func _commit(store: String, cost: Dictionary, support: float, loyalty: Array, present: Dictionary, receipt: String) -> Dictionary:
	if not _can_pay(store, cost): return _failure("The named store is short.")
	var candidate = _campaign.get_script().new()
	if not candidate.restore(_campaign.snapshot()): return _failure("Campaign validation failed.")
	# Prepare the final Campaign snapshot before debiting any real camp ledger.
	if store == "village" or not _campaign.city_occupied:
		var inventory: Dictionary = candidate.resources if store == "village" else candidate.army_supplies
		for key in cost: inventory[key] = float(inventory[key]) - float(cost[key])
	var reactions: Array[Dictionary] = []
	for reaction in loyalty:
		if not present.has(reaction["target"]): continue
		var person: Dictionary = candidate.find_party_member(reaction["target"])
		if person.is_empty() or person["status"] != "active" or float(person["health"]) <= 0.0: continue
		var before := float(person["loyalty"])
		person["loyalty"] = clampf(before + float(reaction["delta"]), 0.0, 100.0)
		person["history"].append(receipt)
		reactions.append({"member_id": person["id"], "before": before, "after": person["loyalty"]})
	candidate.community_support = clampf(candidate.community_support + support, 0.0, 100.0)
	for office in candidate.officers:
		var member: Dictionary = candidate.find_party_member(str(office.get("member_id", "")))
		if not member.is_empty(): office["loyalty"] = member["loyalty"]
	var prepared: Dictionary = candidate.snapshot()
	if not candidate.restore(prepared): return _failure("Recovery reactions failed campaign validation.")
	if store == "army" and not _story.spend_carried(cost): return _failure("The carried inventory is unavailable.")
	# This exact snapshot was validated immediately above; no asynchronous operation intervenes.
	if not _campaign.restore(prepared): return _failure("Validated campaign transaction could not be committed.")
	return {"ok": true, "reactions": reactions}


func _block_reason(event: Dictionary) -> String:
	if not _state["shift"].is_empty(): return "The assigned camp shift is still working."
	if _state["resolved_choices"].has(event["id"]): return "This proposal is already settled."
	if _context["venue"] != event["venue"]: return "Attend the actual " + str(event["venue"]) + " meeting."
	var parent: Dictionary = _story.get_state()
	if parent.get("stage_id") != "repairs": return "The opening is not awaiting recovery."
	if event["phase"] == "return_home":
		if not _state["recovered_sites"] or parent["bridge_owner"] != "patriots" or parent["village_owner"] != "patriots" or _campaign.city_occupied: return "Recover both sites before opening village stores."
		if event["id"] == "quiet_shavings" and not parent["inspection_required"]: return "The inspection has already been settled."
	else:
		if parent["bridge_owner"] != "british": return "This proposal requires the recorded withdrawal."
		if event["phase"] == "winter_camp" and not _campaign.city_occupied: return "The camp proposal requires an occupied village."
	return ""


func _can_start_shift() -> bool:
	if _state.is_empty() or _state["phase_id"] != "winter_camp" or not _state["shift"].is_empty() or _state["shift_uses"].has(_state["event_id"]) or _state["shift_uses"].size() >= 2: return false
	var parent: Dictionary = _story.get_state()
	return _campaign.city_occupied and parent["bridge_owner"] == "british" and parent["stage_id"] == "repairs" and _both_unaffordable(_events[_state["event_id"]]) and not _camp_workers().is_empty()


func _camp_workers() -> Array[String]:
	var result: Array[String] = []
	for member_id in _story.get_state().get("camp_manifest", {}).get("member_ids", []):
		var person: Dictionary = _campaign.find_party_member(str(member_id))
		if not person.is_empty() and person["status"] == "active" and float(person["health"]) > 0.0: result.append(member_id)
	return result


func _present_ids() -> Dictionary:
	var result: Dictionary = {}
	var camp: Array = _camp_workers() if _campaign.city_occupied else []
	for member_id in _context["present_member_ids"]:
		if not member_id is String: continue
		var person: Dictionary = _campaign.find_party_member(member_id)
		if person.is_empty() or person["status"] != "active" or float(person["health"]) <= 0.0: continue
		if _campaign.city_occupied and member_id not in camp: continue
		result[member_id] = true
	return result


func _carried() -> Dictionary:
	return _story.get_state().get("camp_manifest", {}).get("goods", {}) if _campaign.city_occupied else _campaign.army_supplies


func _can_pay(store: String, cost: Dictionary) -> bool:
	if store == "village" and _campaign.city_occupied: return false
	var inventory: Dictionary = _campaign.resources if store == "village" else _carried()
	for key in cost:
		if float(inventory.get(key, 0.0)) < float(cost[key]): return false
	return true


func _both_unaffordable(event: Dictionary) -> bool:
	for choice in event["choices"]:
		if _can_pay(choice["store"], choice["cost"]): return false
	return true


func _choice(event: Dictionary, id: String) -> Dictionary:
	for choice in event["choices"]:
		if choice["id"] == id: return choice
	return {}


func _bind(campaign, story, pack: Dictionary) -> void:
	_campaign = campaign
	_story = story
	_pack = pack.duplicate(true)
	_hash = JSON.stringify(pack).sha256_text()
	_events.clear()
	for event in pack["dilemmas"]: _events[event["id"]] = event


func _valid_pack(pack: Dictionary) -> bool:
	if pack.get("pack_id") != "alder_brook_recovery" or not pack.get("dilemmas") is Array or pack["dilemmas"].size() != 6 or not pack.get("exhaustion_fallback") is Dictionary: return false
	var seen: Dictionary = {}
	for event in pack["dilemmas"]:
		if not event is Dictionary or not event.get("phase") is String or not ORDER.has(event["phase"]) or event.get("id") not in ORDER[event["phase"]] or seen.has(event["id"]) or not event.get("choices") is Array or event["choices"].size() != 2: return false
		seen[event["id"]] = true
		for key in ["title", "speaker_id", "line", "situation", "situation_fallback"]:
			if not event.get(key) is String: return false
		if event.get("venue") not in ["council", "field"] or event.get("once") != true: return false
		var ids: Dictionary = {}
		for choice in event["choices"]:
			if not choice is Dictionary or not choice.get("id") is String or ids.has(choice["id"]) or not choice.get("label") is String or not choice.get("receipt") is String or not choice.get("cost") is Dictionary or not choice.get("loyalty") is Array or not _number(choice.get("support")) or not _nonnegative(choice.get("hold_seconds")): return false
			ids[choice["id"]] = true
			if choice.get("store") != ("village" if event["phase"] == "return_home" else "army") or choice.get("effect") not in ["spend", "repair_route", "hold_route"]: return false
			for key in choice["cost"]:
				if key not in (["food", "ammunition"] if choice["store"] == "army" else ["food", "timber", "funds", "arms", "ammunition"]) or not _nonnegative(choice["cost"][key]): return false
			if not _valid_loyalty(choice["loyalty"]): return false
	var fallback: Dictionary = pack["exhaustion_fallback"]
	return fallback.get("id") == "winter_fatigue_detail" and fallback.get("time", {}).get("duration_seconds") == 90.0 and fallback.get("labor", {}).get("workers_required") == 3.0 and fallback.get("labor", {}).get("min_workers_if_short") == 1.0 and _number(fallback.get("support")) and fallback.get("receipt") is String and fallback.get("loyalty") is Array and _valid_loyalty(fallback["loyalty"])


func _valid_state(campaign, story, pack: Dictionary, state: Dictionary) -> bool:
	for key in ["phase_id", "event_id", "entry_outcome", "last_receipt"]:
		if not state.get(key) is String: return false
	if state["phase_id"] not in PHASES or state["entry_outcome"] not in ["withdrawn", "occupied"] or not state.get("recovered_sites") is bool or not _nonnegative(state.get("hold_remaining")) or float(state["hold_remaining"]) > 16.0 or not _nonnegative(state.get("elapsed_seconds")): return false
	for key in ["resolved_choices", "shift", "shift_uses"]:
		if not state.get(key) is Dictionary: return false
	var parent: Dictionary = story.get_state()
	if parent.get("encounter_outcome") != state["entry_outcome"]: return false
	var lookup: Dictionary = {}
	for event in pack["dilemmas"]: lookup[event["id"]] = event
	var sequence: Array = ORDER.withdrawal.duplicate()
	if state["entry_outcome"] == "occupied": sequence.append_array(ORDER.winter_camp)
	sequence.append_array(ORDER.return_home)
	var gap := false
	var unresolved := ""
	for event_id in sequence:
		if not state["resolved_choices"].has(event_id):
			gap = true
			if unresolved.is_empty(): unresolved = event_id
		elif gap: return false
	for event_id in state["resolved_choices"]:
		if event_id not in sequence: return false
		var record = state["resolved_choices"][event_id]
		if not record is Dictionary or record.get("mode") not in ["choice", "shift", "unmet"] or not record.get("cost") is Dictionary or not record.get("reactions") is Array or not record.get("receipt") is String or not _nonnegative(record.get("at_seconds")) or float(record["at_seconds"]) > float(state["elapsed_seconds"]): return false
		var expected: Dictionary = {}
		if record["mode"] == "choice":
			expected = _choice(lookup[event_id], str(record.get("choice_id", "")))
			if expected.is_empty() or record.get("store") != expected["store"] or record.get("cost") != expected["cost"] or record.get("support") != expected["support"] or record["receipt"] != expected["receipt"]: return false
		elif record["mode"] == "unmet":
			if lookup[event_id]["phase"] != "withdrawal" or record.get("choice_id") != "leave_unmet" or record.get("store") != "army" or not record["cost"].is_empty() or not record["reactions"].is_empty() or record.get("support") != 0.0: return false
		else:
			expected = pack["exhaustion_fallback"]
			if lookup[event_id]["phase"] != "winter_camp" or record.get("choice_id") != expected["id"] or record.get("store") != "army" or record.get("support") != expected["support"] or not state["shift_uses"].has(event_id) or not _valid_shift_cost(record["cost"]) or not _valid_workers(campaign, parent, record.get("member_ids")) or not _nonnegative(record.get("started_at")) or float(record["at_seconds"]) - float(record["started_at"]) < 89.9999: return false
		var reacted: Dictionary = {}
		for reaction in record["reactions"]:
			if not reaction is Dictionary or not reaction.get("member_id") is String or reacted.has(reaction["member_id"]) or campaign.find_party_member(reaction["member_id"]).is_empty() or not _nonnegative(reaction.get("before")) or not _nonnegative(reaction.get("after")) or float(reaction["before"]) > 100 or float(reaction["after"]) > 100: return false
			reacted[reaction["member_id"]] = true
			var matches := false
			for change in expected.get("loyalty", []):
				if change["target"] == reaction["member_id"] and is_equal_approx(clampf(float(reaction["before"]) + float(change["delta"]), 0.0, 100.0), float(reaction["after"])): matches = true
			if not matches: return false
	var expected_phase: String = "complete" if unresolved.is_empty() else lookup[unresolved]["phase"]
	if expected_phase == "return_home" and not state["recovered_sites"]: expected_phase = "retake"
	if state["phase_id"] != expected_phase or state["event_id"] != ("" if expected_phase in ["retake", "complete"] else unresolved): return false
	if state["recovered_sites"] != (expected_phase in ["return_home", "complete"]): return false
	if expected_phase == "complete":
		if parent.get("stage_id") not in ["departure", "complete"] or not parent.has("recovery_repair") or parent["recovery_repair"] != state["resolved_choices"]["quiet_shavings"]["choice_id"]: return false
	elif parent.get("stage_id") != "repairs": return false
	if not state["recovered_sites"] and (parent.get("bridge_owner") != "british" or campaign.city_occupied != (state["entry_outcome"] == "occupied")): return false
	if state["recovered_sites"] and (parent.get("bridge_owner") != "patriots" or parent.get("village_owner") != "patriots" or campaign.city_occupied): return false
	if float(state["hold_remaining"]) > 0.0 and (expected_phase != "complete" or state["resolved_choices"]["quiet_shavings"]["choice_id"] != "mend_roofs_first" or not parent.get("external_route_blocked", false)): return false
	if state["shift_uses"].size() > 2: return false
	for event_id in state["shift_uses"]:
		if event_id not in ORDER.winter_camp or state["shift_uses"][event_id] != true: return false
		if state["resolved_choices"].get(event_id, {}).get("mode", "") != "shift" and state["shift"].get("event_id", "") != event_id: return false
	if not state["shift"].is_empty():
		var shift: Dictionary = state["shift"]
		if expected_phase != "winter_camp" or shift.get("event_id") != state["event_id"] or not state["shift_uses"].has(state["event_id"]) or not _valid_workers(campaign, parent, shift.get("member_ids")) or not shift.get("present_ids") is Array or not _nonnegative(shift.get("remaining")) or float(shift["remaining"]) > 90.0 or not _valid_shift_cost(shift.get("cost")) or not _nonnegative(shift.get("started_at")) or float(shift["started_at"]) > float(state["elapsed_seconds"]): return false
		for member_id in shift["present_ids"]:
			if not member_id is String or member_id not in parent.get("camp_manifest", {}).get("member_ids", []): return false
	return true


func _valid_workers(campaign, parent: Dictionary, ids: Variant) -> bool:
	if not ids is Array or ids.size() < 1 or ids.size() > 3: return false
	var seen: Dictionary = {}
	for id in ids:
		if not id is String or seen.has(id) or id not in parent.get("camp_manifest", {}).get("member_ids", []) or campaign.find_party_member(id).is_empty(): return false
		seen[id] = true
	return true


func _valid_shift_cost(cost: Variant) -> bool:
	return cost is Dictionary and cost.size() == 1 and _nonnegative(cost.get("food")) and float(cost["food"]) <= 2.0


func _valid_loyalty(changes: Array) -> bool:
	for change in changes:
		if not change is Dictionary or not change.get("target") is String or not _number(change.get("delta")): return false
	return true


static func _number(value: Variant) -> bool:
	return (value is int or value is float) and is_finite(float(value))


static func _nonnegative(value: Variant) -> bool:
	return _number(value) and float(value) >= 0.0


static func _failure(reason: String) -> Dictionary:
	return {"ok": false, "reason": reason}
