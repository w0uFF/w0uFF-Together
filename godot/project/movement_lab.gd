extends Node3D
## Original primitive sandbox to calibrate movement, not a reconstruction of Chaos.
## Distances in metres. Only gravity/jump/pad timing come from decoded vanilla data.
const TICK_HZ := 240
const GRAVITY := 26.0
const JUMP_DELTA_V := 12.75
const PAD_DELTA_V := 30.0
const PAD_DELAY_TICKS := 3 # ceil(0.01 * 240); actual UE frame placement needs calibration.
const PAD_COOLDOWN_TICKS := 72
const MAX_FALL := 35.0
const START := Vector3(0, 0.96, 3.0)
const PAD_CENTER := Vector3(0, 0, -7.0)
# These horizontal controls are deliberately provisional, not claimed native constants.
@export var calibration_ground_speed := 7.0
@export var calibration_ground_acceleration := 28.0
@export var calibration_air_acceleration := 8.0
var player: CharacterBody3D
var camera: Camera3D
var hud: Label
var mode_label: Label
var tick := 0
var pad_due := -1
var pad_ready := 0
var touching_pad := false
var yaw := 0.0
var pitch := -0.12
var pending_mouse := Vector2.ZERO
var mode := "MANUAL"
var replay_index := 0
var recording: Array[Dictionary] = []
var replay: Array[Dictionary] = []
var digest_rows: PackedStringArray = []
var smoke := false
var pad_contacts := 0
var pad_impulses := 0
var max_altitude := 0.0
var smoke_duration := 900
var warmup_ticks := 0
var smoke_round := 0
var smoke_first_hash := ""

func _ready() -> void:
	Engine.physics_ticks_per_second=TICK_HZ
	smoke="--smoke-lab" in OS.get_cmdline_user_args()
	build_scene()
	reset_run()
	if smoke:
		mode="SCRIPTED SMOKE"
		for i in range(smoke_duration):
			replay.append({"move_x":0.0,"move_y":1.0 if i<480 else 0.0,"jump":false,"mouse_x":0.0,"mouse_y":0.0})

func make_box(pos: Vector3, dimensions: Vector3, color: Color, solid: bool) -> void:
	var mesh:=BoxMesh.new();mesh.size=dimensions
	var visual:=MeshInstance3D.new();visual.mesh=mesh
	var mat:=StandardMaterial3D.new();mat.albedo_color=color;visual.material_override=mat
	if solid:
		var body:=StaticBody3D.new();body.position=pos;add_child(body);body.add_child(visual)
		var sh:=BoxShape3D.new();sh.size=dimensions;var col:=CollisionShape3D.new();col.shape=sh;body.add_child(col)
	else:
		visual.position=pos;add_child(visual)

func build_scene() -> void:
	var env:=WorldEnvironment.new();env.environment=Environment.new();env.environment.background_mode=Environment.BG_COLOR;env.environment.background_color=Color("71879d");env.environment.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR;env.environment.ambient_light_color=Color("ccd9e9");env.environment.ambient_light_energy=0.6;add_child(env)
	var sun:=DirectionalLight3D.new();sun.rotation_degrees=Vector3(-50,-32,0);sun.light_energy=1.1;sun.shadow_enabled=true;add_child(sun)
	make_box(Vector3(0,-0.5,-4),Vector3(24,1,32),Color("3a495a"),true)
	for z in range(-18,10,2):make_box(Vector3(0,0.008,z),Vector3(22,0.01,0.025),Color("657583"),false)
	make_box(PAD_CENTER+Vector3(0,0.022,0),Vector3(3.2,0.04,3.2),Color("ecaf57"),false)
	make_box(Vector3(0,8,-17),Vector3(6,0.6,4),Color("4cb9b3"),true)
	make_box(Vector3(8,14,-10),Vector3(5,0.6,5),Color("4cb9b3"),true)
	camera=Camera3D.new();camera.fov=85;camera.current=true;add_child(camera)
	var canvas:=CanvasLayer.new();add_child(canvas)
	var panel:=PanelContainer.new();panel.position=Vector2(20,20);panel.custom_minimum_size=Vector2(460,0);canvas.add_child(panel)
	var margin:=MarginContainer.new();for k in ["margin_top","margin_bottom","margin_left","margin_right"]:margin.add_theme_constant_override(k,12)
	panel.add_child(margin);var content:=VBoxContainer.new();margin.add_child(content)
	mode_label=Label.new();mode_label.add_theme_font_size_override("font_size",22);content.add_child(mode_label)
	hud=Label.new();hud.add_theme_font_size_override("font_size",16);content.add_child(hud)
	var help:=Label.new();help.text="WASD / Space  •  mouse aim  •  R reset\nF5 start/finish recording  •  F6 replay last recording\nEsc release cursor  •  F2 return to browser\nResearch approximation — not an official TAS run";content.add_child(help)
	if not smoke:Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

func create_player() -> void:
	player=CharacterBody3D.new();player.floor_snap_length=0.12;player.floor_max_angle=acos(0.7);add_child(player)
	var capsule:=CapsuleShape3D.new();capsule.height=1.85;capsule.radius=0.34
	var shape:=CollisionShape3D.new();shape.shape=capsule;player.add_child(shape)
	var cap_mesh:=CapsuleMesh.new();cap_mesh.height=capsule.height;cap_mesh.radius=capsule.radius
	var character:=MeshInstance3D.new();character.mesh=cap_mesh;var mat:=StandardMaterial3D.new();mat.albedo_color=Color("b8a5ee");character.material_override=mat;player.add_child(character)

func reset_run() -> void:
	# A new body avoids stale CharacterBody contact/cache state from the previous trial.
	if is_instance_valid(player):
		remove_child(player)
		player.queue_free()
	create_player()
	player.global_position=START;player.velocity=Vector3.ZERO
	tick=0;pad_due=-1;pad_ready=0;touching_pad=false;yaw=0;pitch=-0.12;pending_mouse=Vector2.ZERO;pad_contacts=0;pad_impulses=0;max_altitude=0;replay_index=0;digest_rows.clear();warmup_ticks=30

func _unhandled_input(event: InputEvent) -> void:
	if smoke:return
	if event is InputEventMouseMotion and Input.mouse_mode==Input.MOUSE_MODE_CAPTURED: pending_mouse+=event.relative
	if event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_LEFT:Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	if event is InputEventKey and event.pressed and not event.echo:
		match event.physical_keycode:
			KEY_ESCAPE:Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			KEY_R:mode="MANUAL";reset_run()
			KEY_F2:Input.mouse_mode=Input.MOUSE_MODE_VISIBLE;get_tree().change_scene_to_file("res://Main.tscn")
			KEY_F5:
				if mode=="RECORDING":mode="MANUAL";save_recording()
				else:recording.clear();reset_run();mode="RECORDING"
			KEY_F6:
				load_recording()
				if not replay.is_empty():
					reset_run()
					mode="REPLAY"

func manual_input() -> Dictionary:
	var captured:=Input.mouse_mode==Input.MOUSE_MODE_CAPTURED
	var row={"move_x":float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)) if captured else 0.0,"move_y":float(Input.is_physical_key_pressed(KEY_W))-float(Input.is_physical_key_pressed(KEY_S)) if captured else 0.0,"jump":captured and Input.is_physical_key_pressed(KEY_SPACE),"mouse_x":pending_mouse.x,"mouse_y":pending_mouse.y}
	pending_mouse=Vector2.ZERO;return row

func _physics_process(delta: float) -> void:
	# Settle floor contact after each reset before recording/replaying the first tick.
	if warmup_ticks>0:
		player.velocity=Vector3(0,-1,0)
		player.move_and_slide()
		warmup_ticks-=1
		pending_mouse=Vector2.ZERO
		mode_label.text="WOUFF / MOVEMENT LAB — settling start"
		return
	var row:Dictionary
	if mode=="SCRIPTED SMOKE" or mode=="REPLAY":
		if replay_index>=replay.size():
			if smoke:
				var digest:=str("\n".join(digest_rows)).sha256_text()
				print("MOVEMENT_LAB_SMOKE ","round=",smoke_round," pad_contacts=",pad_contacts," pad_impulses=",pad_impulses," apex_m=",max_altitude," replay_sha256=",digest)
				if pad_contacts<1 or pad_impulses<1 or max_altitude<3.0:
					get_tree().quit(2);return
				if smoke_round==0:
					smoke_first_hash=digest;smoke_round=1;reset_run();return
				get_tree().quit(0 if smoke_first_hash==digest else 3);return
			mode="MANUAL";return
		row=replay[replay_index];replay_index+=1
	else:
		row=manual_input();if mode=="RECORDING":recording.append(row.duplicate())
	yaw-=float(row.mouse_x)*0.0025;pitch=clampf(pitch-float(row.mouse_y)*0.0025,-0.8,0.45)
	var movement:=Vector2(float(row.move_x),float(row.move_y)).limit_length(1.0)
	var desired:=Vector3(movement.x,0,-movement.y).rotated(Vector3.UP,yaw)*calibration_ground_speed
	var grounded:=player.is_on_floor()
	var pos:=player.position
	# Detect entry rather than repeatedly firing while standing on a pad.
	var on_pad:=grounded and absf(pos.x-PAD_CENTER.x)<1.6 and absf(pos.z-PAD_CENTER.z)<1.6
	var event_name:=""
	if on_pad and not touching_pad and tick>=pad_ready:
		player.velocity=Vector3.ZERO;pad_due=tick+PAD_DELAY_TICKS;pad_ready=tick+PAD_COOLDOWN_TICKS;pad_contacts+=1;event_name="pad reset"
	touching_pad=on_pad
	var accel:=calibration_ground_acceleration if grounded else calibration_air_acceleration
	player.velocity.x=move_toward(player.velocity.x,desired.x,accel*delta);player.velocity.z=move_toward(player.velocity.z,desired.z,accel*delta)
	if bool(row.jump) and grounded:player.velocity.y=JUMP_DELTA_V;event_name+=" jump"
	if tick==pad_due:player.velocity.y+=PAD_DELTA_V;pad_impulses+=1;pad_due=-1;event_name+=" pad impulse"
	if not grounded or player.velocity.y>0:player.velocity.y=maxf(-MAX_FALL,player.velocity.y-GRAVITY*delta)
	player.move_and_slide();max_altitude=maxf(max_altitude,player.global_position.y)
	if smoke or mode=="REPLAY":digest_rows.append("%d|%.6f|%.6f|%.6f|%.6f|%.6f|%.6f|%s"%[tick,player.position.x,player.position.y,player.position.z,player.velocity.x,player.velocity.y,player.velocity.z,event_name])
	if player.position.y < -15 and not smoke:reset_run()
	var look:=Vector3(0,0,-1).rotated(Vector3.UP,yaw)
	camera.position=player.position-look*6+Vector3(0,3.0,0);camera.look_at(player.position+look*2+Vector3(0,1.0+pitch*3,0))
	mode_label.text="WOUFF  /  MOVEMENT LAB    —    "+mode
	hud.text="Tick %d  •  %d Hz\nW:%d  A:%d  S:%d  D:%d  SPACE:%d\nMouse Δ %.1f / %.1f   yaw %.1f°\nHeight %.2f m  •  speed %.2f m/s  •  vertical %.2f\nGround %s  •  pad contact %d  impulse %d  %s"%[tick,TICK_HZ,int(movement.y>0),int(movement.x<0),int(movement.y<0),int(movement.x>0),int(bool(row.jump)),float(row.mouse_x),float(row.mouse_y),rad_to_deg(yaw),player.position.y,player.velocity.length(),player.velocity.y,"yes" if grounded else "no",pad_contacts,pad_impulses,event_name]
	tick+=1

func save_recording() -> void:
	var f:=FileAccess.open("user://movement_lab_replay.json",FileAccess.WRITE)
	if f:f.store_string(JSON.stringify({"version":1,"tick_hz":TICK_HZ,"map":"primitive_lab","inputs":recording}))

func load_recording() -> void:
	replay.clear();if not FileAccess.file_exists("user://movement_lab_replay.json"):return
	var data:Variant=JSON.parse_string(FileAccess.get_file_as_string("user://movement_lab_replay.json"))
	if not data is Dictionary or data.get("version")!=1 or data.get("tick_hz")!=TICK_HZ or data.get("map")!="primitive_lab":return
	var frames:Variant=data.get("inputs",[])
	if not frames is Array or frames.size()>TICK_HZ*7200:return
	for f in frames:
		if not f is Dictionary or not f.has_all(["move_x","move_y","jump","mouse_x","mouse_y"]):replay.clear();return
		if not f.jump is bool:replay.clear();return
		for k in ["move_x","move_y","mouse_x","mouse_y"]:
			if not (f[k] is float or f[k] is int) or not is_finite(float(f[k])):replay.clear();return
		if absf(float(f.move_x))>1 or absf(float(f.move_y))>1 or absf(float(f.mouse_x))>100000 or absf(float(f.mouse_y))>100000:replay.clear();return
		replay.append(f)
