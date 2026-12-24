extends Node3D
## Original primitive sandbox to calibrate movement, not a reconstruction of Chaos.
## Distances in metres. Only gravity/jump/pad timing come from decoded vanilla data.
const GhostArchive = preload("res://ghost_archive.gd")
const InputOverlay = preload("res://input_overlay.gd")
const PracticeMinimap = preload("res://practice_minimap.gd")
const AirControl = preload("res://air_control.gd")
const PrivateAudio = preload("res://private_audio.gd")
const RouteSearch = preload("res://route_search.gd")
const RouteReference = preload("res://route_reference.gd")
const ReplayClock = preload("res://replay_clock.gd")
const ReplayArchive = preload("res://replay_archive.gd")
const RunComparison = preload("res://run_comparison.gd")
const TICK_HZ := 240
const GRAVITY := 26.0
const JUMP_DELTA_V := 12.75
const PAD_DELTA_V := 30.0
const PAD_DELAY_TICKS := 3 # ceil(0.01 * 240); actual UE frame placement needs calibration.
const PAD_COOLDOWN_TICKS := 72
const LAB_DEMO_JUMP_TICK := 321 # Measured synthetic lab sequence; NOT a native-game timing.
# Fit of one owner-supplied historical native session; profile is unverified.
const OBSERVED_GRAVITY := 17.2288063232
const OBSERVED_DAMPING := 0.09810184625
const OBSERVED_LAUNCH := 8.3274066162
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
var ghost_frames: Array = []
var ghost_runs: Array[Dictionary] = []
var ghost_nodes: Array[MeshInstance3D] = []
var ghost_label: Label
var ghost_enabled := true
var ghost_limit := 10
var ghost_status := ""
var sweep_mode := false
var sweep_results: Array[Dictionary] = []
var sweep_offset := -1000 # baseline without jump
var sweep_base_tick := -1
var first_contact_tick := -1
var air_smoke := false
var observed_smoke := false
var observed_start_y := 0.0
var observed_launch_v := 0.0
var observed_jumps := 0
var movement_model := "legacy"
var air_accel_ticks := 0
var air_blocked_ticks := 0
var air_peak_speed := 0.0
var air_quantized_rows: PackedStringArray = []
var air_projection := 0.0
var air_limit := 0.0
var ghost_smoke := false
var ghost_test_directory := ""
var jump_audio: Array[AudioStreamWAV]=[]
var foot_audio: Array[AudioStreamWAV]=[]
var effect_player: AudioStreamPlayer3D
var foot_player: AudioStreamPlayer3D
var foot_distance := 0.0
var local_audio_enabled := true
var route_search_mode := false
var route_goal_body: StaticBody3D
var route_candidates: Array[Dictionary]=[]
var route_index := -1
var route_contact_tick := -1
var route_contact_position := Vector3.ZERO
var route_landing_tick := -1
var route_landing_error := INF
var route_successes := 0
var route_best: Dictionary={}
var route_retest := false
var route_refined := false
var route_failed := false
var route_initial_contact_position := Vector3.ZERO
var route_reference_smoke := false
var route_ghost_smoke := false
var route_comparison_smoke := false
var route_export_path := ""
var route_pose_frames: Array=[]
var route_reference: Dictionary={}
var route_ghost: MeshInstance3D
var route_ghost_on := false
var route_ghost_started := false
var route_ghost_tick := 0
var route_player_elapsed := 0
var route_player_finish := -1
var route_gap_observation: Dictionary={}
var replay_clock:=ReplayClock.new()
var chosen_ghost_names:=PackedStringArray()
var chosen_ghost_model: String=""
var playback_status: Label
var input_overlay: InputOverlay
var reference_input_overlay: InputOverlay
var reference_inputs: Array=[]
var reference_yaws:=PackedFloat64Array()
var reference_input_overlay_on:=false
var reference_input_ghost_turn_seen:=false
var practice_minimap: PracticeMinimap
var minimap_smoke:=false
var minimap_reference_seen:=false
var slow_reference_smoke:=false
var personal_replay_smoke:=false
var input_overlay_smoke:=false
var paired_run_smoke:=false
var input_overlay_turn_seen:=false
var step_reference_smoke:=false
var step_fixture_callbacks:=0


func _ready() -> void:
	Engine.physics_ticks_per_second=TICK_HZ
	sweep_mode="--pad-sweep" in OS.get_cmdline_user_args()
	air_smoke="--smoke-air" in OS.get_cmdline_user_args()
	if air_smoke:movement_model="projection_air"
	observed_smoke="--smoke-observed" in OS.get_cmdline_user_args()
	if observed_smoke:movement_model="observed_vertical";smoke_duration=240
	ghost_smoke="--smoke-ghosts" in OS.get_cmdline_user_args()
	route_search_mode="--route-sweep" in OS.get_cmdline_user_args()
	if route_search_mode:
		smoke_duration=RouteSearch.DURATION
		for arg in OS.get_cmdline_user_args():
			if arg.begins_with("--route-export="):route_export_path=arg.trim_prefix("--route-export=")
	slow_reference_smoke="--smoke-slow-reference" in OS.get_cmdline_user_args()
	step_reference_smoke="--smoke-step-reference" in OS.get_cmdline_user_args()
	personal_replay_smoke="--smoke-personal-replay" in OS.get_cmdline_user_args()
	input_overlay_smoke="--smoke-input-overlay" in OS.get_cmdline_user_args()
	paired_run_smoke="--smoke-paired-run" in OS.get_cmdline_user_args()
	minimap_smoke="--smoke-practice-minimap" in OS.get_cmdline_user_args()
	route_reference_smoke="--smoke-route-reference" in OS.get_cmdline_user_args() or slow_reference_smoke or step_reference_smoke or personal_replay_smoke or input_overlay_smoke or minimap_smoke or paired_run_smoke
	if route_reference_smoke:smoke_duration=RouteSearch.DURATION
	route_ghost_smoke="--smoke-route-ghost" in OS.get_cmdline_user_args()
	route_comparison_smoke="--smoke-route-comparison" in OS.get_cmdline_user_args()
	smoke="--smoke-lab" in OS.get_cmdline_user_args() or ghost_smoke or sweep_mode or air_smoke or observed_smoke or route_search_mode or route_reference_smoke or route_ghost_smoke or route_comparison_smoke
	if ghost_smoke:
		ghost_test_directory="user://ghost_smoke_%d_%d" %[Time.get_ticks_usec(),randi()]
	build_scene()
	route_reference=RouteReference.load_reference()
	var ref_data:=ReplayArchive.synthetic_reference_data(route_reference)
	if not ref_data.is_empty():
		reference_inputs=ref_data.inputs
		var ref_yaw:=0.0
		for row in reference_inputs:
			ref_yaw-=float(row.mouse_x)*0.0025
			reference_yaws.append(rad_to_deg(ref_yaw))
	if (route_reference_smoke or route_ghost_smoke or route_comparison_smoke) and route_reference.is_empty():print("ROUTE_REFERENCE_MISSING");get_tree().quit(29);return
	if not smoke:
		var candidate:Variant=get_tree().get_meta("selected_ghost_names",PackedStringArray())
		var candidate_model:=str(get_tree().get_meta("selected_ghost_model",""))
		get_tree().remove_meta("selected_ghost_names");get_tree().remove_meta("selected_ghost_model")
		if candidate is PackedStringArray and not candidate.is_empty() and candidate_model in GhostArchive.MODELS:
			chosen_ghost_names=candidate;chosen_ghost_model=candidate_model;movement_model=candidate_model
		refresh_ghosts()
		jump_audio=PrivateAudio.load_clips(PrivateAudio.JUMPS)
		foot_audio=PrivateAudio.load_clips(PrivateAudio.FOOTSTEPS)
		effect_player=AudioStreamPlayer3D.new();effect_player.volume_db=-10;add_child(effect_player)
		foot_player=AudioStreamPlayer3D.new();foot_player.volume_db=-15;add_child(foot_player)
		create_route_ghost()
	reset_run()
	if not smoke:
		var selected_path: String=str(get_tree().get_meta("selected_replay_path",""))
		get_tree().remove_meta("selected_replay_path")
		if not selected_path.is_empty():
			if load_recording(selected_path):reset_run();mode="REPLAY"
			else:ghost_status="Selected replay could not be validated."
	if route_ghost_smoke:run_route_ghost_smoke();return
	if route_comparison_smoke:
		create_route_ghost();route_ghost_on=true;reference_input_overlay_on=true;mode="MANUAL";load_route_reference();return
	if smoke:
		mode="SCRIPTED SMOKE"
		if route_reference_smoke:
			mode="SCRIPTED ROUTE DEMO"
			if personal_replay_smoke:
				var data:=ReplayArchive.synthetic_reference_data()
				var path:=ReplayArchive.save(data.inputs,"legacy","user://replay_fixture_%d"%Time.get_ticks_usec())
				if path.is_empty() or not load_recording(path):get_tree().quit(35);return
			else:load_route_reference()
			if slow_reference_smoke:replay_clock.stride=4
			if step_reference_smoke:replay_clock.paused=true
		elif air_smoke:load_air_trial()
		elif observed_smoke:load_observed_trial()
		else:load_pad_trial(-1)

func load_observed_trial() -> void:
	replay.clear()
	for i in range(smoke_duration):
		replay.append({"move_x":0.0,"move_y":0.0,"jump":i==0,"mouse_x":0.0,"mouse_y":0.0})

func load_air_trial() -> void:
	replay.clear()
	for i in range(smoke_duration):
		replay.append({"move_x":-1.0 if i>=322 and i<520 else 0.0,"move_y":1.0 if i<322 or (i>=520 and i<625) else 0.0,"jump":false,"mouse_x":0.0,"mouse_y":0.0})

func load_pad_trial(jump_tick: int) -> void:
	replay.clear()
	for i in range(smoke_duration):
		replay.append({"move_x":0.0,"move_y":1.0 if i<480 else 0.0,"jump":i==jump_tick,"mouse_x":0.0,"mouse_y":0.0})

func finish_sweep_trial(digest: String) -> void:
	sweep_results.append({"offset":sweep_offset,"contact":first_contact_tick,"contacts":pad_contacts,"impulses":pad_impulses,"apex":max_altitude,"digest":digest})
	print("PAD_SWEEP_TRIAL offset=",sweep_offset," contact_tick=",first_contact_tick," impulses=",pad_impulses," apex_m=",max_altitude," hash=",digest)
	if sweep_offset==-1000:
		if pad_impulses<1 or first_contact_tick<0:get_tree().quit(13);return
		sweep_base_tick=first_contact_tick
		sweep_offset=-8
	elif sweep_offset<8:
		sweep_offset+=1
	else:
		var best:Dictionary=sweep_results[0]
		for result in sweep_results:
			if int(result.impulses)>0 and float(result.apex)>float(best.apex):best=result
		print("PAD_SWEEP_RESULT trials=",sweep_results.size()," baseline_contact=",sweep_base_tick," best_offset=",best.offset," best_apex_m=",best.apex," baseline_apex_m=",sweep_results[0].apex," sequence_sha256=",best.digest)
		get_tree().quit(0 if sweep_results.size()==18 else 14)
		return
	reset_run()
	load_pad_trial(sweep_base_tick+sweep_offset)

func finish_route_trial(digest: String) -> void:
	if route_index<0:
		if pad_impulses<1 or first_contact_tick<0:get_tree().quit(25);return
		route_contact_tick=first_contact_tick
		route_contact_position=route_initial_contact_position
		route_candidates=RouteSearch.candidates(route_contact_position,route_goal_body.position)
		print("ROUTE_SWEEP_BEGIN trials=",route_candidates.size()," contact=",route_contact_tick," goal=upper_right_platform")
		route_index=0
	elif route_retest:
		var same:=route_landing_tick==int(route_best.landing_tick) and pad_impulses==1 and digest==str(route_best.digest)
		print("ROUTE_SWEEP_RETEST ", "PASS" if same else "FAIL", " landing_tick=",route_landing_tick," hash=",digest)
		if same and not route_export_path.is_empty():
			var p:=player.position
			var data={"version":1,"map":"primitive_lab","model":"legacy","contact_tick":route_contact_tick,
				"landing_tick":route_landing_tick,"parameters":{"turn":route_best.turn,"jump_offset":route_best.jump_offset,"hold":route_best.hold},
				"digest":digest,"frames":route_pose_frames,"landing_position":[p.x,p.y,p.z]}
			var payload:=JSON.stringify(data)
			if RouteReference.decode(payload).is_empty() or FileAccess.file_exists(route_export_path):
				print("ROUTE_REFERENCE_EXPORT_REFUSED");get_tree().quit(30);return
			var f:=FileAccess.open(route_export_path,FileAccess.WRITE)
			if not f:get_tree().quit(30);return
			f.store_string(payload);f.close();print("ROUTE_REFERENCE_EXPORTED poses=",route_pose_frames.size())
		get_tree().quit(0 if same else 27);return
	else:
		if route_landing_tick>=0 and pad_impulses==1:
			route_successes+=1
			var result:=route_candidates[route_index].duplicate()
			result["landing_tick"]=route_landing_tick;result["error"]=route_landing_error;result["digest"]=digest
			if RouteSearch.is_better(result,route_best):route_best=result
		route_index+=1
		if route_index%10==0:print("ROUTE_SWEEP_PROGRESS ",route_index,"/",route_candidates.size()," successes=",route_successes)
	if route_index>=route_candidates.size() and not route_refined and not route_best.is_empty():
		route_refined=true
		var fine:=RouteSearch.refine(route_best,route_candidates)
		if fine.is_empty():print("ROUTE_SWEEP_REFINE_FAIL");get_tree().quit(28);return
		route_candidates.append_array(fine)
		print("ROUTE_SWEEP_REFINE additional=",fine.size())
	if route_index>=route_candidates.size():
		if route_best.is_empty():
			print("ROUTE_SWEEP_RESULT none trials=",route_candidates.size());get_tree().quit(26);return
		print("ROUTE_SWEEP_RESULT trials=",route_candidates.size()," successes=",route_successes," contact=",route_contact_tick,
			" turn=",route_best.turn," jump_offset=",route_best.jump_offset," hold=",route_best.hold,
			" landing_tick=",route_best.landing_tick," error_m=",route_best.error," hash=",route_best.digest)
		route_retest=true
	reset_run()
	replay=RouteSearch.inputs(route_contact_tick,route_best if route_retest else route_candidates[route_index])

func make_box(pos: Vector3, dimensions: Vector3, color: Color, solid: bool) -> StaticBody3D:
	var mesh:=BoxMesh.new();mesh.size=dimensions
	var visual:=MeshInstance3D.new();visual.mesh=mesh
	var mat:=StandardMaterial3D.new();mat.albedo_color=color;visual.material_override=mat
	if solid:
		var body:=StaticBody3D.new();body.position=pos;add_child(body);body.add_child(visual)
		var sh:=BoxShape3D.new();sh.size=dimensions;var col:=CollisionShape3D.new();col.shape=sh;body.add_child(col)
		return body
	else:
		visual.position=pos;add_child(visual)
	return null

func build_scene() -> void:
	var env:=WorldEnvironment.new();env.environment=Environment.new();env.environment.background_mode=Environment.BG_COLOR;env.environment.background_color=Color("71879d");env.environment.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR;env.environment.ambient_light_color=Color("ccd9e9");env.environment.ambient_light_energy=0.6;add_child(env)
	var sun:=DirectionalLight3D.new();sun.rotation_degrees=Vector3(-50,-32,0);sun.light_energy=1.1;sun.shadow_enabled=true;add_child(sun)
	var arena_centre:=Vector3(0,-0.5,-4);var arena_size:=Vector3(24,1,32)
	var pad_centre:=PAD_CENTER+Vector3(0,0.022,0);var pad_size:=Vector3(3.2,0.04,3.2)
	var upper_centre:=Vector3(0,8,-17);var upper_size:=Vector3(6,0.6,4)
	var target_centre:=Vector3(8,14,-10);var target_size:=Vector3(5,0.6,5)
	make_box(arena_centre,arena_size,Color("3a495a"),true)
	for z in range(-18,10,2):make_box(Vector3(0,0.008,z),Vector3(22,0.01,0.025),Color("657583"),false)
	make_box(pad_centre,pad_size,Color("ecaf57"),false)
	make_box(upper_centre,upper_size,Color("4cb9b3"),true)
	route_goal_body=make_box(target_centre,target_size,Color("4cb9b3"),true)
	camera=Camera3D.new();camera.fov=85;camera.current=true;add_child(camera)
	var canvas:=CanvasLayer.new();add_child(canvas)
	input_overlay=InputOverlay.new();canvas.add_child(input_overlay)
	reference_input_overlay=InputOverlay.new();canvas.add_child(reference_input_overlay)
	reference_input_overlay.offset_top=-360;reference_input_overlay.offset_bottom=-194
	reference_input_overlay.visible=false
	practice_minimap=PracticeMinimap.new();canvas.add_child(practice_minimap)
	practice_minimap.configure(arena_centre,arena_size,[
		{"centre":pad_centre,"size":pad_size,"colour":Color("ecaf57"),"label":"PAD"},
		{"centre":upper_centre,"size":upper_size,"colour":Color("4cb9b3"),"label":"%.1fm" % (upper_centre.y+upper_size.y/2)},
		{"centre":target_centre,"size":target_size,"colour":Color("75ddd5"),"label":"GOAL"}])
	var panel:=PanelContainer.new();panel.position=Vector2(20,20);panel.custom_minimum_size=Vector2(460,0);canvas.add_child(panel)
	var margin:=MarginContainer.new();for k in ["margin_top","margin_bottom","margin_left","margin_right"]:margin.add_theme_constant_override(k,12)
	panel.add_child(margin);var content:=VBoxContainer.new();margin.add_child(content)
	mode_label=Label.new();mode_label.add_theme_font_size_override("font_size",22);content.add_child(mode_label)
	hud=Label.new();hud.add_theme_font_size_override("font_size",16);content.add_child(hud)
	ghost_label=Label.new();ghost_label.add_theme_font_size_override("font_size",14);content.add_child(ghost_label)
	playback_status=Label.new();playback_status.add_theme_font_size_override("font_size",14);content.add_child(playback_status)
	var help:=Label.new();help.text="WASD / Space  •  mouse aim  •  R reset\nF5 record/save  •  F6 replay  •  F7 toggle ghosts\nF8 automatic ghosts (1/3/5/10)  •  Esc release cursor\nF9 boost demo  •  F10 baseline  •  F11 air model  •  F12 measured vertical\nF2 browser  •  F3 TAS demo  •  F4 TAS ghost  •  M mute effects  •  I input overlay  •  J TAS inputs  •  V map\nScripted playback: [ / ] speed  •  P pause  •  . single tick\nResearch approximation — not an official TAS run";content.add_child(help)
	if not smoke:Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

func create_player() -> void:
	player=CharacterBody3D.new();player.floor_snap_length=0.12;player.floor_max_angle=acos(0.7);add_child(player)
	var capsule:=CapsuleShape3D.new();capsule.height=1.85;capsule.radius=0.34
	var shape:=CollisionShape3D.new();shape.shape=capsule;player.add_child(shape)
	var cap_mesh:=CapsuleMesh.new();cap_mesh.height=capsule.height;cap_mesh.radius=capsule.radius
	var character:=MeshInstance3D.new();character.mesh=cap_mesh;var mat:=StandardMaterial3D.new();mat.albedo_color=Color("b8a5ee");character.material_override=mat;player.add_child(character)

func reset_run() -> void:
	if is_instance_valid(input_overlay):input_overlay.reset()
	if is_instance_valid(reference_input_overlay):reference_input_overlay.reset();reference_input_overlay.source_status.text="TAS INPUTS · READY"
	# A new body avoids stale CharacterBody contact/cache state from the previous trial.
	if is_instance_valid(player):
		remove_child(player)
		player.queue_free()
	create_player()
	player.global_position=START;player.velocity=Vector3.ZERO
	if is_instance_valid(practice_minimap):practice_minimap.set_frame(START,0.0,[],{})
	tick=0;replay_clock.reset();step_fixture_callbacks=0;route_pose_frames.clear();route_ghost_tick=0;route_player_elapsed=0;route_player_finish=-1;route_gap_observation.clear();route_ghost_started=false;route_landing_tick=-1;route_failed=false;route_landing_error=INF;route_initial_contact_position=Vector3.ZERO;foot_distance=0;observed_jumps=0;observed_launch_v=0;observed_start_y=0;air_accel_ticks=0;air_blocked_ticks=0;air_peak_speed=0;air_quantized_rows.clear();air_projection=0;air_limit=0;first_contact_tick=-1;pad_due=-1;pad_ready=0;touching_pad=false;yaw=0;pitch=-0.12;pending_mouse=Vector2.ZERO;pad_contacts=0;pad_impulses=0;max_altitude=0;replay_index=0;digest_rows.clear();warmup_ticks=30

func _unhandled_input(event: InputEvent) -> void:
	if smoke:return
	if event is InputEventMouseMotion and Input.mouse_mode==Input.MOUSE_MODE_CAPTURED: pending_mouse+=event.relative
	if event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_LEFT:Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	if event is InputEventKey and event.pressed and not event.echo:
		match event.physical_keycode:
			KEY_ESCAPE:Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			KEY_R:
				if mode=="RECORDING":ghost_status="Recording discarded (reset)."
				mode="MANUAL";reset_run()
			KEY_F7:
				ghost_enabled=not ghost_enabled
				ghost_status="Ghosts on." if ghost_enabled else "Ghosts off."
			KEY_F8:
				var counts := [1,3,5,10]
				chosen_ghost_names.clear();chosen_ghost_model=""
				ghost_limit=counts[(counts.find(ghost_limit)+1)%counts.size()]
				ghost_status="Show up to %d ghosts." % ghost_limit
				refresh_ghosts()
			KEY_F2:Input.mouse_mode=Input.MOUSE_MODE_VISIBLE;get_tree().change_scene_to_file("res://Main.tscn")
			KEY_F3:
				if mode=="RECORDING":ghost_status="Save or reset the active recording first.";return
				if route_reference.is_empty():ghost_status="Synthetic TAS reference missing.";return
				movement_model="legacy";refresh_ghosts();reset_run();load_route_reference();mode="SCRIPTED ROUTE DEMO"
			KEY_F4:
				if route_reference.is_empty():ghost_status="Synthetic TAS reference missing.";return
				route_ghost_on=not route_ghost_on
				route_ghost_started=false;route_ghost_tick=0;route_player_elapsed=0;route_player_finish=-1;route_gap_observation.clear()
				ghost_status="Synthetic TAS ghost enabled. R to reset at the shared start." if route_ghost_on else "Synthetic TAS ghost disabled."
			KEY_F5:
				if mode=="RECORDING":mode="MANUAL";save_recording()
				else:recording.clear();ghost_frames.clear();reset_run();mode="RECORDING";ghost_status="Recording a new run."
			KEY_F11:
				if mode!="MANUAL":ghost_status="Reset or save before changing the research model.";return
				movement_model="legacy" if movement_model=="projection_air" else "projection_air"
				refresh_ghosts();reset_run();ghost_status="Air model changed; compatible ghost histories only."
			KEY_BRACKETLEFT:
				if scripted_playback():replay_clock.slower()
			KEY_BRACKETRIGHT:
				if scripted_playback():replay_clock.faster()
			KEY_P:
				if scripted_playback():replay_clock.paused=not replay_clock.paused;replay_clock.step_requested=false
			KEY_PERIOD:
				if scripted_playback():replay_clock.single_step()
			KEY_I:input_overlay.visible=not input_overlay.visible
			KEY_J:reference_input_overlay_on=not reference_input_overlay_on;update_reference_input_overlay()
			KEY_V:practice_minimap.visible=not practice_minimap.visible
			KEY_M:
				local_audio_enabled=not local_audio_enabled
				if not local_audio_enabled:
					effect_player.stop();foot_player.stop()
			KEY_F12:
				if mode!="MANUAL":ghost_status="Reset or save before changing the research model.";return
				movement_model="legacy" if movement_model=="observed_vertical" else "observed_vertical"
				refresh_ghosts();reset_run();ghost_status="Vertical session fit selected; pad is still synthetic." if movement_model=="observed_vertical" else "Legacy model selected; compatible ghost histories only."
			KEY_F9,KEY_F10:
				if mode=="RECORDING":ghost_status="Save or reset the active recording first.";return
				movement_model="legacy";refresh_ghosts()
				reset_run()
				load_pad_trial(LAB_DEMO_JUMP_TICK if event.physical_keycode==KEY_F9 else -1)
				mode="SCRIPTED LAB DEMO" if event.physical_keycode==KEY_F9 else "SCRIPTED BASELINE"
			KEY_F6:
				if mode=="RECORDING":ghost_status="Save or reset the active recording first.";return
				load_recording()
				if not replay.is_empty():
					reset_run()
					mode="REPLAY"

func scripted_playback() -> bool:
	return mode in ["REPLAY","SCRIPTED LAB DEMO","SCRIPTED BASELINE","SCRIPTED ROUTE DEMO"]

func update_playback_status() -> void:
	if not scripted_playback():
		playback_status.text="";return
	playback_status.text="Playback: %s • tick %d • %.3f simulated s" % [
		"PAUSED (.) Step" if replay_clock.paused else "%.1f%%"%(100.0/replay_clock.stride),tick,float(tick)/TICK_HZ]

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
		for ghost in ghost_nodes:ghost.visible=false
		if is_instance_valid(route_ghost):route_ghost.visible=false
		return
	if route_search_mode and (route_landing_tick>=0 or route_failed) and route_index>=0:
		finish_route_trial(str("\n".join(digest_rows)).sha256_text());return
	var row:Dictionary
	if route_comparison_smoke and route_player_finish>=0:
		var expected:=int(route_reference.landing_tick)+1
		var map_reference_ok: bool=not practice_minimap.tas.is_empty() and practice_minimap.tas.pos==route_ghost.position and practice_minimap.player_pos==player.position
		var reference_input_bounds_ok:=get_viewport().get_visible_rect().encloses(reference_input_overlay.get_global_rect()) and not reference_input_overlay.get_global_rect().intersects(input_overlay.get_global_rect()) and not reference_input_overlay.get_global_rect().intersects(practice_minimap.get_global_rect())
		var ok:=route_player_finish==expected and map_reference_ok and reference_input_ghost_turn_seen and reference_input_bounds_ok
		print("REFERENCE_INPUT_GHOST_SMOKE ","PASS" if reference_input_ghost_turn_seen and reference_input_bounds_ok else "FAIL"," exact_turn=true bounds=",reference_input_bounds_ok)
		print("PRACTICE_MINIMAP_REFERENCE ","PASS" if map_reference_ok else "FAIL")
		print("ROUTE_COMPARISON_SMOKE ", "PASS" if ok else "FAIL"," player_ticks=",route_player_finish," reference_ticks=",expected," gap_ticks=",route_player_finish-expected)
		get_tree().quit(0 if ok else 33);return
	if mode=="SCRIPTED ROUTE DEMO" and (route_landing_tick>=0 or replay_index>=replay.size()):
		finish_route_demo();return
	if step_reference_smoke:
		step_fixture_callbacks+=1
		if step_fixture_callbacks%3==1:replay_clock.single_step()
	update_playback_status()
	if scripted_playback() and (not smoke or slow_reference_smoke or step_reference_smoke):
		if not replay_clock.admit():return
	if route_comparison_smoke:
		if replay_index>=replay.size():print("ROUTE_COMPARISON_SMOKE FAIL no landing");get_tree().quit(34);return
		row=replay[replay_index];replay_index+=1
	elif mode in ["SCRIPTED SMOKE","REPLAY","SCRIPTED LAB DEMO","SCRIPTED BASELINE","SCRIPTED ROUTE DEMO"]:
		if replay_index>=replay.size():
			if smoke:
				var digest:=str("\n".join(digest_rows)).sha256_text()
				if route_search_mode:finish_route_trial(digest);return
				if sweep_mode:finish_sweep_trial(digest);return
				if observed_smoke:
					var height:=max_altitude-observed_start_y
					print("OBSERVED_VERTICAL_SMOKE round=",smoke_round," launch_m_s=",observed_launch_v," apex_delta_m=",height," hash=",digest)
					if observed_jumps!=1 or pad_contacts!=0 or observed_launch_v<8.2 or observed_launch_v>8.35 or height<1.7 or height>2.2:
						get_tree().quit(18);return
					if smoke_round==0:
						smoke_first_hash=digest;smoke_round=1;reset_run();load_observed_trial();return
					var fixture_dir="user://observed_model_smoke_%d_%d" %[Time.get_ticks_usec(),randi()]
					var fixture=[[0,0,0,0],[8,1,1,1]]
					for model in GhostArchive.MODELS:
						if GhostArchive.save(fixture,fixture_dir,model).is_empty():get_tree().quit(20);return
					for model in GhostArchive.MODELS:
						if GhostArchive.load_recent(fixture_dir,10,model).size()!=1:get_tree().quit(21);return
					print("OBSERVED_MODEL_GHOST_ISOLATION_OK")
					get_tree().quit(0 if smoke_first_hash==digest else 19);return
				print("MOVEMENT_LAB_SMOKE ","round=",smoke_round," pad_contacts=",pad_contacts," pad_impulses=",pad_impulses," apex_m=",max_altitude," replay_sha256=",digest)
				if air_smoke:
					print("AIR_RESEARCH_SMOKE round=",smoke_round," accel_ticks=",air_accel_ticks," blocked_ticks=",air_blocked_ticks," peak_m_s=",air_peak_speed," hash=",digest," mm_hash=",str("\n".join(air_quantized_rows)).sha256_text())
					if air_accel_ticks<1 or air_blocked_ticks<1 or air_peak_speed<7.0:get_tree().quit(15);return
					if smoke_round==1:
						var fixture_dir="user://air_model_smoke_%d_%d" %[Time.get_ticks_usec(),randi()]
						var fixture=[[0,0,0,0],[8,1,1,1]]
						if GhostArchive.save(fixture,fixture_dir,"legacy").is_empty() or GhostArchive.save(fixture,fixture_dir,"projection_air").is_empty():get_tree().quit(16);return
						if GhostArchive.load_recent(fixture_dir,10,"legacy").size()!=1 or GhostArchive.load_recent(fixture_dir,10,"projection_air").size()!=1:get_tree().quit(17);return
						print("AIR_MODEL_GHOST_ISOLATION_OK")
				if pad_contacts<1 or pad_impulses<1 or max_altitude<3.0:
					get_tree().quit(2);return
				if ghost_smoke:
					if GhostArchive.save(ghost_frames,ghost_test_directory).is_empty():get_tree().quit(4);return
					ghost_frames.clear()
				if smoke_round==0:
					smoke_first_hash=digest;smoke_round=1;reset_run();return
				if ghost_smoke:
					var runs:=GhostArchive.load_recent(ghost_test_directory)
					if runs.size()!=2:get_tree().quit(5);return
					if runs[0].frames!=runs[1].frames:get_tree().quit(6);return
					var points:Array=runs[0].frames
					var middle:=GhostArchive.sample(points,4)
					if not middle.is_equal_approx(GhostArchive.sample(points,0).lerp(GhostArchive.sample(points,8),0.5)):get_tree().quit(7);return
					refresh_ghosts(ghost_test_directory)
					tick=4
					update_ghosts()
					if ghost_nodes.size()!=2 or not ghost_nodes[0].visible or ghost_nodes[0].get_child_count()!=0:get_tree().quit(8);return
					update_practice_minimap()
					if practice_minimap.ghosts.size()!=2 or practice_minimap.ghosts[0].pos!=ghost_nodes[0].position:get_tree().quit(52);return
					if not GhostArchive.decode('{"version":1}').is_empty() or GhostArchive.valid_frames([[0,0,0,0],[9,0,0,0]]) or GhostArchive.valid_frames([[0,0,20000,0]]):get_tree().quit(9);return
					if not GhostArchive.save([[0,0,0]],ghost_test_directory).is_empty():get_tree().quit(10);return
					if GhostArchive.load_recent(ghost_test_directory,1).size()!=1:get_tree().quit(11);return
					ghost_enabled=false
					update_ghosts()
					if ghost_nodes[0].visible:get_tree().quit(12);return
					update_practice_minimap()
					if not practice_minimap.ghosts.is_empty():get_tree().quit(53);return
					print("PRACTICE_MINIMAP_GHOSTS PASS visible_pose=true hidden_removed=true")
					print("GHOST_LAB_SMOKE runs=",runs.size()," samples=",points.size()," collisionless=",ghost_nodes[0] is MeshInstance3D," validation=passed")
					chosen_ghost_names=PackedStringArray([str(runs[1].name)])
					chosen_ghost_model="legacy";ghost_enabled=true;refresh_ghosts(ghost_test_directory);update_ghosts()
					if ghost_nodes.size()!=1 or ghost_runs[0].name!=runs[1].name or not ghost_nodes[0].visible:get_tree().quit(49);return
					movement_model="projection_air";refresh_ghosts(ghost_test_directory)
					if not ghost_nodes.is_empty():get_tree().quit(50);return
					movement_model="legacy";chosen_ghost_names.clear();refresh_ghosts(ghost_test_directory)
					if ghost_nodes.size()!=2:get_tree().quit(51);return
					print("GHOST_SELECTED_LAB_SMOKE PASS exact_archive=true incompatible_hidden=true automatic_restored=true")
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
		if first_contact_tick<0:first_contact_tick=tick;route_initial_contact_position=pos
	touching_pad=on_pad
	if not grounded and movement_model=="projection_air":
		var horizontal:=Vector2(player.velocity.x,player.velocity.z)
		var wish:=Vector2(desired.x,desired.z)
		air_limit=AirControl.limit(player.velocity.y)
		air_projection=horizontal.dot(wish.normalized()) if not wish.is_zero_approx() else 0.0
		var force:=AirControl.acceleration(horizontal,player.velocity.y,wish)
		if not force.is_zero_approx():
			air_accel_ticks+=1
		elif not wish.is_zero_approx():
			air_blocked_ticks+=1
		horizontal+=force*delta
		player.velocity.x=horizontal.x;player.velocity.z=horizontal.y
		air_peak_speed=maxf(air_peak_speed,horizontal.length())
	else:
		var accel:=calibration_ground_acceleration if grounded else calibration_air_acceleration
		player.velocity.x=move_toward(player.velocity.x,desired.x,accel*delta);player.velocity.z=move_toward(player.velocity.z,desired.z,accel*delta)
	if bool(row.jump) and grounded:
		player.velocity.y=OBSERVED_LAUNCH if movement_model=="observed_vertical" else JUMP_DELTA_V
		event_name+=" jump"
		if observed_smoke:observed_jumps+=1;observed_start_y=pos.y
	if tick==pad_due:player.velocity.y+=PAD_DELTA_V;pad_impulses+=1;pad_due=-1;event_name+=" pad impulse"
	if not grounded or player.velocity.y>0:
		if movement_model=="observed_vertical":
			# Exact solution of fitted dv/dt = -g - lambda*v over a fixed tick.
			var terminal:=OBSERVED_GRAVITY/OBSERVED_DAMPING
			player.velocity.y=maxf(-MAX_FALL,(player.velocity.y+terminal)*exp(-OBSERVED_DAMPING*delta)-terminal)
		else:player.velocity.y=maxf(-MAX_FALL,player.velocity.y-GRAVITY*delta)
	if observed_smoke and observed_jumps==1 and observed_launch_v==0:observed_launch_v=player.velocity.y
	player.move_and_slide();max_altitude=maxf(max_altitude,player.global_position.y)
	if player.is_on_floor() and (((route_search_mode and route_index>=0) or mode=="SCRIPTED ROUTE DEMO") and route_landing_tick<0 and pad_impulses==1
		or (route_ghost_on and route_ghost_started and route_player_finish<0 and movement_model=="legacy" and mode in ["MANUAL","RECORDING"])):
		for i in player.get_slide_collision_count():
			var hit:=player.get_slide_collision(i)
			if hit.get_collider()==route_goal_body and hit.get_normal().y>0.7:
				if (route_search_mode and route_index>=0) or mode=="SCRIPTED ROUTE DEMO":
					route_landing_tick=tick
					route_landing_error=Vector2(player.position.x-route_goal_body.position.x,player.position.z-route_goal_body.position.z).length()
				else:route_player_finish=route_player_elapsed+1
				break
	if not smoke and local_audio_enabled:
		if event_name.contains(" jump") and not jump_audio.is_empty():
			effect_player.position=player.position;effect_player.stream=jump_audio[tick%jump_audio.size()];effect_player.play()
		if grounded and player.is_on_floor() and not foot_audio.is_empty():
			var d:=player.position-pos
			foot_distance+=Vector2(d.x,d.z).length()
			if foot_distance>=0.8:
				foot_distance=fmod(foot_distance,0.8);foot_player.position=player.position
				foot_player.stream=foot_audio[tick%foot_audio.size()];foot_player.play()
		elif not grounded:foot_distance=0.0
	if route_search_mode and route_index>=0 and route_landing_tick<0 and pad_impulses>=1 and tick>route_contact_tick+30:
		if player.position.y<-15 or pad_impulses>1 or (player.is_on_floor() and player.position.y<5):route_failed=true
	if smoke or mode in ["REPLAY","SCRIPTED ROUTE DEMO"]:digest_rows.append("%d|%.6f|%.6f|%.6f|%.6f|%.6f|%.6f|%s"%[tick,player.position.x,player.position.y,player.position.z,player.velocity.x,player.velocity.y,player.velocity.z,event_name])
	if route_search_mode:
		if route_retest and tick%GhostArchive.STRIDE==0:route_pose_frames.append([tick,player.position.x,player.position.y,player.position.z])
		tick+=1;return
	if air_smoke:
		air_quantized_rows.append("%d|%d|%d|%d|%d|%d|%d|%s" %[tick,roundi(player.position.x*1000),roundi(player.position.y*1000),roundi(player.position.z*1000),roundi(player.velocity.x*1000),roundi(player.velocity.y*1000),roundi(player.velocity.z*1000),event_name])
	if paired_run_smoke:recording.append(row.duplicate())
	if mode=="RECORDING" or ghost_smoke or paired_run_smoke:
		if tick%GhostArchive.STRIDE==0 and ghost_frames.size()<GhostArchive.MAX_SAMPLES:
			ghost_frames.append([tick,player.position.x,player.position.y,player.position.z])
		elif mode=="RECORDING" and ghost_frames.size()>=GhostArchive.MAX_SAMPLES:
			mode="MANUAL";save_recording();ghost_status="20-minute ghost limit reached. Run saved."
	if player.position.y < -15 and not smoke:
		if mode=="RECORDING":mode="MANUAL";save_recording();ghost_status="Fall detected. Run saved; reset to start."
		reset_run()
		return
	update_ghosts()
	if not smoke or route_comparison_smoke:update_route_ghost(movement,bool(row.jump))
	if practice_minimap.visible:update_practice_minimap()
	if minimap_smoke and replay_index==319:
		minimap_reference_seen=practice_minimap.player_pos==player.position and is_equal_approx(practice_minimap.player_yaw,yaw)
	var look:=Vector3(0,0,-1).rotated(Vector3.UP,yaw)
	camera.position=player.position-look*6+Vector3(0,3.0,0);camera.look_at(player.position+look*2+Vector3(0,1.0+pitch*3,0))
	mode_label.text="WOUFF  /  MOVEMENT LAB    —    "+mode
	input_overlay.set_row(movement,bool(row.jump),Vector2(float(row.mouse_x),float(row.mouse_y)),rad_to_deg(yaw),scripted_playback(),mode=="RECORDING")
	update_reference_input_overlay()
	if route_comparison_smoke and route_player_elapsed==319:
		reference_input_ghost_turn_seen=reference_input_overlay.visible and reference_input_overlay.source_status.text=="TAS INPUTS · GHOST TICK 318" and "+455.0" in reference_input_overlay.mouse_status.text
	if input_overlay_smoke and replay_index==319:
		input_overlay_turn_seen=absf(float(row.mouse_x)-455.0)<0.001 and "+455.0" in input_overlay.mouse_status.text and input_overlay.source_status.text=="INPUTS · REPLAY/TAS"
	hud.text="Tick %d  •  %d Hz\nHeight %.2f m  •  speed %.2f m/s  •  vertical %.2f\nGround %s  •  pad contact %d  impulse %d  %s"%[tick,TICK_HZ,player.position.y,player.velocity.length(),player.velocity.y,"yes" if grounded else "no",pad_contacts,pad_impulses,event_name]
	hud.text+="\nLocal effects: "+("mute" if not local_audio_enabled else "private WAV" if not jump_audio.is_empty() else "none loaded")
	hud.text+="\nModel: "+("projected air research" if movement_model=="projection_air" else "historical vertical fit" if movement_model=="observed_vertical" else "legacy approximation")
	if movement_model=="observed_vertical":hud.text+="\nObserved-session gravity %.2f m/s²; pad still synthetic." % OBSERVED_GRAVITY
	if movement_model=="projection_air":hud.text+="\nProjection %.2f / limit %.2f m/s" %[air_projection,air_limit]
	tick+=1

func load_route_reference() -> void:
	replay=RouteSearch.inputs(int(route_reference.contact_tick),route_reference.parameters)

func finish_route_demo() -> void:
	var p: Array=route_reference.landing_position
	var endpoint:=Vector3(p[0],p[1],p[2])
	var distance:=player.position.distance_to(endpoint)
	var digest:=str("\n".join(digest_rows)).sha256_text()
	var success:=route_landing_tick==int(route_reference.landing_tick) and pad_impulses==1 and distance<0.002
	if route_reference_smoke:
		print("ROUTE_REFERENCE_SMOKE ", "PASS" if success else "FAIL"," landing_tick=",route_landing_tick,
			" error_m=",distance," raw_hash_match=",digest==route_reference.digest," hash=",digest)
		if slow_reference_smoke or step_reference_smoke:
			print("REPLAY_CLOCK_SMOKE ", "PASS" if success and digest==route_reference.digest else "FAIL"," mode=","slow" if slow_reference_smoke else "step"," exact_digest=",digest==route_reference.digest)
			success=success and digest==route_reference.digest
		if input_overlay_smoke:
			input_overlay.set_row(Vector2(-1,1),true,Vector2(12,-5),20,false,true)
			var highlighted:=input_overlay.last_pressed==[true,true,false,false,true] and input_overlay.styles[0].bg_color==InputOverlay.KEY_ACTIVE and input_overlay.styles[2].bg_color==InputOverlay.KEY_IDLE
			input_overlay.reset()
			var cleared:=input_overlay.last_pressed==[false,false,false,false,false] and input_overlay.source_status.text=="INPUTS · READY"
			var overlay_rect:=input_overlay.get_global_rect()
			var panel_rect:Rect2=input_overlay.get_child(0).get_global_rect()
			var bounded:=get_viewport().get_visible_rect().encloses(overlay_rect) and get_viewport().get_visible_rect().encloses(panel_rect) and overlay_rect.size.x>=280 and overlay_rect.size.y>=160
			success=success and digest==route_reference.digest and input_overlay_turn_seen and highlighted and cleared and bounded
			print("INPUT_OVERLAY_SMOKE ","PASS" if success else "FAIL"," replay_mouse_455=",input_overlay_turn_seen," highlight=",highlighted," reset=",cleared," within_viewport=",bounded)
		if minimap_smoke:
			var r:=practice_minimap.map_rect()
			var origin_projection:=practice_minimap.project(Vector3.ZERO)
			var corner_projection:=practice_minimap.project(Vector3(-12,0,-20))
			var outside_projection:=practice_minimap.project(Vector3(90,0,-100))
			var projection_ok: bool=not origin_projection.outside and not corner_projection.outside and corner_projection.pixel.is_equal_approx(r.position) and outside_projection.outside and outside_projection.pixel.is_equal_approx(r.position+Vector2(r.size.x,0))
			var own: Array[Dictionary]=[]
			for i in 11:own.append({"pos":Vector3(i,2+i,0),"colour":Color(GhostArchive.COLOURS[i%10])})
			practice_minimap.set_frame(player.position,yaw,own,{"pos":Vector3(5,12,6)})
			var markers_ok: bool=practice_minimap.ghosts.size()==10 and practice_minimap.ghosts[0].pos==Vector3(0,2,0) and practice_minimap.tas.pos==Vector3(5,12,6)
			var bounds_ok:=get_viewport().get_visible_rect().encloses(practice_minimap.get_global_rect()) and not practice_minimap.get_global_rect().intersects(input_overlay.get_global_rect())
			practice_minimap.set_frame(START,0,[],{})
			var reset_ok:=practice_minimap.ghosts.is_empty() and practice_minimap.tas.is_empty() and practice_minimap.player_pos==START
			success=success and digest==route_reference.digest and minimap_reference_seen and projection_ok and markers_ok and bounds_ok and reset_ok
			print("PRACTICE_MINIMAP_SMOKE ","PASS" if success else "FAIL"," actual_player=",minimap_reference_seen," projection=",projection_ok," markers=",markers_ok," bounds=",bounds_ok," reset=",reset_ok)
		if paired_run_smoke:
			var dir:="user://paired_run_fixture_%d_%d"%[Time.get_ticks_usec(),randi()]
			var inputs_dir:=dir.path_join("inputs");var poses_dir:=dir.path_join("poses")
			var saved:=RunComparison.save_pair(recording,ghost_frames,"legacy",inputs_dir,poses_dir)
			var comparison:=RunComparison.prepare(saved.input_path,poses_dir) if not saved.input_path.is_empty() else {"error":"save failed"}
			var pair_ok: bool=not saved.pose_path.is_empty() and not comparison.has("error") and comparison.pose_status=="paired_recorded_samples"
			if pair_ok:
				pair_ok=comparison.personal.inputs.size()==712 and comparison.personal_poses.size()==route_reference.frames.size() and comparison.personal.inputs[318].mouse_x==455.0
				if pair_ok:
					for k in comparison.personal_poses.size():
						var a: Array=comparison.personal_poses[k];var b: Array=route_reference.frames[k]
						if int(a[0])!=int(b[0]) or Vector3(a[1],a[2],a[3]).distance_to(Vector3(b[1],b[2],b[3]))>0.0001:pair_ok=false;break
			var csv_path:=dir.path_join("comparison.csv")
			var csv_ok:=pair_ok and RunComparison.export_csv(csv_path,comparison) and not RunComparison.export_csv(csv_path,comparison)
			if csv_ok:
				var f:=FileAccess.open(csv_path,FileAccess.READ)
				var header:=f.get_csv_line()
				var first:=f.get_csv_line()
				var turn:=PackedStringArray();var last:=PackedStringArray()
				for k in range(1,712):
					var row:=f.get_csv_line()
					if k==318:turn=row
					if k==711:last=row
				f.close()
				csv_ok=header.size()==20 and first.size()==20 and not first[12].is_empty() and not first[15].is_empty() and turn.size()==20 and float(turn[5])==455.0 and float(turn[10])==455.0 and turn[12].is_empty() and turn[15].is_empty() and last.size()==20 and last[12].is_empty() and not last[15].is_empty()
			var duplicate_blocked:=ReplayArchive.save(recording,"legacy",inputs_dir,saved.run_id).is_empty() and GhostArchive.save(ghost_frames,poses_dir,"legacy",saved.run_id).is_empty()
			reference_input_overlay_on=true;mode="REPLAY";replay_index=319;update_reference_input_overlay()
			var equal_tick_ok:=reference_input_overlay.visible and reference_input_overlay.source_status.text=="TAS INPUTS · EQUAL TICK 318" and "+455.0" in reference_input_overlay.mouse_status.text
			replay_index=713;update_reference_input_overlay()
			equal_tick_ok=equal_tick_ok and reference_input_overlay.source_status.text=="TAS INPUTS · REFERENCE FINISHED" and reference_input_overlay.last_pressed==[false,false,false,false,false]
			success=success and digest==route_reference.digest and pair_ok and csv_ok and duplicate_blocked and equal_tick_ok
			print("REFERENCE_INPUT_REPLAY_SMOKE ","PASS" if equal_tick_ok else "FAIL"," equal_tick=true stale_keys_cleared=true")
			print("PAIRED_RUN_SMOKE ","PASS" if success else "FAIL"," same_inputs_poses=",pair_ok," exact_sample_csv=",csv_ok," no_overwrite=",duplicate_blocked)
			for path in [saved.input_path,saved.pose_path,csv_path]:
				if not path.is_empty() and FileAccess.file_exists(path):DirAccess.remove_absolute(path)
			for folder in [inputs_dir,poses_dir,dir]:DirAccess.remove_absolute(folder)
		if personal_replay_smoke:
			success=success and digest==route_reference.digest
			print("PERSONAL_REPLAY_SMOKE ", "PASS" if success else "FAIL"," exact_digest=",digest==route_reference.digest)
		get_tree().quit(0 if success else 31);return
	ghost_status="Synthetic target reached in %.3f s; R to retry." % (float(route_landing_tick+1)/TICK_HZ) if success else "Reference playback deviated; try R then F3."
	mode="MANUAL"

func create_route_ghost() -> void:
	if route_reference.is_empty():return
	route_ghost=MeshInstance3D.new()
	var mesh:=CapsuleMesh.new();mesh.radius=0.34;mesh.height=1.85;route_ghost.mesh=mesh
	var mat:=StandardMaterial3D.new();mat.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA;mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.albedo_color=Color(0.35,0.93,1.0,0.60);route_ghost.material_override=mat
	route_ghost.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF;route_ghost.visible=false;add_child(route_ghost)
	var title:=Label3D.new();title.text="TAS · synthetic";title.position.y=1.2;title.font_size=42;title.pixel_size=0.006;route_ghost.add_child(title)

func update_route_ghost(movement: Vector2,jump: bool) -> void:
	if not is_instance_valid(route_ghost):return
	var comparable:=route_ghost_on and movement_model=="legacy" and mode in ["MANUAL","RECORDING"]
	route_ghost.visible=comparable
	if not comparable:return
	if not route_ghost_started and player.position.distance_to(START)>2.0:
		route_ghost.visible=false
		ghost_label.text+="\nTAS reference: reset at the shared start (R)."
		return
	if not route_ghost_started and (movement.length_squared()>0.0001 or jump):route_ghost_started=true
	route_ghost.position=RouteReference.sample(route_reference,route_ghost_tick)
	var goal_time:=float(int(route_reference.landing_tick)+1)/TICK_HZ
	if route_ghost_started:
		route_player_elapsed=mini(route_player_elapsed+1,TICK_HZ*7200)
		route_ghost_tick=mini(route_ghost_tick+1,int(route_reference.landing_tick))
	if route_player_finish>=0:
		var final_time:=float(route_player_finish)/TICK_HZ
		ghost_label.text+="\nTAS target %.3f s  •  Your landing %.3f s (%+.3f s)" % [goal_time,final_time,final_time-goal_time]
	elif not route_ghost_started:
		ghost_label.text+="\nTAS target %.3f s  •  waiting for movement" % goal_time
	else:
		if route_player_elapsed%GhostArchive.STRIDE==1 or route_gap_observation.is_empty():
			route_gap_observation=RouteReference.project_progress(route_reference,player.position)
		var elapsed:=float(route_player_elapsed)/TICK_HZ
		var progress_text: String="ambiguous route crossing" if route_gap_observation.get("ambiguous",false) else "off reference line"
		if route_gap_observation.get("valid",false):
			var route_time: float=(float(route_gap_observation.tick)+1)/TICK_HZ
			progress_text="Route gap %+.3f s" % (elapsed-route_time)
		ghost_label.text+="\nTAS %.3f s  •  You %.3f s  •  %s" % [goal_time,elapsed,progress_text]

func run_route_ghost_smoke() -> void:
	create_route_ghost()
	route_ghost_on=true
	update_route_ghost(Vector2.ZERO,false)
	var ok:=is_instance_valid(route_ghost) and route_ghost.visible and not route_ghost_started and route_ghost_tick==0
	update_route_ghost(Vector2(0,1),false)
	ok=ok and route_ghost_started and route_ghost_tick==1
	route_ghost_tick=int(route_reference.landing_tick)
	update_route_ghost(Vector2.ZERO,false)
	var p: Array=route_reference.landing_position
	ok=ok and route_ghost.position.distance_to(Vector3(p[0],p[1],p[2]))<0.0001 and route_ghost.get_child_count()==1
	var start_point:=RouteReference.sample(route_reference,0)
	var projection:=RouteReference.project_progress(route_reference,start_point)
	ok=ok and projection.get("valid",false) and absf(float(projection.get("tick",-100)))<0.01
	var far:=RouteReference.project_progress(route_reference,start_point+Vector3(100,0,0))
	ok=ok and not far.get("valid",true)
	var crossing={"frames":[[0,0,0,0],[80,2,0,0],[160,0,0,0],[240,-2,0,0]],"landing_tick":240,"landing_position":[-2,0,0]}
	var ambiguity:=RouteReference.project_progress(crossing,Vector3.ZERO)
	ok=ok and ambiguity.get("ambiguous",false)
	movement_model="projection_air";update_route_ghost(Vector2.ZERO,false)
	ok=ok and not route_ghost.visible
	print("ROUTE_GHOST_SMOKE ", "PASS" if ok else "FAIL", " movement_start=true noncolliding=true model_isolated=true progress_gap=true")
	get_tree().quit(0 if ok else 32)

func save_recording() -> void:
	if recording.is_empty():
		ghost_status="Nothing recorded."
		return
	var saved:=RunComparison.save_pair(recording,ghost_frames,movement_model)
	if saved.input_path.is_empty():
		ghost_status="Could not save replay; previous runs retained."
		return
	if saved.pose_path.is_empty():
		ghost_status="Input history saved; no valid paired ghost poses."
	else:
		ghost_status="Paired input and pose history saved. R to race; F2 for comparison export."
		refresh_ghosts()

func refresh_ghosts(directory: String = GhostArchive.DIRECTORY) -> void:
	for node in ghost_nodes:
		remove_child(node)
		node.queue_free()
	ghost_nodes.clear()
	if not chosen_ghost_names.is_empty():
		if movement_model==chosen_ghost_model:ghost_runs=GhostArchive.load_selected(directory,chosen_ghost_names,movement_model)
		else:ghost_runs.clear()
		ghost_status="Selected ghosts: %d. F8 returns to automatic." % ghost_runs.size() if not ghost_runs.is_empty() else "Selected ghosts unavailable or incompatible. F8 for automatic."
	else:
		ghost_runs=GhostArchive.load_recent(directory,ghost_limit,movement_model)
	for i in ghost_runs.size():
		var ghost:=MeshInstance3D.new()
		var mesh:=CapsuleMesh.new()
		mesh.height=1.85
		mesh.radius=0.34
		ghost.mesh=mesh
		var material:=StandardMaterial3D.new()
		material.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
		material.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
		var colour:=Color(GhostArchive.COLOURS[i])
		colour.a=0.56
		material.albedo_color=colour
		ghost.material_override=material
		ghost.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		ghost.visible=false
		add_child(ghost)
		ghost_nodes.append(ghost)

func update_reference_input_overlay() -> void:
	reference_input_overlay.visible=reference_input_overlay_on
	if not reference_input_overlay_on:return
	var index:=-1
	var caption: String=""
	if movement_model!="legacy" or reference_inputs.is_empty():
		caption="TAS INPUTS · DIFFERENT MODEL"
	elif mode=="REPLAY":
		index=replay_index-1;caption="TAS INPUTS · EQUAL TICK %d"%index
	elif mode in ["MANUAL","RECORDING"]:
		if route_ghost_on and is_instance_valid(route_ghost) and route_ghost.visible and route_ghost_started:
			index=route_player_elapsed-1;caption="TAS INPUTS · GHOST TICK %d"%index
		else:caption="TAS INPUTS · WAITING FOR GHOST"
	else:caption="TAS INPUTS · PERSONAL REPLAY OR GHOST"
	if index<0 or index>=reference_inputs.size():
		reference_input_overlay.reset()
		reference_input_overlay.source_status.text="TAS INPUTS · REFERENCE FINISHED" if index>=reference_inputs.size() and not reference_inputs.is_empty() else caption
		reference_input_overlay.mouse_status.text="F4 ghost / F6 personal replay"
		return
	var row: Dictionary=reference_inputs[index]
	var movement:=Vector2(float(row.move_x),float(row.move_y)).limit_length(1.0)
	reference_input_overlay.set_row(movement,bool(row.jump),Vector2(float(row.mouse_x),float(row.mouse_y)),reference_yaws[index],true,false)
	reference_input_overlay.source_status.text=caption

func update_practice_minimap() -> void:
	var personal: Array[Dictionary]=[]
	for i in ghost_nodes.size():
		var marker:=ghost_nodes[i]
		if marker.visible:
			personal.append({"pos":marker.position,"colour":Color(GhostArchive.COLOURS[i])})
	var reference: Dictionary={}
	if is_instance_valid(route_ghost) and route_ghost.visible:reference={"pos":route_ghost.position}
	practice_minimap.set_frame(player.position,yaw,personal,reference)

func update_ghosts() -> void:
	var lines:=PackedStringArray()
	var deltas:=PackedStringArray()
	lines.append("GHOSTS %s • %d saved • %.2f s" % ["ON" if ghost_enabled else "OFF",ghost_runs.size(),float(tick)/TICK_HZ])
	for i in ghost_nodes.size():
		var ghost:=ghost_nodes[i]
		var frames:Array=ghost_runs[i].frames
		var final_tick:=int(frames[-1][0])
		ghost.visible=ghost_enabled and mode not in ["REPLAY","SCRIPTED LAB DEMO","SCRIPTED BASELINE","SCRIPTED ROUTE DEMO"] and tick<=final_tick
		if not ghost.visible:
			continue
		ghost.position=GhostArchive.sample(frames,tick)
		deltas.append("#%d %+.2f m" %[i+1,ghost.position.y-player.position.y])
	for j in range(0,deltas.size(),2):
		lines.append(deltas[j]+("    "+deltas[j+1] if j+1<deltas.size() else ""))
	if not ghost_status.is_empty():lines.append(ghost_status)
	ghost_label.text="\n".join(lines)

func load_recording(path: String="") -> bool:
	replay.clear()
	var data:=ReplayArchive.load_latest() if path.is_empty() else ReplayArchive.read(path)
	if data.is_empty():return false
	for row in data.inputs:replay.append(row)
	if replay.is_empty():return false
	movement_model=data.model
	if not smoke:refresh_ghosts()
	return true
