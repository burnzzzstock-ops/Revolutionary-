extends SceneTree
## Exercise the real scene after import, including the roster rebuild that
## creates a fresh reserve of opponents before another defense has begun.
var game
var view
var checked := 0
var failures := 0

func _initialize() -> void:
	call_deferred("_run")

func check(ok: bool, label: String) -> bool:
	checked += 1
	if not ok:
		failures += 1
		push_error(label)
	return ok

func _press(code: Key) -> void:
	var key := InputEventKey.new()
	key.pressed = true
	key.physical_keycode = code
	game._unhandled_input(key)

func _run() -> void:
	game = load("res://main.tscn").instantiate()
	var scratch := ProjectSettings.globalize_path("res://../work/company-%d-%d" % [OS.get_process_id(),Time.get_ticks_usec()])
	if not check(DirAccess.make_dir_recursive_absolute(scratch)==OK,"Isolated save directory"):
		quit(1)
		return
	game.save_path = scratch.path_join("company.json")
	root.add_child(game)
	await process_frame
	game.set_process(false)
	game._start_campaign(0)
	game._process(0.0)
	view = game.company_view
	if check(_matches_roster(),"Imported actors match all persistent Patriot identities and offices"):
		_controls()
		_battle()
	game._set_pov(false)
	game.queue_free()
	await process_frame
	print("Company view: %d checks / %d failures" % [checked,failures])
	quit(int(failures>0))

func _matches_roster() -> bool:
	var seen := {}
	for index in game.battle_member_ids.size():
		var key: String = game.battle_member_ids[index]
		if key.is_empty(): continue
		var actor = view.figures.get(key)
		if not actor or not actor.visible or not actor.has_rig() or seen.has(key): return false
		if actor._identity!=int(key.get_slice("_",1)) or actor._role!=("officer" if index<2 else "militia"): return false
		if index<2 and game.campaign.officers[index+1].member_id!=key: return false
		var point: Vector3 = game.battle.positions[index]
		if Vector2(point.x,point.z).distance_to(Vector2(actor.position.x,actor.position.z))>0.01: return false
		seen[key]=true
	return seen.size() == game.campaign.enlisted

func _visible_regulars() -> int:
	var count := 0
	for actor in view.figures.values():
		if actor._role=="british" and actor.is_visible_in_tree(): count+=1
	return count

func _controls() -> void:
	var lt = view.figures[game.battle_member_ids[0]]
	var sgt = view.figures[game.battle_member_ids[1]]
	_press(KEY_TAB)
	game._process(0.0)
	check(game.first_person and game.battle.controlled_index==0 and not lt.visible and sgt.visible,"Tab hides only the possessed lieutenant")
	game._set_pov(true,1)
	game._process(0.0)
	check(game.battle.controlled_index==1 and lt.visible and not sgt.visible,"Control transfer hides the sergeant and restores the lieutenant")
	_press(KEY_TAB)
	game._process(0.0)
	check(not game.first_person and game.battle.controlled_index==-1 and lt.visible and sgt.visible,"Overhead view restores both officers")
	var before: float = lt._phase
	_press(KEY_SPACE)
	game._process(0.1)
	check(game.paused and lt._phase==before,"Paused actors stay frozen")
	_press(KEY_SPACE)
	game._process(0.1)
	check(not game.paused and lt._phase!=before,"Returning to real time advances presentation")

func _battle() -> void:
	game._start_battle()
	game._process(0.0)
	var count: int = game.battle_member_ids.size()
	check(game.battle_active and _visible_regulars()==count and game.soldiers[1].visible,"Active battle displays both sides")
	var key: String = game.battle_member_ids[2]
	var actor = view.figures[key]
	var survivor: String = game.battle_member_ids[3]
	var retained = view.figures[survivor]
	game.battle.damage_soldier(2,100.0)
	game._update_battle_outcome()
	game._process(0.0)
	check(actor.visible and absf(actor.basis.y.y)<0.01,"Fallen Patriot lies down")
	var at: Vector3 = actor.position
	_press(KEY_F5)
	if not check(FileAccess.file_exists(game.save_path),"F5 created the private campaign"): return
	var previous = game.campaign
	_press(KEY_F9)
	game._process(0.0)
	if not check(game.campaign!=previous and game.battle_active,"F9 restored this active battle"): return
	actor = view.figures[key]
	check(game.battle.health[2]==0 and actor.visible and actor.position.is_equal_approx(at) and absf(actor.basis.y.y)<0.01,"F9 keeps the same fallen body on the ground")
	var near: Vector3 = game.camera.position
	game.camera.position = near+Vector3.UP*400
	game._update_soldiers()
	check(not actor.visible and not retained.visible and _visible_regulars()==0,"Distant view hides detailed actors")
	for team in [0,1]:
		var batch: MultiMeshInstance3D = game.soldiers[team]
		check(batch.is_visible_in_tree() and batch.multimesh.instance_count==count,"Distant formation retains every slot for team %d"%team)
	game.camera.position=near
	game._update_soldiers()
	check(actor.visible and absf(actor.basis.y.y)<0.01 and _visible_regulars()==count,"Returning to near view restores both sides and casualty pose")
	for i in range(count,game.battle.health.size()): game.battle.damage_soldier(i,100.0)
	game._update_battle_outcome()
	game._process(0.0)
	check(not game.battle_active and game.casualty_count==1,"Victory fixture retains a Patriot casualty")
	game.local_button.pressed.emit()
	game._process(0.0)
	check(game.campaign.enlisted>count and game.battle.get_team_alive(1)>0,"Recruitment rebuilds the next opponent roster")
	check(not game.soldiers[1].visible and _visible_regulars()==0,"Reserve opponents remain hidden in peacetime")
	check(not view.figures.has(key) and view.figures.get(survivor)==retained and _matches_roster(),"Compacting ranks removes the deceased and keeps each survivor's identity")
	_press(KEY_F5)
	previous=game.campaign
	_press(KEY_F9)
	game._process(0.0)
	check(game.campaign!=previous and not game.soldiers[1].visible and _visible_regulars()==0,"No phantom redcoats after reloading the refreshed company")
	game._start_battle()
	game._process(0.0)
	check(_visible_regulars()==game.battle.get_team_alive(1) and _visible_regulars()>0,"A new active defense reveals the new opponents")
