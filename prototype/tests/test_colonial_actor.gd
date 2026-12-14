extends SceneTree
const Actor = preload("res://scripts/colonial_actor.gd")
var checks := 0
var failures := 0
func check(condition: bool, message: String) -> void:
	checks += 1
	if not condition:
		failures += 1
		push_error(message)

func _initialize() -> void: call_deferred("_test")

func _test() -> void:
	var people: Array = []
	for kind in ["officer","militia","british","civilian","civilian"]:
		var actor = Actor.new()
		root.add_child(actor)
		actor.configure(kind,people.size())
		people.append(actor)
		check(actor.has_rig(),kind+" uses imported skeleton")
		if not actor.has_rig(): continue
		var sk: Skeleton3D = actor._rig
		check(sk.get_bone_count()==22 and sk.get_bone_name(0)=="root","Authored bone hierarchy")
		var player: AnimationPlayer = actor._player
		check(absf(player.get_animation(Actor.IDLE).length-3.0)<0.042 and absf(player.get_animation(Actor.WALK).length-1.0)<0.042,"Authored timing")
		var bounds: AABB = sk.get_child(0).get_aabb()
		check(absf(bounds.position.y)<0.005 and bounds.size.y>1.79 and bounds.size.y<1.835 and bounds.size.x<0.74,"Foot pivot and adult scale")
		var head := sk.find_bone("head")
		var foot := sk.find_bone("foot_l")
		var start := sk.get_bone_global_pose(head)
		actor.animate(0.3,0.0)
		check(not start.is_equal_approx(sk.get_bone_global_pose(head)),"Idle is sampling head movement")
		var initial_phase: float = actor._phase
		actor.animate(0.125,0.96)
		check(is_equal_approx(actor._phase,fposmod(initial_phase+0.125,1.0)),"One stride per 0.96 metres at normal pace")
		var planted := sk.get_bone_global_pose(foot)
		actor.animate(0.125,1.92)
		check(is_equal_approx(actor._phase,fposmod(initial_phase+0.375,1.0)),"Cadence tracks speed")
		var pose := sk.get_bone_global_pose(foot)
		check(not planted.is_equal_approx(pose),"Foot moves on walk")
		check(sk.get_bone_global_pose(0).origin.is_zero_approx(),"Animation does not move the root")
		actor.animate(0.0,0.0)
		await process_frame
		await process_frame
		check(pose.is_equal_approx(sk.get_bone_global_pose(foot)) and actor._clip==Actor.WALK,"No automatic clock during pause")
		actor.face_direction(Vector3(2.0,3.0,-5.0))
		actor.face_direction(Vector3.UP)
		check((-actor.global_basis.z).dot(Vector3(2,0,-5).normalized())>0.9999 and sk.global_basis.z.dot(-actor.global_basis.z)>0.999,"World direction and model forward")
	if failures==0:
		var carrier = people[3]
		var sk: Skeleton3D = carrier._rig
		var hand := sk.find_bone("hand_r")
		var before := sk.get_bone_global_pose(hand)
		carrier.set_activity("carry")
		var held := sk.get_bone_global_pose(hand).origin
		check(held.z>0.30 and held.y>0.88 and held.y<1.1,"Wrist reaches carried load")
		carrier.set_activity("idle")
		check(sk.get_bone_global_pose(hand).is_equal_approx(before),"Releasing load restores authored pose")
		carrier.set_activity("work")
		var first := sk.get_bone_global_pose(hand)
		carrier.animate(0.34)
		check(not first.is_equal_approx(sk.get_bone_global_pose(hand)),"Work reach advances")
		var first_person = people[0]
		var repeat = Actor.new()
		repeat.configure("officer",0)
		root.add_child(repeat)
		repeat.animate(0.3,0.0)
		repeat.animate(0.125,0.96)
		repeat.animate(0.125,1.92)
		check(is_equal_approx(repeat._phase,first_person._phase) and not is_equal_approx(repeat._phase,people[1]._phase),"Identity sets repeatable phase")
		check(repeat._rig.get_child(0).material_override == first_person._rig.get_child(0).material_override,"Equivalent materials shared")
		repeat.configure("british",0)
		check(repeat._rig.get_child(0).material_override != first_person._rig.get_child(0).material_override and repeat.get_child_count()==1,"Separate faction palette and no ghost models")
		repeat.free()
	for person in people: person.free()
	print("Colonial actors: %d checks / %d failures" % [checks,failures])
	quit(int(failures>0))
