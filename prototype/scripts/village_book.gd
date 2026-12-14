extends Control
## A live inspector. Adjusting a workplace affects the same tick as the village ledger.

const PARCHMENT := Color("efe2bf")
const HONEY := Color("eabf72")
const MOSS := Color("add4ac")
const ASH := Color("b6c4be")
const RED := Color("ffa095")
const TERMS := {"food":"food", "timber":"timber", "funds":"funds", "arms":"arms", "ammunition":"cartridges"}
const TITLES := {"farm":"The grain fields", "lumber":"The timber yard", "workshop":"The smithy", "house":"A household", "depot":"The supply depot"}
var game
var index := 0
var heading: Label
var tally: Label
var report: Label
var village: Label
var summary: Label
var seats: Label
var lost: Label
var remove: Button
var assign: Button
var restore_all: Button
var ring: MeshInstance3D
var _left: Control
var _zoom := 83.0
var _focus := Vector3.ZERO
var _orbit := 0.0

func setup(host, parent: Control, panel: Control) -> void:
	game = host
	_left = panel
	parent.add_child(self)
	position = Vector2(18,112)
	size = Vector2(338,633)
	var sheet := ColorRect.new()
	sheet.size = size
	sheet.color = Color(0.053,0.109,0.115,0.976)
	add_child(sheet)
	_strip(0,3,HONEY)
	_text("VILLAGE    /    WORK BOOK",21,21,13,HONEY,282)
	_key("×",285,11,40,close)
	heading = _text("",20,62,25,PARCHMENT)
	tally = _text("",21,105,15,ASH)
	_strip(139,1,Color("4e6660"))
	_text("HANDS AT WORK",21,157,13,HONEY)
	seats = _text("",21,178,24,PARCHMENT)
	remove = _key("−   1",21,222,84,_adjust.bind(-1))
	assign = _key("+   1",113,222,84,_adjust.bind(1))
	restore_all = _key("Fill posts",205,222,111,_adjust.bind(100))
	lost = _text("",21,279,15,ASH)
	_strip(332,1,Color("4e6660"))
	summary = _text("",21,349,13,HONEY)
	report = _text("",21,378,16,MOSS)
	village = _text("",21,467,15,ASH)
	_strip(549,1,Color("4e6660"))
	_key("‹   Previous",21,570,144,_cycle.bind(-1))
	_key("Next   ›",174,570,142,_cycle.bind(1))
	ring = MeshInstance3D.new()
	var m := TorusMesh.new()
	m.inner_radius = 5.65
	m.outer_radius = 5.79
	m.rings = 72
	m.ring_segments = 6
	ring.mesh = m
	ring.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var mat := StandardMaterial3D.new()
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color = HONEY
	ring.material_override = mat
	game.add_child(ring)
	ring.hide()
	hide()

func _strip(y: int, h: int, color: Color) -> void:
	var strip := ColorRect.new()
	strip.position.y = y
	strip.size = Vector2(size.x,h)
	strip.color = color
	add_child(strip)

func _text(value: String, x: int, y: int, px: int, color: Color, width := 294) -> Label:
	var item: Label = game._label(value,px,color)
	item.position = Vector2(x,y)
	item.size.x = width
	item.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	add_child(item)
	return item

func _key(value: String, x: int,y: int,width: int,callback: Callable) -> Button:
	var button: Button = game._button(value,callback)
	button.position = Vector2(x,y)
	button.size = Vector2(width,42)
	button.alignment = HORIZONTAL_ALIGNMENT_CENTER
	button.add_theme_color_override("font_disabled_color",Color("68837e"))
	add_child(button)
	return button

func toggle() -> void:
	if visible: close()
	else: open(index)

func open(i: int) -> void:
	if game.first_person or game.journal.visible or game.map_panel.visible or game.party_panel.visible: return
	if game.campaign.city_occupied:
		game._notify("The village is occupied. Press J to open the retreat ledger.")
		return
	if game.campaign.buildings.is_empty(): return
	if not visible:
		_zoom = game.zoom
		_focus = game.focus
		_orbit = game.orbit
	game.selected_building = ""
	index = posmod(i,game.campaign.buildings.size())
	game.focus = game._vec3(game.campaign.buildings[index].position)
	game.zoom = 16.5
	game.orbit = 0.0
	_left.hide()
	ring.position = game.focus
	ring.position.y = game.landscape.height_at(game.focus.x,game.focus.z) + 0.19
	ring.show()
	show()
	refresh()
	game._update_camera(0)

func close(put_back := true) -> void:
	if not visible: return
	if put_back:
		game.focus = _focus
		game.zoom = _zoom
		game.orbit = _orbit
	_left.visible = not game.first_person
	ring.hide()
	hide()

func _cycle(delta: int) -> void:
	open(index+delta)

func _adjust(delta: int) -> void:
	if not visible or index >= game.campaign.buildings.size(): return
	var campaign = game.campaign
	var site: Dictionary = campaign.buildings[index]
	var capacity := int(campaign.BUILDING_TYPES[site.kind].workers)
	var n := clampi(campaign.staffing_target(index)+delta,0,capacity)
	if not campaign.set_staffing(index,n): return
	if game.story != null: game.story.refresh_progress()
	game.life.tick(0.0,campaign)
	game._refresh_hud()
	refresh()

func refresh() -> void:
	if not visible: return
	var c = game.campaign
	if c.city_occupied or index >= c.buildings.size() or game.first_person:
		close(false)
		return
	var site: Dictionary = c.buildings[index]
	var wanted: int = c.staffing_target(index)
	var capacity := int(c.BUILDING_TYPES[site.kind].workers)
	var workers := int(site.workers)
	var idle: int = c.available_workers() - c.employed_workers()
	var missing := wanted - workers
	heading.text = TITLES[site.kind]
	tally.text = "Property  %02d / %02d     ·     %d idle hands" % [index+1,c.buildings.size(),idle]
	seats.text = "%d of %d   ·   target %d" % [workers,capacity,wanted] if capacity else "Residential"
	remove.disabled = wanted <= 0
	assign.disabled = wanted >= capacity
	restore_all.disabled = wanted >= capacity
	lost.text = "Fully staffed. Release a worker with − 1."
	lost.add_theme_color_override("font_color",ASH)
	if missing > 0:
		lost.text = "%d posts vacant. Release hands at an earlier site or build a house." % missing
		lost.add_theme_color_override("font_color",RED)
	elif capacity == 0:
		lost.text = "Households add civilian workers when a new home is built."
	elif wanted < capacity:
		lost.text = "Posts left open here free workers for the rest of the village."
	summary.text = "OUTPUT AT CURRENT PACE    /    MIN"
	var pieces := PackedStringArray()
	var rates: Dictionary = c.site_flow(index)
	for key in rates:
		pieces.append("%+.2f %s" % [float(rates[key])*60.0,TERMS[key]])
	report.text = "    ".join(pieces)
	if site.kind == "depot":
		summary.text = "WAGON SERVICE"
		report.text = ("Crew ready" if workers == 2 else "Needs two hands") + "\n" + game._route_readout()
		if not c.supply_routes.is_empty():
			var route: Dictionary = c.supply_routes[0]
			report.text += "\nCargo   %d food  ·  %d cartridges" % [route.cargo.food,route.cargo.ammunition]
	elif site.kind == "house":
		summary.text = "SETTLEMENT"
		report.text = "A new house adds four residents. Building costs 30 timber, £15 and 12 food."
	village.text = "%d civilians   ·   %d at work\nPress V to return to the village." % [c.available_workers(),c.employed_workers()]
