extends Node3D

const Campaign = preload("res://scripts/campaign_state.gd")
const Battle = preload("res://scripts/battle_sim.gd")
const Landscape = preload("res://scripts/world_environment.gd")
const ColonyMap = preload("res://scripts/colony_map.gd")
const INK = Color("111e25")
const PAPER = Color("e7dfc9")
const GOLD = Color("c6a567")
const MUTED = Color("a8b5b4")
const BUILD_COSTS = {"farm":"food production", "lumber":"timber production", "workshop":"arms production", "house":"room for families", "depot":"military provisions"}

var campaign = Campaign.new()
var battle = Battle.new()
var landscape: Node3D
var camera: Camera3D
var focus := Vector3(260, 5, -900)
var zoom := 83.0
var yaw := 0.0
var pitch := -0.05
var first_person := false
var officer_index := 0
var running := false
var battle_active := false
var paused := false
var time_scale := 1.0
var selected_building := ""
var selected_start := 0
var pending_orders: Array[Dictionary] = []
var battle_member_ids: Array[String] = []
var party_panel: Control
var party_list: ItemList
var party_title: Label
var profile: Label
var profile_name: Label
var council_title: Label
var council_notice: Label
var reports: RichTextLabel
var priority_button: Button
var commission_button: Button
var selected_member := ""
var soldiers: Array[MultiMeshInstance3D] = []
var company_view := preload("res://scripts/company_view.gd").new()
var life := preload("res://scripts/village_life.gd").new()
var marks := preload("res://scripts/repair_marks.gd").new()
var book := preload("res://scripts/village_book.gd").new()
var horses := preload("res://scripts/draft_horse.gd").new()
var orbit := 0.0
var building_buttons: Array[Button] = []
var crew_button: Button
var pov_buttons: Array[Button] = []
var wagon: Node3D
var wagon_motion := preload("res://scripts/wagon_motion.gd").new()
var wagon_full: MeshInstance3D
var wagon_empty: MeshInstance3D
var ghost: MeshInstance3D
var muzzle: MeshInstance3D
var weapon: Node3D
var tracer_root: Node3D
var hud: Control
var start_panel: Control
var map_panel: Control
var map_canvas: Control
var start_map: Control
var resource_label: Label
var village_label: Label
var officer_label: Label
var status_label: Label
var combat_label: Label
var fps_label: Label
var start_description: Label
var notice_label: Label
var pause_button: Button
var route_button: Button
var crosshair: Label
var event_text := "Your village is the beginning of a country."
var event_ttl := 0.0
var ui_refresh := 0.0
var redraw_timer := 0.0
var casualty_count := 0
var smoke_capture_requested := false
var capture_output := ""
var capture_mode := "gameplay"
var city_panels: Array[Control] = []
const Story = preload("res://scripts/return_fare.gd")
const Journal = preload("res://scripts/campaign_journal.gd")
const Recovery = preload("res://scripts/recovery_state.gd")
var story
var recovery
var recovery_pack: Dictionary
var return_clock := 0.0
var reclaiming := false
var journal
var story_pack: Dictionary
var journal_button: Button
var defense_button: Button
var local_button: Button
var outside_button: Button
var portrait_holder: TextureRect
const SLOT := "user://revolutionary_06.json"
const PRIOR_SLOT := "user://revolutionary_05.json"
var save_path := SLOT

func _ready() -> void:
	campaign.new_campaign(0)
	recovery_pack = JSON.parse_string(FileAccess.get_file_as_string("res://data/recovery.json"))
	story_pack = JSON.parse_string(FileAccess.get_file_as_string("res://data/campaign.json"))
	landscape = Landscape.new()
	add_child(landscape)
	landscape.build_world(Campaign.REGIONS)
	camera = Camera3D.new()
	camera.far = 8000
	camera.near = 0.08
	camera.fov = 60
	add_child(camera)
	camera.make_current()
	tracer_root = Node3D.new()
	add_child(tracer_root)
	add_child(company_view)
	add_child(life)
	add_child(marks)
	_build_soldier_renderers()
	_build_wagon()
	horses.configure(wagon,landscape)
	_build_weapon()
	ghost = MeshInstance3D.new()
	var box := BoxMesh.new()
	box.size = Vector3(9, 0.3, 9)
	ghost.mesh = box
	var preview_mat := StandardMaterial3D.new()
	preview_mat.albedo_color = Color(0.75, 0.85, 0.5, 0.4)
	preview_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	ghost.material_override = preview_mat
	ghost.visible = false
	add_child(ghost)
	_build_interface()
	_show_start()
	_update_camera(0.0)
	for arg in OS.get_cmdline_user_args():
		if arg == "--smoke-test":
			smoke_capture_requested = true
		if arg.begins_with("--capture="):
			capture_output = arg.trim_prefix("--capture=")
		if arg.begins_with("--save-path="):
			save_path = arg.trim_prefix("--save-path=")
		if arg.begins_with("--capture-mode="):
			capture_mode = arg.trim_prefix("--capture-mode=")
	if smoke_capture_requested:
		call_deferred("_run_smoke_test")

func _process(delta: float) -> void:
	var dt := minf(delta, 0.1)
	_update_camera(dt)
	if not running:
		return
	var sim_dt: float = 0.0 if paused or party_panel.visible or journal.visible else dt * time_scale
	if first_person and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED and not paused:
		_walk_officer(sim_dt)
	if sim_dt > 0:
		if story != null:
			_story_tick(sim_dt)
		else:
			campaign.step(sim_dt)
		for order_i in range(pending_orders.size() - 1, -1, -1):
			pending_orders[order_i]["remaining"] -= sim_dt
			if pending_orders[order_i]["remaining"] <= 0:
				battle.issue_move(0, pending_orders[order_i]["destination"])
				pending_orders.remove_at(order_i)
				_notify("Orders received. Your militia is moving.")
		if battle_active:
			battle.step(sim_dt)
			if reclaiming:
				return_clock = minf(12.0,return_clock + sim_dt) if _at_span() else 0.0
			_update_battle_outcome()
		else:
			for i in range(battle.positions.size()):
				if battle.teams[i] != 0 or battle.health[i] <= 0: continue
				battle.cooldowns[i] = maxf(0.0, battle.cooldowns[i] - sim_dt)
				if i != battle.controlled_index:
					battle.positions[i] = battle.positions[i].move_toward(battle.targets[i], battle.movement_speed * sim_dt)
	_update_soldiers(sim_dt)
	life.tick(sim_dt,campaign)
	_update_wagon(sim_dt)
	if not selected_building.is_empty() and not first_person:
		ghost.visible = true
		ghost.position = _ground_at_mouse() + Vector3.UP * 0.2
	else:
		ghost.visible = false
	ui_refresh -= dt
	if ui_refresh <= 0:
		ui_refresh = 0.2
		_refresh_hud()
	event_ttl = maxf(0.0, event_ttl - dt)
	if map_panel.visible:
		map_canvas.player_world_pos = camera.global_position
		map_canvas.queue_redraw()

func _resume() -> void:
	if _load_game():
		running = true
		start_panel.hide()
		hud.show()
		if story != null: _toggle_journal()
	else:
		start_description.text = "No valid campaign save found. Choose a fresh start below."

func _unhandled_input(event: InputEvent) -> void:
	if not running:
		if event is InputEventKey and event.pressed and event.physical_keycode == KEY_F9: _resume()
		return
	if event is InputEventKey and event.pressed and not event.echo:
		if event.physical_keycode == KEY_V and not first_person and not party_panel.visible and not journal.visible and not map_panel.visible:
			book.toggle()
			return
		if book.visible and event.physical_keycode == KEY_ESCAPE:
			book.close()
			return
		if story != null and (event.physical_keycode == KEY_J or (journal.visible and event.physical_keycode == KEY_ESCAPE)):
			_toggle_journal()
			return
		if journal.visible:
			if event.physical_keycode == KEY_F5: _save_ledger()
			if event.physical_keycode == KEY_F9: _load_game()
			return
		if event.physical_keycode == KEY_P or (party_panel.visible and event.physical_keycode == KEY_ESCAPE):
			_toggle_party()
			return
		if party_panel.visible: return
		match event.physical_keycode:
			KEY_TAB:
				_toggle_pov()
			KEY_ESCAPE:
				if map_panel.visible:
					map_panel.hide()
				elif not selected_building.is_empty():
					selected_building = ""
				elif first_person:
					_set_pov(false)
			KEY_SPACE:
				_toggle_pause()
			KEY_M:
				_toggle_map()
			KEY_F5:
				_save_game()
			KEY_F9:
				_load_game()
			KEY_HOME:
				book.close(false)
				orbit = 0.0
				_set_pov(false)
				focus = campaign.town_center
				zoom = 83
	if party_panel.visible or journal.visible: return
	if event is InputEventMouseMotion:
		if first_person and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
			yaw -= event.relative.x * 0.0024
			pitch = clampf(pitch - event.relative.y * 0.0024, -1.3, 1.3)
		elif event.button_mask & MOUSE_BUTTON_MASK_MIDDLE:
			focus += Vector3(-event.relative.x, 0, -event.relative.y).rotated(Vector3.UP,orbit) * zoom * 0.003
	if event is InputEventMouseButton and event.pressed:
		if first_person:
			if event.button_index == MOUSE_BUTTON_LEFT:
				_fire()
			return
		match event.button_index:
			MOUSE_BUTTON_WHEEL_UP:
				zoom = maxf(10,zoom * 0.87)
			MOUSE_BUTTON_WHEEL_DOWN:
				zoom = minf(950,zoom / 0.87)
			MOUSE_BUTTON_LEFT:
				if not selected_building.is_empty():
					_place_building(_ground_at_mouse())
				elif not battle_active and not map_panel.visible and not campaign.city_occupied:
					_inspect_ground(_ground_at_mouse())
			MOUSE_BUTTON_RIGHT:
				if not selected_building.is_empty():
					selected_building = ""
				else:
					_order_move(_ground_at_mouse())

func _inspect_ground(at: Vector3) -> void:
	var nearest := -1
	var distance := 8.5
	for i in range(campaign.buildings.size()):
		var offset := _vec3(campaign.buildings[i].position) - at
		offset.y = 0
		if offset.length() < distance:
			distance = offset.length()
			nearest = i
	if nearest >= 0:
		book.open(nearest)
	elif book.visible:
		book.close()

func _update_camera(delta: float) -> void:
	if first_person and officer_index >= 0 and officer_index < battle.positions.size():
		var p: Vector3 = battle.positions[officer_index]
		camera.position = Vector3(p.x, landscape.height_at(p.x, p.z) + 1.7, p.z)
		camera.rotation = Vector3(pitch, yaw, 0)
		camera.fov = lerpf(camera.fov, 42.0 if Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT) else 75.0, minf(1.0, delta * 10))
	else:
		if running and not map_panel.visible and not party_panel.visible and not journal.visible:
			var pan := Vector3.ZERO
			if Input.is_physical_key_pressed(KEY_W): pan.z -= 1
			if Input.is_physical_key_pressed(KEY_S): pan.z += 1
			if Input.is_physical_key_pressed(KEY_A): pan.x -= 1
			if Input.is_physical_key_pressed(KEY_D): pan.x += 1
			orbit += (float(Input.is_physical_key_pressed(KEY_E))-float(Input.is_physical_key_pressed(KEY_Q))) * delta * 1.3
			var speed := maxf(8, zoom * 0.7)
			if Input.is_physical_key_pressed(KEY_SHIFT): speed *= 3
			focus += pan.normalized().rotated(Vector3.UP,orbit) * delta * speed
		focus.x = clampf(focus.x, -1250, 850)
		focus.z = clampf(focus.z, -1450, 1450)
		focus.y = maxf(1.0, landscape.height_at(focus.x, focus.z))
		var low := 1.0 - smoothstep(12.0,44.0,zoom)
		camera.position = focus + Vector3(zoom * 0.25, zoom * lerpf(0.8,0.32,low), zoom * lerpf(0.78,1.0,low)).rotated(Vector3.UP,orbit)
		camera.look_at(focus+Vector3.UP*low*1.65)
		camera.fov = 60

func _walk_officer(dt: float) -> void:
	if officer_index >= battle.positions.size() or battle.health[officer_index] <= 0:
		_set_pov(false)
		_notify("Your officer is down. Command returns to headquarters.")
		return
	var movement := Vector3.ZERO
	if Input.is_physical_key_pressed(KEY_W): movement.z -= 1
	if Input.is_physical_key_pressed(KEY_S): movement.z += 1
	if Input.is_physical_key_pressed(KEY_A): movement.x -= 1
	if Input.is_physical_key_pressed(KEY_D): movement.x += 1
	movement = movement.normalized().rotated(Vector3.UP, yaw)
	var speed := 5.4 if Input.is_physical_key_pressed(KEY_SHIFT) else 3.5
	var p: Vector3 = battle.positions[officer_index] + movement * speed * dt
	p.x = clampf(p.x, -1250, 850)
	p.z = clampf(p.z, -1450, 1450)
	if landscape.height_at(p.x, p.z) > -0.4:
		battle.positions[officer_index] = p
		battle.targets[officer_index] = p

func _start_campaign(index: int, with_story := false) -> void:
	book.close(false)
	book.index = 0
	orbit = 0.0
	story = null
	recovery = null
	reclaiming = false
	return_clock = 0.0
	journal.hide()
	journal.leader = ""
	journal.recovery_cover = false
	_set_pov(false)
	campaign.new_campaign(index)
	wagon_motion.restore()
	if with_story and index == 0:
		var candidate = Story.new()
		var started: Dictionary = candidate.begin(campaign,story_pack)
		if not started.ok:
			push_error("Story unavailable: " + str(started))
			return
		story = candidate
	battle_member_ids.clear()
	party_panel.hide()
	map_panel.hide()
	selected_member = ""
	selected_building = ""
	officer_index = 0
	battle = Battle.new()
	selected_start = index
	focus = campaign.town_center
	zoom = 83
	paused = false
	time_scale = 1.0
	battle_active = false
	casualty_count = 0
	pending_orders.clear()
	landscape.refresh_settlement(campaign.buildings, campaign.town_center, campaign.supply_routes, story != null)
	_refresh_camp()
	life.configure(campaign,landscape.height_at)
	marks.rebuild(self)
	_reset_parade()
	running = true
	start_panel.hide()
	hud.show()
	_notify("Welcome to your village. Grow its economy, equip the militia, then prepare a defense.", 14)
	_refresh_hud()
	if story != null: _toggle_journal()

func _reset_parade() -> void:
	# Only the first two indices represent offices. All belongings follow the person.
	var previous := {}
	for i in range(battle_member_ids.size()):
		if battle_member_ids[i].is_empty(): continue
		previous[battle_member_ids[i]] = [battle.ammo[i], battle.cooldowns[i], battle.positions[i], battle.targets[i], battle.morale[i]]
	battle_member_ids.clear()
	for officer in campaign.officers.slice(1):
		battle_member_ids.append(str(officer.member_id) if officer.status == "active" else "")
	var active := {}
	for member in campaign.get_active_party():
		active[member.id] = member
		if member.id not in battle_member_ids:
			battle_member_ids.append(member.id)
	battle.setup(battle_member_ids.size(), campaign.town_center)
	for i in range(battle_member_ids.size()):
		var id := battle_member_ids[i]
		battle.ammo[i] = 0
		battle.cooldowns[i] = 0.0
		if id.is_empty():
			battle.health[i] = 0.0
			continue
		battle.health[i] = active[id].health
		if previous.has(id):
			var state: Array = previous[id]
			battle.ammo[i] = state[0]
			battle.cooldowns[i] = state[1]
			battle.positions[i] = state[2]
			battle.targets[i] = state[3]
			battle.morale[i] = state[4]
		else:
			var offset := Vector3(i * 2 - 4, 0, 42) if i < 2 else Vector3(((i - 2) % 12) * 1.4 - 7, 0, 46 + ((i - 2) / 12) * 1.4)
			battle.positions[i] = campaign.town_center + offset
			battle.targets[i] = battle.positions[i]
		var available := floori(float(campaign.army_supplies.ammunition))
		battle.ammo[i] += int(campaign.take_army_supplies("ammunition", mini(maxi(0, 12 - battle.ammo[i]), available)))
	battle.rebuild_caches()
	_resize_soldier_renderers()
	_update_soldiers()

func _start_battle() -> void:
	if story != null and _story_stage() != "defense":
		_notify("Follow the journal [J] to reach the crossing.")
		return
	if battle_active:
		_notify("The defense is already under way.")
		return
	if campaign.enlisted < 2:
		_notify("Recruit at least two militia before engaging.")
		return
	book.close()
	_set_pov(false)
	_reset_parade()
	battle_active = true
	casualty_count = 0
	paused = false
	if story != null:
		_deploy_crossing()
		return
	battle.issue_move(1, campaign.town_center + Vector3(0, 0, 10))
	_notify("British troops approach from the south. Position your militia and choose an officer.", 12)

func _update_battle_outcome() -> void:
	var before: int = campaign.enlisted
	_sync_party_health()
	casualty_count += before - campaign.enlisted
	if first_person and battle.health[officer_index] <= 0:
		_set_pov(false)
		_notify("An officer has fallen. His loss follows this campaign.", 10)
	if reclaiming:
		_check_recapture()
		return
	if story != null:
		if battle.get_team_alive(0) == 0:
			_finish_crossing(false)
		elif battle.get_team_alive(1) == 0 or battle.elapsed >= 75.0:
			_finish_crossing(_holds_crossing())
		return
	if battle.get_team_alive(1) == 0:
		battle_active = false
		_notify("The village holds. Rebuild supplies and care for the survivors.", 18)
	elif battle.get_team_alive(0) == 0:
		battle_active = false
		_set_pov(false)
		_notify("The defense has fallen. Retreat and recapture are planned next; reload F9 to continue this test.", 30)

func _sync_party_health() -> void:
	for i in range(battle_member_ids.size()):
		var id := battle_member_ids[i]
		if id.is_empty(): continue
		var member: Dictionary = campaign.find_party_member(id)
		if member.status == "active" and not is_equal_approx(float(member.health), battle.health[i]):
			campaign.apply_party_health(id, battle.health[i])

func _order_move(destination: Vector3) -> void:
	if _retreat_active() and not reclaiming:
		_notify("Settle the retreat in the journal before sending the company back.")
		return
	var origin: Vector3 = campaign.town_center
	var recipient := Vector3.ZERO
	var recipients := 0
	for i in range(battle.positions.size()):
		if battle.teams[i] == 0 and battle.health[i] > 0:
			recipient += battle.positions[i]
			recipients += 1
	if recipients == 0: return
	recipient /= float(recipients)
	var distance: float = origin.distance_to(recipient)
	var delay: float = 0.2 if distance < 65 else clampf(distance / 70.0, 1.0, 12.0)
	pending_orders.append({"destination":destination, "remaining":delay})
	_notify("Courier dispatched: movement order arrives in %.1f seconds." % delay)
	_draw_order_marker(destination)

func _place_building(position: Vector3) -> void:
	if position.distance_to(campaign.town_center) > 150:
		_notify("Build within 150 metres of your village center in this prototype.")
		return
	if landscape.height_at(position.x, position.z) < 1:
		_notify("Choose dry ground for the building.")
		return
	var space := preload("res://scripts/site_clearance.gd").assess(selected_building,position,campaign.buildings,campaign.supply_routes,campaign.town_center,life.get_state().workers)
	if not space.ok:
		_notify(space.reason)
		return
	if campaign.place_building(selected_building, position):
		landscape.refresh_settlement(campaign.buildings, campaign.town_center, campaign.supply_routes, story != null)
		_refresh_camp()
		life.tick(0.0,campaign)
		_notify(_last_campaign_message("Construction complete.") + "  Click a building to manage its workers.")
		selected_building = ""
	else:
		_notify(_last_campaign_message("The village needs more resources or workers."))
	_refresh_hud()

func _recruit(source: String) -> void:
	if _retreat_active():
		_notify("Keep the retreat roll intact until you return home.")
		return
	if battle_active:
		_notify("Reinforcements can be organized after this defense.")
		return
	var count := mini(1 if story != null else 6, Campaign.PARTY_CAP - campaign.enlisted)
	if count <= 0:
		_notify("Your company has reached 100 members. Commission a general to make room.")
		return
	if campaign.recruit(count, source):
		_reset_parade()
		_notify("One %s recruit joins your company." % source if count == 1 else "%d %s recruits join the militia. Equipment and provisions have been allocated." % [count, source])
	else:
		_notify(_last_campaign_message("Recruitment requires workers, arms, funds and food."))
	_refresh_hud()

func _toggle_route() -> void:
	if story != null:
		var priorities := ["balanced","army","reserve"]
		campaign.set_supply_priority(priorities[(priorities.find(campaign.supply_priority)+1)%3])
		_notify("Wagon priority changed to " + campaign.supply_priority + ".")
		return
	if campaign.supply_routes.is_empty():
		_notify("Build a depot to establish a supply route.")
		return
	var route: Dictionary = campaign.supply_routes[0]
	var currently_intact: bool = route.get("intact", true)
	campaign.set_route_interrupted(str(route.get("id", "")), currently_intact)
	_notify("Supply route interrupted: cargo cannot reach the army." if currently_intact else "Supply route restored: deliveries can resume.")

func _toggle_pause() -> void:
	paused = not paused
	_refresh_hud()

func _toggle_map() -> void:
	book.close()
	if first_person:
		_set_pov(false)
	map_panel.visible = not map_panel.visible
	map_canvas.selected = selected_start
	map_canvas.queue_redraw()

func _toggle_pov() -> void:
	_set_pov(not first_person)

func _set_pov(enabled: bool, index: int = -1) -> void:
	var candidate_index: int = index if index >= 0 else officer_index
	if enabled and index < 0 and campaign.officers[candidate_index + 1].status != "active":
		candidate_index = 1 - candidate_index
	if enabled:
		if recovery != null and candidate_index in [0,1] and campaign.officers[candidate_index + 1].member_id in recovery.get_busy_member_ids():
			_notify("That officer is on the camp shift.")
			return
		if candidate_index < 0 or candidate_index > 1 or battle.positions.is_empty() or candidate_index >= battle.positions.size() or battle.health[candidate_index] <= 0 or campaign.officers[candidate_index + 1].status != "active" or float(campaign.officers[candidate_index + 1].get("health", 100)) <= 0:
			_notify("That officer is unavailable.")
			return
		book.close(false)
		officer_index = candidate_index
		selected_building = ""
		map_panel.hide()
		if not first_person:
			yaw = atan2(-43.0,30.0) if story != null and battle_active else PI
			pitch = 0.0
	first_person = enabled
	battle.controlled_index = officer_index if enabled else -1
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED if enabled else Input.MOUSE_MODE_VISIBLE
	weapon.visible = enabled
	crosshair.visible = enabled
	for panel in city_panels:
		panel.visible = not enabled
	if not enabled and running and officer_index < battle.positions.size():
		focus = battle.positions[officer_index]
	_refresh_hud()

func _fire() -> void:
	if paused or not first_person:
		return
	if Input.mouse_mode != Input.MOUSE_MODE_CAPTURED:
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
		return
	var direction: Vector3 = -camera.global_transform.basis.z
	var hit := -1
	var best_distance: float = battle.engagement_range
	for i in range(battle.positions.size()):
		if not battle_active or battle.teams[i] == 0 or battle.health[i] <= 0:
			continue
		var p: Vector3 = battle.positions[i]
		p.y = landscape.height_at(p.x, p.z) + 1.0
		var diff := p - camera.position
		var distance := diff.length()
		var along := diff.dot(direction)
		if along > 0 and distance < best_distance and (diff - direction * along).length() < 0.9:
			hit = i
			best_distance = distance
	if battle.fire_player(officer_index, hit):
		_shot_effect()
		_notify("Musket fired. Reloading…" if hit < 0 else "Enemy hit. Reloading…", 3)
	else:
		_notify("Reloading — hold your position." if battle.cooldowns[officer_index] > 0 else "No cartridges remaining.", 2)

func _shot_effect() -> void:
	muzzle.show()
	var flash_tween := create_tween()
	flash_tween.tween_interval(0.08)
	flash_tween.tween_callback(muzzle.hide)
	for i in range(5):
		var puff := MeshInstance3D.new()
		var sphere := SphereMesh.new()
		sphere.radius = 0.25
		sphere.height = 0.5
		puff.mesh = sphere
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(0.80, 0.81, 0.77, 0.38)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		puff.material_override = mat
		tracer_root.add_child(puff)
		puff.position = camera.position - camera.global_transform.basis.z * (1.8 + i * 0.3)
		var tween := create_tween().set_parallel(true)
		tween.tween_property(puff, "position", puff.position + Vector3(1.4, 1.4, 1.1), 3.0)
		tween.tween_property(puff, "scale", Vector3.ONE * 5, 3.0)
		tween.tween_property(mat, "albedo_color:a", 0.0, 3.0)
		tween.chain().tween_callback(puff.queue_free)

func _ground_at_mouse() -> Vector3:
	var mouse := get_viewport().get_mouse_position()
	var origin := camera.project_ray_origin(mouse)
	var direction := camera.project_ray_normal(mouse)
	var t: float = (5.0 - origin.y) / minf(-0.01, direction.y)
	var p := origin + direction * t
	for i in range(3):
		var height: float = landscape.height_at(p.x, p.z)
		t = (height - origin.y) / minf(-0.01, direction.y)
		p = origin + direction * t
	p.y = landscape.height_at(p.x, p.z)
	return p

func _draw_order_marker(point: Vector3) -> void:
	var marker := MeshInstance3D.new()
	var torus := TorusMesh.new()
	torus.inner_radius = 2.5
	torus.outer_radius = 3
	marker.mesh = torus
	var mat := StandardMaterial3D.new()
	mat.albedo_color = GOLD
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	marker.material_override = mat
	add_child(marker)
	marker.position = point + Vector3.UP * 0.25
	get_tree().create_timer(4.0).timeout.connect(marker.queue_free)

func _build_soldier_renderers() -> void:
	for team in range(2):
		var instance := MultiMeshInstance3D.new()
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.mesh = _soldier_mesh(Color("354f66") if team == 0 else Color("973b32"))
		instance.multimesh = mm
		var mat := StandardMaterial3D.new()
		mat.vertex_color_use_as_albedo = true
		mat.roughness = 0.94
		instance.material_override = mat
		instance.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
		add_child(instance)
		soldiers.append(instance)

func _soldier_mesh(coat: Color) -> ArrayMesh:
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	_add_mesh_box(surface, Vector3(0, 1.0, 0), Vector3(0.48, 0.72, 0.28), coat)
	_add_mesh_box(surface, Vector3(0, 1.56, 0), Vector3(0.29, 0.32, 0.29), Color("c89c78"))
	_add_mesh_box(surface, Vector3(-0.13, 0.35, 0), Vector3(0.17, 0.66, 0.2), Color("c8bf9f"))
	_add_mesh_box(surface, Vector3(0.13, 0.35, 0), Vector3(0.17, 0.66, 0.2), Color("c8bf9f"))
	_add_mesh_box(surface, Vector3(0, 1.78, 0), Vector3(0.53, 0.1, 0.42), Color("272727"))
	_add_mesh_box(surface, Vector3(0.34, 1.1, 0.14), Vector3(0.08, 1.3, 0.08), Color("523f2f"))
	_add_mesh_box(surface, Vector3(-0.3, 1.0, 0), Vector3(0.15, 0.58, 0.18), coat)
	surface.generate_normals()
	return surface.commit()

func _add_mesh_box(st: SurfaceTool, center: Vector3, size: Vector3, color: Color) -> void:
	var box := BoxMesh.new()
	box.size = size
	var arrays := box.get_mesh_arrays()
	var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
	var indices: PackedInt32Array = arrays[Mesh.ARRAY_INDEX]
	for idx in indices:
		st.set_color(color)
		st.add_vertex(vertices[idx] + center)

func _resize_soldier_renderers() -> void:
	for team in range(2):
		var count := 0
		for t in battle.teams:
			if t == team: count += 1
		soldiers[team].multimesh.instance_count = count

	company_view.sync(self)

func _update_soldiers(dt := 0.0) -> void:
	company_view.show_units(dt)

func _build_wagon() -> void:
	wagon = Node3D.new()
	add_child(wagon)
	if landscape.village_meshes.has("SupplyWagon") and landscape.village_meshes.has("SupplyWagonEmpty"):
		wagon_full = landscape.add_visual(wagon, "SupplyWagon")
		wagon_empty = landscape.add_visual(wagon, "SupplyWagonEmpty")
		return
	_add_box(wagon, Vector3(0, 1, 0), Vector3(2, 0.8, 3.2), Color("73543b"))
	_add_box(wagon, Vector3(0, 1.6, 0), Vector3(1.8, 0.5, 2.7), Color("c5b58b"))
	for side in [-1, 1]:
		for z in [-1.0, 1.0]:
			var wheel := MeshInstance3D.new()
			var mesh := CylinderMesh.new()
			mesh.top_radius = 0.65
			mesh.bottom_radius = 0.65
			mesh.height = 0.18
			wheel.mesh = mesh
			wheel.rotation.z = PI / 2
			wheel.position = Vector3(side * 1.1, 0.65, z)
			var mat := StandardMaterial3D.new()
			mat.albedo_color = Color("3c3228")
			wheel.material_override = mat
			wagon.add_child(wheel)

func _update_wagon(dt := 0.0) -> void:
	wagon.visible = not campaign.supply_routes.is_empty()
	if not wagon.visible:
		return
	var route: Dictionary = campaign.supply_routes[0]
	var from_p := _vec3(route.get("from_position", [campaign.town_center.x, 0, campaign.town_center.z]))
	var to_p := _vec3(route.get("to_position", [campaign.town_center.x + 35, 0, campaign.town_center.z + 25]))
	var mobile: bool = route.intact and not campaign.city_occupied and campaign.has_depot_crew() and route.status in ["outbound","returning"]
	var pose: Transform3D = wagon_motion.pose(route,from_p,to_p,campaign._tick_remainder,mobile,dt)
	pose.origin.y = landscape.height_at(pose.origin.x,pose.origin.z) + 0.024
	wagon.transform = pose
	horses.animate(dt,wagon_motion.speed)
	if wagon_full:
		wagon_full.visible = route.cargo.food + route.cargo.ammunition > 0
		wagon_empty.visible = not wagon_full.visible

func _build_weapon() -> void:
	weapon = Node3D.new()
	camera.add_child(weapon)
	_add_box(weapon, Vector3(0.25, -0.3, -0.65), Vector3(0.12, 0.12, 0.85), Color("624b32"))
	_add_box(weapon, Vector3(0.25, -0.25, -1.12), Vector3(0.055, 0.06, 0.9), Color("656d70"))
	muzzle = _add_box(weapon, Vector3(0.25, -0.25, -1.65), Vector3(0.22, 0.22, 0.22), Color("ffd180"))
	muzzle.hide()
	weapon.hide()

func _add_box(parent: Node3D, position: Vector3, size: Vector3, color: Color) -> MeshInstance3D:
	var instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	instance.mesh = mesh
	instance.position = position
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.85
	instance.material_override = mat
	parent.add_child(instance)
	return instance

func _vec3(value: Variant) -> Vector3:
	if value is Vector3: return value
	if value is Array and value.size() >= 3: return Vector3(value[0], value[1], value[2])
	return Vector3.ZERO

func _save_game() -> bool:
	_sync_party_health()
	var saved_orders: Array[Dictionary] = []
	for order in pending_orders:
		var p: Vector3 = order["destination"]
		saved_orders.append({"destination":[p.x, p.y, p.z], "remaining":order["remaining"]})
	var data := {"schema":4, "battle_member_ids":battle_member_ids, "campaign":campaign.snapshot(), "battle":battle.snapshot(), "focus":[focus.x, focus.y, focus.z], "battle_active":battle_active, "casualty_count":casualty_count, "pending_orders":saved_orders, "paused":paused, "time_scale":time_scale}
	if wagon_motion.phase>=0.0: data["wagon_phase"] = wagon_motion.phase
	if story != null:
		var aggregate: Dictionary = story.snapshot(true)
		data["story"] = aggregate
		data.erase("campaign")
		if recovery != null:
			data["recovery"] = recovery.snapshot()
			data["reclaiming"] = reclaiming
			data["return_clock"] = return_clock
	# Validate the actual bytes read back from storage, including JSON rounding.
	var slot := ProjectSettings.globalize_path(save_path)
	var staged := slot + ".pending-%d-%d" % [OS.get_process_id(),get_instance_id()]
	var candidate := JSON.stringify(data,"\t").to_utf8_buffer()
	if not _write_checked(staged,candidate):
		_notify("Could not write the new campaign. Previous save kept.")
		return false
	if not _restore_record(JSON.parse_string(candidate.get_string_from_utf8()),false):
		DirAccess.remove_absolute(staged)
		_notify("The new save failed validation. Previous save kept.")
		return false
	# Copy, never move, the old slot. Even on filesystems with a non-atomic
	# overwrite fallback, an interrupted rename leaves a complete generation.
	if not _preserve_previous(slot,staged + ".backup"):
		DirAccess.remove_absolute(staged)
		_notify("Could not preserve the old campaign. Save cancelled.")
		return false
	if DirAccess.rename_absolute(staged,slot) != OK:
		DirAccess.remove_absolute(staged)
		_notify("Could not replace the save. Press F9 to recover the last campaign.")
		return false
	if story != null: story.acknowledge_saved()
	_notify("Campaign saved. F9 returns to this moment.")
	return true

func _write_checked(path: String, bytes: PackedByteArray) -> bool:
	var file := FileAccess.open(path,FileAccess.WRITE)
	if file == null: return false
	var written := file.store_buffer(bytes)
	file.flush()
	var status := file.get_error()
	file.close()
	if written and status == OK and FileAccess.get_file_as_bytes(path) == bytes: return true
	DirAccess.remove_absolute(path)
	return false

func _preserve_previous(slot: String, temporary: String) -> bool:
	if not FileAccess.file_exists(slot): return true
	var previous := FileAccess.open(slot,FileAccess.READ)
	if previous == null: return false
	var size := previous.get_length()
	var old := previous.get_buffer(size)
	previous.close()
	if old.size() != size: return false
	if size == 0: return true
	# Never let a damaged primary evict the backup. If there is no backup
	# yet, retain the original bytes even if this build cannot parse them.
	if FileAccess.file_exists(slot + ".bak"):
		var parsed := JSON.new()
		if parsed.parse(old.get_string_from_utf8()) != OK or not _restore_record(parsed.data,false):
			return true
	if not _write_checked(temporary,old): return false
	if DirAccess.rename_absolute(temporary,slot + ".bak") == OK: return true
	DirAccess.remove_absolute(temporary)
	return false

func _load_slot() -> String:
	if save_path == SLOT and not FileAccess.file_exists(SLOT) and not FileAccess.file_exists(SLOT+".bak"):
		if FileAccess.file_exists(PRIOR_SLOT) or FileAccess.file_exists(PRIOR_SLOT+".bak"): return PRIOR_SLOT
	return save_path

func _load_game() -> bool:
	var source := _load_slot()
	if not FileAccess.file_exists(source):
		source += ".bak"
		if not FileAccess.file_exists(source):
			_notify("No saved campaign yet. Press F5 to save.")
			return false
	var input := JSON.new()
	if input.parse(FileAccess.get_file_as_string(source)) != OK:
		_notify("The saved campaign could not be read.")
		return false
	if not _restore_record(input.data,true): return false
	if source.begins_with(PRIOR_SLOT): _notify("Imported the 0.5 campaign. F5 saves a separate 0.6 copy.")
	elif source != save_path: _notify("Recovered the previous campaign from backup. F5 saves it again.")
	return true

func _restore_record(data: Variant, apply: bool) -> bool:
	if not data is Dictionary or data.get("schema", 0) != 4 or not data.get("battle_member_ids") is Array or not data.get("story", data.get("campaign", null)) is Dictionary or not data.get("battle", null) is Dictionary or not data.get("pending_orders", []) is Array:
		_notify("The save file could not be validated.")
		return false
	if not data.get("paused") is bool or not data.get("battle_active") is bool: return false
	var count = data.get("casualty_count")
	if not (count is float or count is int) or not is_finite(count) or count < 0 or count > Campaign.PARTY_CAP or count != floor(count): return false
	var saved_focus = data.get("focus", null)
	if not saved_focus is Array or saved_focus.size() != 3:
		_notify("Invalid saved camera position.")
		return false
	for coordinate in saved_focus:
		if not (coordinate is float or coordinate is int) or not is_finite(float(coordinate)):
			_notify("Invalid saved camera coordinates.")
			return false
	if data.get("time_scale") not in [0.25, 1.0]:
		return false
	var next_campaign = Campaign.new()
	var next_battle = Battle.new()
	var loaded_orders: Array[Dictionary] = []
	for order in data.get("pending_orders", []):
		if not order is Dictionary or not order.get("destination", null) is Array or order["destination"].size() != 3 or not (order.get("remaining", null) is float or order.get("remaining", null) is int):
			_notify("Invalid orders in the saved campaign.")
			return false
		for coordinate in order["destination"]:
			if not (coordinate is float or coordinate is int) or not is_finite(float(coordinate)):
				_notify("Invalid order coordinates in the save.")
				return false
		if not is_finite(float(order["remaining"])) or order["remaining"] < 0:
			_notify("Invalid order timing in the save.")
			return false
		loaded_orders.append({"destination":_vec3(order["destination"]), "remaining":float(order["remaining"])})
	var next_story
	var next_recovery
	var recovery_battle := false
	var next_clock := 0.0
	if data.has("recovery") and not data.has("story"): return false
	if data.has("story"):
		next_story = Story.new()
		if data.has("campaign") or not next_story.restore(next_campaign,story_pack,data.story) or next_campaign.selected_region != 0:
			_notify("Invalid campaign record.")
			return false
		var story_data: Dictionary = next_story.get_state()
		if story_data.encounter_outcome in ["withdrawn","occupied"]:
			if not data.get("recovery") is Dictionary or not data.get("reclaiming") is bool: return false
			if not (data.get("return_clock") is float or data.get("return_clock") is int): return false
			next_clock = float(data.return_clock)
			if not is_finite(next_clock) or next_clock < 0 or next_clock > 12: return false
			next_recovery = Recovery.new()
			if not next_recovery.restore(next_campaign,next_story,recovery_pack,data.recovery): return false
			recovery_battle = data.reclaiming
			if recovery_battle != data.battle_active: return false
			if recovery_battle and (next_recovery.get_state().phase_id != "retake" or next_campaign.enlisted == 0): return false
			if not recovery_battle and next_clock > 0: return false
		elif data.has("recovery") or (data.battle_active and story_data.stage_id != "defense"): return false
		if not next_story.pending_handoffs().is_empty(): return false
	elif not next_campaign.restore(data.campaign):
		return false
	if not next_battle.restore(data.get("battle", {})):
		_notify("The save contains invalid campaign or battle state.")
		return false
	if next_campaign.enlisted != next_battle.get_team_alive(0):
		_notify("The saved army does not match its campaign roster.")
		return false
	if next_battle.health.size() < 2:
		_notify("The saved army has no persistent officer slots.")
		return false
	var expected_roles := ["founder", "lieutenant", "sergeant"]
	if next_campaign.officers.size() != 3:
		_notify("The saved officer roster does not match this version.")
		return false
	for i in range(3):
		if next_campaign.officers[i].get("id", "") != expected_roles[i] or next_campaign.officers[i].get("role", "") != expected_roles[i]:
			_notify("The saved officer identities are inconsistent.")
			return false
	var ids: Array = data.battle_member_ids
	if ids.size() < 2 or ids.size() > Campaign.PARTY_CAP + 2 or ids.size() * 2 != next_battle.teams.size(): return false
	var seen := {}
	for i in range(ids.size()):
		if next_battle.teams[i] != 0 or next_battle.teams[i + ids.size()] != 1 or not ids[i] is String: return false
		var id: String = ids[i]
		if i < 2:
			var officer: Dictionary = next_campaign.officers[i + 1]
			if officer.status == "active" and id != officer.member_id: return false
			if officer.status != "active" and next_battle.health[i] > 0: return false
			if not id.is_empty() and id != officer.member_id: return false
		if id.is_empty():
			if i >= 2 or next_battle.health[i] > 0 or next_battle.ammo[i] != 0: return false
			continue
		var person: Dictionary = next_campaign.find_party_member(id)
		if seen.has(id) or person.is_empty() or person.status == "independent": return false
		if not is_equal_approx(float(person.health), next_battle.health[i]): return false
		seen[id] = true
	if not apply: return true
	_set_pov(false)
	battle_member_ids.assign(ids)
	party_panel.hide()
	selected_building = ""
	campaign = next_campaign
	wagon_motion.restore(data.get("wagon_phase"))
	story = next_story
	recovery = next_recovery
	journal.recovery_cover = false
	reclaiming = recovery_battle
	return_clock = next_clock
	journal.hide()
	battle = next_battle
	battle.controlled_index = -1
	selected_start = campaign.selected_region
	focus = _vec3(data.get("focus", [0, 5, 0]))
	battle_active = data.get("battle_active", false)
	casualty_count = int(data.get("casualty_count", 0))
	pending_orders = loaded_orders
	landscape.refresh_settlement(campaign.buildings, campaign.town_center, campaign.supply_routes, story != null)
	_refresh_camp()
	book.close(false)
	life.configure(campaign,landscape.height_at)
	marks.rebuild(self)
	_resize_soldier_renderers()
	_update_soldiers()
	_update_wagon()
	paused = bool(data.get("paused", false))
	time_scale = 0.25 if float(data.get("time_scale", 1)) < 1 else 1.0
	_notify("Campaign restored: people, stores, supplies, cartridges, and positions.")
	_refresh_hud()
	return true

func _notify(message: String, seconds: float = 6.0) -> void:
	event_text = message
	event_ttl = seconds
	if notice_label: notice_label.text = message

func _last_campaign_message(fallback: String) -> String:
	return campaign.messages.back() if not campaign.messages.is_empty() else fallback

func _build_interface() -> void:
	var canvas := CanvasLayer.new()
	add_child(canvas)
	var root := Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	canvas.add_child(root)
	var theme := Theme.new()
	var font := SystemFont.new()
	font.font_names = PackedStringArray(["Segoe UI", "Arial"])
	theme.default_font = font
	theme.default_font_size = 16
	theme.set_color("font_color", "Label", PAPER)
	theme.set_color("font_color", "Button", PAPER)
	for state in ["normal", "hover", "pressed", "focus"]:
		var style := StyleBoxFlat.new()
		style.bg_color = Color("263a43") if state == "hover" else Color("1a2c34")
		style.border_color = GOLD if state == "hover" else Color("385058")
		style.set_border_width_all(1)
		style.set_corner_radius_all(3)
		style.content_margin_left = 12
		style.content_margin_right = 12
		style.content_margin_top = 9
		style.content_margin_bottom = 9
		theme.set_stylebox(state, "Button", style)
	root.theme = theme
	hud = Control.new()
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hud.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(hud)
	var header := _panel(hud, Vector2(18, 16), Vector2(1564, 78))
	var header_row := HBoxContainer.new()
	header_row.add_theme_constant_override("separation", 30)
	header.add_child(header_row)
	crew_button = _button("Village work book   [V]",book.toggle)
	var title := crew_button
	title.add_theme_color_override("font_color",GOLD)
	title.add_theme_font_size_override("font_size",18)
	title.custom_minimum_size.x = 239
	header_row.add_child(title)
	resource_label = _label("", 18)
	resource_label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	header_row.add_child(resource_label)
	fps_label = _label("", 13, MUTED)
	header_row.add_child(fps_label)
	var left := _panel(hud, Vector2(18, 112), Vector2(282, 634))
	city_panels.append(left)
	var left_box := VBoxContainer.new()
	left_box.add_theme_constant_override("separation", 9)
	left.add_child(left_box)
	left_box.add_child(_label("THE HOME FRONT", 15, GOLD))
	village_label = _label("", 15)
	village_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	left_box.add_child(village_label)
	left_box.add_child(HSeparator.new())
	left_box.add_child(_label("BUILD THE CITY", 14, GOLD))
	for kind in ["farm", "lumber", "workshop", "house", "depot"]:
		var cost: Dictionary = Campaign.BUILDING_TYPES[kind]["cost"]
		var b := _button("%s · %d timber · £%d" % [kind.capitalize(), cost.get("timber",0), cost.get("funds",0)], func(): selected_building = kind; _notify("Place your %s on clear ground. Right click cancels." % kind))
		b.tooltip_text = "%s. Requires %d workers." % [BUILD_COSTS[kind].capitalize(), Campaign.BUILDING_TYPES[kind]["workers"]]
		b.add_theme_font_size_override("font_size", 13)
		if kind == "house":
			b.text = "House · 30 timber · £15 · 12 food"
			b.tooltip_text = "A new household adds four civilians."
		building_buttons.append(b)
		left_box.add_child(b)
	left_box.add_child(HSeparator.new())
	left_box.add_child(_label("COMPANY & SUPPLY", 14, GOLD))
	local_button = _button("Recruit 6 townspeople", func(): _recruit("local"))
	left_box.add_child(local_button)
	outside_button = _button("Hire 6 outside recruits", func(): _recruit("outside"))
	left_box.add_child(outside_button)
	defense_button = _button("Prepare a village defense", _defense_action)
	left_box.add_child(defense_button)
	route_button = _button("Test supply interruption", _toggle_route)
	left_box.add_child(route_button)
	var right := _panel(hud, Vector2(1280, 112), Vector2(302, 390))
	city_panels.append(right)
	var right_box := VBoxContainer.new()
	right_box.add_theme_constant_override("separation", 6)
	right.add_child(right_box)
	right_box.add_child(_label("FAMILY & FIELD OFFICERS", 15, GOLD))
	officer_label = _label("", 14)
	officer_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	right_box.add_child(officer_label)
	right_box.add_child(_button("Company & council  [P]", _toggle_party))
	for i in range(2):
		var lead := _button("",_set_pov.bind(true,i))
		pov_buttons.append(lead)
		right_box.add_child(lead)
	right_box.add_child(_button("Return to headquarters  [Home]", func(): _set_pov(false); focus = campaign.town_center))
	var orders := _panel(hud, Vector2(1280, 510), Vector2(302, 290))
	city_panels.append(orders)
	var orders_box := VBoxContainer.new()
	orders_box.add_theme_constant_override("separation", 6)
	orders.add_child(orders_box)
	orders_box.add_child(_label("COMMAND", 15, GOLD))
	combat_label = _label("", 14)
	combat_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	orders_box.add_child(combat_label)
	pause_button = _button("Pause / plan orders  [Space]", _toggle_pause)
	orders_box.add_child(pause_button)
	orders_box.add_child(_button("Normal / slow motion", func(): time_scale = 0.25 if time_scale == 1.0 else 1.0; _refresh_hud()))
	orders_box.add_child(_button("Thirteen colonies  [M]", _toggle_map))
	var notice := _panel(hud, Vector2(320, 761), Vector2(940, 55))
	notice_label = _label("", 15)
	notice_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	notice.add_child(notice_label)
	var footer := _panel(hud, Vector2(18, 834), Vector2(1564, 48))
	status_label = _label("", 14, MUTED)
	footer.add_child(status_label)
	crosshair = _label("+", 28, PAPER)
	crosshair.position = Vector2(788, 433)
	crosshair.custom_minimum_size = Vector2(24, 28)
	crosshair.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	crosshair.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	crosshair.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hud.add_child(crosshair)
	crosshair.hide()
	journal_button = _button("", _toggle_journal)
	journal_button.position = Vector2(320,112)
	journal_button.size = Vector2(940,48)
	journal_button.add_theme_color_override("font_color",GOLD)
	hud.add_child(journal_button)
	journal_button.hide()
	book.setup(self,hud,left)
	journal = Journal.new()
	root.add_child(journal)
	journal.setup(self,story_pack)
	_build_start_panel(root)
	_build_map_panel(root)
	_build_party_panel(root)

func _build_party_panel(root: Control) -> void:
	party_panel = ColorRect.new()
	party_panel.color = Color(0.035, 0.07, 0.09, 0.99)
	party_panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.add_child(party_panel)
	party_title = _label("", 32)
	party_title.position = Vector2(64, 50)
	party_panel.add_child(party_title)
	var close := _button("Return to village    [P / Esc]", _toggle_party)
	close.position = Vector2(1290, 54)
	party_panel.add_child(close)
	var columns: Array[VBoxContainer] = []
	for i in range(3):
		var panel := _panel(party_panel, Vector2([60, 480, 1020][i], 140), Vector2([400, 520, 520][i], 616))
		var box := VBoxContainer.new()
		box.add_theme_constant_override("separation", 12)
		columns.append(box)
		panel.add_child(box)
	var roster := columns[0]
	roster.add_child(_label("PERSONAL COMPANY", 17, GOLD))
	party_list = ItemList.new()
	party_list.focus_mode = Control.FOCUS_NONE
	var selection_style := StyleBoxFlat.new()
	selection_style.bg_color = Color("385058")
	party_list.add_theme_stylebox_override("selected", selection_style)
	party_list.add_theme_stylebox_override("selected_focus", selection_style)
	var list_style := StyleBoxFlat.new()
	list_style.bg_color = Color("111e25")
	party_list.add_theme_stylebox_override("panel", list_style)
	party_list.add_theme_color_override("font_color", PAPER)
	party_list.add_theme_color_override("font_selected_color", GOLD)
	party_list.add_theme_constant_override("v_separation", 10)
	party_list.size_flags_vertical = Control.SIZE_EXPAND_FILL
	party_list.item_selected.connect(_select_member)
	roster.add_child(party_list)
	var details := columns[1]
	details.add_child(_label("SERVICE RECORD", 17, GOLD))
	profile_name = _label("", 28)
	var head := HBoxContainer.new()
	head.add_theme_constant_override("separation",18)
	portrait_holder = journal.portrait("",106)
	head.add_child(portrait_holder)
	profile_name.add_theme_font_size_override("font_size",23)
	head.add_child(profile_name)
	details.add_child(head)
	profile = _label("", 15)
	profile.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	profile.size_flags_vertical = Control.SIZE_EXPAND_FILL
	details.add_child(profile)
	var appointments := HBoxContainer.new()
	details.add_child(appointments)
	for role in ["lieutenant", "sergeant"]:
		var btn := _button("Appoint " + role, _appoint.bind(role))
		btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		appointments.add_child(btn)
	commission_button = _button("Commission as independent general", _commission)
	details.add_child(commission_button)
	details.add_child(_label("Six companions leave with the general. You give up command.\nCosts £57, 28 food and 42 cartridges. Requires 60 loyalty.", 15, MUTED))
	var council := columns[2]
	council_title = _label("", 17, GOLD)
	council.add_child(council_title)
	council.add_child(_button("Protect the harvest    ·    £30    ·    +5 support", _policy.bind("protect_harvest")))
	council.add_child(_button("War levy    ·    net +£50    ·    20 food    ·    −6 support", _policy.bind("war_levy")))
	council.add_child(_button("Relief    ·    £20    ·    40 food    ·    +9 support", _policy.bind("provision_relief")))
	priority_button = _button("", _cycle_priority)
	council.add_child(priority_button)
	council.add_child(HSeparator.new())
	council.add_child(_label("INDEPENDENT COMMANDS", 17, GOLD))
	reports = RichTextLabel.new()
	reports.meta_clicked.connect(_toggle_support)
	reports.size_flags_vertical = Control.SIZE_EXPAND_FILL
	reports.add_theme_color_override("default_color", PAPER)
	council.add_child(reports)
	council_notice = _label("", 17, GOLD)
	council_notice.position = Vector2(64, 794)
	party_panel.add_child(council_notice)
	party_panel.hide()

func _toggle_party() -> void:
	book.close()
	if party_panel.visible:
		party_panel.hide()
		_refresh_hud()
		return
	if first_person: _set_pov(false)
	map_panel.hide()
	selected_building = ""
	party_panel.show()
	_refresh_party("Time is paused here. Return to the village to let policies and patrols take effect.")

func _refresh_party(note: String) -> void:
	commission_button.text = "Commission at the final supper    [J]" if story != null and _story_stage() != "complete" else "Commission as independent general"
	party_title.text = "Company & council    /    %d of 100    ·    £%d    ·    %d food" % [campaign.enlisted, campaign.resources.funds, campaign.resources.food]
	council_title.text = "VILLAGE COUNCIL    ·    %d support" % campaign.community_support
	if campaign.council_cooldown > 0: council_title.text += "    ·    %ds" % ceili(campaign.council_cooldown)
	council_notice.text = note
	priority_button.text = "Wagon priority    ·    " + campaign.supply_priority.capitalize() + "    ↻"
	var selection := 0
	party_list.clear()
	for member in campaign.get_active_party():
		var row := party_list.add_item("%s    ·    %s" % [member.name, str(member.role if member.role != "companion" else member.trade).capitalize()])
		party_list.set_item_metadata(row, member.id)
		if member.id == selected_member: selection = row
	if party_list.item_count:
		party_list.select(selection)
		party_list.ensure_current_is_visible()
		_select_member(selection)
	else:
		selected_member = ""
		portrait_holder.hide()
		profile_name.text = "No active companions"
		profile.text = "Recruit volunteers at the village."
	reports.clear()
	if campaign.autonomous_forces.is_empty(): reports.add_text("No general has been commissioned. Independent generals choose their own patrols. Funding a recruit costs £12, 2 food, 1 arm and 6 cartridges each minute.")
	for force in campaign.autonomous_forces:
		reports.add_text("%s    ·    %d people    ·    %d loyalty\n%s    ·    %d food    ·    %d cartridges\n%s\n\n" % [force.commander, force.strength, force.loyalty, str(force.stance).capitalize(), force.supplies.food, force.supplies.ammunition, force.reports.back() if not force.reports.is_empty() else "Awaiting dispatch."])
		reports.push_meta(force.id)
		reports.push_color(GOLD)
		reports.add_text("Suspend recruitment funding" if force.support_enabled else "Resume recruitment funding")
		reports.pop()
		reports.pop()
		reports.add_text("\n\n")

func _toggle_support(id: Variant) -> void:
	for force in campaign.autonomous_forces:
		if force.id == id:
			campaign.set_force_support(force.id, not force.support_enabled)
			_refresh_party(_last_campaign_message("Support updated."))
			return

func _select_member(row: int) -> void:
	selected_member = party_list.get_item_metadata(row)
	var m: Dictionary = campaign.find_party_member(selected_member)
	portrait_holder.texture = journal.faces.get(selected_member) if story != null else null
	portrait_holder.visible = portrait_holder.texture != null
	profile_name.text = "%s   ·   %d" % [m.name, m.age]
	profile.text = "%s   /   %s   /   %s\n%s   ·   %s\n\n%s\n\nHealth   %d     ·     Loyalty   %d     ·     Courage   %d\nLeadership   %d     ·     Aim   %d     ·     Logistics   %d\n\n%s" % [str(m.role).capitalize(), str(m.trade).capitalize(), str(m.trait).capitalize(), m.relation, str(m.source).capitalize(), m.background, m.health, m.loyalty, m.courage, m.skills.leadership, m.skills.marksmanship, m.skills.logistics, m.history.back() if not m.history.is_empty() else ""]

func _appoint(role: String) -> void:
	if _retreat_active():
		council_notice.text = "Field appointments resume when the crossing is secure."
		return
	if battle_active:
		council_notice.text = "Wait until the defense ends to change field officers."
		return
	if selected_member.is_empty(): return
	if campaign.assign_officer_role(selected_member, role): _reset_parade()
	_refresh_party(_last_campaign_message("Appointment unavailable."))

func _commission() -> void:
	if story != null and _story_stage() != "complete":
		council_notice.text = "The committee considers independent commands at the final supper. Open the journal [J]."
		return
	if battle_active:
		council_notice.text = "Wait until the defense ends to commission a general."
		return
	if selected_member.is_empty(): return
	if campaign.promote_commander(selected_member):
		var force: Dictionary = campaign.autonomous_forces.back()
		for i in range(battle_member_ids.size()):
			if battle_member_ids[i] in force.member_ids:
				force.supplies.ammunition += battle.ammo[i]
		_reset_parade()
	_refresh_party(_last_campaign_message("Commission unavailable."))

func _policy(action: String) -> void:
	campaign.council_action(action)
	_refresh_party(_last_campaign_message("Policy unavailable."))

func _cycle_priority() -> void:
	var options := ["balanced", "army", "reserve"]
	campaign.set_supply_priority(options[(options.find(campaign.supply_priority) + 1) % options.size()])
	_refresh_party(_last_campaign_message("Priority updated."))

func _build_start_panel(root: Control) -> void:
	start_panel = ColorRect.new()
	start_panel.color = Color(0.035, 0.07, 0.09, 0.97)
	start_panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.add_child(start_panel)
	var heading := _label("REVOLUTIONARY", 48, PAPER)
	heading.position = Vector2(70, 44)
	start_panel.add_child(heading)
	var subtitle := _label("A FOUNDER'S CAMPAIGN  /  WINDOWS PROTOTYPE 0.6", 15, GOLD)
	subtitle.position = Vector2(74, 108)
	start_panel.add_child(subtitle)
	var map_frame := _panel(start_panel, Vector2(60, 155), Vector2(890, 630))
	start_map = ColonyMap.new()
	start_map.regions = Campaign.REGIONS
	start_map.selected = 0
	start_map.custom_minimum_size = Vector2(850, 590)
	start_map.size_flags_vertical = Control.SIZE_EXPAND_FILL
	start_map.region_selected.connect(_choose_start)
	map_frame.add_child(start_map)
	var choices := _panel(start_panel, Vector2(975, 155), Vector2(560, 630))
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 11)
	choices.add_child(box)
	box.add_child(_label("SANDBOX     /     CHOOSE A STARTING REGION", 17, GOLD))
	for i in range(Campaign.REGIONS.size()):
		var name: String = Campaign.REGIONS[i].get("name", "Region")
		box.add_child(_button("%02d  %s" % [i + 1, name], _choose_start.bind(i)))
	start_description = _label("", 16)
	start_description.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	start_description.custom_minimum_size.y = 80
	box.add_child(start_description)
	box.add_child(_button("BEGIN SANDBOX     →", func(): _start_campaign(selected_start)))
	var cover := _panel(start_panel,Vector2(60,155),Vector2(890,630))
	var column := VBoxContainer.new()
	column.add_theme_constant_override("separation",10)
	cover.add_child(column)
	var art := TextureRect.new()
	art.texture = load("res://data/alder_brook.jpg")
	art.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	art.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	art.custom_minimum_size = Vector2(854,428)
	column.add_child(art)
	column.add_child(_label("THE RETURN FARE    /    MASSACHUSETTS, MAY 1775",18,GOLD))
	column.add_child(_label("Your son signed for a wagon’s return trip. The village has only paid for the journey out.",18))
	var begin := _button("Begin the story     →", func(): _start_campaign(0,true))
	begin.add_theme_color_override("font_color", GOLD)
	column.add_child(begin)
	map_frame.hide()
	var toggle := _button("Explore the seven starts on the map",func(): cover.visible = not cover.visible; map_frame.visible = not cover.visible)
	toggle.pressed.connect(func(): toggle.text = "Explore the seven starts on the map" if cover.visible else "Return to The Return Fare")
	toggle.position = Vector2(995,816)
	toggle.size = Vector2(520,48)
	start_panel.add_child(toggle)
	var resume := _button("Resume save   [F9]",_resume)
	resume.position = Vector2(1306,62)
	resume.visible = FileAccess.file_exists(_load_slot()) or FileAccess.file_exists(_load_slot() + ".bak")
	start_panel.add_child(resume)
	var note := _label("Build a village. Supply an army. Know the people you lead.\nContinuous compressed terrain • seven starts • prototype landscape", 17, MUTED)
	note.position = Vector2(74, 815)
	start_panel.add_child(note)
	_choose_start(0)

func _build_map_panel(root: Control) -> void:
	map_panel = _panel(root, Vector2(340, 85), Vector2(920, 720))
	var box := VBoxContainer.new()
	map_panel.add_child(box)
	var title_row := HBoxContainer.new()
	box.add_child(title_row)
	var title := _label("THE THIRTEEN COLONIES", 25, GOLD)
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title_row.add_child(title)
	title_row.add_child(_button("Close  [M]", _toggle_map))
	map_canvas = ColonyMap.new()
	map_canvas.regions = Campaign.REGIONS
	map_canvas.allow_selection = false
	map_canvas.custom_minimum_size = Vector2(850, 580)
	box.add_child(map_canvas)
	box.add_child(_label("A continuous terrain scaffold. No region loading or map teleportation.\nFull historical geography, streaming, and occupation systems remain production milestones.", 14, MUTED))
	map_panel.hide()

func _choose_start(index: int) -> void:
	selected_start = index
	start_map.selected = index
	start_map.queue_redraw()
	var region: Dictionary = Campaign.REGIONS[index]
	start_description.text = str(region.get("description", "")) + "\nA small village, farms, workshops, and an inexperienced militia."

func _show_start() -> void:
	running = false
	hud.hide()
	start_panel.show()

func _panel(parent: Node, position: Vector2, size: Vector2) -> PanelContainer:
	var panel := PanelContainer.new()
	panel.position = position
	panel.size = size
	panel.custom_minimum_size = size
	var style := StyleBoxFlat.new()
	style.bg_color = Color(0.055, 0.10, 0.125, 0.94)
	style.border_color = Color("415151")
	style.set_border_width_all(1)
	style.set_corner_radius_all(4)
	style.content_margin_left = 16
	style.content_margin_right = 16
	style.content_margin_top = 14
	style.content_margin_bottom = 14
	panel.add_theme_stylebox_override("panel", style)
	parent.add_child(panel)
	return panel

func _label(text: String, font_size: int = 16, color: Color = PAPER) -> Label:
	var label := Label.new()
	label.text = text
	label.add_theme_font_size_override("font_size", font_size)
	label.add_theme_color_override("font_color", color)
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	return label

func _button(text: String, action: Callable) -> Button:
	var button := Button.new()
	button.text = text
	button.alignment = HORIZONTAL_ALIGNMENT_LEFT
	button.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	button.pressed.connect(action)
	button.focus_mode = Control.FOCUS_NONE
	var inactive := StyleBoxFlat.new()
	inactive.bg_color = Color("14252b")
	inactive.border_color = Color("364448")
	inactive.set_border_width_all(1)
	inactive.set_corner_radius_all(3)
	inactive.content_margin_left = 10
	button.add_theme_stylebox_override("disabled",inactive)
	button.add_theme_color_override("font_disabled_color",Color("92a19e"))
	return button

func _route_readout() -> String:
	if campaign.supply_routes.is_empty(): return "No depot route"
	if campaign.city_occupied: return "Wagon stranded"
	if recovery != null and recovery.get_state().hold_remaining > 0:
		return "Bridge closed  ·  %ds left" % ceili(recovery.get_state().hold_remaining)
	if not campaign.has_depot_crew(): return "Wagon stopped · staff depot [V]"
	var route: Dictionary = campaign.supply_routes[0]
	if not route.intact: return "Supply route on hold"
	return "Supply route  ·  " + str(route.status)

func _refresh_hud() -> void:
	if not resource_label:
		return
	book.refresh()
	crew_button.disabled = campaign.city_occupied or first_person
	crew_button.text = "REVOLUTIONARY" if first_person else ("Village occupied" if campaign.city_occupied else "Village work book   [V]")
	if book.visible: crew_button.text = "Close work book    [V]"
	for i in pov_buttons.size():
		var person: Dictionary = campaign.officers[i+1]
		var rank: String = ["Lieutenant","Sergeant"][i]
		var busy: bool = recovery != null and person.member_id in recovery.get_busy_member_ids()
		var vacant: bool = person.status != "active" or person.health <= 0
		pov_buttons[i].disabled = vacant or busy
		pov_buttons[i].text = rank + "   ·   Vacant" if vacant else (rank+" on camp duty" if busy else "Lead the " + rank.to_lower() + ("  [Tab]" if i == 0 else ""))
	for b in building_buttons: b.disabled = campaign.city_occupied
	route_button.disabled = campaign.city_occupied
	local_button.disabled = _retreat_active() or battle_active
	outside_button.disabled = _retreat_active() or battle_active
	journal_button.visible = story != null and not first_person
	local_button.text = "Muster 1 local   ·   £2" if story != null else "Recruit 6 townspeople"
	outside_button.text = "Hire 1 outsider   ·   £12" if story != null else "Hire 6 outside recruits"
	defense_button.text = "Prepare a village defense"
	route_button.text = "Test supply interruption"
	if story != null:
		journal_button.text = "JOURNAL   [J]      /      " + _objective()
		route_button.text = "Wagon   ·   " + campaign.supply_priority.capitalize() + "   ↻"
		defense_button.text = ("Withdraw to village" if battle_active else "Defend the crossing") if _story_stage() == "defense" else "The Return Fare   [J]"
	if campaign.city_occupied:
		village_label.tooltip_text = "Village stores are sealed until you return."
	else:
		village_label.tooltip_text = ""
	var r: Dictionary = campaign.resources
	resource_label.text = "FOOD  %d    TIMBER  %d    FUNDS  £%d    ARMS  %d    CARTRIDGES  %d" % [r.get("food",0),r.get("timber",0),r.get("funds",0),r.get("arms",0),r.get("ammunition",0)]
	if campaign.city_occupied and story != null:
		var carried: Dictionary = story.get_state().camp_manifest.goods
		resource_label.text = "RIDGE CAMP     /     FOOD  %d     /     CARTRIDGES  %d     /     VILLAGE STORES SEALED" % [carried.get("food",0),carried.get("ammunition",0)]
	fps_label.text = ("Paused" if paused else "%d FPS" % Engine.get_frames_per_second())+"\nPrototype 0.6"
	village_label.text = "%s\n%d residents  ·  %d idle workers\n%d / 100 company  ·  %d buildings" % [Campaign.REGIONS[campaign.selected_region].get("name","Village"), campaign.population, campaign.available_workers() - campaign.employed_workers(), campaign.enlisted, campaign.buildings.size()]
	var officer_lines := PackedStringArray()
	for officer in campaign.officers:
		if officer.get("status") in ["fallen", "independent"]:
			officer_lines.append("%s   ·   Vacant\n%s   ·   %s" % [str(officer.role).capitalize(), officer.name, officer.status])
			continue
		officer_lines.append("%s\n%s · loyalty %d · health %d" % [officer.get("name","Officer"), str(officer.get("role","")).capitalize(), officer.get("loyalty",0), officer.get("health",100)])
	officer_label.text = "\n".join(officer_lines)
	var route_status := _route_readout()
	combat_label.text = "%s\nPatriots %d  ·  British %d\nArmy reserve: %d cartridges\n%s\nOrders in transit: %d" % ["DEFENSE UNDER WAY" if battle_active else "VILLAGE WATCH",battle.get_team_alive(0),battle.get_team_alive(1) if battle_active else 0,campaign.army_supplies.get("ammunition",0),route_status,pending_orders.size()]
	if campaign.city_occupied and not battle_active:
		combat_label.text = "RIDGE CAMP\n%d survivors  ·  village occupied\nArmy reserve inaccessible\nSupply wagon stranded\nJ  ·  Retreat ledger" % campaign.enlisted
	pause_button.text = "Resume simulation  [Space]" if paused else "Pause / plan orders  [Space]"
	if first_person and officer_index < battle.ammo.size():
		status_label.text = "OFFICER VIEW    WASD move · Shift run · Mouse aim · LMB fire · RMB aim · Tab command    |    Cartridges %d · Reload %.1fs · Health %.0f" % [battle.ammo[officer_index],battle.cooldowns[officer_index],battle.health[officer_index]]
	else:
		status_label.text = "WASD pan · Q/E orbit · Wheel zoom · Click a building for workers · Right click orders · Tab officer · Space pause · F5 save · F9 load    |    %s" % ("PAUSED" if paused else "SLOW MOTION" if time_scale < 1 else "REAL TIME")

func _run_smoke_test() -> void:
	await get_tree().process_frame
	_start_campaign(0)
	await get_tree().process_frame
	var before: Dictionary = campaign.snapshot()
	campaign.step(1.0)
	_start_battle()
	for i in range(120):
		battle.step(1.0 / 30.0)
	_update_battle_outcome()
	_order_move(campaign.town_center + Vector3(-10, 0, 35))
	_set_pov(true, 0)
	if not first_person:
		_fail_smoke("Officer possession failed")
		return
	_set_pov(false)
	focus = campaign.town_center
	var food_at_save: float = campaign.resources["food"]
	var orders_at_save := pending_orders.size()
	if not _save_game():
		_fail_smoke("Save operation failed")
		return
	campaign.resources["food"] = 0.0
	pending_orders.clear()
	if not _load_game():
		_fail_smoke("Load operation failed")
		return
	if not is_equal_approx(campaign.resources["food"], food_at_save) or pending_orders.size() != orders_at_save or campaign.selected_region != 0 or campaign.buildings.size() != before.get("buildings", []).size():
		_fail_smoke("Save/load failed to restore mutated resources, orders, region or buildings")
		return
	paused = true
	_notify("Playable systems check: economy, battle, orders, officer control, and save/load passed.", 20)
	_refresh_hud()
	if capture_mode in marks.KEYS or capture_mode in ["worksite","camp","camp-hud","ridge","ledger","petition","promise","bridge","defense","repairs","supper","story","withdraw","meal","occupied"]:
		if not _story_playthrough(capture_mode):
			_fail_smoke("Story failed at stage " + _story_stage() + " / " + event_text)
			return
		paused = true
		print("STORY_PASS ",capture_mode," / ",_story_stage())
	elif capture_mode in ["workbook","workers","company06"]:
		_start_campaign(0)
		campaign.step(10.0)
		life.tick(0.1,campaign)
		paused = true
		_refresh_hud()
		if capture_mode == "workbook":
			book.open(0)
			_refresh_hud()
			_update_camera(0)
		else:
			hud.hide()
			var rank := capture_mode == "company06"
			focus = campaign.town_center + (Vector3(-2,0,44) if rank else Vector3(-38,0,24))
			focus.y = landscape.height_at(focus.x,focus.z)
			camera.position = focus + (Vector3(3.1,1.9,-6.8) if rank else Vector3(-6.8,3.0,9))
			camera.look_at(focus+Vector3.UP*1.3)
		set_process(false)
		_update_soldiers()
		_update_wagon()
	elif capture_mode == "menu":
		_show_start()
	elif capture_mode == "company04":
		_start_campaign(0,true)
		_toggle_journal()
		_toggle_party()
	elif capture_mode == "company":
		_start_campaign(0)
		_toggle_party()
		_select_member(1)
		_commission()
		if campaign.enlisted != 17 or campaign.autonomous_forces.size() != 1 or not _save_game() or not _load_game():
			_fail_smoke("Commission and reload failed")
			return
		_toggle_party()
	elif capture_mode in ["village", "farm", "smithy", "house", "wagon"]:
		if not wagon_full or landscape.village_meshes.size() < 11:
			_fail_smoke("Alder Brook meshes missing")
			return
		_start_campaign(0)
		campaign.step(10)
		paused = true
		hud.hide()
		var offset: Vector3 = {"village":Vector3(-4, 0, 5), "farm":Vector3(-28, 0, 16), "smithy":Vector3(15, 0, -22), "house":Vector3(-7, 0, 20), "wagon":Vector3(22.59, 0, -16.27)}[capture_mode]
		focus = campaign.town_center + offset
		zoom = 70 if capture_mode == "village" else 14
		_update_camera(0.0)
		if capture_mode != "village":
			if capture_mode == "wagon":
				_update_wagon()
				focus = wagon.position+1.55*wagon.basis.z
			var distance := 7.0 if capture_mode == "wagon" else 17.0
			camera.position = focus + Vector3(0.44, 0.28, 0.85) * distance
			camera.look_at(focus + Vector3.UP * (1 if capture_mode == "wagon" else 2.5))
			set_process(false)
			_update_soldiers()
			_update_wagon()
	elif capture_mode == "officer":
		_set_pov(true, 0)
	await get_tree().process_frame
	await get_tree().process_frame
	if not capture_output.is_empty() and DisplayServer.get_name() != "headless":
		await get_tree().create_timer(1.3).timeout
		await RenderingServer.frame_post_draw
		var image := get_viewport().get_texture().get_image()
		var result := image.save_png(capture_output)
		print("CAPTURE_RESULT=", result)
	print("SMOKE_TEST_PASS: economy, battle setup, orders, officer view, save/load")
	get_tree().quit(0)

func _fail_smoke(message: String) -> void:
	push_error("SMOKE_TEST_FAIL: " + message)
	get_tree().quit(1)

func _story_stage() -> String:
	return story.get_state().stage_id if story != null else ""

func _answered(id: String) -> bool:
	return story.get_state().resolved_choices.has(id)

func _last_receipt() -> String:
	return story.get_state().last_receipt

func _objective() -> String:
	var state: Dictionary = story.get_state()
	var route: Dictionary = campaign.supply_routes[0]
	if recovery != null and recovery.get_state().hold_remaining > 0:
		return "Roofs first   ·   The crossing reopens in %ds" % ceili(recovery.get_state().hold_remaining)
	if state.stage_id in ["bread","muster","dispatch","crossing"] and not campaign.has_depot_crew():
		return "Wagon stopped   ·   Press V and fill both jobs at one depot"
	match state.stage_id:
		"bread": return "Add a staffed farm. Watch food rise." if _answered("flour_book") else "The mill key   ·   Hear the flour petition"
		"muster": return "Muster one recruit and keep both officers appointed." if _answered("forge_book") else "The unpaid hand   ·   Settle the shop account"
		"dispatch":
			if not _answered("return_fare"): return "His father’s name   ·   Decide the return fare"
			return "Watch the first delivery   ·   %d%% outbound   ·   %d food, %d cartridges" % [route.progress * 100,route.cargo.food,route.cargo.ammunition]
		"crossing":
			if not _answered("last_cart"): return "Two blue bundles   ·   Make room on the road"
			if state.hold_remaining > 0: return "The hired cart goes first   ·   %ds left" % ceili(state.hold_remaining)
			return "The families are through. Wait for the wagon   ·   %d%% home" % [(1.0-route.progress)*100]
		"defense":
			if battle_active: return "Keep a survivor within 25 m of the bridge for %ds   ·   Withdraw in journal" % maxi(0,ceili(75.0-battle.elapsed))
			return "Alder Brook Bridge   ·   Defend the crossing or withdraw"
		"repairs":
			if recovery != null: return _recovery_objective()
			return "The crossing holds   ·   %d lost   ·   Fund repairs" % casualty_count
		"departure": return "Save the final account with F5." if _answered("seven_places") else "Seven places at supper   ·   Divide the company or share a meal"
		"complete": return "The Return Fare   ·   Chapter complete   ·   Review the ledger"
	return ""

func _toggle_journal() -> void:
	book.close()
	if story == null: return
	if journal.visible:
		journal.hide()
		_refresh_hud()
		return
	if first_person: _set_pov(false)
	map_panel.hide()
	party_panel.hide()
	selected_building = ""
	journal.redraw()

func _story_tick(dt: float) -> void:
	var old: String = _story_stage()
	var had_shift: bool = recovery != null and not recovery.get_state().shift.is_empty()
	# Route authority stays with the recovery ledger until the shift or closure expires.
	story.tick(dt)
	if recovery != null:
		recovery.tick(dt)
		marks.update_barrier(self)
		if had_shift and recovery.get_state().shift.is_empty():
			_notify(recovery.get_state().last_receipt,12)
			if not first_person and not party_panel.visible and not map_panel.visible: journal.redraw()
	var current := _story_stage()
	if old != current:
		_notify(_objective(),14)
		if current in ["muster","dispatch","crossing", "defense"] and not first_person and not party_panel.visible and not map_panel.visible:
			journal.redraw()

func _answer(event_id: String, choice_id: String) -> void:
	if story == null or journal.event.get("id") != event_id: return
	if _recovery_active():
		_recovery_choice(choice_id)
		return
	var present: Array[String] = []
	for member in campaign.get_active_party(): present.append(member.id)
	var result: Dictionary = story.choose(event_id,choice_id,{"venue":journal.event.venue,"present_member_ids":present},journal.leader)
	if not result.ok:
		journal.notice.text = result.reason
		return
	if not result.handoff.is_empty():
		var force: Dictionary = campaign.autonomous_forces.back()
		for i in range(battle_member_ids.size()):
			if battle_member_ids[i] in force.member_ids:
				force.supplies.ammunition += battle.ammo[i]
		# Orders target the remaining personal company only. The new force has its own orders.
		_reset_parade()
		story.acknowledge_handoff(result.handoff.id)
	_notify(result.receipt,15)
	if event_id == "span_account": marks.rebuild(self)
	journal.redraw(result.receipt)

func _story_actions(panel) -> void:
	var state: Dictionary = story.get_state()
	if state.stage_id == "defense":
		if not battle_active: panel._button("Defend the bridge",525,614,338,_defense_action)
		else: panel._button("Resume defense",525,614,338,_toggle_journal)
		panel._button("Fall back to village",879,614,267,_withdraw)
		panel._button("Evacuate to ridge camp",1160,614,324,_evacuate)
	elif state.stage_id == "bread":
		panel._button("Place a farm   ·   35 timber, £20",525,614,380,_journal_farm)
	elif state.stage_id == "muster":
		panel._button("Muster a local   ·   £2",525,614,315,_journal_recruit.bind("local"))
		panel._button("Hire an outsider   ·   £12",860,614,315,_journal_recruit.bind("outside"))
		panel._text("Either recruit also requires 1 arm, 2 food and 6 cartridges.",526,677,944,17,MUTED)
	elif state.stage_id in ["dispatch","crossing"]:
		panel._button("Follow the wagon",525,614,315,_journal_wagon)
		panel._button("Priority   ·   " + campaign.supply_priority.capitalize() + "   ↻",860,614,315,_journal_priority)
	elif state.stage_id in ["departure","complete"] and not state.commission_force_id.is_empty():
		var letter: Dictionary = state.request_status.get(state.commission_force_id,{})
		if letter.is_empty():
			panel._button("Write to the general   ·   Ask for help on the home road",525,614,670,_send_letter)
		elif letter.status == "undeliverable":
			panel._text(letter.reason,526,615,965,19)
		elif letter.status == "pending":
			panel._text("Letter in transit. Return to the village for %ds, then open the journal." % ceili(letter.remaining),526,615,964,19)
		else:
			panel._text("%s   /   “%s”" % [str(letter.answer).capitalize(),letter.reply],526,610,965,19)
	panel._button("Save ledger    [F5]",525,714,302,_save_ledger)
	panel._button("Return to village",850,714,314,_toggle_journal)

func _save_ledger() -> void:
	var saved := _save_game()
	if journal.visible: journal.redraw("Ledger saved. F9 restores this account." if saved else "Save failed. Your ledger remains open.")

func _journal_farm() -> void:
	_toggle_journal()
	selected_building = "farm"
	_notify("Place a farm on open land. The village needs three free workers.",12)

func _journal_recruit(source: String) -> void:
	_recruit(source)
	story.refresh_progress()
	journal.redraw(event_text)

func _journal_priority() -> void:
	_toggle_route()
	journal.redraw(event_text)

func _journal_wagon() -> void:
	_toggle_journal()
	_update_wagon()
	focus = wagon.position
	zoom = 43.0
	paused = false

func _send_letter() -> void:
	var result: Dictionary = story.request_general(story.get_state().commission_force_id)
	if not result.ok:
		journal.notice.text = result.reason
		return
	_toggle_journal()
	paused = false
	_notify("Letter sent. Read the general’s reply in the journal [J] in five seconds.",12)

func _defense_action() -> void:
	if story == null:
		_start_battle()
		return
	if _story_stage() != "defense" or battle_active:
		if not journal.visible: _toggle_journal()
		return
	journal.hide()
	_start_battle()

func _bridge() -> Vector3:
	var route: Dictionary = campaign.supply_routes[0]
	return _vec3(route.from_position).lerp(_vec3(route.to_position),0.67)

func _deploy_crossing() -> void:
	# Deploy on the two approaches in the same terrain, preserving the roster and all equipment.
	var center := _bridge()
	var along := Vector3(43,0,-30).normalized()
	var side := Vector3(-along.z,0,along.x)
	var slots := battle_member_ids.size()
	for i in range(battle.positions.size()):
		var idx := i % slots
		var enemy: bool = battle.teams[i] == 1
		var row := float(idx / 10) * 1.8
		var p := center + along * ((61 + row) if enemy else (-8 - row)) + side * ((idx % 10) - 4.5) * 1.3
		battle.positions[i] = p
		battle.targets[i] = p - along * 48 if enemy else p
	pending_orders.clear()
	battle.rebuild_caches()
	focus = center + along * 10
	zoom = 54
	_notify("Hold the crossing for 75 seconds. Keep someone within 25 metres, or withdraw through the journal.",15)

func _holds_crossing() -> bool:
	for i in range(battle_member_ids.size()):
		if battle.health[i] > 0 and battle.positions[i].distance_to(_bridge()) <= 25: return true
	return false

func _withdraw() -> void:
	_finish_crossing(false)

func _evacuate() -> void:
	_finish_crossing(false,true)

func _finish_crossing(held: bool, evacuate := false) -> void:
	if first_person: _set_pov(false)
	var lost: bool = campaign.enlisted == 0 or evacuate
	var escaped := []
	for member in campaign.get_active_party(): escaped.append(member.id)
	var loadout := {}
	if lost and escaped.size() > 0:
		loadout = {"food":minf(campaign.army_supplies.food,escaped.size()*1.0),"ammunition":minf(campaign.army_supplies.ammunition,escaped.size()*2.0)}
	var result: Dictionary = story.record_encounter("patriots" if held else "british","british" if lost else "patriots",{"member_ids":escaped,"goods":loadout,"location":Campaign.vector_to_array(campaign.town_center + Vector3(-86,0,45))})
	if not result.ok:
		_notify(result.reason)
		return
	battle_active = false
	pending_orders.clear()
	if not held:
		recovery = Recovery.new()
		journal.recovery_cover = true
		var initialized: Dictionary = recovery.begin(campaign,story,recovery_pack)
		if not initialized.ok:
			push_error(initialized.reason)
			return
		_refresh_camp()
		if campaign.enlisted:
			# Fall back as a company, keeping the exact surviving roster, injuries and carried supplies.
			var destination := _refuge()
			_form_survivors(destination)
			focus = destination
			zoom = 36
		battle.issue_move(1,_bridge() + Vector3(14,0,-10))
		for i in range(battle_member_ids.size(),battle.positions.size()):
			battle.positions[i] = battle.targets[i]
		battle.rebuild_caches()
	_notify(_objective(),16)
	journal.redraw(_objective())



# Deterministic story playthrough for source tests and the actual Windows release.
func _inspect_work(id: String, account := false) -> bool:
	if not _save_game() or not _load_game() or marks.choice != id: return false
	if not journal.visible: _toggle_journal()
	journal.review_repairs()
	if not journal.has_node("RepairView"): return false
	if not account:
		journal._survey()
		paused = true
		_update_soldiers()
		_update_wagon()
		_refresh_hud()
	return true

func _story_playthrough(mode: String) -> bool:
	_start_campaign(0,true)
	if story == null or not journal.visible or journal.faces.size() != 24: return false
	if mode == "petition": return journal.event.id == "flour_book"
	_answer("flour_book","sealed_tally")
	if campaign.find_party_member("patriot_00005").loyalty != 61: return false
	_journal_farm()
	_place_building(campaign.town_center + Vector3(-32,0,54))
	_story_tick(2.0)
	if _story_stage() != "muster": return false
	if not journal.visible: _toggle_journal()
	_answer("forge_book",journal.event.choices[0].id)
	_journal_recruit("local")
	if _story_stage() != "dispatch" or campaign.enlisted != 25: return false
	if mode == "promise": return true
	_answer("return_fare",journal.event.choices[0].id)
	_journal_wagon()
	_story_tick(10)
	if campaign.supply_routes[0].cargo.food <= 0 or not _save_game() or not _load_game(): return false
	if mode == "bridge":
		_story_tick(6)
		paused = true
		_update_wagon()
		focus = _bridge()
		focus.y = landscape.height_at(focus.x,focus.z)
		camera.position = focus + Vector3(3.5,6,12)
		camera.look_at(focus + Vector3.UP * 0.75)
		hud.hide()
		set_process(false)
		return true
	_story_tick(13)
	if _story_stage() != "crossing" or not journal.visible: return false
	_answer("last_cart",journal.event.choices[0].id)
	_toggle_journal()
	_story_tick(5)
	if not _save_game() or not _load_game() or not is_equal_approx(story.get_state().hold_remaining,7.0): return false
	_story_tick(31)
	if _story_stage() != "defense" or not journal.visible: return false
	_defense_action()
	if not battle_active: return false
	if mode == "defense":
		paused = true
		_refresh_hud()
		return true
	if mode in ["mend_roofs_first","reopen_the_span"]:
		_evacuate()
		journal._open_retreat_book()
		for pick in [0,0,0,1]:
			if journal.event.is_empty(): return false
			_answer(journal.event.id,journal.event.choices[pick].id)
		_attempt_return()
		for frame in range(400):
			_process(0.1)
			if not reclaiming: break
		if recovery.get_state().phase_id != "return_home": return false
		_answer(journal.event.id,journal.event.choices[0].id)
		_answer("quiet_shavings",mode)
		return _inspect_work(mode)
	if mode in ["camp","camp-hud","ridge","ledger"]:
		_evacuate()
		if not campaign.city_occupied or recovery == null: return false
		if mode == "ledger": journal._open_retreat_book()
		if mode in ["camp","camp-hud"]:
			_toggle_journal()
			if mode == "camp": hud.hide()
			_update_soldiers()
			_update_wagon()
			focus = _refuge()
			focus.y = landscape.height_at(focus.x,focus.z)
			camera.position = focus + Vector3(8,10,18)
			camera.look_at(focus + Vector3(0,1,-3))
			set_process(false)
		return true
	if mode == "withdraw":
		_withdraw()
		return _save_game() and _load_game() and story.get_state().encounter_outcome == "withdrawn" and not campaign.supply_routes[0].intact
	if mode == "occupied":
		for i in range(battle_member_ids.size()): battle.damage_soldier(i,100)
		_update_battle_outcome()
		return _save_game() and _load_game() and campaign.city_occupied and story.get_state().encounter_outcome == "occupied"
	if not _save_game() or not _load_game() or not battle_active: return false
	for i in range(760):
		story.tick(0.1)
		battle.step(0.1)
		_update_battle_outcome()
		if not battle_active: break
	if _story_stage() != "repairs" or story.get_state().encounter_outcome != "held": return false
	if mode == "repairs": return true
	if mode in ["fresh_boards","salvage_crew","worksite"]:
		var repair := "fresh_boards" if mode == "worksite" else mode
		_answer("span_account",repair)
		return _inspect_work(repair,mode == "worksite")
	_answer("span_account",journal.event.choices[1].id)
	if _story_stage() != "departure": return false
	if mode == "supper": return true
	if mode == "meal":
		_answer("seven_places","common_table")
		return _save_game() and _load_game() and _story_stage() == "complete" and campaign.autonomous_forces.is_empty()
	var before: int = campaign.enlisted
	var chosen: String = journal.leader
	var expected: Array = story.commander_preview(chosen).member_ids
	_answer("seven_places","separate_roll")
	if campaign.enlisted != before - 7 or campaign.autonomous_forces[0].member_ids != expected: return false
	_send_letter()
	_story_tick(2)
	if not _save_game() or not _load_game() or _story_stage() != "complete": return false
	_story_tick(4)
	if not _save_game() or not _load_game(): return false
	_toggle_journal()
	return story.get_state().request_status.values()[0].status == "answered" and story.pending_handoffs().is_empty()

func _retreat_active() -> bool:
	return recovery != null and not recovery.get_state().recovered_sites

func _recovery_active() -> bool:
	return recovery != null and recovery.get_state().phase_id != "complete"

func _refuge() -> Vector3:
	return _vec3(story.get_state().camp_manifest.location) if campaign.city_occupied else campaign.town_center + Vector3(0,0,40)

func _refresh_camp() -> void:
	landscape.show_refuge(_refuge() if campaign.city_occupied else Vector3.ZERO, campaign.city_occupied)

func _form_survivors(point: Vector3) -> void:
	var rank := 0
	for i in range(battle_member_ids.size()):
		if battle.health[i] <= 0: continue
		var p := point + Vector3((rank % 8 - 3.5) * 1.25,0,(rank / 8) * 1.5)
		battle.positions[i] = p
		battle.targets[i] = p
		rank += 1
	battle.rebuild_caches()

func _at_span() -> bool:
	for i in range(battle_member_ids.size()):
		if battle.health[i] > 0 and battle.positions[i].distance_to(_bridge()) <= 7: return true
	return false

func _attempt_return() -> void:
	if not _retreat_active() or recovery.get_state().phase_id != "retake" or campaign.enlisted == 0: return
	journal.hide()
	paused = false
	battle_active = true
	reclaiming = true
	return_clock = 0.0
	# Redeploy the survivors on the approach. Existing opposing losses also carry over.
	_form_survivors(_bridge()+Vector3(-19,0,13))
	pending_orders.clear()
	_order_move(_bridge())
	focus = _bridge()
	zoom = 42
	_notify("Hold a living member on the crossing for twelve consecutive seconds. Press J to fall back.",14)

func _check_recapture() -> void:
	if campaign.enlisted == 0:
		_stop_return()
	elif return_clock >= 12.0:
		if not recovery.recover_sites():
			_notify("The recovery ledger rejected control of the crossing.")
			return
		_stop_return()

func _stop_return() -> void:
	if first_person: _set_pov(false)
	battle_active = false
	reclaiming = false
	return_clock = 0
	pending_orders.clear()
	if _retreat_active() and campaign.enlisted > 0:
		_form_survivors(_refuge())
		focus = _refuge()
	else:
		for i in range(battle_member_ids.size()): battle.targets[i] = battle.positions[i]
	_refresh_camp()
	_refresh_hud()
	journal.redraw(_objective())

func _recovery_objective() -> String:
	if campaign.enlisted == 0: return "No survivors remain. Load an earlier ledger with F9 or begin a new campaign."
	var state: Dictionary = recovery.get_state()
	if reclaiming: return "Hold the bridge within 7 metres   ·   %.1f / 12s    ·    J to fall back" % return_clock
	if not state.shift.is_empty(): return "Camp shift underway   ·   %ds left" % ceili(state.shift.remaining)
	match state.phase_id:
		"withdrawal": return "After the Crossing   ·   Settle the retreat accounts"
		"winter_camp": return "The ridge camp   ·   Choose how to use the carried stores"
		"retake": return "Return to Alder Brook   ·   Regain the crossing"
		"return_home": return "Alder Brook is yours again   ·   Settle the village accounts"
	return "Road repairs complete"

func _recovery_event() -> Dictionary:
	if not _recovery_active() or campaign.enlisted == 0: return {}
	var state: Dictionary = recovery.get_state()
	if state.event_id.is_empty() or not state.shift.is_empty(): return {}
	for item in recovery_pack.dilemmas:
		if item.id != state.event_id: continue
		var ids: Array[String] = []
		for member in campaign.get_active_party(): ids.append(member.id)
		recovery.set_context(item.venue,ids)
		var display: Dictionary = recovery.current_event()
		if not display.ok: return {}
		display.speaker = display.speaker_id
		return display
	return {}

func _recovery_choice(choice_id: String) -> void:
	if _recovery_event().is_empty(): return
	var result: Dictionary = recovery.choose(choice_id)
	if not result.ok:
		journal.notice.text = result.reason
		return
	var receipt: String = recovery.get_state().last_receipt
	if choice_id in ["mend_roofs_first","reopen_the_span"]: marks.rebuild(self)
	_refresh_hud()
	journal.redraw(receipt)
	_notify(receipt,12)

func _begin_shift() -> void:
	var result: Dictionary = recovery.start_shift()
	if not result.ok:
		journal.notice.text = result.reason
		return
	journal.hide()
	paused = false
	focus = _refuge()
	zoom = 33
	_notify("The selected hands will be unavailable for 90 seconds. The village stores remain sealed.",12)
