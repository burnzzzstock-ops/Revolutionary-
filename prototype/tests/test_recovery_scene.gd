extends SceneTree

var game
var checks := 0
var failed := 0

func _initialize() -> void:
	call_deferred("_run")

func check(value: bool, context: String) -> bool:
	checks += 1
	if not value:
		failed += 1
		push_error(context)
	return value

func _run() -> void:
	game = load("res://main.tscn").instantiate()
	root.add_child(game)
	await process_frame
	game.set_process(false)
	game.save_path = ProjectSettings.globalize_path("res://../work/recovery-scene.json")
	for occupied in [false,true]:
		_run_route(occupied)
	_test_shortage()
	game.queue_free()
	await process_frame
	print("Recovery scene: %d checks / %d failures" % [checks,failed])
	quit(int(failed > 0))

func _start(occupied: bool) -> bool:
	if not check(game._story_playthrough("defense"),"Opening reaches the same defense"): return false
	game.battle.damage_soldier(2,22.0)
	game.battle.damage_soldier(3,100.0)
	game._update_battle_outcome()
	var old_resources: Dictionary = game.campaign.resources.duplicate(true)
	var issued: Dictionary = game.campaign.army_supplies.duplicate(true)
	var prior_count: int = game.campaign.enlisted
	if occupied: game._evacuate()
	else: game._withdraw()
	check(game.campaign.enlisted == prior_count and game.battle.health[2] == 78 and game.battle.health[3] == 0,"Retreat preserves wounded, fallen and head count")
	check(game.campaign.resources == old_resources,"Flight cannot grant or take village inventory")
	check(game.journal.visible and game.journal.recovery_cover,"Refuge scene shown")
	check(game.campaign.city_occupied == occupied,"Occupation and fallback remain separate")
	check(game.landscape.has_node("RidgeRefuge") == occupied,"Physical ridge tents appear only during occupation")
	var carried: Dictionary = game.story.get_state().camp_manifest.get("goods",{})
	for key in ["food","ammunition"]:
		check(is_equal_approx(issued[key], game.campaign.army_supplies[key]+carried.get(key,0.0)), "Flight conserves " + key)
	game.journal._open_retreat_book()
	return check(game.journal.event.get("id") == "chalked_manifest","First retreat card is actionable")

func _answer(index := 0) -> bool:
	var event: Dictionary = game.journal.event
	if not check(not event.is_empty(),"Pending recovery decision"): return false
	var count: int = game.recovery.get_state().resolved_choices.size()
	game._answer(event.id,event.choices[index].id)
	return check(game.recovery.get_state().resolved_choices.size() == count+1,"Record exactly one choice for " + event.id + ": " + game.journal.notice.text)

func _run_route(occupied: bool) -> void:
	if not _start(occupied): return
	var sealed: Dictionary = game.campaign.resources.duplicate(true)
	var stranded: Dictionary = game.campaign.supply_routes[0].duplicate(true)
	if not _answer(): return
	if not _answer(): return
	if occupied:
		if not _answer(): return
		if not _answer(1): return
	if not check(game.recovery.get_state().phase_id == "retake","Retake ready"): return
	var provisions: Dictionary = game.story.get_state().camp_manifest.get("goods",{}).duplicate(true)
	var prior: Dictionary = game.campaign.army_supplies.duplicate(true)
	if not check(game._save_game() and game._load_game(),"Restore retreat prior to returning"): return
	var camp_time: float = game.campaign.elapsed_seconds
	var total_upkeep := 0.0
	game._attempt_return()
	for frame in range(350):
		var active: int = game.campaign.enlisted
		game._process(0.1)
		total_upkeep += active * 0.004 * (game.campaign.elapsed_seconds - camp_time)
		camp_time = game.campaign.elapsed_seconds
		if game.return_clock > 2: break
	if not check(game.reclaiming and game.return_clock > 2,"Existing courier and soldiers reach the crossing"): return
	var timer: float = game.return_clock
	game.paused = true
	game._process(0.1)
	check(is_equal_approx(timer,game.return_clock),"Pause freezes control time")
	game.paused = false
	if not check(game._save_game() and game._load_game() and game.reclaiming and is_equal_approx(timer,game.return_clock),"Restore mid-return position and timer"): return
	if occupied:
		for key in sealed:
			check(absf(float(sealed[key])-float(game.campaign.resources[key]))<0.000001,"Sealed village %s stays untouched: %.8f -> %.8f" % [key,sealed[key],game.campaign.resources[key]])
	check(game.campaign.supply_routes[0].cargo == stranded.cargo and game.campaign.supply_routes[0].progress == stranded.progress,"Stranded wagon remains separate")
	for frame in range(250):
		var active: int = game.campaign.enlisted
		game._process(0.1)
		total_upkeep += active * 0.004 * (game.campaign.elapsed_seconds - camp_time)
		camp_time = game.campaign.elapsed_seconds
		if not game.reclaiming: break
	if not check(game.recovery.get_state().phase_id == "return_home","Reached the brook through actual simulation"): return
	check(not game.campaign.city_occupied and not game.landscape.has_node("RidgeRefuge"),"Recapture restores access and leaves camp")
	check(not game.campaign.supply_routes[0].intact,"Route remains closed pending repairs")
	if occupied:
		check(total_upkeep > 0, "Occupation consumes real camp food")
		provisions.food = maxf(0,provisions.food-total_upkeep)
		for key in ["food","ammunition"]:
			check(is_equal_approx(game.campaign.army_supplies[key],prior[key]+provisions[key]),"Surviving camp goods returned once: " + key)
		check(not game.story.retake_sites(),"No second transfer from camp")
	if not _answer(): return
	var timber: float = game.campaign.resources.timber
	if not _answer(1 if occupied else 0): return
	check(game.campaign.resources.timber == timber - (14 if occupied else 28),"One timber bill")
	check(game._story_stage() == "departure" and not game._answered("span_account"),"No second repair bill")
	if not check(game._save_game() and game._load_game(),"Save and restore after repair"): return
	if occupied:
		game._story_tick(7)
		check(not game.campaign.supply_routes[0].intact,"Roof delay preserves closure")
		check(game._save_game() and game._load_game(),"Roof delay survives reload")
		game._story_tick(9)
	check(game.campaign.supply_routes[0].intact,"Inspection permits deliveries")
	game._toggle_journal()
	game._answer("seven_places","common_table")
	check(game._save_game() and game._load_game() and game._story_stage()=="complete","Finish original story after recovery")

func _test_shortage() -> void:
	if not check(game._story_playthrough("defense"),"Shortage fixture setup"): return
	game.campaign.army_supplies = {"food":0.0, "ammunition":0.0}
	game._evacuate()
	game.journal._open_retreat_book()
	game._recovery_choice("leave_unmet")
	game._recovery_choice("leave_unmet")
	if not check(game.recovery.get_state().phase_id=="winter_camp","Unfunded retreat cannot strand the player"): return
	game._begin_shift()
	check(game.recovery.get_busy_member_ids().size()==3,"Shift occupies real survivors")
	game._story_tick(30)
	if not check(game._save_game() and game._load_game(),"Camp shift saves"): return
	check(game.recovery.get_state().shift.remaining==60,"Exact time remaining")
	game._story_tick(60)
	check(game.recovery.get_busy_member_ids().is_empty(),"Shift releases all workers")
	check(game.story.get_state().camp_manifest.goods.food==0 and game.campaign.city_occupied,"No free stock or automatic recapture")

