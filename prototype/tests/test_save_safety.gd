extends SceneTree
## All writes go to a test-only directory outside the project and player slots.
var game
var tests := 0
var failed := 0
var folder: String

func _initialize() -> void:
	call_deferred("_run")

func check(condition: bool, label: String) -> bool:
	tests += 1
	if not condition:
		failed += 1
		push_error(label)
	return condition

func press(key: Key) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = key
	event.pressed = true
	game._unhandled_input(event)

func write_fixture(path: String, text: String) -> void:
	var file := FileAccess.open(path,FileAccess.WRITE)
	file.store_string(text)
	file.close()

func _run() -> void:
	folder = ProjectSettings.globalize_path("res://../work/save-test-%d-%d" % [OS.get_process_id(),Time.get_ticks_usec()])
	if not check(DirAccess.make_dir_recursive_absolute(folder)==OK,"Isolated test folder"):
		quit(1)
		return
	game = load("res://main.tscn").instantiate()
	game.save_path = folder.path_join("slot.json")
	root.add_child(game)
	await process_frame
	game.set_process(false)
	for rate in [10,30,60,144]: _test_rate(rate)
	_test_save()
	_test_boundary()
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--legacy-dir="):
			var lane := arg.trim_prefix("--legacy-dir=")
			for name in ["rate-10.json","rate-30.json","rate-60.json","near-one-30.json","precision-30.json"]:
				var fixture := lane.path_join(name)
				if not check(FileAccess.file_exists(fixture),"Original case "+name): continue
				write_fixture(game.save_path,FileAccess.get_file_as_string(fixture))
				check(game._load_game(),"Load original QA case "+name)
	game.queue_free()
	await process_frame
	print("Save safety: %d assertions, %d failures" % [tests,failed])
	quit(int(failed>0))

func _test_rate(rate: int) -> void:
	game._start_campaign(0,true)
	press(KEY_J)
	for tick in range(rate): game._process(1.0/rate)
	check(game.campaign.elapsed_seconds==1.0,"One fixed tick at %d Hz"%rate)
	press(KEY_F5)
	check(game.event_text.begins_with("Campaign saved"),"F5 at %d Hz"%rate)
	if not check(FileAccess.file_exists(game.save_path),"Slot written"): return
	var data: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(game.save_path))
	check(data.story.campaign.tick_remainder>=0.0 and data.story.campaign.tick_remainder<1.0e-9,"Canonical remainder at %d Hz"%rate)
	game._process(0.07)
	var prior = game.campaign
	press(KEY_F9)
	check(game.campaign!=prior and game.campaign.elapsed_seconds==1 and game.campaign._tick_remainder<1.0e-9,"F9 loads the recorded moment")
	game._process(0.03)
	check(game.campaign.elapsed_seconds==1.0,"No extra tick after load")

func _test_save() -> void:
	game._start_campaign(1)
	var slot: String = game.save_path
	if not check(game._save_game(),"Save a sandbox"): return
	var current := FileAccess.get_file_as_bytes(slot)
	var old := FileAccess.get_file_as_bytes(slot+".bak")
	game.time_scale = 0.75
	check(not game._save_game(),"Serialized invalid candidate rejected")
	check(FileAccess.get_file_as_bytes(slot)==current and FileAccess.get_file_as_bytes(slot+".bak")==old,"Both generations remain byte-identical after rejected write")
	game.time_scale = 1.0
	var focus: Vector3 = game.focus
	game.focus += Vector3.RIGHT
	var prior = game.campaign
	check(game._save_game() and prior==game.campaign,"Validation uses detached state")
	check(FileAccess.get_file_as_bytes(slot+".bak")==current,"Backup equals previous valid generation")
	check(DirAccess.rename_absolute(slot,slot+".interrupted")==OK,"Simulate interruption")
	check(game._load_game() and game.focus.is_equal_approx(focus),"Recover missing slot from backup")
	check(game._save_game(),"Restore recovered generation to primary")
	write_fixture(slot,"{")
	prior = game.campaign
	check(not game._load_game() and prior==game.campaign,"Corrupt primary cannot replace live state")
	check(game._save_game() and FileAccess.get_file_as_bytes(slot+".bak")==current,"A corrupt primary never displaces good backup")
	var pending := slot+".pending-%d-%d"%[OS.get_process_id(),game.get_instance_id()]
	current = FileAccess.get_file_as_bytes(slot)
	check(DirAccess.make_dir_absolute(pending)==OK,"Block staging with a test directory")
	check(not game._save_game() and FileAccess.get_file_as_bytes(slot)==current,"Staging failure preserves primary")
	check(DirAccess.remove_absolute(pending)==OK,"Release staging")
	check(DirAccess.make_dir_absolute(pending+".backup")==OK,"Block backup copy")
	check(not game._save_game() and FileAccess.get_file_as_bytes(slot)==current and not FileAccess.file_exists(pending),"Backup failure cancels replacement and cleans stage")
	check(DirAccess.remove_absolute(pending+".backup")==OK,"Release backup staging")
	var damaged := folder.path_join("damaged.json")
	write_fixture(damaged,"{")
	game.save_path = damaged
	check(game._save_game() and FileAccess.get_file_as_string(damaged+".bak")=="{","An unreadable first slot is archived before replacement")
	game.save_path = slot

func _test_boundary() -> void:
	var slot: String = game.save_path
	var data: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(slot))
	data.campaign.tick_remainder=1.0
	write_fixture(slot,JSON.stringify(data))
	if not check(game._load_game(),"Legacy 1.0 remainder loads"): return
	var prior: float = game.campaign.elapsed_seconds
	game.campaign.step(0)
	check(game.campaign.elapsed_seconds==prior and game.campaign._tick_remainder<1,"No progression on load or zero step")
	check(game._save_game() and game._load_game(),"Immediate resave remains valid")
	game.campaign.step(0.01)
	check(game.campaign.elapsed_seconds==prior+1.0 and absf(game.campaign._tick_remainder-0.01)<0.00000001,"Settle exactly one pending tick")
	for bad in [-0.1,1.0001,2.0,"1.0",null]:
		data.campaign.tick_remainder=bad
		check(not game.campaign.restore(data.campaign),"Reject invalid remainder "+str(bad))
