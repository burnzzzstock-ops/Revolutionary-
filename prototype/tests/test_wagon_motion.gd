extends SceneTree

var game
var checks := 0
var failures := 0

func _initialize() -> void: call_deferred("_run")
func check(ok: bool, label: String) -> void:
	checks+=1
	if not ok:
		failures+=1
		push_error(label)

func _run() -> void:
	game=load("res://main.tscn").instantiate()
	game.save_path=ProjectSettings.globalize_path("res://../work/drive-test-%d.json"%OS.get_process_id())
	DirAccess.make_dir_recursive_absolute(game.save_path.get_base_dir())
	root.add_child(game)
	await process_frame
	game.set_process(false)
	game._start_campaign(0)
	game._update_wagon()
	var route: Dictionary=game.campaign.supply_routes[0]
	var old: Vector3=game.wagon.position
	var old_team: Vector3=game.horses._team[0].global_position
	var old_dir: Vector3=game.wagon.basis.z
	var worst_wagon:=0.0
	var worst_team:=0.0
	var worst_turn:=0.0
	var depot: Vector3=game._vec3(route.from_position)
	var bridge: Vector3=game._bridge()
	var edge := 0.0
	var along := Vector3(43,0,-30).normalized()
	var across := Vector3(-along.z,0,along.x)
	var nearest := [100.0,100.0]
	var shipped_food:=0.0
	var clearance:=100.0
	var hit:={}
	var obstacles: Array=[]
	for mesh in game.landscape._settlement_root.find_children("*","MeshInstance3D",true,false):
		if mesh.name in ["EnglishBarn","TimberDwelling","VillageSmithy","SupplyWagon","SupplyWagonEmpty"]:
			obstacles.append([mesh.global_transform.affine_inverse(),mesh.get_aabb().grow(0.28),mesh.get_parent().name+"/"+mesh.name])
	for frame in range(1,461):
		game.campaign.step(0.1)
		var data: Dictionary=game.campaign.snapshot()
		game._update_wagon(0.1)
		if data!=game.campaign.snapshot(): check(false,"Visuals changed goods or times")
		var p: Vector3=game.wagon.position
		var heading: Vector3=game.wagon.basis.z
		var team: Vector3=game.horses._team[0].global_position
		worst_wagon=maxf(worst_wagon,p.distance_to(old))
		worst_team=maxf(worst_team,team.distance_to(old_team))
		worst_turn=maxf(worst_turn,rad_to_deg(old_dir.angle_to(heading)))
		for x in [-0.86,0.0,0.86]:
			for z in [-1.3,0.0,1.3,2.35,2.96,3.9,4.35]:
				var sample: Vector3=game.wagon.to_global(Vector3(x,1,z))
				if absf((sample-bridge).dot(along))<5.0: edge=maxf(edge,absf((sample-bridge).dot(across)))
				clearance=minf(clearance,Vector2(sample.x-depot.x,sample.z-depot.z).length())
				for entry in obstacles:
					if entry[1].has_point(entry[0]*sample): hit[entry[2]]=frame
		var leg := 0 if route.status=="outbound" else 1
		nearest[leg]=minf(nearest[leg],Vector2(p.x-bridge.x,p.z-bridge.z).length())
		if frame==10:
			shipped_food=route.cargo.food
			check(shipped_food>0 and route.status=="outbound","Wagon departs on schedule")
		if frame==230: check(route.status=="returning" and route.cargo.food==0,"Unloads on original tick")
		if frame==450: check(route.status=="loading","Returns on original tick")
		old=p
		old_team=team
		old_dir=heading
	print("Peak wagon / team metres per 0.1s / degrees ",worst_wagon," / ",worst_team," / ",worst_turn," hits ",hit," stand ",clearance," bridge ",nearest)
	print("Bridge max lateral ",edge)
	check(edge<1.65,"Team clears deck rails")
	check(hit.is_empty(),"Wagon and horses clear existing buildings and parked carts")
	check(clearance>7.5,"Depot stand clear of barn")
	check(worst_wagon<0.35 and worst_team<0.62 and worst_turn<8.0,"Continuous turns at both ends")
	check(nearest[0]<0.2 and nearest[1]<0.2,"Crosses actual bridge on both trips")
	game.campaign.step(0.95)
	game._update_wagon(0.95)
	game.book.open(6)
	var stand: Transform3D=game.wagon.transform
	game.book.remove.pressed.emit()
	game._update_wagon(0)
	check(game.wagon.transform.is_equal_approx(stand),"Crew change during pause holds exact pose")
	for frame in 24:
		game.campaign.step(0.1)
		game._update_wagon(0.1)
	check(game.wagon.transform.is_equal_approx(stand),"Unstaffed wagon stays put")
	check(game._save_game(),"Save stopped wagon")
	game._start_campaign(1)
	game._update_wagon()
	check(game._load_game(),"Load stopped wagon")
	check(game.wagon.transform.is_equal_approx(stand),"Saved stand and heading survive load")
	game.book.open(6)
	game.book.assign.pressed.emit()
	game._update_wagon(0)
	check(game.wagon.transform.is_equal_approx(stand),"Restaffing does not jump")
	for frame in 25:
		game.campaign.step(0.1)
		old=game.wagon.position
		game._update_wagon(0.1)
		check(game.wagon.position.distance_to(old)<0.4,"No jump after restart")
	check(game.wagon.position.distance_to(stand.origin)>1.0,"Resumed progress")
	stand=game.wagon.transform
	check(game._save_game() and game._load_game() and game.wagon.transform.is_equal_approx(stand),"Moving save reload")
	var legacy: Dictionary=JSON.parse_string(FileAccess.get_file_as_string(game.save_path))
	legacy.erase("wagon_phase")
	check(game._restore_record(legacy,true),"Legacy save without visual phase")
	game._toggle_route()
	stand=game.wagon.transform
	for frame in 25:
		game.campaign.step(0.1)
		game._update_wagon(0.1)
	check(game.wagon.transform.is_equal_approx(stand),"Closed route cannot drift")
	game._toggle_route()
	game._update_wagon(0)
	check(game.wagon.transform.is_equal_approx(stand),"Reopening while paused leaves pose alone")
	game.queue_free()
	await process_frame
	print("Wagon motion: %d checks / %d failures"%[checks,failures])
	quit(int(failures>0))
