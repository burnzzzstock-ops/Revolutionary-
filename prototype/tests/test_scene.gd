extends SceneTree
## Scene-level regression tests. Uses procedural presentation but requires no display.

var assertions := 0
var failures := 0
var game


func _initialize() -> void:
	call_deferred("_run")


func _run() -> void:
	game = load("res://main.tscn").instantiate()
	root.add_child(game)
	await process_frame
	game.set_process(false)
	game.save_path = ProjectSettings.globalize_path("res://../../scene-test-save.json")
	_test_ammunition_rebuild()
	_test_casualty_recruitment_and_possession()
	_test_scene_save()
	_test_party_panel()
	_test_village_art()
	_test_opening_scene()
	game._set_pov(false)
	game.queue_free()
	await process_frame
	print("Scene tests: %d assertions, %d failures" % [assertions, failures])
	quit(1 if failures else 0)


func check(condition: bool, message: String) -> void:
	assertions += 1
	if not condition:
		failures += 1
		push_error(message)


func _test_ammunition_rebuild() -> void:
	game._start_campaign(0)
	var before := _total_ammunition()
	check(is_equal_approx(before, 1488.0), "Initial parade issues ammunition from actual campaign stores")
	game._reset_parade()
	check(is_equal_approx(_total_ammunition(), before), "Repeated parade reconstruction does not duplicate ammunition")
	game._start_battle()
	check(is_equal_approx(_total_ammunition(), before), "Starting a defense does not create free ammunition")
	game.battle_active = false
	game.battle.ammo[0] = 11
	game.campaign.army_supplies["ammunition"] = 0.5
	before = _total_ammunition()
	game._reset_parade()
	check(is_equal_approx(_total_ammunition(), before), "Fractional reserve must not disappear when issuing integer cartridges")
	check(game.battle.ammo[0] == 11, "Half a cartridge cannot become a usable full round")


func _test_casualty_recruitment_and_possession() -> void:
	game._start_campaign(0)
	game._start_battle()
	game.battle.damage_soldier(0, 32.0)
	game.battle.damage_soldier(1, 100.0)
	game.battle.damage_soldier(3, 100.0)
	game._update_battle_outcome()
	check(game.campaign.officers[1]["health"] == 68.0, "Unpossessed lieutenant injury persists")
	check(game.campaign.officers[2]["health"] == 0.0, "Unpossessed sergeant death persists")
	check(game.campaign.enlisted == 22, "Army loses both actual casualties")
	game._set_pov(true, 0)
	check(game.first_person, "Surviving wounded officer remains possessable")
	game._set_pov(true, 1)
	check(not game.first_person or (game.officer_index == game.battle.controlled_index and game.battle.health[game.officer_index] > 0.0), "Refusing a fallen officer must not change camera identity to the casualty")
	game._set_pov(false)
	game.battle_active = false
	var workers: int = game.campaign.available_workers()
	var ammunition := _total_ammunition()
	# The fallen members' pouches are explicit battlefield losses upon roster rebuild.
	var lost_ammunition: int = game.battle.ammo[3] + game.battle.ammo[1]
	game._recruit("local")
	check(game.campaign.enlisted == 28 and game.battle.get_team_alive(0) == 28, "Post-casualty recruitment adds six living soldiers")
	check(game.campaign.available_workers() == workers - 6, "New local recruits still cost civilian labor")
	check(game.battle.health[0] == 68.0 and game.battle.health[1] == 0.0, "Recruiting preserves wounded and fallen named officers")
	check(is_equal_approx(_total_ammunition() + lost_ammunition, ammunition), "Recruitment/rebuild accounts for lost casualty cartridges without fabricating new rounds")
	game._set_pov(true, 1)
	check(not game.first_person, "Recruitment cannot resurrect and possess the fallen sergeant")


func _test_scene_save() -> void:
	game._start_campaign(2)
	game._start_battle()
	game.battle.damage_soldier(0, 26.0)
	game._update_battle_outcome()
	game._order_move(game.campaign.town_center + Vector3(20, 0, 40))
	game.paused = true
	game.time_scale = 0.25
	var food: float = game.campaign.resources["food"]
	var ammunition := _total_ammunition()
	check(game._save_game(), "Scene save writes successfully")
	game.campaign.resources["food"] = 1.0
	game.pending_orders.clear()
	game.paused = false
	game.time_scale = 1.0
	check(game._load_game(), "Scene load validates a real saved state")
	check(game.campaign.resources["food"] == food, "Scene load actually restores mutated stores")
	check(game.pending_orders.size() == 1, "Courier orders survive scene save/load")
	check(game.paused and game.time_scale == 0.25, "Paused slow-motion state survives scene save/load")
	check(is_equal_approx(_total_ammunition(), ammunition), "Scene save/load preserves all ammunition accounts")
	check(game.campaign.officers[1]["health"] == 74.0 and game.battle.health[0] == 74.0, "Named officer injury survives both systems")
	var valid_text := FileAccess.get_file_as_string(game.save_path)
	var invalid: Dictionary = JSON.parse_string(valid_text)
	invalid["campaign"]["officers"][1]["health"] = 100.0
	_write_payload(invalid)
	var before := JSON.stringify(game.campaign.snapshot())
	check(not game._load_game(), "Scene load rejects cross-system officer health disagreement")
	check(JSON.stringify(game.campaign.snapshot()) == before, "Rejected joint save leaves current campaign untouched")
	invalid = JSON.parse_string(valid_text)
	invalid["pending_orders"][0]["remaining"] = -5.0
	_write_payload(invalid)
	check(not game._load_game(), "Scene load rejects invalid courier timing")
	invalid = JSON.parse_string(valid_text)
	invalid["campaign"]["enlisted"] += 1
	invalid["campaign"]["outside_enlisted"] += 1
	_write_payload(invalid)
	check(not game._load_game(), "Scene load rejects battle/campaign military count mismatch")
	invalid = JSON.parse_string(valid_text)
	# Founder and sergeant are both at full health, so health checks alone miss this swap.
	var previous_founder: Dictionary = invalid["campaign"]["officers"][0]
	invalid["campaign"]["officers"][0] = invalid["campaign"]["officers"][2]
	invalid["campaign"]["officers"][2] = previous_founder
	var campaign_probe = load("res://scripts/campaign_state.gd").new()
	check(campaign_probe.restore(invalid["campaign"]), "Reordered records are structurally valid and require scene identity checks")
	_write_payload(invalid)
	check(not game._load_game(), "Scene load rejects reordered founder and subordinate identities")
	check(JSON.stringify(game.campaign.snapshot()) == before, "Officer identity rejection leaves the current campaign unchanged")
	invalid = JSON.parse_string(valid_text)
	var enemy_index: int = invalid["battle"]["teams"].find(1.0)
	if enemy_index < 0:
		enemy_index = invalid["battle"]["teams"].find(1)
	check(enemy_index >= 0, "Malicious team-save test has an opposing soldier to exchange")
	invalid["battle"]["teams"][0] = 1
	invalid["battle"]["teams"][enemy_index] = 0
	# Cached formation membership is optional; ask the data layer to rebuild it legitimately.
	invalid["battle"].erase("formation_targets")
	invalid["battle"].erase("live_members")
	var battle_probe = load("res://scripts/battle_sim.gd").new()
	check(battle_probe.restore(invalid["battle"]), "Exchanged teams remain a valid generic battle payload")
	check(battle_probe.get_team_alive(0) == int(invalid["campaign"]["enlisted"]), "Exchanged teams preserve military counts and evade count-only checks")
	_write_payload(invalid)
	check(not game._load_game(), "Scene load rejects an enemy soldier in the lieutenant's persistent slot")
	check(JSON.stringify(game.campaign.snapshot()) == before, "Officer-team rejection leaves the current campaign unchanged")
	var file := FileAccess.open(game.save_path, FileAccess.WRITE)
	file.store_string(valid_text)
	file.close()
	check(game._load_game(), "Valid state still loads after rejected corrupt saves")


func _write_payload(payload: Dictionary) -> void:
	var file := FileAccess.open(game.save_path, FileAccess.WRITE)
	file.store_string(JSON.stringify(payload))
	file.close()


func _total_ammunition() -> float:
	var total: float = game.campaign.resources["ammunition"] + game.campaign.army_supplies["ammunition"]
	for force in game.campaign.autonomous_forces:
		total += force.supplies.ammunition
	for route in game.campaign.supply_routes:
		total += float(route["cargo"]["ammunition"])
	for index in range(game.battle.ammo.size()):
		if game.battle.teams[index] == 0:
			total += game.battle.ammo[index]
	return total

func _test_party_panel() -> void:
	game._start_campaign(0)
	var before := _total_ammunition()
	var leader: String = game.battle_member_ids[0]
	var replacement: String = game.battle_member_ids[8]
	var position: Vector3 = game.battle.positions[8]
	game.battle.cooldowns[8] = 9.5
	game.battle.damage_soldier(8, 22)
	game._sync_party_health()
	game._toggle_party()
	check(game.party_panel.visible and game.party_list.item_count == 24, "Company panel shows the full active roster")
	game._policy("protect_harvest")
	check(game.campaign.community_support == 70, "Council decisions affect the village")
	game._cycle_priority()
	check(game.campaign.supply_priority == "army", "Wagon priorities are actionable")
	game._commission()
	check(game.campaign.autonomous_forces.size() == 1 and game.campaign.enlisted == 17, "General and six companions leave direct control")
	check(is_equal_approx(_total_ammunition(), before), "Departing pouches follow the general exactly once")
	check(game.battle_member_ids[0] == "" and leader not in game.battle_member_ids, "Vacant officer slot excludes independent general")
	check(game.campaign.find_party_member(leader).health == 100, "Commission does not wound the officer")
	game._toggle_support(game.campaign.autonomous_forces[0].id)
	check(not game.campaign.autonomous_forces[0].support_enabled, "Treasury can suspend allied recruitment")
	game._toggle_party()
	game._set_pov(true, 0)
	check(not game.first_person, "General is unavailable to possess")
	check(game._save_game() and game._load_game(), "Independent general and vacant office survive reload")
	game._toggle_party()
	game.selected_member = replacement
	game._appoint("lieutenant")
	check(game.battle_member_ids[0] == replacement and game.battle.health[0] == 78, "Replacement keeps their own injury")
	check(game.battle.positions[0] == position and game.battle.cooldowns[0] == 9.5, "Appointment preserves movement and reload")
	game._toggle_party()
	game._set_pov(true, 0)
	check(game.first_person, "Newly appointed officer is playable")
	game._set_pov(false)
	check(game._save_game() and game._load_game(), "Reassigned officer and independent command survive reload")
	var invalid := JSON.parse_string(FileAccess.get_file_as_string(game.save_path)) as Dictionary
	invalid.battle_member_ids[3] = invalid.battle_member_ids[2]
	_write_payload(invalid)
	check(not game._load_game(), "Duplicated field identity is rejected")

func _test_village_art() -> void:
	game._start_campaign(0)
	game._update_wagon()
	if "--procedural-village" in OS.get_cmdline_user_args() or not ResourceLoader.exists("res://assets/generated/Village.glb"):
		check(game.wagon_full == null and game.wagon.get_child_count() > 0, "Procedural fallback still builds a wagon")
		check(game.landscape._settlement_root.get_child_count() > 7, "Procedural settlement remains usable without art")
		return
	var kit: Dictionary = game.landscape.village_meshes
	var sizes := {"TimberDwelling":Vector3(8.454, 6.999, 7.014), "EnglishBarn":Vector3(11.722, 6.73, 7.716), "VillageSmithy":Vector3(9.379, 5.592, 6.13), "SupplyWagon":Vector3(2.024, 1.83, 5.22)}
	for id in sizes:
		check(kit.has(id), "Expected imported visual " + id)
		if not kit.has(id): continue
		var bounds: AABB = kit[id][1] * kit[id][0].get_aabb()
		check(bounds.size.distance_to(sizes[id]) < 0.03, id + " has the original dimensions in metres")
		check(absf(bounds.position.y) < 0.11, id + " pivot is at grade")
	var mat: ORMMaterial3D = game.landscape.village_material
	check(mat != null and mat.orm_texture != null and mat.normal_texture != null and mat.albedo_texture != null, "Shared surface has all three texture maps")
	check(game.wagon_empty.visible and not game.wagon_full.visible, "Unloaded wagon at rest")
	game.campaign.step(1)
	game._update_wagon()
	check(game.wagon_full.visible and not game.wagon_empty.visible, "Cargo model tracks a loaded wagon")
	game.campaign.step(22)
	game._update_wagon()
	check(game.wagon_empty.visible and not game.wagon_full.visible, "Wagon returns empty after delivery")

func _test_opening_scene() -> void:
	game._start_campaign(0,true)
	check(game.story != null and game.journal.visible, "New Massachusetts story starts in its journal")
	check(game.campaign.party.size() == 24, "Story profiles enrich the existing company")
	for member in game.campaign.party:
		check(game.journal.faces.has(member.id), "Alder Brook portrait mapped for " + member.name)
	if game.landscape.village_meshes.has("TimberBridge"):
		check(game.landscape._settlement_root.find_child("TimberBridge",true,false) != null, "The Blender crossing is in the story village")
	var first_button: Button
	for child in game.journal.get_children():
		if child is Button and child.text.begins_with("A     "): first_button = child
	check(first_button != null, "The first card offers a clickable choice")
	if first_button: first_button.pressed.emit()
	check(game._answered("flour_book") and game.campaign.resources.food == 176, "Card click spends flour once")
	game._answer("flour_book","sealed_tally")
	check(game.campaign.resources.food == 176, "Replaying an old click has no effect")
	for branch in ["story","meal","withdraw","occupied"]:
		check(game._story_playthrough(branch), "Story playthrough and reload for " + branch)
		if branch == "story":
			check(game.story.get_state().resolved_choices.size() == 6, "Six decisions persisted")
			check(game.campaign.autonomous_forces.size() == 1, "One independent command persists")
			var damaged: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(game.save_path))
			damaged.story.mission.stage_id = "bread"
			_write_payload(damaged)
			check(not game._load_game() and game._story_stage() == "complete", "Inconsistent stage cannot replace the live story")
	for index in range(7):
		game._start_campaign(index)
		check(game.story == null and game.campaign.selected_region == index and not game.journal.visible, "Sandbox start %d remains independent" % index)
