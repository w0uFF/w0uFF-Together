extends Node3D
## Isolated original-primitives diagnostic, not native-game physics replication.
## Source evidence: separate simulated sphere and capsule, 300/76 kg,
## capsule radius 26 cm and half-height 85 cm, relative offset +64 cm,
## both automatic gravity disabled, joint collision disabled.
## SimulateGravity applies an acceleration change to Sphere only.
const TICK_HZ := 240
const SPHERE_MASS := 300.0
const CAPSULE_MASS := 76.0
const CAPSULE_RADIUS := 0.26
const CAPSULE_HEIGHT := 1.70
const OFFSET := 0.64
const GRAVITY := 26.0
const DAMP := 0.1
const START_Y := 16.0
const TRIAL_TICKS := 240

var rigs: Array[Dictionary] = []
var ticks := 0
var settling := 12
var smoke := false
var finished := false
var radius := 0.21 # Assumed for this isolated visual diagnostic; asset not yet exported.
var summary: Label
var radius_input: SpinBox
var reset_button: Button
var current_results: Array[Dictionary] = []
var smoke_round := 0
var first_ratio := 0.0

func _ready() -> void:
	Engine.physics_ticks_per_second=TICK_HZ
	smoke="--smoke-rigid" in OS.get_cmdline_user_args()
	build_scene()
	reset_trial()

func body(name_: String,pos: Vector3,mass_: float,shape: Shape3D,mesh: Mesh,color: Color) -> RigidBody3D:
	var b:=RigidBody3D.new()
	b.name=name_;b.mass=mass_;b.position=pos
	b.gravity_scale=0.0;b.linear_damp_mode=RigidBody3D.DAMP_MODE_REPLACE;b.linear_damp=DAMP
	b.angular_damp_mode=RigidBody3D.DAMP_MODE_REPLACE
	b.angular_damp=5000.0 if mass_==CAPSULE_MASS else DAMP
	b.axis_lock_angular_x=true;b.axis_lock_angular_y=true;b.axis_lock_angular_z=true
	b.can_sleep=false;b.continuous_cd=true
	# Collisionless free-fall isolates coupling from unknown native contact geometry.
	b.collision_layer=0;b.collision_mask=0
	var col:=CollisionShape3D.new();col.shape=shape;b.add_child(col)
	var visual:=MeshInstance3D.new();visual.mesh=mesh
	var mat:=StandardMaterial3D.new();mat.albedo_color=color;visual.material_override=mat
	b.add_child(visual);add_child(b);return b

func make_rig(x: float,apply_to_both: bool) -> Dictionary:
	var prefix: String="Both" if apply_to_both else "SphereOnly"
	var sh:=SphereShape3D.new();sh.radius=radius
	var sm:=SphereMesh.new();sm.radius=radius;sm.height=radius*2.0
	var sphere:=body(prefix+"Sphere",Vector3(x,START_Y,0),SPHERE_MASS,sh,sm,Color("f4b65d"))
	var ch:=CapsuleShape3D.new();ch.radius=CAPSULE_RADIUS;ch.height=CAPSULE_HEIGHT
	var cm:=CapsuleMesh.new();cm.radius=CAPSULE_RADIUS;cm.height=CAPSULE_HEIGHT
	var cap:=body(prefix+"Capsule",Vector3(x,START_Y+OFFSET,0),CAPSULE_MASS,ch,cm,Color("84c7e9"))
	var joint:=PinJoint3D.new();joint.name=prefix+"Joint";joint.position=sphere.position
	joint.exclude_nodes_from_collision=true
	add_child(joint);joint.node_a=joint.get_path_to(sphere);joint.node_b=joint.get_path_to(cap)
	return {"sphere":sphere,"capsule":cap,"joint":joint,"both":apply_to_both,"gap_error":0.0}

func reset_trial() -> void:
	for r in rigs:
		for key in ["joint","sphere","capsule"]:
			var n: Node=r[key]
			remove_child(n);n.queue_free()
	rigs.clear()
	rigs.append(make_rig(-2.2,false));rigs.append(make_rig(2.2,true))
	ticks=0;settling=12;finished=false;current_results.clear()
	reset_button.disabled=true
	radius_input.editable=false
	summary.text="Settling the two independent joints…"

func build_scene() -> void:
	var env:=WorldEnvironment.new()
	env.environment=Environment.new();env.environment.background_mode=Environment.BG_COLOR
	env.environment.background_color=Color("142337");env.environment.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color=Color("c0daed");env.environment.ambient_light_energy=0.7;add_child(env)
	var sun:=DirectionalLight3D.new();sun.rotation_degrees=Vector3(-39,-30,0);sun.light_energy=1.1;add_child(sun)
	var cam:=Camera3D.new();cam.position=Vector3(0,10,26);cam.projection=Camera3D.PROJECTION_ORTHOGONAL;cam.size=20
	add_child(cam);cam.look_at(Vector3(0,9,0));cam.current=true
	for i in range(0,18,2):
		var line:=MeshInstance3D.new();var m:=BoxMesh.new();m.size=Vector3(8,0.015,0.015);line.mesh=m;line.position=Vector3(0,i,-0.5)
		var mat:=StandardMaterial3D.new();mat.albedo_color=Color("344958");line.material_override=mat;add_child(line)
		var label:=Label3D.new();label.text="%d m"%i;label.position=Vector3(-4.7,i,0);label.font_size=42;label.pixel_size=0.008;add_child(label)
	for i in 2:
		var label:=Label3D.new();label.text="SPHERE ONLY" if i==0 else "BOTH BODIES (CONTROL)"
		label.position=Vector3(-2.2 if i==0 else 2.2,17.4,0);label.font_size=44;label.pixel_size=0.007;add_child(label)
	var ui:=CanvasLayer.new();add_child(ui)
	var panel:=PanelContainer.new();panel.position=Vector2(12,12);panel.custom_minimum_size.x=420;ui.add_child(panel)
	var margin:=MarginContainer.new()
	for side in ["top","bottom","left","right"]:margin.add_theme_constant_override("margin_"+side,12)
	panel.add_child(margin)
	var box:=VBoxContainer.new();box.add_theme_constant_override("separation",7);margin.add_child(box)
	var title:=Label.new();title.text="RIGID BODY / GRAVITY DIAGNOSTIC";title.add_theme_font_size_override("font_size",19);box.add_child(title)
	var desc:=Label.new();desc.text="Native masses and offset, approximate Godot pin joints.\nNo automatic gravity or floor collision. Sphere radius\nis an assumption, not measured game geometry.";box.add_child(desc)
	var row:=HBoxContainer.new();box.add_child(row)
	var radius_label:=Label.new();radius_label.text="Assumed sphere radius (m)";row.add_child(radius_label)
	radius_input=SpinBox.new();radius_input.min_value=0.08;radius_input.max_value=0.55;radius_input.step=0.01;radius_input.value=radius
	row.add_child(radius_input)
	summary=Label.new();summary.custom_minimum_size.y=132;box.add_child(summary)
	reset_button=Button.new();reset_button.text="Repeat 1-second comparison"
	reset_button.pressed.connect(func():radius=radius_input.value;reset_trial());box.add_child(reset_button)
	var back:=Button.new();back.text="Back to checkpoint browser";back.pressed.connect(func():get_tree().change_scene_to_file("res://Main.tscn"));box.add_child(back)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func _physics_process(_dt: float) -> void:
	if finished:return
	if settling>0:
		settling-=1
		return
	if ticks>=TRIAL_TICKS:
		finish_trial()
		return
	for r in rigs:
		var sphere: RigidBody3D=r.sphere
		var cap: RigidBody3D=r.capsule
		sphere.apply_central_force(Vector3.DOWN*GRAVITY*SPHERE_MASS)
		if r.both:cap.apply_central_force(Vector3.DOWN*GRAVITY*CAPSULE_MASS)
		r.gap_error=maxf(r.gap_error,absf((cap.position-sphere.position).y-OFFSET))
	ticks+=1
	if ticks%8==0:refresh_summary()

func refresh_summary() -> void:
	var lines:=PackedStringArray(["Elapsed: %.3f s  /  1.000 s"%(float(ticks)/TICK_HZ)])
	for r in rigs:
		var sphere: RigidBody3D=r.sphere
		var cap: RigidBody3D=r.capsule
		lines.append("%s: %.3f m/s down"%["Control" if r.both else "Sphere only",-sphere.linear_velocity.y])
		lines.append("  Capsule %.3f m/s  •  separation %.3f m"%[-cap.linear_velocity.y,(cap.position-sphere.position).y])
	summary.text="\n".join(lines)

func finish_trial() -> void:
	refresh_summary()
	for r in rigs:
		var sphere: RigidBody3D=r.sphere
		var cap: RigidBody3D=r.capsule
		current_results.append({"speed":-sphere.linear_velocity.y,"capsule_speed":-cap.linear_velocity.y,"drop":START_Y-sphere.position.y,"gap_error":r.gap_error})
		sphere.freeze=true;cap.freeze=true
	finished=true;reset_button.disabled=false;radius_input.editable=true
	var measured:=float(current_results[0].speed)
	var control:=float(current_results[1].speed)
	var measured_ratio:=measured/control if control>0 else 0.0
	var ideal_ratio:=SPHERE_MASS/(SPHERE_MASS+CAPSULE_MASS)
	summary.text+="\nCoupled/control ratio: %.4f  •  ideal rigid ratio %.4f"%[measured_ratio,ideal_ratio]
	print("RIGID_LAB_RESULT sphere_only=",current_results[0]," both=",current_results[1]," measured_ratio=",measured_ratio," ideal_ratio=",ideal_ratio)
	if smoke:
		var ok:=measured>15.0 and control>20.0 and absf(measured_ratio-ideal_ratio)<0.02
		for result in current_results:ok=ok and float(result.gap_error)<0.02 and absf(result.speed-result.capsule_speed)<0.5
		if not ok:
			print("RIGID_LAB_CHECK FAIL");get_tree().quit(1);return
		if smoke_round==0:
			first_ratio=measured_ratio;smoke_round=1;radius=0.35;reset_trial();return
		ok=absf(first_ratio-measured_ratio)<0.002
		print("RIGID_LAB_CHECK ", "PASS" if ok else "FAIL", " rounds=2")
		get_tree().quit(0 if ok else 1)
