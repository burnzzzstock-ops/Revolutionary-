extends SceneTree

var game
var out: String
var report := {}
var seconds := 10.0
var counts := {}
var traces := {}
var rows: Array = []
var phase: String
var last_us: int
var full_start: int

func _init():
	call_deferred("_run")

func _fail(reason: String):
	push_error(reason)
	quit(3)

func mark(label: String):
	var f := FileAccess.open(out + "/phase.txt",FileAccess.WRITE)
	f.store_string(label)
	f.close()

func state() -> Dictionary:
	var c = game.campaign
	var b = game.battle
	var r = c.supply_routes[0]
	return {
		"elapsed_s":c.elapsed_seconds,"stage":game._story_stage(),"population":c.population,
		"workers":c.available_workers(),"employed":c.employed_workers(),"buildings":c.buildings.size(),
		"local_enlisted":c.local_enlisted,"enlisted":c.enlisted,"active_party":c.get_active_party().size(),
		"food":c.resources.food,"routes":c.supply_routes.size(),"wagon_progress":r.progress,"route":r.status,
		"cargo_food":r.cargo.food,"wagon_visible":game.wagon.visible,"wagon_position":str(game.wagon.position),
		"slots":b.positions.size(),"patriots_alive":b.get_team_alive(0),"enemy_slots_alive":b.get_team_alive(1),
		"enemy_active":b.get_team_alive(1) if game.battle_active else 0,
		"enemy_renderer":game.soldiers[1].visible,"battle":game.battle_active,"battle_seconds":b.elapsed,
		"shots":b.shots_fired,"controlled":b.controlled_index,"first_person":game.first_person,
		"officer":game.battle_member_ids[game.officer_index] if game.first_person else "",
		"paused":game.paused,"journal":game.journal.visible,"party_panel":game.party_panel.visible,
		"camera":str(game.camera.global_position),"rotation":str(game.camera.rotation),"fov":game.camera.fov,
		"resolution":[root.size.x,root.size.y],"scale":root.scaling_3d_scale,
		"node_count":get_node_count(),"frames_drawn":Engine.get_frames_drawn()
	}

func wait_render(duration: float):
	var start := Time.get_ticks_usec()
	while Time.get_ticks_usec()-start < duration*1000000:
		await RenderingServer.frame_post_draw

func screenshot(label: String):
	var img := root.get_texture().get_image()
	report[label+"_image"] = [img.get_width(),img.get_height(),img.save_png(out+"/"+label+".png")]

func measure(label:String):
	var rid := root.get_viewport_rid()
	var officer := bool(game.first_person)
	var combat := bool(game.battle_active)
	var base_focus:Vector3 = game.focus
	var base_yaw:float = game.yaw
	var start_state := state()
	var invalid := 0
	var data := []
	var before := Time.get_ticks_usec()
	var started := before
	mark(label)
	await RenderingServer.frame_post_draw
	before = Time.get_ticks_usec()
	started = before
	while before-started < seconds*1000000:
		var t := float(before-started)/1000000.0
		if officer:
			game.yaw = base_yaw + 0.14*sin(t*0.7)
			game.pitch = -0.035 + 0.02*sin(t*0.9)
		else:
			game.focus = base_focus + Vector3(10*sin(t*0.54),0,7*sin(t*0.76))
		await RenderingServer.frame_post_draw
		var after := Time.get_ticks_usec()
		if game.paused or game.party_panel.visible or game.journal.visible or game.first_person != officer or game.battle_active != combat or root.size != Vector2i(2560,1440) or not game.running:
			invalid += 1
		data.append([after,after-before,RenderingServer.viewport_get_measured_render_time_cpu(rid),
			RenderingServer.viewport_get_measured_render_time_gpu(rid),
			Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME),
			Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME),
			Performance.get_monitor(Performance.MEMORY_STATIC),
			Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED),
			game.campaign.population,game.battle.get_team_alive(0),
			game.battle.get_team_alive(1) if combat else 0,game.battle.shots_fired])
		before = after
	mark("between")
	report[label]={"start":start_state,"end":state(),"invalid_frames":invalid,"samples":data.size(),"start_us":started,"end_us":before}
	screenshot(label)
	var csv := FileAccess.open(out+"/"+label+".csv",FileAccess.WRITE)
	csv.store_line("end_us,frame_us,viewport_cpu_ms,viewport_gpu_ms,draws,primitives,static_bytes,video_bytes,population,patriots,active_enemies,shots")
	for row in data:
		csv.store_line(",".join(row.map(func(x): return str(x))))
	csv.close()
	print("MEASURED ",label," ",data.size()," frames")

func _run():
	out = OS.get_cmdline_user_args()[0]
	seconds = float(OS.get_cmdline_user_args()[1])
	if DisplayServer.get_name() == "headless" or RenderingServer.get_video_adapter_name().is_empty():
		_fail("Real renderer required")
		return
	DisplayServer.window_set_flag(DisplayServer.WINDOW_FLAG_NO_FOCUS,true)
	root.position = Vector2i(-10000,-10000)
	root.size = Vector2i(2560,1440)
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	Engine.max_fps = 0
	OS.low_processor_usage_mode = false
	RenderingServer.viewport_set_measure_render_time(root.get_viewport_rid(),true)
	game = load("res://main.tscn").instantiate()
	root.add_child(game)
	game.save_path = out+"/private-save.json"
	game._start_campaign(0,true)
	if game.story == null or game.journal.event.id != "flour_book" or game.landscape.village_meshes.is_empty():
		_fail("No story or village meshes")
		return
	game._answer("flour_book","sealed_tally")
	game._journal_farm()
	game._place_building(game.campaign.town_center + Vector3(-32,0,54))
	game._story_tick(2.0)
	game._answer("forge_book",game.journal.event.choices[0].id)
	game._journal_recruit("local")
	game._answer("return_fare",game.journal.event.choices[0].id)
	game._toggle_journal()
	if game._story_stage()!="dispatch" or game.journal.visible or game.campaign.enlisted!=25:
		_fail("Failed to dispatch")
		return
	mark("warmup")
	await wait_render(2.5)
	var instances := {}
	for node in game.find_children("*","MeshInstance3D",true,false):
		if node.material_override == game.landscape.village_material and node.is_visible_in_tree():
			instances[str(node.name)] = instances.get(str(node.name),0)+1
	report={"engine":Engine.get_version_info().string,"cpu":OS.get_processor_name(),"os":OS.get_distribution_name(),
		"gpu":RenderingServer.get_video_adapter_name(),"api":RenderingServer.get_video_adapter_api_version(),
		"renderer":RenderingServer.get_current_rendering_method(),"driver":RenderingServer.get_current_rendering_driver_name(),
		"display":DisplayServer.get_name(),"vsync":DisplayServer.window_get_vsync_mode(),"fps_cap":Engine.max_fps,
		"window_position":str(root.position),"village_library":game.landscape.village_meshes.keys(),"village_instances":instances,
		"warmup_s":2.5,"requested_s":seconds,"chapter":"The Return Fare"}
	await measure("village")
	for i in 28:
		if game._story_stage()!="dispatch": break
		game._story_tick(1.0)
	if game._story_stage()!="crossing":
		_fail("Missing crossing")
		return
	game._answer("last_cart",game.journal.event.choices[0].id)
	game._toggle_journal()
	for i in 50:
		if game._story_stage()!="crossing": break
		game._story_tick(1.0)
	if game._story_stage()!="defense" or not game.journal.visible:
		_fail("Missing defense")
		return
	game._defense_action()
	await RenderingServer.frame_post_draw
	report["defense_entry"]=state()
	screenshot("defense")
	await wait_render(1.0)
	var key := InputEventKey.new()
	key.physical_keycode = KEY_TAB
	key.pressed = true
	game._unhandled_input(key)
	if not game.first_person or not game.battle_active:
		_fail("Officer unavailable")
		return
	await wait_render(2.5)
	while game.battle.elapsed < 13.0 and game.battle_active and game.first_person:
		await RenderingServer.frame_post_draw
	await measure("officer")
	var f := FileAccess.open(out+"/scene.json",FileAccess.WRITE)
	f.store_string(JSON.stringify(report,"  "))
	f.close()
	print("CHAPTER_CAPTURE_OK")
	quit(0)

