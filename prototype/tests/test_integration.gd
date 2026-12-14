extends SceneTree
## Integration contract for campaign stores, convoy transport, finite soldier ammunition,
## persistent casualties, and save/load. This test does not validate the main scene wiring.

const Campaign = preload("res://scripts/campaign_state.gd")
const Battle = preload("res://scripts/battle_sim.gd")
var assertions := 0
var failures := 0


func _initialize() -> void:
	_test_supply_to_battle_lifecycle()
	print("Integration tests: %d assertions, %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(condition: bool, message: String) -> void:
	assertions += 1
	if not condition:
		failures += 1
		push_error(message)


func _test_supply_to_battle_lifecycle() -> void:
	var campaign = Campaign.new()
	campaign.new_campaign(2)
	var initial_ammunition: float = _total_cartridges(campaign, null)
	var initial_workers: int = campaign.available_workers()
	check(campaign.recruit(6, "local"), "Local recruiting begins the campaign sequence")
	check(campaign.recruit(2, "outside"), "Outside recruits supplement the local company")
	check(campaign.enlisted == 32 and campaign.available_workers() == initial_workers - 6, "Army growth has the correct civilian labor cost")
	check(is_equal_approx(_total_cartridges(campaign, null), initial_ammunition), "Equipping recruits transfers cartridges without manufacturing them")

	# The wagon removes its load from city inventory. Blocking the road pauses delivery.
	campaign.step(1.0)
	var route: Dictionary = campaign.supply_routes[0]
	var army_before: float = campaign.army_supplies["ammunition"]
	check(float(route["cargo"]["ammunition"]) > 0.0, "An automatic convoy contains actual cartridges")
	campaign.set_route_interrupted("village_army", true)
	campaign.step(7.0)
	check(campaign.army_supplies["ammunition"] == army_before, "An interrupted route cannot resupply the army")
	check(float(route["progress"]) == 0.0, "The blocked convoy remains at its actual progress")
	campaign.set_route_interrupted("village_army", false)
	campaign.step(22.0)
	check(campaign.army_supplies["ammunition"] > army_before, "Reopening the road allows physical delivery")
	# One four-worker workshop manufactures 0.48 cartridges per one-second economy tick.
	var produced_ammunition: float = 4.0 * 0.12 * campaign.elapsed_seconds
	check(is_equal_approx(_total_cartridges(campaign, null), initial_ammunition + produced_ammunition), "Only recorded workshop output increases the cartridge total")

	var battle = Battle.new()
	battle.setup(campaign.enlisted, campaign.town_center)
	# setup() also serves standalone combat benchmarks and gives abstract test ammunition.
	# A campaign integration MUST replace Patriot test ammunition with real issued stock.
	for index in range(battle.ammo.size()):
		if battle.teams[index] == 0:
			battle.ammo[index] = 0
	var before_issue: float = _total_cartridges(campaign, battle)
	var issued := _issue_ammunition(campaign, battle, 12)
	check(issued == 32 * 12, "The supplied company receives twelve cartridges per soldier")
	check(is_equal_approx(_total_cartridges(campaign, battle), before_issue), "Issuing cartridges debits army stores exactly once")
	check(_issue_ammunition(campaign, battle, 12) == 0, "Repeated top-up calls cannot duplicate a full cartridge pouch")

	# One aimed shot, an injured named officer, and an additional local casualty.
	battle.controlled_index = 0
	battle.cooldowns[0] = 0.0
	var target: int = battle.get_nearest_enemy(battle.positions[0], 0)
	check(target >= 0 and battle.fire_player(0, target), "A supplied officer can fire in the battle")
	var spent_rounds := 1
	check(is_equal_approx(_total_cartridges(campaign, battle) + spent_rounds, before_issue), "Firing consumes one real issued cartridge")
	check(not battle.fire_player(0, target), "Reload time prevents an immediate second shot")
	battle.damage_soldier(0, 35.0)
	campaign.apply_party_health(campaign.officers[1].member_id, battle.health[0])
	battle.damage_soldier(2, 100.0)
	campaign.apply_party_health(campaign.get_active_party()[2].id, battle.health[2])
	check(campaign.enlisted == 31 and campaign.population == 95, "Battle losses persist in both military and village population")
	check(campaign.officers[1]["health"] == 65.0, "The named lieutenant carries his wound into campaign state")
	check(campaign.enlisted == battle.get_team_alive(0), "Live army and campaign enlistment agree")

	var payload := {"campaign": campaign.snapshot(), "battle": battle.snapshot(), "spent_rounds": spent_rounds}
	var decoded: Dictionary = JSON.parse_string(JSON.stringify(payload))
	var restored_campaign = Campaign.new()
	var restored_battle = Battle.new()
	check(restored_campaign.restore(decoded["campaign"]), "Campaign half of the joint save validates")
	check(restored_battle.restore(decoded["battle"]), "Battle half of the joint save validates")
	check(restored_campaign.enlisted == restored_battle.get_team_alive(0), "Joint save retains army consistency")
	check(is_equal_approx(_total_cartridges(restored_campaign, restored_battle) + spent_rounds, before_issue), "Joint save/load cannot replenish ammunition")
	check(restored_battle.health[0] == 65.0 and restored_campaign.officers[1]["health"] == 65.0, "Officer injuries survive in both systems")
	check(restored_battle.cooldowns[0] > 0.0 and restored_battle.ammo[0] == 11, "Reload and cartridge count persist")
	check(restored_battle.health[2] == 0.0, "Loading does not resurrect a casualty")

	# Return surviving troops' remaining ammunition once. Ammunition on casualties is lost.
	var lost_rounds := 0
	var recovered_rounds := 0
	for index in range(restored_battle.ammo.size()):
		if restored_battle.teams[index] != 0:
			continue
		if restored_battle.health[index] > 0.0:
			recovered_rounds += restored_battle.ammo[index]
		else:
			lost_rounds += restored_battle.ammo[index]
		restored_battle.ammo[index] = 0
	restored_campaign.army_supplies["ammunition"] += recovered_rounds
	check(is_equal_approx(_total_cartridges(restored_campaign, restored_battle) + spent_rounds + lost_rounds, before_issue), "Debrief conserves remaining cartridges and accounts for casualty losses")
	check(_sum_team_ammo(restored_battle, 0) == 0, "Recovered rounds cannot be returned to stock a second time")

	# Exhaust the reserve. A new empty cartridge pouch cannot refill from a blocked route.
	var withdrawn: float = restored_campaign.take_army_supplies("ammunition", 1000000.0)
	restored_campaign.set_route_interrupted("village_army", true)
	check(_issue_ammunition(restored_campaign, restored_battle, 12) == 0, "An empty army reserve cannot fabricate ammunition")
	check(withdrawn >= recovered_rounds, "Withdrawal accounts for all recovered cartridges")


func _issue_ammunition(campaign, battle, target_per_soldier: int) -> int:
	var total := 0
	for index in range(battle.ammo.size()):
		if battle.teams[index] != 0 or battle.health[index] <= 0.0:
			continue
		var needed: int = maxi(0, target_per_soldier - battle.ammo[index])
		var available: int = floori(float(campaign.army_supplies["ammunition"]))
		var issued: int = int(campaign.take_army_supplies("ammunition", mini(needed, available)))
		battle.ammo[index] += issued
		total += issued
	return total


func _sum_team_ammo(battle, team: int) -> int:
	var total := 0
	for index in range(battle.ammo.size()):
		if battle.teams[index] == team:
			total += battle.ammo[index]
	return total


func _total_cartridges(campaign, battle) -> float:
	var total: float = float(campaign.resources["ammunition"]) + float(campaign.army_supplies["ammunition"])
	for route in campaign.supply_routes:
		total += float(route["cargo"]["ammunition"])
	if battle != null:
		total += _sum_team_ammo(battle, 0)
	return total
