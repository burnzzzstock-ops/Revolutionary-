extends RefCounted
## Visual only. Cargo, delivery times and the status of each leg remain in Campaign.
## Phase 0 is the depot, 1 is delivery and 2 wraps back to the depot.
var phase := -1.0
var speed := 0.0
var _distance := -1.0
var _out := Curve2D.new()
var _back := Curve2D.new()
var _span_out := 0.0
var _span_back := 0.0

func _make_lane(length: float) -> void:
	_distance = length
	_out.clear_points()
	_back.clear_points()
	_out.bake_interval = 0.06
	_back.bake_interval = 0.06
	# Coordinates are (metres along the route, metres to its right).
	# A quarter circle each side of the unload point keeps the team facing
	# the same way through the change of cargo and direction.
	var scale := minf(length / 52.43,1.0)
	var r := 3.25 * scale
	var k := 0.55228475 * r
	var start := 10.5 * scale
	var stand := Vector2(start,r)
	var exchange := Vector2(length,0)
	var bridge := Vector2(length*0.67,0)
	var x := Vector2(k,0)
	var y := Vector2(0,k)
	_out.add_point(stand,Vector2.ZERO,-y)
	_out.add_point(Vector2(start+r,0),-x,x)
	_out.add_point(bridge,-x,x)
	_span_out = _out.get_baked_length()
	_out.add_point(Vector2(length-10.0*scale,0),-x,x*1.4)
	_out.add_point(Vector2(length-r,-r),-x*1.4,x)
	_out.add_point(exchange,-y)
	_back.add_point(exchange,Vector2.ZERO,y)
	_back.add_point(Vector2(length-r,r),x,-x*1.25)
	_back.add_point(Vector2(length-8.45*scale,0),x*1.25,-x)
	_back.add_point(bridge,x,-x)
	_span_back = _back.get_baked_length()
	_back.add_point(Vector2(start+15.0*scale,0),x,-x*2.5)
	_back.add_point(Vector2(start+r,2*r),x*2.5,-x)
	_back.add_point(stand,y)

func _route_phase(route: Dictionary) -> float:
	if route.status=="returning": return 2.0-float(route.progress)
	return float(route.progress) if route.status=="outbound" else 0.0

func _gap(target: float) -> float:
	return fposmod(target-phase+1.0,2.0)-1.0

func restore(saved: Variant = null) -> void:
	phase = -1.0
	if (saved is float or saved is int) and is_finite(saved) and saved>=0.0 and saved<2.0:
		phase = float(saved)
	speed = 0.0

func _position(t: float) -> Vector2:
	var back := t>=1.0
	var track := _back if back else _out
	var fraction := t-1.0 if back else t
	var length := track.get_baked_length()
	# Align both legs with the physical bridge at the original simulation
	# progress, despite the longer arc length through the turning bays.
	var span := 0.33 if back else 0.67
	var ratio := (_span_back if back else _span_out) / length
	var warped := fraction + (ratio-span)*fraction*(1.0-fraction)/(span*(1.0-span))
	return track.sample_baked(warped*length,true)

func pose(route: Dictionary, origin: Vector3, destination: Vector3, remainder: float, mobile: bool, dt: float) -> Transform3D:
	var road := destination-origin
	road.y = 0
	var length := road.length()
	speed = 0.0
	if length<0.1: return Transform3D(Basis.IDENTITY,origin)
	if length!=_distance: _make_lane(length)
	var tick := 1.0/float(route.travel_time)
	var target := _route_phase(route)
	if mobile: target += remainder*tick
	# Only explicit reloads, fast-forwards and a first placement may snap.
	# On a crew or route interruption keep the fractional visual progress.
	# When the clock resumes allow the integer ledger to catch up, or ease
	# forward to it without ever reversing or changing the dispatch time.
	var previous := phase
	var gap := _gap(target)
	if phase<0.0 or absf(gap)>tick*2.01:
		phase = fposmod(target,2.0)
		previous = phase
	elif dt>0.0 and gap>0.0 and (mobile or route.status=="loading" or absf(_gap(_route_phase(route)))<dt*tick*1.5):
		phase = fposmod(phase + minf(gap,dt*tick*1.3),2.0)
	var point := _position(phase)
	if dt>0.0 and previous!=phase: speed = point.distance_to(_position(previous))/dt
	var tangent := (_position(fposmod(phase+0.001,2.0))-_position(fposmod(phase-0.001,2.0))).normalized()
	var forward := road/length
	var side := Vector3(-forward.z,0,forward.x)
	var facing := forward*tangent.x + side*tangent.y
	return Transform3D(Basis(Vector3.UP,atan2(facing.x,facing.z)),origin + forward*point.x + side*point.y)
