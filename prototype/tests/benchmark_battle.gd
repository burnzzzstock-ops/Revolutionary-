extends SceneTree
## Headless simulation benchmark. It does not measure rendered/gameplay FPS.

const Battle = preload("res://scripts/battle_sim.gd")


func _init() -> void:
	call_deferred("_run")


func _run() -> void:
	var total := 15000
	var iterations := 300
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--soldiers="):
			total = maxi(2, int(argument.get_slice("=", 1)))
		elif argument.begins_with("--steps="):
			iterations = maxi(10, int(argument.get_slice("=", 1)))
	var sim = Battle.new()
	var setup_start := Time.get_ticks_usec()
	sim.setup(total / 2, Vector3.ZERO)
	var setup_ms := float(Time.get_ticks_usec() - setup_start) / 1000.0
	for frame in range(60):
		sim.step(0.05)
	var durations: Array[float] = []
	var run_start := Time.get_ticks_usec()
	for frame in range(iterations):
		if frame == iterations / 2:
			sim.issue_move(1, Vector3(0.0, 0.0, 55.0))
		var tick_start := Time.get_ticks_usec()
		sim.step(0.05)
		durations.append(float(Time.get_ticks_usec() - tick_start) / 1000.0)
	var wall_ms := float(Time.get_ticks_usec() - run_start) / 1000.0
	durations.sort()
	var report := {
		"mode": "headless_simulation_only",
		"renderer_measured": false,
		"engine": Engine.get_version_info()["string"],
		"soldiers_initial": sim.positions.size(),
		"formations": ceili(float(total / 2) / 128.0) * 2,
		"steps": iterations,
		"simulation_step_seconds": 0.05,
		"setup_ms": setup_ms,
		"wall_ms": wall_ms,
		"step_ms_p50": durations[int((iterations - 1) * 0.50)],
		"step_ms_p95": durations[int((iterations - 1) * 0.95)],
		"step_ms_p99": durations[int((iterations - 1) * 0.99)],
		"step_ms_max": durations[-1],
		"shots_fired": sim.shots_fired,
		"patriots_alive": sim.get_team_alive(0),
		"british_alive": sim.get_team_alive(1),
		"memory_static_bytes": Performance.get_monitor(Performance.MEMORY_STATIC),
		"limitations": "Formation-targeted probabilistic fire; flat terrain; no physics bodies, graphics, smoke, animation, city simulation, or full-game FPS measurement.",
	}
	print(JSON.stringify(report, "  "))
	quit(0)
