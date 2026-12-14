extends Node3D
## Rebuild physical repairs from the mission's paid choice. No parallel inventory or event timer.
const KEYS := ["fresh_boards","salvage_crew","reopen_the_span","mend_roofs_first"]
const TITLES := ["The Warren boards","The Hayes timber","The open road","Roofs before roads"]
const NOTES := [
	"One pale band marks the new boards. The Warren crew tested them with a loaded wagon.",
	"The Hayes crew sorted the old timber. The painted ends still show where each board came from.",
	"The approach is sound again. The next wagon can use the road once the depot is staffed.",
	"Fresh cedar closes four roofs. The crossing stays shut while the crew finishes the work."
]
var choice := ""
var barrier: Node3D
var _material_cache := {}
var viewpoint := Vector3.ZERO
var _world

static func decision(state: Dictionary) -> String:
	var direct: String = state.get("resolved_choices",{}).get("span_account",{}).get("choice_id","")
	var recovered: String = state.get("recovery_repair","")
	if direct != "" and recovered != "": return ""
	if direct in KEYS.slice(0,2): return direct
	if recovered in KEYS.slice(2): return recovered
	return ""

func rebuild(host) -> void:
	_world = host.landscape
	for child in get_children():
		remove_child(child)
		child.queue_free()
	barrier = null
	choice = decision(host.story.get_state()) if host.story != null else ""
	if choice.is_empty(): return
	var bridge: Vector3 = host._bridge()
	bridge.y = _world.height_at(bridge.x,bridge.z)+0.04
	var road := Vector3(43,0,-30).normalized()
	var span := _node(self,"BridgeRepairs",bridge)
	span.rotation.y = atan2(road.x,road.z)
	viewpoint = bridge
	match choice:
		"fresh_boards":
			for row in range(6):
				_board(span,-1.1+row*0.38,["ddbc80","d7b373","e9ca97"][row%3],0.364)
		"salvage_crew":
			for row in range(11):
				var z := (row-5)*0.386
				_board(span,z,["79583b","a67a59","8d6344","88654d"][row%4],0.37)
				for side in [-1,1]:
					var old_paint: String = ["92463a","bc893d","46634f","656f68"][(row+side+1)%4]
					_block(span,Vector3(1.17*side,0.075,z),Vector3(0.51,0.018,0.355),old_paint)
		"reopen_the_span":
			for row in range(11):
				var z := -6.95+row*0.33
				_board(span,z,"e1b87e" if row%3 else "be935f",0.31)
			viewpoint = bridge-road*4.6
		"mend_roofs_first":
			# Four original sites, matching the actual Blender barn and dwelling profiles.
			var count := 0
			for site in host.campaign.buildings:
				if site.kind not in ["house","farm"]: continue
				var pos: Vector3 = host._vec3(site.position)
				pos.y = _world.height_at(pos.x,pos.z)
				if site.kind == "house": viewpoint = pos
				_roof(pos,site.kind=="farm",count)
				count += 1
				if count == 4: break
			barrier = _node(span,"Inspection",Vector3(0,0,-5.8))
			for side in [-1,1]:
				_block(barrier,Vector3(side*1.25,0.57,0),Vector3(0.11,1.14,0.11),"664730")
				_block(barrier,Vector3(side*1.25,0.085,0),Vector3(0.2,0.17,1),"4e3422")
			_block(barrier,Vector3(0,0.82,0),Vector3(3.05,0.24,0.12),"9c4732")
			_block(barrier,Vector3(0,0.82,-0.08),Vector3(0.42,0.45,0.075),"f3d4a4")
			update_barrier(host)

func update_barrier(host) -> void:
	if is_instance_valid(barrier):
		barrier.visible = host.recovery != null and host.recovery.get_state().hold_remaining > 0

func _board(root: Node3D, z: float, color: String, thickness: float) -> void:
	_block(root,Vector3(0,0.034,z),Vector3(2.86,0.064,thickness),color)
	for side in [-1,1]:
		_block(root,Vector3(0.94*side,0.071,z),Vector3(0.043,0.013,0.043),"443d35")

func _roof(pos: Vector3,barn: bool,number: int) -> void:
	var building := _node(self,"CedarPatch"+str(number),pos)
	var art: bool = _world.village_meshes.has("TimberDwelling")
	var height := (6.61 if barn else 5.633) if art else (7.78 if barn else 6.792)
	var pitch := (2.926/3.52 if barn else 2.6/3.11) if art else (2.88/4.55 if barn else 2.592/4.15)
	var patch := _node(building,"Courses",Vector3.ZERO)
	if not art: patch.rotation.y = PI*0.5
	for x in [-2.07,1.6]:
		for row in range(6):
			for col in range(6-row%2):
				var z := 0.74+row*0.258
				var xx := float(x)+(col-2.5+0.5*(row%2))*0.285
				var block := _block(patch,Vector3(xx,height-pitch*z+0.105,z),Vector3(0.28,0.054,0.402),["aa835b","ae875f","b79773","a37c57"][(number+row+col*3)%4])
				block.rotation.x = atan(pitch)
	var eave := (3.62 if barn else 3.18) if art else (5.45 if barn else 4.45)
	var rails := _node(building,"Ladder",Vector3(-2.05 if barn else -3.69,0,eave+1.12))
	rails.rotation.x = -0.316
	for side in [-1,1]:
		_block(rails,Vector3(side*0.34,2.23,0),Vector3(0.076,4.46,0.082),"845536")
	for i in range(13):
		_block(rails,Vector3(0,0.31+i*0.321,0),Vector3(0.703,0.059,0.079),"c99b66")

func _node(root: Node3D,title: String,at: Vector3) -> Node3D:
	var part := Node3D.new()
	part.name = title
	part.position = at
	root.add_child(part)
	return part

func _block(parent: Node3D,at: Vector3,dimensions: Vector3,tint: String) -> MeshInstance3D:
	if not _material_cache.has(tint):
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(tint)
		mat.roughness = 0.91
		_material_cache[tint] = mat
	var mesh := BoxMesh.new()
	mesh.size = dimensions
	var item := MeshInstance3D.new()
	item.mesh = mesh
	item.position = at
	item.material_override = _material_cache[tint]
	parent.add_child(item)
	return item
