extends SceneTree
## Pay each branch through the actual journal. Check its state after disk reload.
var checks := 0
var failed := 0
var game

func _initialize() -> void:
	call_deferred("_run")

func check(condition: bool, label: String) -> bool:
	checks += 1
	if not condition:
		failed += 1
		push_error(label)
	return condition

func _run() -> void:
	var scratch := ProjectSettings.globalize_path("res://../work/repairs-%d" % OS.get_process_id())
	DirAccess.make_dir_recursive_absolute(scratch)
	game = load("res://main.tscn").instantiate()
	game.save_path = scratch.path_join("slot.json")
	root.add_child(game)
	await process_frame
	game.set_process(false)
	for id in game.marks.KEYS:
		if not check(game._story_playthrough(id),"Paid branch, F5/F9, illustrated account and survey "+id): break
		var marks = game.marks
		check(marks.choice == id and marks.has_node("BridgeRepairs"),"Restored decision "+id)
		check(game.focus.distance_to(marks.viewpoint) < 0.15 and not game.journal.visible,"Camera inspection "+id)
		var stores: Dictionary = game.campaign.resources.duplicate(true)
		game._toggle_journal()
		game.journal.review_repairs()
		check(game.journal.has_node("RepairView") and game.journal.get_node("RepairView").texture.region.size == Vector2(668,374),"Painting crop "+id)
		game.journal._survey()
		check(game.campaign.resources == stores,"Never pay twice "+id)
		if id == "mend_roofs_first":
			check(marks.get_child_count()==5 and marks.barrier.visible,"Four patched sites and barrier")
			check(game._route_readout().contains("16s") and not game.campaign.supply_routes[0].intact,"Closed route in HUD and simulation")
			game.paused = false
			for n in range(165): game._process(0.1)
			check(not marks.barrier.visible and game.campaign.supply_routes[0].intact,"Barrier clears when service resumes")
		else:
			var pieces := int(marks.get_node("BridgeRepairs").get_child_count())
			check(pieces == {"fresh_boards":18,"salvage_crew":55,"reopen_the_span":33}[id],"Distinct visible work "+id)
		for i in range(2):
			check(game.pov_buttons[i].disabled == (game.campaign.officers[i+1].status != "active"),"Officer availability")
		await process_frame
	game._start_campaign(0)
	check(game.marks.choice.is_empty() and game.marks.get_child_count()==0,"New campaign clears old work")
	game.selected_building = "house"
	var before: Dictionary = game.campaign.resources.duplicate(true)
	game._place_building(game.campaign.town_center + Vector3(33.81,0,-24.1))
	check(game.selected_building=="house" and game.campaign.resources==before,"Obstructing the delivery line is free to retry")
	game.queue_free()
	await process_frame
	print("Repairs: %d checks, %d failures" % [checks,failed])
	quit(1 if failed else 0)
