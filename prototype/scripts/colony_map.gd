extends Control

signal region_selected(index: int)

var regions: Array = []
var selected: int = 0
var player_world_pos: Vector3 = Vector3.ZERO
var allow_selection: bool = true

const WORLD_MIN := Vector2(-1300.0, -1500.0)
const WORLD_MAX := Vector2(900.0, 1500.0)
const INK := Color("263b40")
const MUTED_INK := Color("66706a")
const GOLD := Color("b18a44")
const OCEAN := Color("a8c0bc")
const LAND := Color("d2c8a5")

var _hovered: int = -1


func _ready() -> void:
	custom_minimum_size = Vector2(600, 480)
	mouse_filter = Control.MOUSE_FILTER_STOP
	mouse_exited.connect(func() -> void:
		_hovered = -1
		queue_redraw()
	)


func _map_rect() -> Rect2:
	return Rect2(Vector2(24, 82), Vector2(maxf(100, size.x - 48), maxf(100, size.y - 139)))


func _project(point: Vector3) -> Vector2:
	var rect := _map_rect()
	return rect.position + Vector2(
		(point.x - WORLD_MIN.x) / (WORLD_MAX.x - WORLD_MIN.x) * rect.size.x,
		(point.z - WORLD_MIN.y) / (WORLD_MAX.y - WORLD_MIN.y) * rect.size.y
	)


func _coastline(z: float) -> float:
	return 350.0 - 0.2 * z + 45.0 * sin(z / 160.0)


func _region_position(region: Variant) -> Vector3:
	if region is Dictionary:
		for key in ["world_pos", "position", "center", "spawn", "world_position"]:
			if region.has(key):
				var value: Variant = region[key]
				if value is Vector3:
					return value
				if value is Array and value.size() >= 3:
					return Vector3(float(value[0]), float(value[1]), float(value[2]))
	return Vector3.ZERO


func _region_name(index: int) -> String:
	var fallback: Array[String] = ["Massachusetts", "Hudson Valley", "Pennsylvania", "Virginia", "North Carolina", "South Carolina", "Georgia"]
	var region: Variant = regions[index]
	if region is Dictionary:
		return str(region.get("short_name", region.get("name", fallback[index % fallback.size()])))
	return fallback[index % fallback.size()]


func _draw() -> void:
	var font: Font = ThemeDB.fallback_font
	var canvas := Rect2(Vector2.ZERO, size)
	draw_style_box(_panel_style(), canvas)
	draw_string(font, Vector2(25, 33), "THE THIRTEEN COLONIES", HORIZONTAL_ALIGNMENT_LEFT, size.x - 50, 23, INK)
	var subtitle := "Choose your founding settlement" if allow_selection else "Your position in the continuous world"
	draw_string(font, Vector2(26, 58), subtitle, HORIZONTAL_ALIGNMENT_LEFT, size.x - 52, 13, MUTED_INK)
	draw_line(Vector2(25, 68), Vector2(size.x - 25, 68), Color("b8ad8a"), 1)
	var rect := _map_rect()
	draw_rect(rect, OCEAN)
	var land_points := PackedVector2Array()
	land_points.append(rect.position)
	var coast_points := PackedVector2Array()
	for z_value in range(-1500, 1501, 50):
		var z: float = float(z_value)
		var point := _project(Vector3(_coastline(z), 0, z))
		land_points.append(point)
		coast_points.append(point)
	land_points.append(rect.position + Vector2(0, rect.size.y))
	draw_colored_polygon(land_points, LAND)
	draw_polyline(coast_points, Color("718c81"), 2.0, true)
	_draw_relief(font)
	# The route is schematic and shares the actual compressed world coordinates.
	var route := PackedVector2Array()
	for region in regions:
		route.append(_project(_region_position(region)))
	if route.size() > 1:
		draw_polyline(route, Color("9e8d68"), 2.0, true)
	_draw_colony_labels(font)
	for index in range(regions.size()):
		_draw_region(font, index)
	if not allow_selection:
		var player_point := _project(player_world_pos)
		if rect.has_point(player_point):
			draw_circle(player_point, 11, Color(0.12, 0.28, 0.34, 0.2))
			draw_colored_polygon(PackedVector2Array([player_point + Vector2(0, -8), player_point + Vector2(6, 6), player_point + Vector2(0, 3), player_point + Vector2(-6, 6)]), Color("294f63"))
	_draw_compass(font, rect.position + Vector2(rect.size.x - 33, 35))
	draw_rect(rect, Color("a79c79"), false, 1)
	draw_string(font, Vector2(26, size.y - 32), "COMPRESSED GEOGRAPHIC PROTOTYPE", HORIZONTAL_ALIGNMENT_LEFT, size.x - 52, 11, INK)
	draw_string(font, Vector2(26, size.y - 14), "Schematic terrain and positions; historical borders are not depicted.", HORIZONTAL_ALIGNMENT_LEFT, size.x - 52, 11, MUTED_INK)


func _panel_style() -> StyleBoxFlat:
	var panel := StyleBoxFlat.new()
	panel.bg_color = Color("e8dec0")
	panel.border_color = Color("9a895e")
	panel.set_border_width_all(1)
	panel.set_corner_radius_all(7)
	return panel


func _draw_relief(font: Font) -> void:
	for index in range(18):
		var z: float = -1400 + index * 155.0
		var x: float = -950 + 70 * sin(z / 450)
		var point := _project(Vector3(x, 0, z))
		var spread: float = 10 + 3 * sin(index)
		draw_polyline(PackedVector2Array([point + Vector2(-spread, 6), point + Vector2(0, -7), point + Vector2(spread, 6)]), Color(0.39, 0.42, 0.31, 0.28), 1.2, true)
	var label_at := _project(Vector3(-1150, 0, 0))
	draw_string(font, label_at, "UPLANDS", HORIZONTAL_ALIGNMENT_LEFT, 120, 10, Color("8b8b6b"))
	var sea_at := _project(Vector3(450, 0, 600))
	draw_string(font, sea_at, "ATLANTIC", HORIZONTAL_ALIGNMENT_CENTER, 90, 12, Color("66847f"))


func _draw_colony_labels(font: Font) -> void:
	var additional: Array = [
		["NH", Vector3(240, 0, -1170)],
		["RI", Vector3(370, 0, -785)],
		["CT", Vector3(130, 0, -775)],
		["NJ", Vector3(190, 0, -470)],
		["DE", Vector3(200, 0, -235)],
		["MD", Vector3(-15, 0, -140)],
	]
	for item in additional:
		var point := _project(item[1])
		draw_string(font, point, str(item[0]), HORIZONTAL_ALIGNMENT_LEFT, 40, 10, Color("858266"))


func _draw_region(font: Font, index: int) -> void:
	var point := _project(_region_position(regions[index]))
	var active: bool = index == selected
	var hovered: bool = index == _hovered and allow_selection
	if active or hovered:
		draw_circle(point, 14.0 if active else 11.0, Color(0.67, 0.47, 0.18, 0.22))
	draw_circle(point, 7, INK)
	draw_circle(point, 4.2, GOLD if active else Color("e9dcb5"))
	var rect := _map_rect()
	var name_position := point + Vector2(15, 4)
	var maximum_width: float = rect.end.x - name_position.x - 4
	if maximum_width < 100:
		maximum_width = 155
		name_position = point + Vector2(-173, 4)
	var label := "%d  %s" % [index + 1, _region_name(index)]
	draw_string(font, name_position, label, HORIZONTAL_ALIGNMENT_LEFT, maximum_width, 13 if active else 12, INK)


func _draw_compass(font: Font, at: Vector2) -> void:
	draw_line(at + Vector2(0, -13), at + Vector2(0, 14), Color("627c75"), 1.0)
	draw_line(at + Vector2(-10, 0), at + Vector2(10, 0), Color("627c75"), 1.0)
	draw_colored_polygon(PackedVector2Array([at + Vector2(0, -15), at + Vector2(-4, 0), at + Vector2(4, 0)]), INK)
	draw_string(font, at + Vector2(-4, -20), "N", HORIZONTAL_ALIGNMENT_LEFT, 20, 11, INK)


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion:
		var next_hover: int = _nearest_region(event.position)
		if next_hover != _hovered:
			_hovered = next_hover
			mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND if allow_selection and _hovered >= 0 else Control.CURSOR_ARROW
			queue_redraw()
	if allow_selection and event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT and event.pressed:
		var index: int = _nearest_region(event.position)
		if index >= 0:
			selected = index
			region_selected.emit(index)
			queue_redraw()
			accept_event()


func _nearest_region(point: Vector2) -> int:
	var nearest := -1
	var distance := 26.0
	for index in range(regions.size()):
		var candidate: float = point.distance_to(_project(_region_position(regions[index])))
		if candidate < distance:
			distance = candidate
			nearest = index
	return nearest
