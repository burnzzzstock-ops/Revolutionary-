extends Node3D

## Original Alder Brook scenery with procedural fallbacks for a source-only checkout.
## Gameplay owns world state; this node only builds its presentation.

const WORLD_MIN := Vector2(-1300.0, -1500.0)
const WORLD_MAX := Vector2(900.0, 1500.0)
const TERRAIN_STEP := 25.0
const TOWN_HEIGHT := 5.0

var _regions: Array = []
var _start_centers: Array[Vector3] = []
var _world_root: Node3D
var _settlement_root: Node3D
var _materials: Dictionary = {}
var _rng := RandomNumberGenerator.new()


const ART := "res://assets/generated/"
var village_meshes := {}
var village_material: ORMMaterial3D

func _load_art() -> void:
	village_meshes.clear()
	if "--procedural-village" in OS.get_cmdline_user_args(): return
	for path in ["Village.glb", "BC.png", "N_GL.png", "ORM.png"]:
		if not ResourceLoader.exists(ART + path): return
	var kit := load(ART + "Village.glb") as PackedScene
	if kit == null: return
	var library := kit.instantiate()
	for node in library.find_children("*", "MeshInstance3D", true, false):
		village_meshes[str(node.name)] = [node.mesh, node.transform]
	library.free()
	village_material = ORMMaterial3D.new()
	village_material.albedo_texture = load(ART + "BC.png")
	village_material.normal_enabled = true
	village_material.normal_texture = load(ART + "N_GL.png")
	village_material.orm_texture = load(ART + "ORM.png")
	village_material.ao_enabled = true
	village_material.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	print("ALDER_BROOK_ART=", village_meshes.keys())

func add_visual(parent: Node3D, asset: String, at := Vector3.ZERO, yaw := 0.0, stretch := 1.0) -> MeshInstance3D:
	if not village_meshes.has(asset): return null
	var visual := MeshInstance3D.new()
	visual.name = asset
	var pair: Array = village_meshes[asset]
	visual.mesh = pair[0]
	visual.material_override = village_material
	visual.transform = Transform3D(Basis(Vector3.UP, yaw).scaled_local(Vector3(stretch, 1, 1)), at) * pair[1]
	parent.add_child(visual)
	return visual

func build_world(regions: Array) -> void:
	_regions = regions.duplicate(true)
	_start_centers.clear()
	for region in _regions:
		_start_centers.append(_region_position(region))
	if is_instance_valid(_world_root):
		remove_child(_world_root)
		_world_root.queue_free()
	_world_root = Node3D.new()
	_world_root.name = "ContinuousWorldPresentation"
	add_child(_world_root)
	_materials.clear()
	_rng.seed = 1776
	_load_art()
	_make_lighting()
	_make_terrain()
	_make_ocean()
	_make_forests()
	_make_region_roads()
	_make_landmarks()


func height_at(x: float, z: float) -> float:
	# Interpolate the same diagonal triangles used by the terrain ArrayMesh.
	var cell_x: float = floorf((x - WORLD_MIN.x) / TERRAIN_STEP) * TERRAIN_STEP + WORLD_MIN.x
	var cell_z: float = floorf((z - WORLD_MIN.y) / TERRAIN_STEP) * TERRAIN_STEP + WORLD_MIN.y
	var u: float = (x - cell_x) / TERRAIN_STEP
	var v: float = (z - cell_z) / TERRAIN_STEP
	var a: float = _sample_height(cell_x, cell_z)
	var b: float = _sample_height(cell_x + TERRAIN_STEP, cell_z)
	var c: float = _sample_height(cell_x, cell_z + TERRAIN_STEP)
	if u + v <= 1.0:
		return a + u * (b - a) + v * (c - a)
	var d: float = _sample_height(cell_x + TERRAIN_STEP, cell_z + TERRAIN_STEP)
	return d + (1.0 - u) * (c - d) + (1.0 - v) * (b - d)


func _sample_height(x: float, z: float) -> float:
	var coast: float = _coastline(z)
	var inland: float = coast - x
	var waves: float = 9.0 * sin(x * 0.006) * cos(z * 0.004)
	waves += 4.0 * sin((x + z) * 0.012)
	var highlands: float = 80.0 * exp(-pow((x + 950.0 + 70.0 * sin(z / 450.0)) / 290.0, 2.0))
	var ground: float = 8.0 + waves + highlands
	ground = lerpf(-3.5, ground, smoothstep(-50.0, 95.0, inland))
	for center in _start_centers:
		var distance: float = Vector2(x - center.x, z - center.z).length()
		# Padding keeps every mesh triangle within the 80 m town radius flat.
		if distance < 190.0:
			ground = lerpf(TOWN_HEIGHT, ground, smoothstep(120.0, 190.0, distance))
	return ground


func refresh_settlement(buildings: Array, center: Vector3, routes: Array = [], crossing := false) -> void:
	if is_instance_valid(_settlement_root):
		remove_child(_settlement_root)
		_settlement_root.queue_free()
	_settlement_root = Node3D.new()
	_settlement_root.name = "ActiveSettlementPresentation"
	add_child(_settlement_root)
	var town_center := Vector3(center.x, height_at(center.x, center.z), center.z)
	_add_box(_settlement_root, Vector3(23.0, 0.008, 24.0), town_center + Vector3(0, 0.004, 0), _material("green", Color("697553")))
	var green: StandardMaterial3D = _materials["green"]
	green.albedo_texture = _materials["turf"].albedo_texture
	green.uv1_triplanar = true
	green.uv1_scale = Vector3.ONE / 14.0
	_make_flag(_settlement_root, town_center + Vector3(-5, 0, -10))
	_make_well(_settlement_root, town_center + Vector3(-5, 0, 3))
	for route in routes:
		var a := _to_vector3(route.from_position)
		var b := _to_vector3(route.to_position)
		if crossing:
			var span := a.lerp(b,0.67)
			span.y = height_at(span.x,span.z) + 0.04
			var direction := (b-a).normalized()
			var yaw := atan2(direction.x,direction.z)
			_make_road(_settlement_root, a, span - direction * 4.95, 3.25)
			_make_road(_settlement_root, span + direction * 4.95, b, 3.25)
			_make_brook(span, yaw)
			if not add_visual(_settlement_root,"TimberBridge",span,yaw):
				_add_box(_settlement_root,Vector3(3.4,0.16,10),span,_material("plank",Color("82613c")),yaw)
		else:
			_make_road(_settlement_root, a, b, 3.25)
	_make_tree_line(town_center, buildings)
	for index in range(buildings.size()):
		var entry: Variant = buildings[index]
		if not entry is Dictionary:
			continue
		var data: Dictionary = entry
		var building_position := _building_position(data, town_center, index)
		building_position.y = height_at(building_position.x, building_position.z)
		var building := Node3D.new()
		building.name = "Building_%s_%d" % [str(data.get("kind", "house")), index]
		building.position = building_position
		_settlement_root.add_child(building)
		var kind: String = str(data.get("kind", "house")).to_lower()
		match kind:
			"farm", "farmland", "field":
				_make_farm(building)
			"lumber", "lumberyard", "lumber_camp", "woodcutter", "sawmill":
				_make_lumberyard(building)
			"workshop", "smithy", "blacksmith":
				_make_workshop(building)
			"depot", "storehouse", "warehouse", "supply_depot":
				_make_depot(building)
			_:
				_make_house(building, index)
		var road_end := building_position + Vector3(0, 0, 3.6)
		_make_road(_settlement_root, town_center, road_end, 3.4)
		_make_worker_details(building, int(data.get("workers", 0)))


# Keep the town edge planted while leaving building footprints and the parade open.
func _make_tree_line(center: Vector3, buildings: Array) -> void:
	var random := RandomNumberGenerator.new()
	random.seed = 1724
	var crown := SphereMesh.new()
	crown.radial_segments = 9
	crown.rings = 5
	crown.radius = 1
	crown.height = 2
	var foliage := ["304b32", "566539", "70783c", "825f32", "52622c"]
	for anchor in [Vector2(-51,-37), Vector2(-19,-37), Vector2(4,-53), Vector2(35,-52), Vector2(58,19), Vector2(64,-16), Vector2(-74,13), Vector2(-64,34)]:
		for i in range(9):
			var p := center + Vector3(anchor.x + random.randf_range(-10,10), 0, anchor.y + random.randf_range(-8,8))
			var clear := true
			for building in buildings:
				var offset: Vector3 = p - _to_vector3(building.position)
				if absf(offset.z) < 14 and offset.x > (-33 if building.kind == "farm" else -10) and offset.x < 10: clear = false
			if not clear: continue
			p.y = height_at(p.x, p.z)
			var size := random.randf_range(0.59, 1.42)
			_add_cylinder(_settlement_root, size * 0.38, 5 * size, p + Vector3.UP * 2.5 * size, _material("bark", Color("594635")), size * 0.15)
			var tone: String = foliage[random.randi_range(0, foliage.size() - 1)]
			for part in range(4):
				var leaves := MeshInstance3D.new()
				leaves.mesh = crown
				leaves.material_override = _material("grove_" + tone, Color(tone))
				var angle := float(part) * TAU / 3.0
				leaves.position = p + (Vector3.UP * 7.8 if part == 3 else Vector3(sin(angle) * 1.65, random.randf_range(4.5, 6.5), cos(angle) * 1.65)) * size
				leaves.scale = Vector3(2.15, 2.7, 2.15) * size
				_settlement_root.add_child(leaves)

func _coastline(z: float) -> float:
	return 350.0 - 0.2 * z + 45.0 * sin(z / 160.0)


func _region_position(region: Variant) -> Vector3:
	if region is Dictionary:
		for key in ["world_pos", "position", "center", "spawn", "world_position"]:
			if region.has(key):
				return _to_vector3(region[key])
	return Vector3.ZERO


func _to_vector3(value: Variant) -> Vector3:
	if value is Vector3:
		return value
	if value is Array and value.size() >= 3:
		return Vector3(float(value[0]), float(value[1]), float(value[2]))
	if value is Vector2:
		return Vector3(value.x, 0, value.y)
	return Vector3.ZERO


func _building_position(data: Dictionary, center: Vector3, index: int) -> Vector3:
	if data.has("position"):
		return _to_vector3(data["position"])
	if data.has("pos"):
		return _to_vector3(data["pos"])
	var angle: float = float(index) * 2.39996
	var radius: float = 24.0 + floorf(float(index) / 5.0) * 20.0
	return center + Vector3(cos(angle) * radius, 0, sin(angle) * radius)


func _material(key: String, color: Color, roughness: float = 0.9) -> StandardMaterial3D:
	if _materials.has(key):
		return _materials[key]
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	_materials[key] = mat
	return mat


func _make_lighting() -> void:
	var environment_node := WorldEnvironment.new()
	var environment := Environment.new()
	var sky := Sky.new()
	var sky_material := ProceduralSkyMaterial.new()
	sky_material.sky_top_color = Color("547b9b")
	sky_material.sky_horizon_color = Color("dfd6be")
	sky_material.ground_bottom_color = Color("3b4545")
	sky_material.ground_horizon_color = Color("c7bd9d")
	sky_material.sun_angle_max = 6.0
	sky.sky_material = sky_material
	environment.background_mode = Environment.BG_SKY
	environment.sky = sky
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color("b9c6ce")
	environment.ambient_light_energy = 0.3
	environment.ambient_light_sky_contribution = 0.0
	environment.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	environment.fog_enabled = true
	environment.fog_light_color = Color("c2c4b4")
	environment.fog_density = 0.00045
	environment.fog_sky_affect = 0.15
	environment_node.environment = environment
	_world_root.add_child(environment_node)
	var sunlight := DirectionalLight3D.new()
	sunlight.name = "WarmAfternoonSun"
	sunlight.rotation_degrees = Vector3(-39, -38, 0)
	sunlight.light_color = Color("fff0dc")
	sunlight.light_energy = 0.9
	sunlight.shadow_enabled = true
	sunlight.directional_shadow_max_distance = 260.0
	_world_root.add_child(sunlight)


func _ground_cover() -> ImageTexture:
	# Use tileable low-frequency clumps and fine speckle on metre-scaled surfaces.
	var noise := FastNoiseLite.new()
	noise.seed = 1776
	noise.frequency = 0.019
	noise.fractal_octaves = 5
	var detail := noise.get_seamless_image(512, 512)
	var grains := RandomNumberGenerator.new()
	grains.seed = 1777
	var image := Image.create(512, 512, false, Image.FORMAT_RGB8)
	for y in range(512):
		for x in range(512):
			var value := clampf(0.64 + detail.get_pixel(x, y).r * 0.32 + grains.randf_range(-0.115, 0.115), 0.4, 1.0)
			image.set_pixel(x, y, Color(value, value, value))
	image.generate_mipmaps()
	return ImageTexture.create_from_image(image)

func _make_terrain() -> void:
	var columns: int = int((WORLD_MAX.x - WORLD_MIN.x) / TERRAIN_STEP) + 1
	var rows: int = int((WORLD_MAX.y - WORLD_MIN.y) / TERRAIN_STEP) + 1
	var vertices := PackedVector3Array()
	var normals := PackedVector3Array()
	var colors := PackedColorArray()
	var indices := PackedInt32Array()
	vertices.resize(columns * rows)
	normals.resize(columns * rows)
	colors.resize(columns * rows)
	for row in range(rows):
		var z: float = WORLD_MIN.y + row * TERRAIN_STEP
		for column in range(columns):
			var x: float = WORLD_MIN.x + column * TERRAIN_STEP
			var i: int = row * columns + column
			var h: float = height_at(x, z)
			vertices[i] = Vector3(x, h, z)
			normals[i] = Vector3(height_at(x - 2, z) - height_at(x + 2, z), 4.0, height_at(x, z - 2) - height_at(x, z + 2)).normalized()
			var variation: float = clampf(0.5 + 0.22 * sin(x * 0.019) + 0.18 * cos(z * 0.024), 0.0, 1.0)
			var ground_color := Color("637650").lerp(Color("81905e"), variation)
			if _coastline(z) - x < 40:
				ground_color = Color("b6ac86")
			elif h > 55:
				ground_color = ground_color.lerp(Color("777c69"), clampf((h - 55) / 60.0, 0, 1))
			colors[i] = ground_color
	for row in range(rows - 1):
		for column in range(columns - 1):
			var i: int = row * columns + column
			indices.append_array(PackedInt32Array([i, i + 1, i + columns, i + 1, i + columns + 1, i + columns]))
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_NORMAL] = normals
	arrays[Mesh.ARRAY_COLOR] = colors
	arrays[Mesh.ARRAY_INDEX] = indices
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var mat := StandardMaterial3D.new()
	mat.vertex_color_use_as_albedo = true
	mat.vertex_color_is_srgb = true
	mat.roughness = 1.0
	mat.albedo_texture = _ground_cover()
	mat.uv1_triplanar = true
	mat.uv1_scale = Vector3.ONE / 19.0
	mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	_materials["turf"] = mat
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	var terrain := MeshInstance3D.new()
	terrain.name = "ContinuousColoredTerrain"
	terrain.mesh = mesh
	terrain.material_override = mat
	_world_root.add_child(terrain)


func _make_ocean() -> void:
	var water := _material("ocean", Color("476e79"), 0.32)
	_add_box(_world_root, Vector3(2800, 0.3, 3800), Vector3(150, -0.65, 0), water)
	# Narrow shore lines break up the flat water without expensive transparency.
	var shore := _material("shore", Color("9eae9d"))
	for z_value in range(-1500, 1500, 45):
		var z: float = float(z_value)
		var point := Vector3(_coastline(z) + 15, -0.42, z)
		_add_box(_world_root, Vector3(3.0, 0.12, 22.0), point, shore, -0.19)


func _make_forests() -> void:
	var trunk_mesh := CylinderMesh.new()
	trunk_mesh.top_radius = 0.38
	trunk_mesh.bottom_radius = 0.68
	trunk_mesh.height = 5.5
	trunk_mesh.radial_segments = 5
	var crown_mesh := SphereMesh.new()
	crown_mesh.radius = 3.8
	crown_mesh.height = 7.8
	crown_mesh.radial_segments = 7
	crown_mesh.rings = 4
	var trunks := _new_multimesh(trunk_mesh, 1500, _material("bark", Color("594635")))
	var crowns := _new_multimesh(crown_mesh, 1500, _material("leaves", Color.WHITE), true)
	var total := 0
	var attempts := 0
	while total < 1500 and attempts < 15000:
		attempts += 1
		var x: float = _rng.randf_range(-1250, 540)
		var z: float = _rng.randf_range(-1460, 1460)
		if x > _coastline(z) - 70:
			continue
		var near_town := false
		for center in _start_centers:
			if Vector2(x - center.x, z - center.z).length() < 130:
				near_town = true
				break
		if near_town or _near_main_road(x, z, 13.0):
			continue
		var scale_value: float = _rng.randf_range(0.7, 1.5)
		var base := Vector3(x, height_at(x, z), z)
		var basis := Basis(Vector3.UP, _rng.randf_range(0, TAU)).scaled(Vector3.ONE * scale_value)
		trunks.set_instance_transform(total, Transform3D(basis, base + Vector3.UP * 2.75 * scale_value))
		crowns.set_instance_transform(total, Transform3D(basis, base + Vector3.UP * 6.6 * scale_value))
		crowns.set_instance_color(total, Color("355c42").lerp(Color("8b904d"), _rng.randf() * 0.85))
		total += 1
	trunks.visible_instance_count = total
	crowns.visible_instance_count = total


func _new_multimesh(mesh: Mesh, count: int, mat: Material, colors: bool = false) -> MultiMesh:
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.use_colors = colors
	multi.mesh = mesh
	multi.instance_count = count
	var instance := MultiMeshInstance3D.new()
	instance.multimesh = multi
	instance.material_override = mat
	if colors and mat is StandardMaterial3D:
		mat.vertex_color_use_as_albedo = true
		mat.vertex_color_is_srgb = true
	_world_root.add_child(instance)
	return multi


func _near_main_road(x: float, z: float, margin: float) -> bool:
	var point := Vector2(x, z)
	for index in range(_start_centers.size() - 1):
		var a := Vector2(_start_centers[index].x, _start_centers[index].z)
		var b := Vector2(_start_centers[index + 1].x, _start_centers[index + 1].z)
		var nearest: Vector2 = Geometry2D.get_closest_point_to_segment(point, a, b)
		if point.distance_to(nearest) < margin:
			return true
	return false


func _make_region_roads() -> void:
	for index in range(_start_centers.size() - 1):
		_make_road(_world_root, _start_centers[index], _start_centers[index + 1], 5.5)
	for center in _start_centers:
		_make_road(_world_root, center - Vector3(70, 0, 0), center + Vector3(85, 0, 0), 5.0)


func _make_road(parent: Node3D, from: Vector3, to: Vector3, width: float) -> void:
	var delta := Vector2(to.x - from.x, to.z - from.z)
	if delta.length() < 0.1:
		return
	var segments: int = maxi(1, ceili(delta.length() / 18.0))
	var side := Vector2(-delta.y, delta.x).normalized() * width * 0.5
	var vertices := PackedVector3Array()
	var indices := PackedInt32Array()
	var normals := PackedVector3Array()
	for index in range(segments + 1):
		var t: float = float(index) / segments
		var point: Vector3 = from.lerp(to, t)
		for sign_value in [-1.0, 1.0]:
			var x: float = point.x + side.x * sign_value
			var z: float = point.z + side.y * sign_value
			vertices.append(Vector3(x, height_at(x, z) + (0.022 if parent == _settlement_root else 0.016), z))
			normals.append(Vector3.UP)
	for index in range(segments):
		var i: int = index * 2
		indices.append_array(PackedInt32Array([i, i + 2, i + 1, i + 1, i + 2, i + 3]))
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	arrays[Mesh.ARRAY_NORMAL] = normals
	arrays[Mesh.ARRAY_INDEX] = indices
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var visual := MeshInstance3D.new()
	visual.mesh = mesh
	visual.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	visual.material_override = _material("road", Color("9c8865"))
	visual.material_override.cull_mode = BaseMaterial3D.CULL_DISABLED
	visual.material_override.albedo_texture = _materials["turf"].albedo_texture
	visual.material_override.uv1_triplanar = true
	visual.material_override.uv1_scale = Vector3.ONE / 9.0
	parent.add_child(visual)


func _make_landmarks() -> void:
	for index in range(_start_centers.size()):
		var center: Vector3 = _start_centers[index]
		var marker := Node3D.new()
		marker.name = "RegionalWaystation_%d" % index
		marker.position = Vector3(center.x + 65, height_at(center.x + 65, center.z), center.z)
		_world_root.add_child(marker)
		_add_box(marker, Vector3(0.25, 3, 0.25), Vector3(0, 1.5, 0), _material("wood", Color("73543c")))
		_add_box(marker, Vector3(2.5, 0.65, 0.12), Vector3(0.75, 2.65, 0), _material("sign", Color("b69d6c")))
		_make_fence(marker, Vector3(-9, 0, -5), Vector3(9, 0, -5), 3)


func _add_box(parent: Node3D, size_value: Vector3, at: Vector3, mat: Material, yaw: float = 0.0) -> MeshInstance3D:
	var mesh := BoxMesh.new()
	mesh.size = size_value
	var instance := MeshInstance3D.new()
	instance.mesh = mesh
	instance.position = at
	instance.rotation.y = yaw
	instance.material_override = mat
	parent.add_child(instance)
	return instance


func _add_cylinder(parent: Node3D, radius: float, height: float, at: Vector3, mat: Material, top_radius: float = -1.0) -> MeshInstance3D:
	var mesh := CylinderMesh.new()
	mesh.bottom_radius = radius
	mesh.top_radius = radius if top_radius < 0 else top_radius
	mesh.height = height
	mesh.radial_segments = 8
	var instance := MeshInstance3D.new()
	instance.mesh = mesh
	instance.position = at
	instance.material_override = mat
	parent.add_child(instance)
	return instance


func _make_roof(parent: Node3D, width: float, depth: float, eaves: float, rise: float, color: Color) -> void:
	var w: float = width * 0.5
	var d: float = depth * 0.5
	var points := PackedVector3Array([
		Vector3(-w, eaves, -d), Vector3(w, eaves, -d), Vector3(0, eaves + rise, -d),
		Vector3(-w, eaves, d), Vector3(w, eaves, d), Vector3(0, eaves + rise, d),
	])
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = points
	arrays[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 2, 1, 3, 4, 5, 0, 3, 5, 0, 5, 2, 1, 2, 5, 1, 5, 4])
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var material := _material("roof_%s" % color.to_html(), color)
	material.cull_mode = BaseMaterial3D.CULL_DISABLED
	var surface := SurfaceTool.new()
	surface.create_from(mesh, 0)
	surface.generate_normals()
	var instance := MeshInstance3D.new()
	instance.mesh = surface.commit()
	instance.material_override = material
	parent.add_child(instance)


func _house_shell(parent: Node3D, width: float, depth: float, wall_height: float, wall_color: Color, roof_color: Color) -> void:
	var stone := _material("stone", Color("81817a"))
	_add_box(parent, Vector3(width + 0.3, 0.4, depth + 0.3), Vector3(0, 0.2, 0), stone)
	_add_box(parent, Vector3(width, wall_height, depth), Vector3(0, 0.4 + wall_height * 0.5, 0), _material("wall_%s" % wall_color.to_html(), wall_color))
	_make_roof(parent, width + 1.1, depth + 0.9, wall_height + 0.4, width * 0.36, roof_color)
	var timber := _material("dark_timber", Color("463c31"))
	var trim := _material("trim", Color("c8bc98"))
	var glass := _material("window", Color("4f7376"), 0.3)
	_add_box(parent, Vector3(1.3, 2.3, 0.14), Vector3(0, 1.55, depth * 0.5 + 0.08), timber)
	for x: float in [-width * 0.3, width * 0.3]:
		_add_box(parent, Vector3(1.5, 1.4, 0.13), Vector3(x, 2.35, depth * 0.5 + 0.09), trim)
		_add_box(parent, Vector3(1.15, 1.05, 0.15), Vector3(x, 2.35, depth * 0.5 + 0.17), glass)
		_add_box(parent, Vector3(0.08, 1.1, 0.05), Vector3(x, 2.35, depth * 0.5 + 0.27), trim)
		_add_box(parent, Vector3(1.2, 0.08, 0.05), Vector3(x, 2.35, depth * 0.5 + 0.27), trim)
	for x: float in [-width * 0.5 + 0.12, width * 0.5 - 0.12]:
		_add_box(parent, Vector3(0.18, wall_height, 0.18), Vector3(x, 0.4 + wall_height * 0.5, depth * 0.5 + 0.02), timber)
	_add_box(parent, Vector3(1.1, 3.7, 1.1), Vector3(-width * 0.3, wall_height + 0.7, -depth * 0.23), _material("brick", Color("795b4b")))


func _make_house(parent: Node3D, index: int) -> void:
	var colors: Array[Color] = [Color("b9ab8b"), Color("a6997b"), Color("b9b9a3")]
	if not add_visual(parent, "TimberDwelling"):
		_house_shell(parent, 7.2, 8.0, 3.8, colors[index % colors.size()], Color("57544a"))
	_make_fence(parent, Vector3(-6, 0, 6.5), Vector3(-6, 0, -6.5), 4)
	_make_fence(parent, Vector3(-6, 0, -6.5), Vector3(6, 0, -6.5), 4)
	_add_box(parent, Vector3(4, 0.12, 2.7), Vector3(0, 0.07, -6), _material("garden", Color("756a45")))
	_make_barrel(parent, Vector3(4.4, 0, 2.6))


func _make_farm(parent: Node3D) -> void:
	if not add_visual(parent, "EnglishBarn"):
		_house_shell(parent, 8, 10, 4.5, Color("a4815e"), Color("6c5843"))
	var field := _material("field", Color("7c6441"))
	_add_box(parent, Vector3(22, 0.14, 24), Vector3(-19, 0.1, 0), field)
	for row in range(11):
		var x: float = -9.0 - float(row) * 1.9
		_add_box(parent, Vector3(0.85, 0.4, 21.5), Vector3(x, 0.36, 0), _material("crops", Color("b1a35d")))
	_make_fence(parent, Vector3(-7, 0, -13), Vector3(-31, 0, -13), 8)
	_make_fence(parent, Vector3(-31, 0, -13), Vector3(-31, 0, 13), 8)
	for offset in [Vector3(-7, 0, -3), Vector3(-7, 0, 1)]:
		_add_cylinder(parent, 1.3, 2.1, offset + Vector3.UP * 1.05, _material("hay", Color("bea968")))


func _make_lumberyard(parent: Node3D) -> void:
	if not add_visual(parent, "TimberDwelling"):
		_house_shell(parent, 8, 6.5, 3.4, Color("8d7351"), Color("4e5146"))
	var bark := _material("bark", Color("594635"))
	for row in range(3):
		for column in range(5 - row):
			var log_mesh := _add_cylinder(parent, 0.46, 7.0, Vector3(-7.5 + column * 0.91 + row * 0.46, 0.5 + row * 0.79, -1), bark)
			log_mesh.rotation.x = PI * 0.5
	_add_box(parent, Vector3(3.5, 0.3, 1.5), Vector3(0, 1.25, 5.7), _material("wood", Color("73543c")))
	for x: float in [-1.3, 1.3]:
		_add_box(parent, Vector3(0.24, 1.1, 1.1), Vector3(x, 0.55, 5.7), bark)


func _make_workshop(parent: Node3D) -> void:
	if add_visual(parent, "VillageSmithy"):
		_make_barrel(parent, Vector3(-4.7, 0, 3.3))
		add_visual(parent, "Crate", Vector3(3.4, 0, 4.1), 0.2)
		return
	_house_shell(parent, 9, 8, 4.0, Color("a5967b"), Color("67584c"))
	var timber := _material("wood", Color("73543c"))
	_add_box(parent, Vector3(6.4, 0.22, 4.5), Vector3(0, 3.25, 6.0), timber)
	for x: float in [-2.8, 2.8]:
		_add_box(parent, Vector3(0.25, 3.2, 0.25), Vector3(x, 1.6, 7.8), timber)
	_add_box(parent, Vector3(2.5, 0.4, 1.4), Vector3(0, 1.1, 5.6), _material("iron", Color("424c4d")))
	_add_box(parent, Vector3(0.9, 0.9, 0.9), Vector3(0, 0.45, 5.6), timber)
	_make_barrel(parent, Vector3(-5.2, 0, 3.2))


func _make_depot(parent: Node3D) -> void:
	if not add_visual(parent, "EnglishBarn"):
		_house_shell(parent, 12, 10, 5, Color("9d9c81"), Color("665c4b"))
	if village_meshes.has("Crate"):
		for i in range(12):
			add_visual(parent, "Crate", Vector3(-4.6 + (i % 4) * 0.86, (i / 4) * 0.46, 5.5))
		for i in range(4):
			add_visual(parent, "GrainSack", Vector3(3.4 + i * 0.5, 0, 5.4), 0.32 * i)
			add_visual(parent, "FieldstoneWall", Vector3(-7.7, 0, -6 + 3 * i), -PI * 0.5)
		_make_barrel(parent, Vector3(5.4, 0, 6.6))
		_make_wagon(parent, Vector3(9, 0, 2))
		return
	var plank := _material("crate", Color("ac8d60"))
	for index in range(5):
		_add_box(parent, Vector3(1.6, 1.5, 1.6), Vector3(-4 + (index % 3) * 1.85, 0.75 + floorf(index / 3.0) * 1.5, 6.8), plank)
	_make_barrel(parent, Vector3(5.4, 0, 6.6))
	_make_wagon(parent, Vector3(9, 0, 2))


func _make_fence(parent: Node3D, start: Vector3, end: Vector3, count: int) -> void:
	if village_meshes.has("SplitRail") and village_meshes.has("FenceEnd"):
		var step := (end - start) / count
		var yaw := atan2(-step.z, step.x)
		for i in range(count):
			add_visual(parent, "SplitRail", start + step * i, yaw, step.length() / 3.0)
		add_visual(parent, "FenceEnd", end, yaw)
		return
	var wood := _material("fence", Color("9b8a65"))
	for index in range(count + 1):
		var point: Vector3 = start.lerp(end, float(index) / count)
		_add_box(parent, Vector3(0.2, 1.6, 0.2), point + Vector3.UP * 0.8, wood)
	var delta: Vector3 = end - start
	var midpoint: Vector3 = (start + end) * 0.5
	for level: float in [0.65, 1.2]:
		_add_box(parent, Vector3(0.12, 0.15, delta.length()), midpoint + Vector3.UP * level, wood, atan2(delta.x, delta.z))


func _make_barrel(parent: Node3D, at: Vector3) -> void:
	if add_visual(parent, "Barrel", at): return
	_add_cylinder(parent, 0.57, 1.35, at + Vector3.UP * 0.675, _material("barrel", Color("94744b")))
	for y: float in [0.25, 1.1]:
		_add_cylinder(parent, 0.59, 0.08, at + Vector3.UP * y, _material("iron", Color("424c4d")))


func _make_wagon(parent: Node3D, at: Vector3) -> void:
	if add_visual(parent, "SupplyWagonEmpty", at): return
	var wagon := Node3D.new()
	wagon.position = at
	parent.add_child(wagon)
	var wood := _material("wood", Color("73543c"))
	_add_box(wagon, Vector3(2.3, 0.3, 3.7), Vector3(0, 1.0, 0), wood)
	for x: float in [-1.15, 1.15]:
		_add_box(wagon, Vector3(0.15, 0.9, 3.7), Vector3(x, 1.5, 0), wood)
		for z: float in [-1.1, 1.1]:
			var wheel := _add_cylinder(wagon, 0.75, 0.16, Vector3(x * 1.13, 0.75, z), _material("wheel", Color("4f4436")))
			wheel.rotation.z = PI * 0.5
	for x: float in [-0.7, 0.7]:
		_add_box(wagon, Vector3(0.12, 0.12, 3.7), Vector3(x, 1.0, 3.0), wood)


func _make_flag(parent: Node3D, at: Vector3) -> void:
	_add_cylinder(parent, 0.11, 8.5, at + Vector3.UP * 4.25, _material("flagpole", Color("c2b594")))
	var cloth := _material("banner", Color("a03f38"))
	cloth.cull_mode = BaseMaterial3D.CULL_DISABLED
	_add_box(parent, Vector3(2.4, 1.45, 0.035), at + Vector3(1.2, 7.4, 0), cloth)
	for y: float in [6.95, 7.4, 7.85]:
		_add_box(parent, Vector3(2.4, 0.17, 0.045), at + Vector3(1.2, y, 0), _material("linen", Color("e4d8b8")))
	_add_box(parent, Vector3(0.85, 0.8, 0.05), at + Vector3(0.42, 7.72, 0), _material("blue", Color("344c62")))


func _make_well(parent: Node3D, at: Vector3) -> void:
	_add_cylinder(parent, 1.2, 0.9, at + Vector3.UP * 0.45, _material("stone", Color("81817a")))
	_add_cylinder(parent, 0.83, 0.03, at + Vector3.UP * 0.92, _material("well_water", Color("3e5559")))
	for x: float in [-1.15, 1.15]:
		_add_box(parent, Vector3(0.18, 2.9, 0.18), at + Vector3(x, 1.45, 0), _material("wood", Color("73543c")))
	_add_box(parent, Vector3(2.7, 0.18, 0.18), at + Vector3(0, 2.7, 0), _material("wood", Color("73543c")))


func _make_worker_details(parent: Node3D, workers: int) -> void:
	# Decorative work-yard props only. Campaign workers are simulated elsewhere.
	for index in range(mini(workers, 3)):
		if add_visual(parent, "Crate", Vector3(3 + index, 0, -5.2), 0.09 * index): continue
		_add_box(parent, Vector3(0.8, 0.65, 0.8), Vector3(3 + index, 0.325, -5.2), _material("crate", Color("ac8d60")))

func _make_brook(center: Vector3, yaw: float) -> void:
	var channel := Node3D.new()
	channel.position = center
	channel.rotation.y = yaw
	_settlement_root.add_child(channel)
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	var edge := SurfaceTool.new()
	edge.begin(Mesh.PRIMITIVE_TRIANGLES)
	var rng := RandomNumberGenerator.new()
	rng.seed = 1775
	for i in range(-54,55):
		var x := float(i)
		var u := x / 54.0
		var width := minf(1, (1.0 - absf(u))*6) * (3.4 + sin(x*0.53)*0.25 + rng.randf_range(-0.28,0.28))
		var bend := smoothstep(3,22,absf(x)) * (4.5 * sin(x*0.14) + 1.8 * sin(x*0.37))
		for bank in [-1,1]:
			var pos := Vector3(x,-0.011,bend + width * bank)
			surface.set_normal(Vector3.UP)
			surface.add_vertex(pos)
			edge.set_normal(Vector3.UP)
			edge.add_vertex(pos)
			edge.set_normal(Vector3.UP)
			edge.add_vertex(pos + Vector3(0,0.017,bank * rng.randf_range(0.18,0.75)))
			if absf(x)>3.0 and rng.randf() < 0.40:
				var rock := _add_cylinder(channel, rng.randf_range(0.17,0.58),rng.randf_range(0.2,0.55),pos,_material("riverstone",Color("696753")),0.14)
				rock.rotation.z = rng.randf_range(-0.4,0.4)
				rock.scale.z = 1.55
			if i > -54:
				var e := (i+54)*4 + (0 if bank == -1 else 2)
				for n in [e-4,e-3,e,e,e-3,e+1]: edge.add_index(n)
		if i > -54:
			var c := (i+54)*2
			for n in [c-2,c-1,c,c,c-1,c+1]: surface.add_index(n)
	for layer in [surface,edge]:
		var visual := MeshInstance3D.new()
		visual.mesh = layer.commit()
		visual.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		var mat := _material("brook", Color("40656a"),0.44) if layer == surface else _material("earth", Color("766649"))
		mat.cull_mode = BaseMaterial3D.CULL_DISABLED
		mat.albedo_texture = _materials["turf"].albedo_texture
		mat.uv1_triplanar = true
		mat.uv1_scale = Vector3(0.055,0.15,0.85)
		visual.material_override = mat
		channel.add_child(visual)

func show_refuge(at: Vector3, active: bool) -> void:
	var old := get_node_or_null("RidgeRefuge")
	if old != null:
		remove_child(old)
		old.queue_free()
	if not active: return
	var camp := Node3D.new()
	camp.name = "RidgeRefuge"
	camp.position = Vector3(at.x,height_at(at.x,at.z),at.z)
	add_child(camp)
	var canvas := _material("ridge_linen",Color("c5af82"))
	var wood := _material("ridge_oak",Color("543c29"))
	for i in range(5):
		var tent := Node3D.new()
		tent.position = Vector3((i-2)*4.4,0,-8.5+absf(i-2)*1.4)
		tent.rotation.y = (2-i)*0.19
		camp.add_child(tent)
		for side in [-1,1]:
			var sheet := _add_box(tent,Vector3(2.64,0.07,4.2),Vector3(side*0.87,1.0,0),canvas)
			sheet.rotation.z = -side * 0.849
			_add_cylinder(tent,0.06,2.18,Vector3(0,1.09,side*1.93),wood)
		_add_box(tent,Vector3(0.13,0.13,4.5),Vector3(0,1.99,0),wood)
		_add_box(tent,Vector3(1.2,0.12,2.8),Vector3(0.36,0.065,0),_material("wool",Color("684937")))
		add_visual(tent,"Crate",Vector3(1,0,2.7))
	for j in range(10):
		var angle := TAU*j/10.0
		_add_cylinder(camp,0.15,0.2,Vector3(cos(angle)*0.72,0.1,-3+sin(angle)*0.72),_material("ridge_rock",Color("72685a")))
	var embers := _material("fire",Color("e68232"))
	embers.emission_enabled = true
	embers.emission = Color("ed6025")
	_add_cylinder(camp,0.59,0.13,Vector3(0,0.065,-3),embers)
	for j in range(3):
		var branch := _add_cylinder(camp,0.1,1.0,Vector3(0,0.21+j*0.12,-3),wood)
		branch.rotation = Vector3(PI/2.0,j*1.7,0)
	var light := OmniLight3D.new()
	light.position = Vector3(0,1,-3)
	light.light_color = Color("ffba67")
	light.light_energy = 2.0
	light.omni_range = 7.0
	camp.add_child(light)
	_make_flag(camp,Vector3(-5.9,0,0))
