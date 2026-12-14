extends ColorRect
## Presentation only. Campaign and ReturnFare validate and commit every choice.
const GOLD := Color("d8b26c")
const LIGHT := Color("f3ebd5")
const DIM := Color("afc2c4")
const SEA := Color("10242d")

var game
var pack: Dictionary
var faces := {}

var leader := ""
var notice: Label
var stage_id := ""
var event: Dictionary
var actions: Control

func setup(owner_game, story: Dictionary) -> void:
	game = owner_game
	pack = story
	color = Color("0a171e")
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hide()
	for name_json in ["cast.json","cast2.json"]:
		var records: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://data/" + name_json))
		var path := "res://data/" + str(records.portrait_sheet.file)
		if not ResourceLoader.exists(path): continue
		var sheet: Texture2D = load(path)
		for person in records.cast:
			var face := AtlasTexture.new()
			face.atlas = sheet
			face.region = Rect2(person.column * 288, person.row * 288, 288, 288)
			face.filter_clip = true
			faces[person.id] = face

func portrait(id: String, side: float) -> TextureRect:
	var image := TextureRect.new()
	image.texture = faces.get(id)
	image.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	image.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	image.custom_minimum_size = Vector2.ONE * side
	image.mouse_filter = Control.MOUSE_FILTER_IGNORE
	return image

func _text(value: String, x: float, y: float, width: float, pixels := 18, ink := LIGHT) -> Label:
	var label: Label = game._label(value, pixels, ink)
	label.position = Vector2(x,y)
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	add_child(label)
	label.size = Vector2(width,0)
	return label

func _rule(x: float, y: float, width: float, height := 1.0, ink := Color("3d5257")) -> void:
	var line := ColorRect.new()
	line.position = Vector2(x,y)
	line.size = Vector2(width,height)
	line.color = ink
	line.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(line)

func _button(title: String, x: float, y: float, width: float, action: Callable) -> Button:
	var btn: Button = game._button(title, action)
	btn.position = Vector2(x,y)
	btn.size = Vector2(width,45)
	btn.add_theme_font_size_override("font_size",17)
	add_child(btn)
	return btn

func _choice(choice: Dictionary, number: int) -> void:
	var y := 318.0 + number * 182
	_rule(526, y, 995, 166, SEA)
	_rule(526, y, 4, 166, GOLD)
	var btn := _button(("A     " if number == 0 else "B     ") + str(choice.label), 548, y+12, 951, game._answer.bind(event.id, choice.id))
	btn.add_theme_color_override("font_color", GOLD)
	var deltas := PackedStringArray()
	var costs := PackedStringArray()
	for key in choice.cost:
		costs.append("£%d" % choice.cost[key] if key == "funds" else "%d %s" % [choice.cost[key], key])
	for reaction in choice.loyalty:
		var person: Dictionary = game.campaign.find_party_member(reaction.target)
		if person.get("status") != "active": continue
		var change := clampi(int(person.loyalty) + int(reaction.delta),0,100) - int(person.loyalty)
		deltas.append("%s %+d" % [person.name, change])
	var store: Dictionary = game.campaign.resources if choice.store == "village" else game.campaign.army_supplies
	var shortfalls := PackedStringArray()
	for key in choice.cost:
		if int(store[key]) < choice.cost[key]: shortfalls.append(str(key))
	if not shortfalls.is_empty():
		btn.disabled = true
		costs.append("short of " + ", ".join(shortfalls))
	var shift := clampi(int(game.campaign.community_support) + int(choice.support),0,100) - int(game.campaign.community_support)
	var cost := "%s pays %s      /      Support %+d" % ["Village" if choice.store == "village" else "Company", " + ".join(costs), shift]
	if choice.hold_seconds > 0: cost += "      /      Wagon waits %ds" % choice.hold_seconds
	if choice.effect == "commission": cost += "      /      7 leave your command"
	_text(cost, 560, y+68, 935, 18)
	_text("Loyalty     " + "    ·    ".join(deltas),560,y+104,935,16,DIM)

func _draw_speaker(id: String, quotation: String) -> void:
	var person: Dictionary = game.campaign.find_party_member(id)
	if person.get("status") != "active":
		_text("ALDER BROOK",95,235,335,17,GOLD)
		_text("West of Boston",95,278,330,32)
		_text("May 1775\n\nThe account stands even when its speaker cannot attend.",95,358,330,20,DIM)
		return
	if id in faces:
		_rule(99, 170, 296, 296, GOLD)
		var face := portrait(id,288)
		face.position = Vector2(103,174)
		add_child(face)
	_text(person.name,99,486,364,29)
	_text("%s    ·    %s    ·    Loyalty %d" % [str(person.trade).capitalize(),str(person.trait).capitalize(),person.loyalty],100,535,360,16,GOLD)
	_text("“" + quotation + "”",99,580,345,20)

func redraw(message := "") -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	show()
	var campaign = game.campaign
	stage_id = game._story_stage()
	var index := 0
	for item in pack.mission.stages:
		if item.id == stage_id: break
		index += 1
	event = {}
	for item in pack.events:
		if item.stage == stage_id and not game._answered(item.id) and game.story.get_state().bridge_owner == "patriots":
			event = item
			break
	_text("THE RETURN FARE     /     ALDER BROOK     ·     MAY 1775",78,45,660,18,GOLD)
	_text("£%d     /     %d food     /     %d timber     /     %d support" % [campaign.resources.funds,campaign.resources.food,campaign.resources.timber,campaign.community_support],760,45,545,18)
	_button("Close   [J / Esc]",1340,35,180,game._toggle_journal)
	for i in range(7): _rule(80 + i * 207,106,197,4,GOLD if i <= index else Color("36494f"))
	_rule(475,156,1,603)
	if not event.is_empty():
		_draw_speaker(event.speaker,event.line)
		_text("%02d     /     %s" % [index+1,str(event.venue).to_upper()],525,142,580,15,GOLD)
		_text(event.title,524,168,995,37)
		_text(event.situation,526,225,984,18)
		_choice(event.choices[0],0)
		_choice(event.choices[1],1)
		if stage_id == "departure": _draw_leader()
		else: _text(game._objective(),528,698,985,17,DIM)
	else:
		_draw_summary(index)
	_rule(80,787,1440)
	notice = _text(message if not message.is_empty() else "The clock pauses here. Choose once, or return to the village and decide later.",80,810,1420,18,GOLD)

func _draw_leader() -> void:
	var eligible := []
	for member in game.campaign.get_active_party():
		if member.loyalty >= 60: eligible.append(member.id)
	if eligible.is_empty() or game.campaign.enlisted < 7:
		leader = ""
		_text("A commission needs a leader with 60 loyalty and six other living companions.",526,706,990,17,DIM)
		return
	if leader not in eligible: leader = eligible[0]
	var candidate: Dictionary = game.campaign.find_party_member(leader)
	_button("‹",526,697,45,_cycle.bind(eligible,-1))
	_text(candidate.name,588,707,257,19,GOLD)
	_button("›",805,697,45,_cycle.bind(eligible,1))
	var names := PackedStringArray()
	var preview: Dictionary = game.story.commander_preview(leader)
	if not preview.ok:
		_text(preview.reason,871,690,645,16,DIM)
		return
	for id in preview.member_ids:
		if id == leader: continue
		var member: Dictionary = game.campaign.find_party_member(id)
		names.append(member.name + (" (" + member.role + ")" if member.role != "companion" else ""))
	_text("With " + ", ".join(names),871,690,645,16,DIM)
	if not preview.vacated_offices.is_empty(): _text("Vacant office   ·   " + ", ".join(preview.vacated_offices),527,749,910,15,GOLD)

func _cycle(eligible: Array, direction: int) -> void:
	leader = eligible[posmod(eligible.find(leader) + direction,eligible.size())]
	redraw()

func _draw_summary(index: int) -> void:
	var campaign = game.campaign
	var stage: Dictionary = pack.mission.stages[mini(index,6)]
	var title: String = stage.title if index < 7 else "The final account"
	var guide: String = game._objective()
	if stage_id == "defense" and not game.battle_active:
		guide = "The families have arrived. Keep at least one survivor within 25 metres of the crossing at the end of 75 seconds, or withdraw to save the company."
	if game.story.get_state().encounter_outcome in ["occupied","withdrawn"]: title = "The village falls" if campaign.city_occupied else "The company falls back"
	var focus_id := "patriot_00001"
	var line := "Father, I gave him my word. I thought you’d be glad I gave him mine."
	if stage_id == "defense":
		focus_id = "patriot_00002"
		line = "Caleb need only shake his head. I gave him that much."
	if stage_id in ["complete","departure"] and not campaign.autonomous_forces.is_empty():
		var commander: Dictionary = campaign.find_party_member(campaign.autonomous_forces[0].commander_id)
		if commander.id in faces:
			_rule(99,170,296,296,GOLD)
			var face := portrait(commander.id,288)
			face.position = Vector2(103,174)
			add_child(face)
		_text(commander.name,99,486,364,29)
		_text("Independent general",99,535,352,17,GOLD)
		_text("%d people    ·    %s" % [campaign.autonomous_forces[0].strength,campaign.autonomous_forces[0].stance],99,589,350,18,DIM)
	else: _draw_speaker(focus_id,line)
	_text("CAMPAIGN RECORD    /    %d OF 7" % mini(7,index+1),525,144,580,15,GOLD)
	_text(title,524,175,995,37)
	_text(guide,526,245,980,21)
	_rule(526,340,990)
	var route: Dictionary = campaign.supply_routes[0]
	_text("COMPANY    /    %d people    ·    %d food    ·    %d reserve cartridges" % [campaign.enlisted,campaign.army_supplies.food,campaign.army_supplies.ammunition],526,363,980,19)
	_text("WAGON    /    %s    ·    %d food    ·    %d cartridges" % [str(route.status).capitalize(),route.cargo.food,route.cargo.ammunition],526,403,980,19)
	_text("VILLAGE    /    %d residents    ·    %d civilians    ·    %d staffed jobs" % [campaign.population,campaign.available_workers(),campaign.employed_workers()],526,443,980,19)
	_text(game._last_receipt(),526,505,983,20,GOLD)
	game._story_actions(self)


