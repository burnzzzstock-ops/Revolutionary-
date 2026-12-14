extends RefCounted
## Persistent, renderer-independent campaign state for the playable mechanics build.
## Rates and geography are explicit prototype abstractions, not historical measurements.

const SAVE_VERSION := 2
const PARTY_CAP := 100
const COMMISSION_LOYALTY := 60.0
const MEMBER_TRADES := ["farmer", "carpenter", "smith", "merchant", "hunter", "teamster", "miller", "sailor"]
const MEMBER_TRAITS := ["steadfast", "ambitious", "compassionate", "cautious", "defiant", "pragmatic", "generous", "disciplined"]
const FIRST_NAMES := ["Samuel", "Thomas", "William", "Caleb", "Joseph", "Benjamin", "Ephraim", "Daniel", "Josiah", "Peter", "Henry", "Abel", "Robert", "David", "Silas", "James", "Levi", "Jonathan", "Nathan", "Amos", "Matthew", "Andrew", "Simon", "Edward"]
const SURNAMES := ["Hale", "Brooks", "Reed", "Carter", "Bennett", "Parker", "Hayes", "Turner", "Collins", "Foster", "Webb", "Cole", "Hughes", "Mason", "Cooper", "Baker", "Morris", "Ellis", "Porter", "Cook", "Fletcher", "Warren", "Bishop", "Price", "Sawyer"]
const RESOURCE_KEYS := ["food", "timber", "funds", "arms", "ammunition"]
const REGIONS := [
	{"id": "massachusetts", "name": "Massachusetts", "description": "A militia village west of Boston. Workshops and road defenses.", "world_pos": [260.0, 0.0, -900.0]},
	{"id": "hudson", "name": "Hudson Valley", "description": "River crossings and a contested northern supply corridor.", "world_pos": [100.0, 0.0, -640.0]},
	{"id": "pennsylvania", "name": "Pennsylvania", "description": "Farms, ironworking, and stores supporting a growing army.", "world_pos": [30.0, 0.0, -340.0]},
	{"id": "virginia", "name": "Virginia", "description": "A village near the James River and its vulnerable depots.", "world_pos": [-100.0, 0.0, 40.0]},
	{"id": "north_carolina", "name": "North Carolina", "description": "Piedmont woodland, dispersed settlements, and mobile militia.", "world_pos": [-250.0, 0.0, 360.0]},
	{"id": "south_carolina", "name": "South Carolina", "description": "An inland community among contested outposts and supply routes.", "world_pos": [-220.0, 0.0, 650.0]},
	{"id": "georgia", "name": "Georgia", "description": "An inland Savannah River settlement with long supply lines.", "world_pos": [-300.0, 0.0, 900.0]},
]
const BUILDING_TYPES := {
	"farm": {"label": "Farm", "cost": {"timber": 35.0, "funds": 20.0}, "workers": 3},
	"lumber": {"label": "Timber yard", "cost": {"timber": 25.0, "funds": 15.0}, "workers": 4},
	"workshop": {"label": "Workshop", "cost": {"timber": 55.0, "funds": 45.0}, "workers": 4},
	"house": {"label": "House", "cost": {"timber": 30.0, "funds": 15.0, "food": 12.0}, "workers": 0},
	"depot": {"label": "Supply depot", "cost": {"timber": 45.0, "funds": 30.0}, "workers": 2},
}

var resources: Dictionary = {}
var population: int = 96
var enlisted: int = 24
var local_enlisted: int = 24
var outside_enlisted: int = 0
var selected_region: int = 0
var buildings: Array[Dictionary] = []
var officers: Array[Dictionary] = []
## Includes active companions and the histories of fallen/commissioned people.
var party: Array[Dictionary] = []
var autonomous_forces: Array[Dictionary] = []
var community_support: float = 65.0
var council_cooldown: float = 0.0
var _next_member_number: int = 1
var _next_force_number: int = 1
var supply_routes: Array[Dictionary] = []
var messages: Array[String] = []
var army_supplies: Dictionary = {"food": 36.0, "ammunition": 288.0}
var supply_priority: String = "balanced"
var elapsed_seconds: float = 0.0
var town_center: Vector3 = Vector3.ZERO
var city_occupied: bool = false
var _tick_remainder: float = 0.0
var _starvation_warning: bool = false


func new_campaign(region_index: int) -> void:
	selected_region = clampi(region_index, 0, REGIONS.size() - 1)
	town_center = array_to_vector(REGIONS[selected_region]["world_pos"])
	resources = {"food": 200.0, "timber": 180.0, "funds": 260.0, "arms": 60.0, "ammunition": 1200.0}
	population = 96
	enlisted = 24
	local_enlisted = 24
	outside_enlisted = 0
	army_supplies = {"food": 36.0, "ammunition": 288.0}
	supply_priority = "balanced"
	elapsed_seconds = 0.0
	_tick_remainder = 0.0
	_starvation_warning = false
	city_occupied = false
	buildings.clear()
	officers.clear()
	party.clear()
	autonomous_forces.clear()
	community_support = 65.0
	council_cooldown = 0.0
	_next_member_number = 1
	_next_force_number = 1
	supply_routes.clear()
	messages.clear()
	_add_building("farm", town_center + Vector3(-24, 0, -14))
	_add_building("farm", town_center + Vector3(-28, 0, 16))
	_add_building("lumber", town_center + Vector3(34, 0, 18))
	_add_building("workshop", town_center + Vector3(15, 0, -22))
	_add_building("house", town_center + Vector3(-7, 0, 20))
	_add_building("house", town_center + Vector3(10, 0, 22))
	_add_building("depot", town_center + Vector3(5, 0, -4))
	officers.append({"id": "founder", "name": "Gen. Elias Mercer", "role": "founder", "relation": "Founder", "health": 100.0, "loyalty": 100.0, "experience": 40.0, "age": 48})
	officers.append({"id": "lieutenant", "name": "Lt. Nathaniel Mercer", "role": "lieutenant", "relation": "Adult son", "health": 100.0, "loyalty": 92.0, "experience": 8.0, "age": 26})
	officers.append({"id": "sergeant", "name": "Sgt. Isaac Ward", "role": "sergeant", "relation": "Trusted veteran", "health": 100.0, "loyalty": 86.0, "experience": 24.0, "age": 39})
	_initialize_party()
	supply_routes.append({"id": "village_army", "from_position": vector_to_array(town_center + Vector3(5, 0, -4)), "to_position": vector_to_array(town_center + Vector3(48, 0, -34)), "cargo": {"food": 0.0, "ammunition": 0.0}, "progress": 0.0, "travel_time": 22.0, "intact": true, "status": "loading"})
	_reassign_workers()
	_message("The Mercer family takes charge of a village in " + str(REGIONS[selected_region]["name"]) + ".")
	_message("Twenty-four militia stand ready. Keep their food and powder moving.")


func get_region() -> Dictionary:
	return REGIONS[selected_region].duplicate(true)


func available_workers() -> int:
	return maxi(0, population - local_enlisted)


func employed_workers() -> int:
	var employed := 0
	for building in buildings:
		employed += int(building["workers"])
	return employed


func staffing_target(index: int) -> int:
	if index < 0 or index >= buildings.size(): return 0
	var site: Dictionary = buildings[index]
	return int(site.get("staff_limit", BUILDING_TYPES[site.kind].workers))


func set_staffing(index: int, target: int) -> bool:
	if city_occupied or index < 0 or index >= buildings.size(): return false
	var site: Dictionary = buildings[index]
	var capacity := int(BUILDING_TYPES[site.kind].workers)
	if capacity == 0 or target < 0 or target > capacity: return false
	if target == capacity:
		site.erase("staff_limit")
	else:
		site.staff_limit = target
	_reassign_workers()
	return true


func has_depot_crew() -> bool:
	for site in buildings:
		if site.kind == "depot" and int(site.workers) == 2: return true
	return false


func site_flow(index: int) -> Dictionary:
	if city_occupied or index < 0 or index >= buildings.size(): return {}
	var site: Dictionary = buildings[index]
	var n := float(site.workers)
	match site.kind:
		"farm": return {"food": n * 0.22}
		"lumber": return {"timber": n * 0.12}
		"workshop":
			var units := minf(n, minf(float(resources.timber) / 0.08, float(resources.funds) / 0.018))
			return {"timber": -units*0.08, "funds": -units*0.018, "arms": units*0.025, "ammunition": units*0.12}
	return {}


func step(delta: float) -> void:
	if not is_finite(delta) or delta <= 0.0:
		return
	_tick_remainder += delta
	# Fixed ticks ensure resource and transport outcomes do not depend on rendering FPS.
	# Ten 0.1 s frames or thirty 1/30 s frames can land one ULP short.
	while _tick_remainder >= 1.0 - 1.0e-10:
		_tick_remainder = maxf(0.0, _tick_remainder - 1.0)
		elapsed_seconds += 1.0
		_tick_economy()
		_tick_routes()
		_tick_autonomous_forces()
		council_cooldown = maxf(0.0, council_cooldown - 1.0)


func place_building(kind: String, position: Vector3) -> bool:
	if not BUILDING_TYPES.has(kind) or not position.is_finite() or city_occupied:
		return false
	# Building access remains local to the active settlement in this first build.
	if position.distance_to(town_center) > 180.0:
		_message("Build within reach of the settlement's workers.")
		return false
	for building in buildings:
		if position.distance_to(array_to_vector(building["position"])) < 9.0:
			_message("Leave space between buildings and their work yards.")
			return false
	var cost: Dictionary = BUILDING_TYPES[kind]["cost"]
	if not _can_pay(cost):
		_message("The village cannot yet afford this " + str(BUILDING_TYPES[kind]["label"]).to_lower() + ".")
		return false
	_pay(cost)
	_add_building(kind, position)
	if kind == "house":
		population += 4
	_reassign_workers()
	_message("A new household brings four civilian workers." if kind == "house" else str(BUILDING_TYPES[kind]["label"]) + " established.")
	return true


func recruit(count: int, source: String = "local") -> bool:
	if count <= 0 or count > 10000 or source not in ["local", "outside"] or city_occupied:
		return false
	if enlisted + count > PARTY_CAP:
		_message("Your personal party is limited to 100. Commission a companion before recruiting more.")
		return false
	if source == "local" and available_workers() < count:
		_message("There are not enough local workers to answer the muster.")
		return false
	var cost := {"arms": float(count), "ammunition": float(count * 6), "food": float(count * 2), "funds": float(count * (2 if source == "local" else 12))}
	if not _can_pay(cost):
		_message("Recruitment needs muskets, ammunition, food, and funds.")
		return false
	_pay(cost)
	for _index in range(count):
		party.append(_make_member(source, "active"))
	_recount_mobilized()
	# Issued cartridges leave city stores and enter the army's physical supply account.
	army_supplies["ammunition"] = float(army_supplies["ammunition"]) + count * 6.0
	army_supplies["food"] = float(army_supplies["food"]) + count * 2.0
	_reassign_workers()
	_message(str(count) + (" local residents leave their work to join the militia." if source == "local" else " outside volunteers are equipped and join the army."))
	return true


func set_supply_priority(priority: String) -> void:
	if priority not in ["balanced", "army", "reserve"]:
		return
	supply_priority = priority
	_message("Supply priority: " + priority + ".")


func set_route_interrupted(route_id: String, interrupted: bool) -> bool:
	for route in supply_routes:
		if route["id"] == route_id:
			route["intact"] = not interrupted
			_message("The army road is blocked. The wagon is holding its cargo." if interrupted else "The army road is open. Wagon service resumes.")
			return true
	return false


func take_army_supplies(kind: String, amount: float) -> float:
	if not army_supplies.has(kind) or not is_finite(amount) or amount <= 0.0:
		return 0.0
	var issued := minf(amount, float(army_supplies[kind]))
	army_supplies[kind] = float(army_supplies[kind]) - issued
	return issued


func report_battle_losses(count: int) -> void:
	var losses := clampi(count, 0, enlisted)
	if losses == 0:
		return
	# Legacy count-based adapter; scene combat uses apply_party_health for exact identities.
	var active := get_active_party()
	var local_count := 0
	for member in active:
		if member["source"] == "local": local_count += 1
	var local_losses := mini(local_count, roundi(float(losses) * local_count / maxi(1, active.size())))
	var remaining := {"local": local_losses, "outside": losses - local_losses}
	# Prefer unnamed role slots here. The identity itself is still recorded permanently.
	active.reverse()
	for member in active:
		var source: String = member["source"]
		if int(remaining[source]) > 0:
			apply_party_health(str(member["id"]), 0.0)
			remaining[source] -= 1
	_message(str(losses) + " soldiers did not return; " + str(local_losses) + " belonged to village households.")


func record_officer_wound(officer_id: String, damage: float) -> bool:
	if not is_finite(damage) or damage < 0.0:
		return false
	for officer in officers:
		if officer["id"] == officer_id:
			if officer.get("member_id", "") != "":
				return apply_party_health(str(officer["member_id"]), maxf(0.0, float(officer["health"]) - damage))
			officer["health"] = maxf(0.0, float(officer["health"]) - damage)
			return true
	return false


func get_active_party() -> Array[Dictionary]:
	var active: Array[Dictionary] = []
	for member in party:
		if member["status"] == "active" and float(member["health"]) > 0.0:
			active.append(member)
	return active


func find_party_member(member_id: String) -> Dictionary:
	# Records are authoritative references. Use apply_party_health for health mutations.
	for member in party:
		if member["id"] == member_id:
			return member
	return {}


func apply_party_health(member_id: String, new_health: float) -> bool:
	if not is_finite(new_health) or new_health < 0.0 or new_health > 100.0:
		return false
	var member := find_party_member(member_id)
	if member.is_empty() or (member["status"] == "fallen" and new_health > 0.0):
		return false
	var was_alive: bool = float(member["health"]) > 0.0
	member["health"] = new_health
	if new_health <= 0.0 and was_alive:
		member["status"] = "fallen"
		member["history"].append("Fell in the campaign at %.0f seconds." % elapsed_seconds)
		if member["source"] == "local": population = maxi(0, population - 1)
		_message(str(member["name"]) + " has fallen. Their service remains in the company record.")
	_recount_mobilized()
	_sync_officer_profiles()
	_refresh_force_records()
	_reassign_workers()
	return true


func promote_commander(member_id: String, volunteers: int = 6) -> bool:
	var commander := find_party_member(member_id)
	if commander.is_empty() or commander["status"] != "active" or float(commander["health"]) <= 0.0 or volunteers < 0 or volunteers >= PARTY_CAP or city_occupied:
		_message("Only a living member of your personal party can receive a commission.")
		return false
	if float(commander["loyalty"]) < COMMISSION_LOYALTY:
		_message("A commission requires at least 60 loyalty. Earn this companion's trust through council decisions.")
		return false
	var active := get_active_party()
	if active.size() < volunteers + 1:
		_message("There are not enough companions to form that detachment.")
		return false
	var detachment: Array[Dictionary] = [commander]
	# Preserve the other core field officer when enough ordinary companions can volunteer.
	for role_pass in range(2):
		for member in active:
			if detachment.size() >= volunteers + 1: break
			if member["id"] == member_id or detachment.has(member): continue
			var is_core: bool = member["role"] in ["lieutenant", "sergeant"]
			if (role_pass == 0 and is_core) or (role_pass == 1 and not is_core): continue
			detachment.append(member)
	var strength := detachment.size()
	var cost := {"funds": 45.0 + volunteers * 2.0, "food": strength * 4.0, "ammunition": strength * 6.0}
	if not _can_pay(cost):
		_message("A commission needs %d funds, %d provisions, and %d cartridges." % [cost["funds"], cost["food"], cost["ammunition"]])
		return false
	_pay(cost)
	var force_id := "force_%05d" % _next_force_number
	_next_force_number += 1
	var member_ids: Array[String] = []
	for member in detachment:
		member["status"] = "independent"
		member["force_id"] = force_id
		member["history"].append("Joined the independent command of " + str(commander["name"]) + ".")
		member_ids.append(str(member["id"]))
	commander["role"] = "commander"
	commander["skills"]["leadership"] = minf(100.0, float(commander["skills"]["leadership"]) + 8.0)
	var stance := "guarding roads"
	if commander["trait"] in ["ambitious", "defiant"]: stance = "seeking recruits"
	elif commander["trait"] in ["cautious", "pragmatic"]: stance = "securing provisions"
	autonomous_forces.append({"id": force_id, "commander_id": member_id, "commander": commander["name"], "member_ids": member_ids, "strength": strength, "loyalty": commander["loyalty"], "stance": stance, "location": vector_to_array(town_center + Vector3(75 + autonomous_forces.size() * 25, 0, 45)), "outside_player_control": true, "support_enabled": true, "supplies": {"food": cost["food"], "ammunition": cost["ammunition"]}, "recruit_timer": 0.0, "dispatch_timer": 0.0, "reports": [str(commander["name"]) + " accepted an independent commission."]})
	_recount_mobilized()
	_sync_officer_profiles()
	_refresh_force_records()
	_reassign_workers()
	_message(str(commander["name"]) + " departs with %d companions. Their command now acts independently." % volunteers)
	return true


func set_force_support(force_id: String, enabled: bool) -> bool:
	# Treasury policy changes support, not the allied general's orders or autonomy.
	for force in autonomous_forces:
		if force["id"] == force_id:
			force["support_enabled"] = enabled
			_message(("Treasury support restored for " if enabled else "Treasury support suspended for ") + str(force["commander"]) + ".")
			return true
	return false


func assign_officer_role(member_id: String, role: String) -> bool:
	if role not in ["lieutenant", "sergeant"]:
		return false
	var member := find_party_member(member_id)
	if member.is_empty() or member["status"] != "active" or float(member["health"]) <= 0.0:
		return false
	var target_index := 1 if role == "lieutenant" else 2
	var other_index := 2 if role == "lieutenant" else 1
	if officers[other_index].get("member_id", "") == member_id:
		_message("Assign another companion; one person cannot occupy both field offices.")
		return false
	var previous := find_party_member(str(officers[target_index].get("member_id", "")))
	if not previous.is_empty() and previous["status"] == "active" and previous["id"] != member_id:
		previous["role"] = "companion"
	member["role"] = role
	member["history"].append("Appointed " + role + " of the founder's party.")
	officers[target_index]["member_id"] = member_id
	officers[target_index]["relation"] = member.get("relation", "Trusted companion")
	_sync_officer_profiles()
	_message(str(member["name"]) + " now serves as " + role + ".")
	return true


func council_action(action: String) -> bool:
	if city_occupied or council_cooldown > 0.0:
		_message("The council must finish its current policy before meeting again.")
		return false
	var cost: Dictionary
	match action:
		"protect_harvest": cost = {"funds": 30.0}
		"war_levy": cost = {"food": 20.0, "funds": 10.0}
		"provision_relief": cost = {"food": 40.0, "funds": 20.0}
		_: return false
	if not _can_pay(cost):
		_message("The council's policy cannot be funded from current stores.")
		return false
	_pay(cost)
	if action == "war_levy": resources["funds"] = float(resources["funds"]) + 60.0
	var support_change := 5.0 if action == "protect_harvest" else -6.0 if action == "war_levy" else 9.0
	community_support = clampf(community_support + support_change, 0.0, 100.0)
	for member in party:
		if member["status"] == "fallen": continue
		var reaction := 0.0
		match action:
			"protect_harvest":
				reaction = 5.0 if member["trade"] in ["farmer", "miller"] else 1.0
				if member["trait"] == "ambitious": reaction -= 3.0
				if member["trait"] == "cautious": reaction += 2.0
			"war_levy":
				reaction = 4.0 if member["trait"] in ["ambitious", "disciplined"] else -2.0
				if member["trait"] in ["compassionate", "generous"] or member["trade"] == "farmer": reaction -= 3.0
			"provision_relief":
				reaction = 6.0 if member["trait"] in ["compassionate", "generous"] else 2.0
				if member["trait"] == "pragmatic": reaction -= 4.0
		member["loyalty"] = clampf(float(member["loyalty"]) + reaction, 0.0, 100.0)
	_sync_officer_profiles()
	_refresh_force_records()
	council_cooldown = 30.0
	_message("Council policy: " + action.replace("_", " ") + ". Households and companions respond according to their interests.")
	return true


func _initialize_party() -> void:
	for _index in range(enlisted):
		party.append(_make_member("local", "active"))
	party[0].merge({"name": "Nathaniel Mercer", "trade": "merchant", "trait": "ambitious", "role": "lieutenant", "relation": "Adult son", "loyalty": 92.0, "courage": 72.0, "age": 26, "background": "The founder's adult son, raised among village accounts and militia musters.", "skills": {"leadership": 62.0, "marksmanship": 38.0, "logistics": 65.0}}, true)
	party[1].merge({"name": "Isaac Ward", "trade": "hunter", "trait": "steadfast", "role": "sergeant", "relation": "Trusted veteran", "loyalty": 86.0, "courage": 84.0, "age": 39, "background": "A trusted veteran whose field experience steadies the new militia.", "skills": {"leadership": 48.0, "marksmanship": 76.0, "logistics": 40.0}}, true)
	officers[0]["member_id"] = ""
	officers[0]["status"] = "headquarters"
	officers[1]["member_id"] = party[0]["id"]
	officers[2]["member_id"] = party[1]["id"]
	_sync_officer_profiles()
	_recount_mobilized()


func _make_member(source: String, status: String) -> Dictionary:
	var serial := _next_member_number
	_next_member_number += 1
	var number := serial - 1
	var name := str(FIRST_NAMES[number % FIRST_NAMES.size()]) + " " + str(SURNAMES[(number * 7 + number / FIRST_NAMES.size()) % SURNAMES.size()])
	if number >= FIRST_NAMES.size() * SURNAMES.size(): name += " " + str(number / (FIRST_NAMES.size() * SURNAMES.size()) + 1)
	var trade: String = MEMBER_TRADES[(number * 3 + number / 8) % MEMBER_TRADES.size()]
	var disposition: String = MEMBER_TRAITS[(number + number / 8) % MEMBER_TRAITS.size()]
	return {"id": "patriot_%05d" % serial, "name": name, "source": source, "trade": trade, "trait": disposition, "background": ("A village " if source == "local" else "A traveling ") + trade + " who answered the Patriot muster; household account " + str(serial) + ".", "skills": {"leadership": float(20 + (number * 13) % 49), "marksmanship": float(25 + (number * 17) % 51), "logistics": float(20 + (number * 11) % 56)}, "courage": float(45 + (number * 7) % 46), "loyalty": float(55 + (number * 9) % 36), "health": 100.0, "status": status, "role": "companion", "relation": "Village acquaintance" if source == "local" else "Outside volunteer", "age": 19 + (number * 3) % 29, "force_id": "", "history": ["Joined the founder's company from " + source + " recruitment."]}


func _recount_mobilized() -> void:
	enlisted = 0
	local_enlisted = 0
	outside_enlisted = 0
	for member in party:
		if member["status"] == "fallen" or float(member["health"]) <= 0.0: continue
		if member["status"] == "active": enlisted += 1
		if member["source"] == "local": local_enlisted += 1
		else: outside_enlisted += 1


func _sync_officer_profiles() -> void:
	for officer in officers:
		var member_id: String = officer.get("member_id", "")
		if member_id.is_empty(): continue
		var member := find_party_member(member_id)
		if member.is_empty(): continue
		officer["name"] = ("Lt. " if officer["role"] == "lieutenant" else "Sgt. ") + str(member["name"])
		officer["health"] = member["health"]
		officer["loyalty"] = member["loyalty"]
		officer["status"] = member["status"]
		officer["age"] = member["age"]


func _refresh_force_records() -> void:
	for force in autonomous_forces:
		var strength := 0
		var loyalty_total := 0.0
		for member_id in force["member_ids"]:
			var member := find_party_member(str(member_id))
			if not member.is_empty() and member["status"] == "independent" and float(member["health"]) > 0.0:
				strength += 1
				loyalty_total += float(member["loyalty"])
		force["strength"] = strength
		force["loyalty"] = loyalty_total / strength if strength > 0 else 0.0
		var commander := find_party_member(str(force["commander_id"]))
		if commander.is_empty() or commander["status"] == "fallen":
			for member_id in force["member_ids"]:
				var successor := find_party_member(str(member_id))
				if not successor.is_empty() and successor["status"] == "independent":
					successor["role"] = "commander"
					force["commander_id"] = successor["id"]
					force["commander"] = successor["name"]
					break


func _tick_autonomous_forces() -> void:
	for force in autonomous_forces:
		if int(force["strength"]) <= 0: continue
		force["supplies"]["food"] = maxf(0.0, float(force["supplies"]["food"]) - int(force["strength"]) * 0.004)
		force["recruit_timer"] = float(force["recruit_timer"]) + 1.0
		force["dispatch_timer"] = float(force["dispatch_timer"]) + 1.0
		if float(force["recruit_timer"]) >= 60.0:
			force["recruit_timer"] = 0.0
			var cost := {"funds": 12.0, "food": 2.0, "arms": 1.0, "ammunition": 6.0}
			if force["support_enabled"] and not city_occupied and int(force["strength"]) < 5000 and _can_pay(cost):
				_pay(cost)
				var volunteer := _make_member("outside", "independent")
				volunteer["force_id"] = force["id"]
				party.append(volunteer)
				force["member_ids"].append(volunteer["id"])
				force["supplies"]["food"] = float(force["supplies"]["food"]) + 2.0
				force["supplies"]["ammunition"] = float(force["supplies"]["ammunition"]) + 6.0
				force["reports"].append("An outside volunteer joined; equipment and provisions charged to the war treasury.")
				_recount_mobilized()
				_refresh_force_records()
			else:
				force["reports"].append("Recruitment is waiting for arms, provisions, or treasury support.")
		if float(force["dispatch_timer"]) >= 90.0:
			force["dispatch_timer"] = 0.0
			var location := array_to_vector(force["location"])
			location += Vector3(9.0, 0.0, -6.0) if force["stance"] == "guarding roads" else Vector3(-7.0, 0.0, 4.0)
			location.x = clampf(location.x, -1200.0, 800.0)
			location.z = clampf(location.z, -1400.0, 1400.0)
			force["location"] = vector_to_array(location)
			var dispatch := str(force["commander"]) + " reports %d troops, %s; command remains independent." % [force["strength"], force["stance"]]
			force["reports"].append(dispatch)
			_message(dispatch)
		while force["reports"].size() > 12: force["reports"].pop_front()


func snapshot() -> Dictionary:
	return {"version": SAVE_VERSION, "resources": resources.duplicate(true), "population": population, "enlisted": enlisted, "local_enlisted": local_enlisted, "outside_enlisted": outside_enlisted, "selected_region": selected_region, "buildings": buildings.duplicate(true), "officers": officers.duplicate(true), "party": party.duplicate(true), "autonomous_forces": autonomous_forces.duplicate(true), "community_support": community_support, "council_cooldown": council_cooldown, "next_member_number": _next_member_number, "next_force_number": _next_force_number, "supply_routes": supply_routes.duplicate(true), "messages": messages.duplicate(), "army_supplies": army_supplies.duplicate(true), "supply_priority": supply_priority, "elapsed_seconds": elapsed_seconds, "tick_remainder": _tick_remainder, "town_center": vector_to_array(town_center), "city_occupied": city_occupied}


func restore(data: Dictionary) -> bool:
	# Fully validate before assigning anything: malformed saves must not corrupt a live campaign.
	# Older saves rounded a nearly due tick up to 1.0 in JSON. Keep it
	# pending until play resumes, without mutating the caller's payload.
	var remainder = data.get("tick_remainder")
	if (remainder is int or remainder is float) and remainder == 1.0:
		data = data.duplicate()
		data["tick_remainder"] = 0.999999999
	if not _valid_snapshot(data):
		return false
	resources = data["resources"].duplicate(true)
	population = int(data["population"])
	enlisted = int(data["enlisted"])
	local_enlisted = int(data["local_enlisted"])
	outside_enlisted = int(data["outside_enlisted"])
	selected_region = int(data["selected_region"])
	buildings.assign(data["buildings"].duplicate(true))
	officers.assign(data["officers"].duplicate(true))
	party.assign(data["party"].duplicate(true))
	autonomous_forces.assign(data["autonomous_forces"].duplicate(true))
	community_support = float(data["community_support"])
	council_cooldown = float(data["council_cooldown"])
	_next_member_number = int(data["next_member_number"])
	_next_force_number = int(data["next_force_number"])
	supply_routes.assign(data["supply_routes"].duplicate(true))
	messages.assign(data["messages"].duplicate())
	army_supplies = data["army_supplies"].duplicate(true)
	supply_priority = data["supply_priority"]
	elapsed_seconds = float(data["elapsed_seconds"])
	_tick_remainder = float(data["tick_remainder"])
	town_center = array_to_vector(data["town_center"])
	city_occupied = data["city_occupied"]
	_starvation_warning = float(resources["food"]) <= 0.0
	return true


func _tick_economy() -> void:
	if city_occupied: return
	for index in range(buildings.size()):
		var changes := site_flow(index)
		for key in changes:
			resources[key] = maxf(0.0, float(resources[key]) + float(changes[key]))
	resources["funds"] = float(resources["funds"]) + available_workers() * 0.004
	resources["food"] = maxf(0.0, float(resources["food"]) - available_workers() * 0.003)
	army_supplies["food"] = maxf(0.0, float(army_supplies["food"]) - enlisted * 0.004)
	if float(resources["food"]) <= 0.0 and not _starvation_warning:
		_starvation_warning = true
		_message("The village granary is empty. Expand food production or reduce military demands.")
	elif float(resources["food"]) > 5.0:
		_starvation_warning = false


func _tick_routes() -> void:
	if not has_depot_crew(): return
	for route in supply_routes:
		if not route["intact"] or city_occupied:
			continue
		if route["status"] == "loading":
			_load_wagon(route)
		elif route["status"] == "outbound":
			route["progress"] = minf(1.0, float(route["progress"]) + 1.0 / float(route["travel_time"]))
			if float(route["progress"]) >= 1.0 - 0.00001:
				for key in ["food", "ammunition"]:
					army_supplies[key] = float(army_supplies[key]) + float(route["cargo"][key])
					route["cargo"][key] = 0.0
				route["status"] = "returning"
		elif route["status"] == "returning":
			route["progress"] = maxf(0.0, float(route["progress"]) - 1.0 / float(route["travel_time"]))
			if float(route["progress"]) <= 0.00001:
				route["progress"] = 0.0
				route["status"] = "loading"


func _load_wagon(route: Dictionary) -> void:
	var food_reserve := 40.0
	var ammo_reserve := 120.0
	if supply_priority == "army":
		food_reserve = 15.0
		ammo_reserve = 30.0
	elif supply_priority == "reserve":
		food_reserve = 120.0
		ammo_reserve = 500.0
	var food_needed := maxf(0.0, maxf(32.0, enlisted * 6.0) - float(army_supplies["food"]))
	var ammo_needed := maxf(0.0, maxf(240.0, enlisted * 18.0) - float(army_supplies["ammunition"]))
	var food_load := minf(12.0, minf(food_needed, maxf(0.0, float(resources["food"]) - food_reserve)))
	var ammo_load := minf(80.0, minf(ammo_needed, maxf(0.0, float(resources["ammunition"]) - ammo_reserve)))
	if food_load + ammo_load <= 0.0:
		return
	resources["food"] = float(resources["food"]) - food_load
	resources["ammunition"] = float(resources["ammunition"]) - ammo_load
	route["cargo"] = {"food": food_load, "ammunition": ammo_load}
	route["progress"] = 0.0
	route["status"] = "outbound"


func _add_building(kind: String, position: Vector3) -> void:
	buildings.append({"kind": kind, "position": vector_to_array(position), "workers": int(BUILDING_TYPES[kind]["workers"])})


func _reassign_workers() -> void:
	var remaining := available_workers()
	for i in range(buildings.size()):
		var assigned := mini(remaining, staffing_target(i))
		buildings[i]["workers"] = assigned
		remaining -= assigned


func _can_pay(cost: Dictionary) -> bool:
	for key in cost:
		if not resources.has(key) or float(resources[key]) < float(cost[key]):
			return false
	return true


func _pay(cost: Dictionary) -> void:
	for key in cost:
		resources[key] = float(resources[key]) - float(cost[key])


func _message(message: String) -> void:
	messages.append(message)
	if messages.size() > 30:
		messages.pop_front()


static func vector_to_array(value: Vector3) -> Array:
	return [value.x, value.y, value.z]


static func array_to_vector(value: Array) -> Vector3:
	return Vector3(float(value[0]), float(value[1]), float(value[2]))


func _valid_snapshot(data: Dictionary) -> bool:
	if data.get("version") != SAVE_VERSION:
		return false
	for key in ["population", "enlisted", "local_enlisted", "outside_enlisted", "selected_region"]:
		if not _is_count(data.get(key)):
			return false
	if int(data["selected_region"]) >= REGIONS.size() or int(data["population"]) < int(data["local_enlisted"]) or int(data["enlisted"]) > PARTY_CAP:
		return false
	if not _resource_dictionary(data.get("resources"), RESOURCE_KEYS) or not _resource_dictionary(data.get("army_supplies"), ["food", "ammunition"]):
		return false
	if not _valid_vector(data.get("town_center")) or not _nonnegative(data.get("elapsed_seconds")) or not _nonnegative(data.get("tick_remainder")):
		return false
	if float(data["tick_remainder"]) >= 1.0 or data.get("supply_priority") not in ["balanced", "army", "reserve"] or not data.get("city_occupied") is bool:
		return false
	if not data.get("buildings") is Array or not data.get("officers") is Array or not data.get("supply_routes") is Array or not data.get("messages") is Array:
		return false
	if data["buildings"].size() > 20000 or data["officers"].size() > 10000 or data["supply_routes"].size() > 10000 or data["messages"].size() > 30:
		return false
	var employed := 0
	for building in data["buildings"]:
		if not building is Dictionary or not BUILDING_TYPES.has(building.get("kind")) or not _valid_vector(building.get("position")) or not _is_count(building.get("workers")):
			return false
		var capacity := int(BUILDING_TYPES[building["kind"]]["workers"])
		var limit_value = building.get("staff_limit", capacity)
		if not _is_count(limit_value) or int(limit_value) > capacity or int(building["workers"]) > int(limit_value):
			return false
		employed += int(building["workers"])
	if employed > int(data["population"]) - int(data["local_enlisted"]):
		return false
	var officer_ids: Dictionary = {}
	for officer in data["officers"]:
		if not officer is Dictionary or not officer.get("id") is String or not officer.get("name") is String or not officer.get("role") is String or not officer.get("relation") is String or not _is_count(officer.get("age")):
			return false
		if officer["id"].is_empty() or officer["name"].is_empty() or officer["role"] not in ["founder", "lieutenant", "sergeant"]:
			return false
		if officer_ids.has(officer["id"]):
			return false
		officer_ids[officer["id"]] = true
		for key in ["health", "loyalty", "experience"]:
			if not _nonnegative(officer.get(key)):
				return false
		if float(officer["health"]) > 100.0 or float(officer["loyalty"]) > 100.0:
			return false
	for required_id in ["founder", "lieutenant", "sergeant"]:
		if not officer_ids.has(required_id):
			return false
	var route_ids: Dictionary = {}
	for route in data["supply_routes"]:
		if not route is Dictionary or not route.get("id") is String or route_ids.has(route.get("id")):
			return false
		route_ids[route["id"]] = true
		if not _valid_vector(route.get("from_position")) or not _valid_vector(route.get("to_position")) or not _resource_dictionary(route.get("cargo"), ["food", "ammunition"]):
			return false
		if not route.get("intact") is bool or route.get("status") not in ["loading", "outbound", "returning"] or not _nonnegative(route.get("progress")) or not _nonnegative(route.get("travel_time")):
			return false
		if float(route["progress"]) > 1.0 or float(route["travel_time"]) < 1.0:
			return false
		var cargo_total := float(route["cargo"]["food"]) + float(route["cargo"]["ammunition"])
		if route["status"] == "loading" and (float(route["progress"]) != 0.0 or cargo_total != 0.0):
			return false
		if route["status"] == "returning" and cargo_total != 0.0:
			return false
		if route["status"] == "outbound" and cargo_total <= 0.0:
			return false
	for message in data["messages"]:
		if not message is String:
			return false
	return _valid_party_snapshot(data)


func _valid_party_snapshot(data: Dictionary) -> bool:
	if not data.get("party") is Array or not data.get("autonomous_forces") is Array or data["party"].size() > 100000 or data["autonomous_forces"].size() > 1000:
		return false
	for key in ["community_support", "council_cooldown"]:
		if not _nonnegative(data.get(key)): return false
	if float(data["community_support"]) > 100.0 or float(data["council_cooldown"]) > 30.0:
		return false
	if not _is_count(data.get("next_member_number")) or int(data["next_member_number"]) < 1 or not _is_count(data.get("next_force_number")) or int(data["next_force_number"]) < 1:
		return false
	var by_id: Dictionary = {}
	var active_count := 0
	var live_locals := 0
	var live_outsiders := 0
	for member in data["party"]:
		if not member is Dictionary: return false
		for key in ["id", "name", "source", "trade", "trait", "background", "status", "role", "relation", "force_id"]:
			if not member.get(key) is String: return false
		var member_id: String = member["id"]
		if by_id.has(member_id) or not member_id.begins_with("patriot_") or member_id.trim_prefix("patriot_").to_int() < 1 or member_id.trim_prefix("patriot_").to_int() >= int(data["next_member_number"]):
			return false
		if member["name"].is_empty() or member["background"].is_empty() or member["source"] not in ["local", "outside"] or member["trade"] not in MEMBER_TRADES or member["trait"] not in MEMBER_TRAITS or member["status"] not in ["active", "fallen", "independent"] or member["role"] not in ["companion", "lieutenant", "sergeant", "commander"]:
			return false
		for key in ["health", "loyalty", "courage"]:
			if not _nonnegative(member.get(key)) or float(member[key]) > 100.0: return false
		if not _is_count(member.get("age")) or int(member["age"]) < 16 or int(member["age"]) > 100 or not member.get("skills") is Dictionary:
			return false
		for skill in ["leadership", "marksmanship", "logistics"]:
			if not _nonnegative(member["skills"].get(skill)) or float(member["skills"][skill]) > 100.0: return false
		if not member.get("history") is Array or member["history"].size() > 10000: return false
		for entry in member["history"]:
			if not entry is String: return false
		if (member["status"] == "fallen") != (float(member["health"]) <= 0.0): return false
		if member["status"] == "active":
			active_count += 1
			if not member["force_id"].is_empty(): return false
		if member["status"] != "fallen":
			if member["source"] == "local": live_locals += 1
			else: live_outsiders += 1
		by_id[member_id] = member
	if active_count > PARTY_CAP or active_count != int(data["enlisted"]) or live_locals != int(data["local_enlisted"]) or live_outsiders != int(data["outside_enlisted"]):
		return false
	var officer_member_ids: Dictionary = {}
	for officer in data["officers"]:
		if not officer.get("member_id") is String or not officer.get("status") is String: return false
		if officer["role"] == "founder":
			if officer["member_id"] != "" or officer["status"] != "headquarters": return false
			continue
		var member_id: String = officer["member_id"]
		if not by_id.has(member_id) or officer_member_ids.has(member_id): return false
		officer_member_ids[member_id] = true
		var member: Dictionary = by_id[member_id]
		if not is_equal_approx(float(officer["health"]), float(member["health"])) or not is_equal_approx(float(officer["loyalty"]), float(member["loyalty"])) or officer["status"] != member["status"]:
			return false
		if member["status"] == "active" and member["role"] != officer["role"]: return false
	var force_ids: Dictionary = {}
	var assigned_ids: Dictionary = {}
	for force in data["autonomous_forces"]:
		if not force is Dictionary: return false
		for key in ["id", "commander_id", "commander", "stance"]:
			if not force.get(key) is String: return false
		var force_id: String = force["id"]
		if force_ids.has(force_id) or not force_id.begins_with("force_") or force_id.trim_prefix("force_").to_int() < 1 or force_id.trim_prefix("force_").to_int() >= int(data["next_force_number"]): return false
		force_ids[force_id] = true
		if not force.get("outside_player_control") is bool or force["outside_player_control"] != true or not force.get("support_enabled") is bool or not force.get("member_ids") is Array or not _is_count(force.get("strength")) or not _nonnegative(force.get("loyalty")) or float(force["loyalty"]) > 100.0:
			return false
		if not _valid_vector(force.get("location")) or not _resource_dictionary(force.get("supplies"), ["food", "ammunition"]): return false
		if force["stance"] not in ["guarding roads", "seeking recruits", "securing provisions"]: return false
		if not _nonnegative(force.get("recruit_timer")) or float(force["recruit_timer"]) >= 60.0 or not _nonnegative(force.get("dispatch_timer")) or float(force["dispatch_timer"]) >= 90.0: return false
		if not force.get("reports") is Array or force["reports"].size() > 12: return false
		for report in force["reports"]:
			if not report is String: return false
		var strength := 0
		var loyalty := 0.0
		for member_id in force["member_ids"]:
			if not member_id is String or not by_id.has(member_id) or assigned_ids.has(member_id): return false
			var member: Dictionary = by_id[member_id]
			if member["status"] == "active" or member["force_id"] != force_id: return false
			assigned_ids[member_id] = true
			if member["status"] == "independent":
				strength += 1
				loyalty += float(member["loyalty"])
		if strength != int(force["strength"]) or not is_equal_approx(float(force["loyalty"]), loyalty / strength if strength > 0 else 0.0): return false
		if not force["commander_id"] in force["member_ids"] or not by_id.has(force["commander_id"]): return false
		var commander: Dictionary = by_id[force["commander_id"]]
		if strength > 0 and commander["status"] != "independent": return false
		if force["commander"] != commander["name"]: return false
	for member_id in by_id:
		var member: Dictionary = by_id[member_id]
		if member["status"] == "independent" and not assigned_ids.has(member_id): return false
		if not member["force_id"].is_empty() and not assigned_ids.has(member_id): return false
	return true


static func _valid_vector(value: Variant) -> bool:
	if not value is Array or value.size() != 3:
		return false
	for component in value:
		if not _number(component) or not is_finite(float(component)) or absf(float(component)) > 10000000.0:
			return false
	return true


static func _resource_dictionary(value: Variant, keys: Array) -> bool:
	if not value is Dictionary:
		return false
	for key in keys:
		if not _nonnegative(value.get(key)):
			return false
	return true


static func _number(value: Variant) -> bool:
	return typeof(value) == TYPE_INT or typeof(value) == TYPE_FLOAT


static func _nonnegative(value: Variant) -> bool:
	return _number(value) and is_finite(float(value)) and float(value) >= 0.0


static func _is_count(value: Variant) -> bool:
	return _nonnegative(value) and float(value) == floorf(float(value)) and float(value) <= 1000000.0
