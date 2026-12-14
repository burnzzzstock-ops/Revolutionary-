extends RefCounted
## Small shared meshes grown from deterministic seeds. No per-frame crop scripts.
var _stalks: ArrayMesh
var _rick: ArrayMesh
var _crown: ArrayMesh
var _wood: ArrayMesh
var _surface: SurfaceTool
var _rng := RandomNumberGenerator.new()

func _begin(seed_value: int) -> void:
	_rng.seed = seed_value
	_surface = SurfaceTool.new()
	_surface.begin(Mesh.PRIMITIVE_TRIANGLES)

func _finish() -> ArrayMesh:
	var mat := StandardMaterial3D.new()
	mat.vertex_color_use_as_albedo = true
	mat.vertex_color_is_srgb = true
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mat.roughness = 0.98
	_surface.set_material(mat)
	_surface.index()
	return _surface.commit()

func _tri(a: Vector3, b: Vector3, c: Vector3, tint: Color) -> void:
	var normal := (c-a).cross(b-a).normalized()
	if normal.y < 0: normal = -normal
	_surface.set_normal(normal.lerp(Vector3.UP,0.42).normalized())
	_surface.set_color(tint)
	_surface.add_vertex(a)
	_surface.add_vertex(b)
	_surface.add_vertex(c)

func _strip(a: Vector3, b: Vector3, width: Vector3, taper: float, tint: Color) -> void:
	_tri(a-width,a+width,b-width*taper,tint)
	_tri(b-width*taper,a+width,b+width*taper,tint)

func _ray(angle: float) -> Vector3:
	return Vector3(sin(angle),0,cos(angle))

func _bundle() -> ArrayMesh:
	_begin(725)
	for n in range(38):
		var angle := _rng.randf()*TAU
		var root := Vector3(_rng.randf_range(-0.44,0.44),0,_rng.randf_range(-0.48,0.48))
		var tip := root + Vector3(_rng.randf_range(-0.09,0.07),_rng.randf_range(0.57,0.96),_rng.randf_range(-0.1,0.1))
		var w := _ray(angle)*0.014
		var straw := Color("745328").lerp(Color("ccae57"),_rng.randf())
		_strip(root,tip,w,0.52,straw)
		var mid := root.lerp(tip,0.49)
		_tri(mid-w*1.7,mid+w*1.7,mid+_ray(angle+1.7)*0.145+Vector3.UP*0.18,straw.darkened(0.14))
		var head := tip + _ray(angle+0.47)*0.052 + Vector3.UP*0.166
		_strip(tip,head,w*2.3,0.31,Color("b98738").lerp(Color("edd58a"),_rng.randf()))
	return _finish()

func _hay() -> ArrayMesh:
	_begin(6324)
	var base := Color("a67632")
	for side in range(60):
		var axis := _ray(side*TAU/60.0)
		var tangent := _ray(side*TAU/60.0+PI/2)
		for ring in range(6):
			var h := ring*0.37
			var r := 1.19-0.94*pow(h/2.14,2)
			var hr := h+0.45
			var upper := 1.19-0.94*pow(hr/2.14,2)
			var a := axis*(r+_rng.randf()*0.065)+Vector3.UP*h
			var b := axis*upper+Vector3.UP*hr
			var color := base.lerp(Color("d4ac58"),_rng.randf())
			_strip(a,b,tangent*r*0.097,upper/r,color)
			_tri(a-axis*0.04,a+tangent*0.09+axis*0.19-Vector3.UP*0.12,b+axis*0.02,color.lightened(0.15))
		_tri(axis*0.26+Vector3.UP*2.17,axis*0.26+tangent*0.15+Vector3.UP*2.17,Vector3.UP*2.38,base)
	return _finish()

func _batch(parent: Node3D, mesh: ArrayMesh, count: int, title: String) -> MultiMesh:
	var group := MultiMeshInstance3D.new()
	group.name = title
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = mesh
	mm.instance_count = count
	group.multimesh = mm
	parent.add_child(group)
	return mm

func field(parent: Node3D) -> void:
	if not _stalks: _stalks = _bundle()
	if not _rick: _rick = _hay()
	var wheat := _batch(parent,_stalks,11*22,"RipeGrain")
	var stacks := _batch(parent,_rick,2,"Haystacks")
	_rng.seed = 1913
	for row in range(11):
		for section in range(22):
			var index := row*22+section
			var p := Vector3(-9.0-row*1.9,0.16,section-10.5)
			var basis := Basis(Vector3.UP,_rng.randf_range(-0.13,0.13)).scaled(Vector3(1.24,_rng.randf_range(0.85,1.2),1.06))
			wheat.set_instance_transform(index,Transform3D(basis,p))
			wheat.set_instance_color(index,Color.WHITE.darkened(_rng.randf()*0.2))
	for n in range(2):
		stacks.set_instance_transform(n,Transform3D(Basis(Vector3.UP,1.6*n),Vector3(-7,0,1-4*n)))
		stacks.set_instance_color(n,Color.WHITE)

func _grove_mesh(wood: bool) -> ArrayMesh:
	_begin(1776)
	var bark := Color("584032")
	for branch in range(13):
		var angle := branch * 2.4
		var ray := _ray(angle)
		var p := ray*_rng.randf_range(1.4,2.7)*(1-branch/16.0) + Vector3.UP*(4.1+branch*0.36)
		var origin := Vector3.UP*(2.0+branch*0.29)
		var width := _ray(angle+1.57)*0.14
		if wood:
			_strip(origin,p,width,0.17,bark)
			_strip(origin,p,ray*0.12,0.17,bark)
		var hue := Color("757346").lerp(Color("e1de93"),branch/15.0)
		for n in range(115):
			var d := _ray(_rng.randf()*TAU)
			var offset := (d+Vector3.UP*_rng.randf_range(-1.0,1.0)).normalized()*_rng.randf_range(0.51,1.97)
			var at := p+offset
			var a := _rng.randf()*TAU
			var b := _ray(a)*_rng.randf_range(0.22,0.62)
			var tint := hue.lightened(_rng.randf_range(0.0,0.16)).darkened(_rng.randf_range(0.0,0.26))
			if wood: continue
			var t := _ray(a+1.57)*0.47+Vector3.UP*0.29
			_tri(at-b,at+b,at+t,tint)
			_tri(at-b,at-t+Vector3.UP*0.18,at+b,tint.darkened(0.1))
	return _finish()

func grove(parent: Node3D, plants: Array) -> void:
	if not _crown: _crown = _grove_mesh(false)
	if not _wood: _wood = _grove_mesh(true)
	var canopies := _batch(parent,_crown,plants.size(),"Canopies")
	var branches := _batch(parent,_wood,plants.size(),"Branches")
	for n in range(plants.size()):
		var plant: Array = plants[n]
		var xform := Transform3D(Basis(Vector3.UP,2.4*n).scaled(Vector3.ONE*plant[1]),plant[0])
		canopies.set_instance_transform(n,xform)
		canopies.set_instance_color(n,plant[2])
		branches.set_instance_transform(n,xform)
		branches.set_instance_color(n,Color.WHITE)
