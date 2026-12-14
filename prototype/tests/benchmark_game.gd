extends SceneTree
## Real main-scene baseline. Run without --headless, with a writable --log-file.
## This intentionally measures the small actual game scene, not the 15k stress scene.

var game
var warmup: int = 120
var samples_per_view: int = 150
var report_path: String = ""
var started_usec: int = 0
var deadline_usec: int = 0
var timed_out: bool = false
var results: Dictionary = {}
var resolution := Vector2i(1600, 900)
var actual_initial_warmup_frames: int = 0
var actual_officer_warmup_frames: int = 0


func _init() -> void:
	call_deferred("_run")


func _run() -> void:
	started_usec = Time.get_ticks_usec()
	deadline_usec = started_usec + 27000000
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--warmup="):
			warmup = maxi(1, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--frames="):
			samples_per_view = maxi(10, int(argument.get_slice("=", 1)) / 2)
		elif argument.begins_with("--report="):
			report_path = argument.trim_prefix("--report=")
	if DisplayServer.get_name() == "headless" or RenderingServer.get_video_adapter_name().is_empty():
		push_error("Main-game benchmark requires a real renderer; do not use --headless.")
		quit(2)
		return
	Engine.max_fps = 0
	OS.low_processor_usage_mode = false
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	DisplayServer.window_set_flag(DisplayServer.WINDOW_FLAG_NO_FOCUS, true)
	root.size = resolution
	root.position = Vector2i(-10000, -10000)
	RenderingServer.viewport_set_measure_render_time(root.get_viewport_rid(), true)
	var scene: PackedScene = load("res://main.tscn")
	game = scene.instantiate()
	root.add_child(game)
	game.call("_start_campaign", 0)
	game.call("_start_battle")
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	var warmup_started := Time.get_ticks_usec()
	while actual_initial_warmup_frames < warmup or Time.get_ticks_usec() - warmup_started < 2000000:
		await RenderingServer.frame_post_draw
		actual_initial_warmup_frames += 1
		if _deadline_reached():
			_finish()
			return
	results["overhead"] = await _measure_view(samples_per_view)
	if not timed_out:
		var available_officer: int = 0 if game.battle.health[0] > 0.0 else 1
		game.call("_set_pov", true, available_officer)
		# Preserve the user's mouse; rendering an officer view needs no pointer capture.
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
		var officer_warmup_started := Time.get_ticks_usec()
		while actual_officer_warmup_frames < 20 or Time.get_ticks_usec() - officer_warmup_started < 2000000:
			await RenderingServer.frame_post_draw
			actual_officer_warmup_frames += 1
			if _deadline_reached():
				break
		if not timed_out:
			results["officer"] = await _measure_view(samples_per_view)
	_finish()


func _measure_view(count: int) -> Dictionary:
	var intervals: Array[float] = []
	var engine_process_ms: Array[float] = []
	var render_cpu_ms: Array[float] = []
	var gpu_ms: Array[float] = []
	var draw_calls: Array[float] = []
	var rendered_objects: Array[float] = []
	var primitives: Array[float] = []
	var before := Time.get_ticks_usec()
	var viewport_rid := root.get_viewport_rid()
	var initial_alive := [game.battle.get_team_alive(0), game.battle.get_team_alive(1)]
	for frame in range(count):
		await RenderingServer.frame_post_draw
		var after := Time.get_ticks_usec()
		intervals.append(float(after - before) / 1000.0)
		engine_process_ms.append(Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0)
		render_cpu_ms.append(RenderingServer.viewport_get_measured_render_time_cpu(viewport_rid))
		gpu_ms.append(RenderingServer.viewport_get_measured_render_time_gpu(viewport_rid))
		draw_calls.append(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))
		rendered_objects.append(Performance.get_monitor(Performance.RENDER_TOTAL_OBJECTS_IN_FRAME))
		primitives.append(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME))
		before = after
		if _deadline_reached():
			break
	var frame_stats := _stats(intervals)
	return {
		"sampled_frames": intervals.size(),
		"requested_frames": count,
		"actual_first_person": bool(game.first_person),
		"actual_paused": bool(game.paused),
		"battle_active": bool(game.battle_active),
		"soldier_slots": game.battle.positions.size(),
		"initial_alive": initial_alive,
		"final_alive": [game.battle.get_team_alive(0), game.battle.get_team_alive(1)],
		"average_fps": 1000.0 / float(frame_stats.get("mean", 1.0)),
		"frame_interval_ms": frame_stats,
		"engine_process_ms": _stats(engine_process_ms),
		"render_cpu_ms": _stats(render_cpu_ms),
		"gpu_ms": _stats(gpu_ms),
		"draw_calls": _stats(draw_calls),
		"rendered_objects": _stats(rendered_objects),
		"primitives": _stats(primitives),
		"node_count": get_node_count(),
		"raw_frame_ms": intervals,
		"raw_engine_process_ms": engine_process_ms,
		"raw_render_cpu_ms": render_cpu_ms,
		"raw_gpu_ms": gpu_ms,
		"raw_draw_calls": draw_calls,
	}


func _stats(values: Array[float]) -> Dictionary:
	if values.is_empty():
		return {}
	var sorted: Array[float] = values.duplicate()
	sorted.sort()
	var sum := 0.0
	for value in values:
		sum += value
	return {
		"mean": sum / values.size(),
		"p50": sorted[int((sorted.size() - 1) * 0.50)],
		"p95": sorted[int((sorted.size() - 1) * 0.95)],
		"p99": sorted[int((sorted.size() - 1) * 0.99)],
		"max": sorted[-1],
	}


func _deadline_reached() -> bool:
	if Time.get_ticks_usec() >= deadline_usec:
		timed_out = true
	return timed_out


func _finish() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	var report := {
		"mode": "actual_main_scene_small_battle",
		"engine": Engine.get_version_info()["string"],
		"rendering_method": RenderingServer.get_current_rendering_method(),
		"rendering_driver": RenderingServer.get_current_rendering_driver_name(),
		"video_adapter": RenderingServer.get_video_adapter_name(),
		"video_api": RenderingServer.get_video_adapter_api_version(),
		"display_driver": DisplayServer.get_name(),
		"headless": false,
		"resolution": [resolution.x, resolution.y],
		"vsync_disabled": DisplayServer.window_get_vsync_mode() == DisplayServer.VSYNC_DISABLED,
		"max_fps": Engine.max_fps,
		"window_offscreen": true,
		"initial_warmup_frames_minimum": warmup,
		"initial_warmup_frames_actual": actual_initial_warmup_frames,
		"officer_transition_warmup_frames_minimum": 20,
		"officer_transition_warmup_frames_actual": actual_officer_warmup_frames,
		"minimum_warmup_seconds_per_view": 2.0,
		"timed_out": timed_out,
		"total_wall_seconds": float(Time.get_ticks_usec() - started_usec) / 1000000.0,
		"views": results,
		"limitations": "Small initial village battle at one starting location. No 15,000-soldier claim, no smoke stress, no long-distance streaming traversal, no representative production assets. Window was offscreen; results are not a substitute for interactive sustained gameplay testing.",
	}
	if not report_path.is_empty():
		var file := FileAccess.open(report_path, FileAccess.WRITE)
		if file:
			file.store_string(JSON.stringify(report, "  "))
			file.close()
		else:
			push_warning("Could not write main-game benchmark report.")
	var summary := report.duplicate(true)
	for key in summary["views"]:
		for field in summary["views"][key].keys():
			if str(field).begins_with("raw_"):
				summary["views"][key].erase(field)
	print(JSON.stringify(summary, "  "))
	quit(0 if not results.is_empty() else 3)
