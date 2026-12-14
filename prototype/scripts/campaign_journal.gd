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
var recovery_cover := false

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

func _resource_name(key: String) -> String:
	return "cartridges" if key == "ammunition" else key

func _choice(choice: Dictionary, number: int) -> void:
	var y := 318.0 + number * 182
	_rule(526, y, 995, 166, SEA)
	_rule(526, y, 4, 166, GOLD)
	var btn := _button(("A     " if number == 0 else "B     ") + str(choice.label), 548, y+12, 951, game._answer.bind(event.id, choice.id))
	btn.add_theme_color_override("font_color", GOLD)
	var deltas := PackedStringArray()
	var costs := PackedStringArray()
	for key in choice.cost:
		costs.append("£%d" % choice.cost[key] if key == "funds" else "%d %s" % [choice.cost[key], _resource_name(key)])
	for reaction in choice.loyalty:
		var person: Dictionary = game.campaign.find_party_member(reaction.target)
		if person.get("status") != "active": continue
		var change := clampi(int(person.loyalty) + int(reaction.delta),0,100) - int(person.loyalty)
		deltas.append("%s %+d" % [person.name, change])
	var store: Dictionary = game.campaign.resources if choice.store == "village" else game.campaign.army_supplies
	if game.campaign.city_occupied: store = game.story.get_state().camp_manifest.goods
	var shortfalls := PackedStringArray()
	for key in choice.cost:
		if int(store.get(key,0)) < choice.cost[key]: shortfalls.append(_resource_name(key))
	if not shortfalls.is_empty():
		btn.disabled = true
		costs.append("short of " + ", ".join(shortfalls))
	var shift := clampi(int(game.campaign.community_support) + int(choice.support),0,100) - int(game.campaign.community_support)
	var cost := "%s pays %s      /      Support %+d" % ["Village" if choice.store == "village" else ("Camp" if game.campaign.city_occupied else "Company"), " + ".join(costs), shift]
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
	if game._recovery_active():
		if recovery_cover and game.campaign.enlisted > 0:
			_draw_refuge_cover()
			return
		_redraw_recovery(message)
		return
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
	var repaired: bool = not game.marks.choice.is_empty()
	notice = _text(message if not message.is_empty() else "The clock pauses here. Choose once, or return to the village and decide later.",80,810,1140 if repaired else 1420,18,GOLD)
	if repaired:
		var review := _button("Inspect the repairs    →",1254,798,262,review_repairs)
		review.add_theme_color_override("font_color",GOLD)

func review_repairs() -> void:
	var i: int = game.marks.KEYS.find(game.marks.choice)
	if i < 0: return
	for child in get_children():
		remove_child(child)
		child.queue_free()
	event = {}
	_text("ALDER BROOK     /     THE WORKS ACCOUNT",79,46,875,17,GOLD)
	_button("Back to the journal",1272,34,244,redraw)
	_rule(78,110,1440)
	var painting := AtlasTexture.new()
	painting.atlas = load("res://data/mending.jpg")
	painting.region = Rect2(672*(i%2)+2,378*floori(i/2.0)+2,668,374)
	painting.filter_clip = true
	var illustration := TextureRect.new()
	illustration.name = "RepairView"
	illustration.texture = painting
	illustration.position = Vector2(78,178)
	illustration.size = Vector2(934,523)
	illustration.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	add_child(illustration)
	_text("ACCOUNT SETTLED",1060,201,455,16,GOLD)
	_text(game.marks.TITLES[i],1058,238,466,34)
	_text(game.marks.NOTES[i],1060,333,437,21,DIM)
	var mission: Dictionary = game.story.get_state()
	var entry: Dictionary = mission.resolved_choices.get("span_account",{})
	if game.recovery != null:
		entry = game.recovery.get_state().resolved_choices.get("quiet_shavings",{})
	var cost: Dictionary = entry.get("cost",{})
	_text("Timber   %d      /      Wages   £%d" % [cost.get("timber",0),cost.get("funds",0)],1060,546,441,20,GOLD)
	_button("See the work in the village    →",1060,647,445,_survey)
	_rule(78,770,1440)
	notice = _text("The work is paid for. Inspecting it leaves the ledger unchanged.",78,800,1272,17,DIM)

func _survey() -> void:
	game._toggle_journal()
	game.focus = game.marks.viewpoint
	game.zoom = 13.3 if game.marks.choice == "mend_roofs_first" else 11.0
	game.orbit = 0.13 if game.marks.choice == "mend_roofs_first" else -0.4
	var title: String = game.marks.TITLES[game.marks.KEYS.find(game.marks.choice)]
	game._notify(title+"   /   "+game._route_readout()+"    ·    Q / E turn    ·    J journal",12)
	game._update_camera(0)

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



func _redraw_recovery(message: String) -> void:
	var campaign = game.campaign
	var progress: Dictionary = game.recovery.get_state()
	var mission: Dictionary = game.story.get_state()
	var occupied: bool = campaign.city_occupied
	var stores: Dictionary = mission.camp_manifest.goods if occupied else campaign.army_supplies
	var phases := ["withdrawal","winter_camp","retake","return_home"]
	if progress.entry_outcome == "withdrawn": phases.erase("winter_camp")
	var step := phases.find(progress.phase_id)
	var heading := "RIDGE CAMP" if occupied else "ALDER BROOK"
	_text("AFTER THE CROSSING    /    " + heading,78,45,560,18,GOLD)
	var account := "%d food    /    %d cartridges" % [stores.get("food",0),stores.get("ammunition",0)]
	if progress.phase_id == "return_home":
		account = "£%d    /    %d food    /    %d timber" % [campaign.resources.funds,campaign.resources.food,campaign.resources.timber]
	_text("%s    /    %d support" % [account,campaign.community_support],725,45,595,18)
	_button("Close   [J / Esc]",1340,35,180,game._toggle_journal)
	var width := 1440.0 / phases.size()
	for i in range(phases.size()): _rule(80 + i * width,106,width-10,4,GOLD if i <= step else Color("36494f"))
	_rule(475,156,1,603)
	event = game._recovery_event()
	if not event.is_empty():
		_draw_speaker(event.speaker,event.line)
		_text("%02d    /    %s" % [step+1,str(progress.phase_id).replace("_"," ").to_upper()],525,139,800,15,GOLD)
		_text(event.title,525,165,992,36)
		_text(event.situation,526,218,988,17)
		_choice(event.choices[0],0)
		_choice(event.choices[1],1)
		if event.can_shift:
			_button("Work a 90-second shift   ·   Uses up to 2 remaining food",526,700,764,game._begin_shift)
		elif event.choices.size() == 3 and progress.phase_id == "withdrawal":
			_button("Neither offer is affordable   ·   Leave the obligation unmet",526,700,764,game._recovery_choice.bind("leave_unmet"))
		else:
			_text("Village stores sealed. Only the food and cartridges carried out can be spent." if occupied else game._objective(),526,700,976,17,DIM)
	else:
		var title := "Return to the bridge" if not game.reclaiming else "On the crossing"
		if campaign.enlisted == 0: title = "The last roll"
		elif not progress.shift.is_empty(): title = "Deadfall and creek lines"
		_text("THE COMPANY    /    %d living" % campaign.enlisted,94,184,350,19,GOLD)
		var people := PackedStringArray()
		for person in campaign.get_active_party():
			if people.size() == 10: break
			people.append("%s    ·    %d health" % [person.name,person.health])
		_text("\n".join(people),94,248,360,17)
		_text(title,525,163,985,37)
		_text(game._recovery_objective(),525,240,980,20,GOLD)
		_text("The village stores remain sealed. No wagon deliveries can reach the camp." if occupied else "The village is still ours. The crossing remains closed to supplies.",526,340,962,19)
		var cargo: Dictionary = campaign.supply_routes[0].cargo
		_text("Stranded cargo    /    %d food    /    %d cartridges" % [cargo.food,cargo.ammunition],526,423,987,18,DIM)
		_text(progress.last_receipt,526,495,983,19,GOLD)
		if campaign.enlisted > 0 and progress.phase_id == "retake":
			if game.reclaiming:
				_button("Fall back with survivors",525,610,560,game._stop_return)
			else:
				_button("Return and hold the bridge for 12 seconds",525,610,685,game._attempt_return)
		_button("Save ledger    [F5]",525,714,302,game._save_ledger)
		_button("Back to the field",850,714,314,game._toggle_journal)
	_rule(80,787,1440)
	notice = _text(message if not message.is_empty() else "J closes the ledger. F5 saves your survivors, cargo, accounts and remaining time.",80,810,1420,18,GOLD)

func _open_retreat_book() -> void:
	recovery_cover = false
	redraw()

func _draw_refuge_cover() -> void:
	event = {}
	var occupied: bool = game.campaign.city_occupied
	var stock: Dictionary = game.story.get_state().camp_manifest.goods if occupied else game.campaign.army_supplies
	_text("AFTER THE CROSSING   /   ALDER BROOK",78,44,850,19,GOLD)
	_button("Back to the field   [J]",1254,34,266,game._toggle_journal)
	_rule(78,111,1443)
	var scene := TextureRect.new()
	scene.texture = load("res://data/refuge.jpg")
	scene.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	scene.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	scene.size = Vector2(996,560)
	scene.position = Vector2(78,161)
	add_child(scene)
	_text("THE RIDGE CAMP" if occupied else "THE VILLAGE",1110,165,390,17,GOLD)
	_text("A night on the ridge" if occupied else "A road cut short",1110,208,405,35)
	_text("The village is occupied. The families on the ridge have only what the company carried out." if occupied else "The company has pulled back to Alder Brook. The village is safe for now, but the crossing is lost.",1110,304,392,21)
	_text("The wagon stays where it stopped. Its cargo cannot pay for the retreat.",1110,469,388,19,DIM)
	_rule(1110,594,390)
	_text("%d survivors\n%d food   ·   %d cartridges" % [game.campaign.enlisted,stock.get("food",0),stock.get("ammunition",0)],1110,618,385,21,GOLD)
	var advance := _button("Continue to the retreat ledger    →",1110,753,391,_open_retreat_book)
	advance.add_theme_color_override("font_color",GOLD)
	notice = _text("The company keeps its names, injuries and supplies. Press F5 to save.",78,764,985,18,DIM)
