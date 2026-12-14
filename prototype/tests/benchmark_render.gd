extends SceneTree
## Real GPU rendering benchmark. Run WITHOUT --headless.
## Offscreen desktop window + always-updating offscreen GPU viewport, no screen capture.
## This measures primitive instancing and the optional simple battle simulation only.

const Battle = preload("res://scripts/battle_sim.gd")
var sim = Battle.new()
var view: SubViewport
var camera: Camera3D
var batches: Array[MultiMesh] = []
var batch_members: Array[PackedInt32Array] = []
var total: int = 15000
var samples: int = 600
var warmup: int = 120
var resolution := Vector2i(1280, 720)
var simulate: bool = true
var report_path: String = ""
var capture_path: String = ""
var frame_times: Array[float] = []
var script_times: Array[float] = []
var gpu_times: Array[float] = []
var render_cpu_times: Array[float] = []
var simulation_times: Array[float] = []
var draw_calls: Array[int] = []


func _init() -> void:
	call_deferred("_run")


func _run() -> void:
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--count="):
			total = maxi(2, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--frames="):
			samples = maxi(30, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--warmup="):
			warmup = maxi(10, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--width="):
			resolution.x = maxi(320, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--height="):
			resolution.y = maxi(240, int(argument.get_slice("=", 1)))
		elif argument == "--simulate=false":
			simulate = false
		elif argument.begins_with("--report="):
			report_path = argument.trim_prefix("--report=")
		elif argument.begins_with("--capture="):
			capture_path = argument.trim_prefix("--capture=")
	if DisplayServer.get_name() == "headless" or RenderingServer.get_video_adapter_name().is_empty():
		push_error("Rendering benchmark requires a real desktop renderer. Do not use --headless.")
		quit(2)
		return
	Engine.max_fps = 0
	OS.low_processor_usage_mode = false
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	# Godot's main window cannot be hidden. Keep it tiny, unfocused, and offscreen;
	# the real benchmark scene renders to its independent full-resolution viewport.
	DisplayServer.window_set_flag(DisplayServer.WINDOW_FLAG_NO_FOCUS, true)
	root.size = Vector2i(64, 64)
	root.position = Vector2i(-10000, -10000)
	sim.setup(total / 2, Vector3.ZERO)
	total = sim.positions.size()
	_create_world()
	var viewport_rid := view.get_viewport_rid()
	RenderingServer.viewport_set_measure_render_time(viewport_rid, true)
	var previous_end := Time.get_ticks_usec()
	var accumulator := 0.0
	var elapsed_time := 0.0
	for frame in range(warmup + samples):
		var frame_start := Time.get_ticks_usec()
		var delta := maxf(float(frame_start - previous_end) / 1000000.0, 0.0001)
		if frame_times.size() > 0:
			delta = frame_times[-1] / 1000.0
		else:
			delta = 1.0 / 120.0
		elapsed_time += delta
		accumulator += delta
		var simulation_start := Time.get_ticks_usec()
		if simulate:
			while accumulator >= 0.05:
				sim.step(0.05)
				accumulator -= 0.05
		else:
			accumulator = 0.0
		var simulation_ms := float(Time.get_ticks_usec() - simulation_start) / 1000.0
		_update_instances(elapsed_time)
		# A shallow camera sweep keeps both armies in view while exercising transforms.
		camera.position = Vector3(sin(elapsed_time * 0.12) * 50.0, 265.0, 400.0)
		camera.look_at(Vector3(0.0, 0.0, 105.0))
		var script_ms := float(Time.get_ticks_usec() - frame_start) / 1000.0
		await RenderingServer.frame_post_draw
		var frame_end := Time.get_ticks_usec()
		if frame >= warmup:
			frame_times.append(float(frame_end - previous_end) / 1000.0)
			script_times.append(script_ms)
			simulation_times.append(simulation_ms)
			render_cpu_times.append(RenderingServer.viewport_get_measured_render_time_cpu(viewport_rid))
			gpu_times.append(RenderingServer.viewport_get_measured_render_time_gpu(viewport_rid))
			draw_calls.append(int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)))
		previous_end = frame_end
	if not capture_path.is_empty():
		var capture := view.get_texture().get_image()
		var capture_error := capture.save_png(capture_path)
		if capture_error != OK:
			push_warning("Could not save benchmark image: %s" % error_string(capture_error))
	_finish()


func _create_world() -> void:
	view = SubViewport.new()
	view.size = resolution
	view.own_world_3d = true
	view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	view.msaa_3d = Viewport.MSAA_DISABLED
	root.add_child(view)
	var world := Node3D.new()
	view.add_child(world)
	var environment := WorldEnvironment.new()
	environment.environment = Environment.new()
	environment.environment.background_mode = Environment.BG_COLOR
	environment.environment.background_color = Color(0.18, 0.25, 0.31)
	environment.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.environment.ambient_light_color = Color(0.8, 0.85, 0.95)
	environment.environment.ambient_light_energy = 0.6
	world.add_child(environment)
	var sunlight := DirectionalLight3D.new()
	sunlight.rotation_degrees = Vector3(-55.0, -25.0, 0.0)
	sunlight.light_energy = 1.5
	sunlight.shadow_enabled = true
	world.add_child(sunlight)
	var ground := MeshInstance3D.new()
	var ground_mesh := PlaneMesh.new()
	ground_mesh.size = Vector2(550.0, 450.0)
	ground.mesh = ground_mesh
	ground.position.z = 110.0
	var ground_material := StandardMaterial3D.new()
	ground_material.albedo_color = Color(0.27, 0.33, 0.20)
	ground_material.roughness = 1.0
	ground.material_override = ground_material
	world.add_child(ground)
	camera = Camera3D.new()
	camera.near = 0.1
	camera.far = 1600.0
	camera.fov = 65.0
	world.add_child(camera)
	camera.current = true
	var mesh := _soldier_mesh()
	for group in range(sim._formation_members.size()):
		var members: PackedInt32Array = sim._formation_members[group].duplicate()
		var batch := MultiMesh.new()
		batch.transform_format = MultiMesh.TRANSFORM_3D
		batch.mesh = mesh
		batch.instance_count = members.size()
		var instance := MultiMeshInstance3D.new()
		instance.multimesh = batch
		var material := StandardMaterial3D.new()
		material.albedo_color = Color(0.16, 0.28, 0.58) if sim.teams[members[0]] == 0 else Color(0.61, 0.15, 0.12)
		material.roughness = 0.95
		instance.material_override = material
		world.add_child(instance)
		batches.append(batch)
		batch_members.append(members)
	_update_instances(0.0)


func _soldier_mesh() -> ArrayMesh:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	# Five boxes: torso, head, two legs, and a musket silhouette: 60 triangles total.
	var parts := [
		[Vector3(0.50, 0.75, 0.27), Vector3(0.0, 1.10, 0.0)],
		[Vector3(0.28, 0.29, 0.28), Vector3(0.0, 1.65, 0.0)],
		[Vector3(0.17, 0.72, 0.22), Vector3(-0.14, 0.36, 0.0)],
		[Vector3(0.17, 0.72, 0.22), Vector3(0.14, 0.36, 0.0)],
		[Vector3(0.07, 0.07, 1.32), Vector3(0.36, 1.10, -0.30)],
	]
	for part in parts:
		var box := BoxMesh.new()
		box.size = part[0]
		surface.append_from(box, 0, Transform3D(Basis.IDENTITY, part[1]))
	return surface.commit()


func _update_instances(time: float) -> void:
	for group in range(batches.size()):
		var batch := batches[group]
		var members := batch_members[group]
		for slot in range(members.size()):
			var index := members[slot]
			var position: Vector3 = sim.positions[index]
			position.y += sin(time * 2.0 + float(index) * 0.21) * 0.025
			var basis := Basis.IDENTITY
			if sim.teams[index] == 0:
				basis = Basis(Vector3.UP, PI)
			if sim.health[index] <= 0.0:
				basis = basis.rotated(Vector3.RIGHT, PI * 0.5)
				position.y = 0.14
			batch.set_instance_transform(slot, Transform3D(basis, position))


func _stats(values: Array[float]) -> Dictionary:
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


func _finish() -> void:
	var frame_stats := _stats(frame_times)
	var draw_sum := 0
	var draw_max := 0
	for calls in draw_calls:
		draw_sum += calls
		draw_max = maxi(draw_max, calls)
	var gpu_nonzero := false
	for milliseconds in gpu_times:
		gpu_nonzero = gpu_nonzero or milliseconds > 0.0
	var report := {
		"mode": "offscreen_real_gpu_with_simplified_simulation" if simulate else "offscreen_real_gpu_rendering_only",
		"headless": false,
		"engine": Engine.get_version_info()["string"],
		"display_driver": DisplayServer.get_name(),
		"rendering_method": RenderingServer.get_current_rendering_method(),
		"rendering_driver": RenderingServer.get_current_rendering_driver_name(),
		"video_adapter": RenderingServer.get_video_adapter_name(),
		"video_api": RenderingServer.get_video_adapter_api_version(),
		"resolution": [resolution.x, resolution.y],
		"soldier_instances": total,
		"instance_batches": batches.size(),
		"triangles_per_soldier": 60,
		"directional_shadows": true,
		"msaa": "disabled",
		"vsync": "disabled",
		"upscaling_or_frame_generation": false,
		"warmup_frames": warmup,
		"measured_frames": samples,
		"average_throughput_fps": 1000.0 / float(frame_stats["mean"]),
		"frame_interval_ms": frame_stats,
		"script_work_ms": _stats(script_times),
		"simulation_work_ms": _stats(simulation_times),
		"render_cpu_ms": _stats(render_cpu_times),
		"gpu_ms": _stats(gpu_times),
		"gpu_timing_available": gpu_nonzero,
		"draw_calls_mean": float(draw_sum) / draw_calls.size(),
		"draw_calls_max": draw_max,
		"patriots_alive": sim.get_team_alive(0),
		"british_alive": sim.get_team_alive(1),
		"shots_fired": sim.shots_fired,
		"capture_path": capture_path,
		"limitations": "Offscreen GPU viewport with desktop window outside display, primitive 60-triangle figures with no skeletal animation, flat ground, no smoke, no physics/pathfinding, no city or streaming-world simulation. This is not full-game or production-art performance.",
	}
	if not report_path.is_empty():
		var raw_report := report.duplicate(true)
		raw_report["raw_frame_ms"] = frame_times
		raw_report["raw_script_ms"] = script_times
		raw_report["raw_simulation_ms"] = simulation_times
		raw_report["raw_render_cpu_ms"] = render_cpu_times
		raw_report["raw_gpu_ms"] = gpu_times
		raw_report["raw_draw_calls"] = draw_calls
		var file := FileAccess.open(report_path, FileAccess.WRITE)
		if file:
			file.store_string(JSON.stringify(raw_report, "  "))
			file.close()
		else:
			push_warning("Could not save raw report: %s" % report_path)
	print(JSON.stringify(report, "  "))
	if draw_max == 0:
		push_error("No draw calls measured; this run is not a valid rendering benchmark.")
		quit(3)
	else:
		quit(0)
