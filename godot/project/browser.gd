extends Control
const PrivateAudio=preload("res://private_audio.gd")
const CatalogueData=preload("res://catalogue_data.gd")
const ReplayArchive=preload("res://replay_archive.gd")
const RunComparison=preload("res://run_comparison.gd")
const GhostArchive=preload("res://ghost_archive.gd")
const GhostLibrary=preload("res://ghost_library.gd")
## Private catalogue inspector. This does not yet simulate or certify collisions.
const BG := Color("0e1520")
const PANEL := Color("182333")
const GRID := Color("304257")
const TEXT := Color("e4edf5")
const MUTED := Color("9fb4c9")
const RESCUE := Color("52d7ce")
const PAD := Color("f6b85d")
const CHECKPOINT := Color("c4a4ff")
var rows: Array[Dictionary] = []
var visible_rows: Array[Dictionary] = []
var selected: Dictionary = {}
var map_name := "Demo — synthetic landmarks"
var origin := 0.0
var span_low := 0.0
var span_high := 3600.0
var map_low:=0.0
var map_high:=3600.0
var map_min_x:=0.0
var map_max_x:=0.0
var geometry_button: Button
var replay_paths:=PackedStringArray()
var replay_options: OptionButton
var replay_status: Label
var replay_export: FileDialog
var pending_export: Dictionary={}
var pending_export_source:=""
var query := ""
var category := "All"
var load_message := "No private catalogue loaded. Demo only."
var search: LineEdit
var filters: OptionButton
var details: RichTextLabel
var list: ItemList
var plot: Control
var _syncing := false

class MapPlot extends Control:
	var owner_browser: Control
	var points: Array[Vector2] = []
	var entries: Array[Dictionary] = []
	var drag_y := 0.0
	var dragging := false
	func _draw() -> void:
		if owner_browser == null: return
		var b = owner_browser
		var inset := Rect2(Vector2(62, 18), size - Vector2(82, 40))
		draw_rect(Rect2(Vector2.ZERO,size), PANEL)
		var f := ThemeDB.fallback_font
		var range_m: float = maxf(1.0,b.span_high-b.span_low)
		var step: float = 100.0 if range_m < 1000 else 500.0
		var val: float = ceil(b.span_low/step)*step
		while val <= b.span_high:
			var yy: float = inset.end.y - (val-b.span_low)/range_m*inset.size.y
			draw_line(Vector2(inset.position.x, yy),Vector2(inset.end.x, yy),GRID,1)
			draw_string(f,Vector2(7,yy+4),str(int(val))+" m",HORIZONTAL_ALIGNMENT_LEFT,-1,12,MUTED)
			val += step
		points.clear(); entries.clear()
		if b.visible_rows.is_empty(): return
		# Keep the world X projection stable when filters change.
		var min_x: float=b.map_min_x
		var max_x: float=b.map_max_x
		for row in b.visible_rows:
			var alt: float = float(row.altitude_m)
			if alt < b.span_low or alt > b.span_high: continue
			var x: float = float(row.actor_origin_cm[0]);var fraction:=0.5 if max_x-min_x<1.0 else (x-min_x)/(max_x-min_x);var p := Vector2(inset.position.x+fraction*inset.size.x,inset.end.y-(alt-b.span_low)/range_m*inset.size.y)
			points.append(p); entries.append(row)
			var col := RESCUE if row.type=="BP_RescuePoint_C" else PAD if row.type=="BP_Trampoline_C" else CHECKPOINT
			var is_selected: bool = CatalogueData.identity(b.selected)==CatalogueData.identity(row)
			if is_selected: draw_circle(p, 9.0, TEXT, false, 2.0)
			draw_circle(p,4.0 if is_selected else 3.0,col)
	func _gui_input(event: InputEvent) -> void:
		var b = owner_browser
		if event is InputEventMouseButton and event.pressed:
			if event.button_index==MOUSE_BUTTON_WHEEL_UP or event.button_index==MOUSE_BUTTON_WHEEL_DOWN:
				var ratio := clampf(1.0-event.position.y/maxf(size.y,1.0),0,1)
				var old: float = b.span_high-b.span_low;var new: float=clampf(old*(0.78 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1.28),100,maxf(100,b.map_high-b.map_low))
				var centre: float=b.span_low+old*ratio;b.set_span(centre-new*ratio,centre-new*ratio+new)
				queue_redraw();accept_event()
			elif event.button_index==MOUSE_BUTTON_LEFT:
				var best := 12.0;var idx := -1
				for i in points.size():
					var d := points[i].distance_to(event.position)
					if d<best: best=d;idx=i
				if idx>=0: b.choose(entries[idx]); accept_event()
			elif event.button_index==MOUSE_BUTTON_MIDDLE: dragging=true;drag_y=event.position.y
		elif event is InputEventMouseButton and event.button_index==MOUSE_BUTTON_MIDDLE: dragging=false
		elif event is InputEventMouseMotion and dragging:
			var delta: float=(event.position.y-drag_y)/maxf(size.y,1)*(b.span_high-b.span_low)
			b.set_span(b.span_low+delta,b.span_high+delta);drag_y=event.position.y;queue_redraw()

func _ready() -> void:
	var catalogue_path := ""
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--catalogue="): catalogue_path=arg.trim_prefix("--catalogue=")
	if not catalogue_path.is_empty(): load_catalogue(catalogue_path)
	if rows.is_empty():
		map_name="Demo — synthetic landmarks";origin=0.0
		for i in range(18):
			rows.append({"actor":"demo_%d"%i,"name":"Demo checkpoint %02d"%(i+1),"level":"Synthetic","type":"BP_RescuePoint_C" if i%4!=3 else "BP_Trampoline_C","actor_origin_cm":[sin(i)*4000,0,i*20000],"altitude_m":i*200.0,"validated":false})
	compute_extent();build_ui();refresh()
	if not "--smoke" in OS.get_cmdline_user_args():restore_view()
	if "--smoke-browser-navigation" in OS.get_cmdline_user_args():
		if rows.size()<2:get_tree().quit(5);return
		var min_x:=map_min_x;var max_x:=map_max_x
		choose(rows[-1]);var key:=CatalogueData.identity(selected)
		var altitude:=float(selected.altitude_m);set_span(altitude-200,altitude+50);save_view()
		query="no_such_landmark";refresh()
		var ok:=selected.is_empty() and geometry_button.disabled and map_min_x==min_x and map_max_x==max_x
		restore_view()
		ok=ok and not selected.is_empty() and CatalogueData.identity(selected)==key and not geometry_button.disabled
		get_tree().set_meta("collision_focus_key",CatalogueData.identity(rows[0]));restore_view()
		ok=ok and not selected.is_empty() and CatalogueData.identity(selected)==CatalogueData.identity(rows[0]) and float(selected.altitude_m)>=span_low
		print("BROWSER_NAV_SMOKE ", "PASS" if ok else "FAIL", " stable_projection=true selection_restore=true")
		get_tree().quit(0 if ok else 6);return
	if "--smoke-ghost-library" in OS.get_cmdline_user_args():
		run_ghost_library_smoke();return
	if "--smoke-run-comparison" in OS.get_cmdline_user_args():
		run_comparison_smoke();return
	if "--smoke-replay-history" in OS.get_cmdline_user_args():
		run_replay_history_smoke();return
	if "--smoke-private-audio" in OS.get_cmdline_user_args():
		if PrivateAudio.load_clip("not_allowlisted.wav")!=null or PrivateAudio.import_pack("res://missing.zip")!="Not the supplied Audio.zip.":
			get_tree().quit(4);return
		print("PRIVATE_AUDIO_OPTIONAL_SMOKE_OK");get_tree().quit();return
	if "--smoke" in OS.get_cmdline_user_args():
		if rows.size()<1 or visible_rows.size()!=rows.size(): get_tree().quit(1);return
		choose(rows[0]); query="no_such_landmark";refresh()
		if not visible_rows.is_empty(): get_tree().quit(2);return
		print("CHECKPOINT_BROWSER_SMOKE_OK count=",rows.size()," map=",map_name);get_tree().quit()

func load_catalogue(path: String) -> void:
	var v:=CatalogueData.read(path)
	if v.is_empty():load_message="Missing or unsupported catalogue — demo only.";return
	map_name=str(v.get("map","Unknown map"));origin=float(v.get("height_origin_cm",0))
	rows=CatalogueData.landmarks(v)
	load_message="Private catalogue loaded. All teleport points remain unverified." if not rows.is_empty() else "No valid native landmarks — demo only."

func compute_extent() -> void:
	map_low=floor(float(rows[0].altitude_m)/100)*100
	map_high=maxf(map_low+100,ceil(float(rows[-1].altitude_m)/100)*100)
	map_min_x=INF;map_max_x=-INF
	for row in rows:
		var x:=float(row.actor_origin_cm[0]);map_min_x=minf(map_min_x,x);map_max_x=maxf(map_max_x,x)
	span_low=map_low;span_high=map_high

func set_span(low: float,high: float) -> void:
	if not is_finite(low) or not is_finite(high) or high<=low:return
	var width:=clampf(high-low,100,map_high-map_low)
	span_low=clampf(low,map_low,map_high-width);span_high=span_low+width

func save_view() -> void:
	get_tree().set_meta("catalogue_view",{"map":map_name,"selected":CatalogueData.identity(selected) if not selected.is_empty() else "",
		"span_low":span_low,"span_high":span_high,"query":query,"category":category})

func restore_view() -> void:
	var saved: Variant=get_tree().get_meta("catalogue_view",{})
	if not saved is Dictionary or saved.get("map")!=map_name:return
	var key: String=str(saved.get("selected",""))
	# A marker chosen in 3D takes priority over a previously selected browser row.
	var focus_key: String=str(get_tree().get_meta("collision_focus_key",""))
	if not focus_key.is_empty() and focus_key!=key:
		key=focus_key;query="";category="All"
	else:
		query=str(saved.get("query",""))
		category=str(saved.get("category","All"))
	if CatalogueData.number(saved.get("span_low")) and CatalogueData.number(saved.get("span_high")):
		set_span(float(saved.span_low),float(saved.span_high))
	search.text=query
	for i in filters.item_count:
		if filters.get_item_text(i)==category:filters.select(i);break
	refresh()
	for row in visible_rows:
		if CatalogueData.identity(row)==key:
			choose(row)
			# Ensure a 3D-selected landmark is visible in the restored projection.
			var alt:=float(row.altitude_m)
			if alt<span_low or alt>span_high:
				var width:=span_high-span_low;set_span(alt-width*0.5,alt+width*0.5);plot.queue_redraw()
			break
	get_tree().remove_meta("collision_focus_key")

func label(text: String, size_px: int=16, color: Color=TEXT) -> Label:
	var l:=Label.new();l.text=text;l.add_theme_font_size_override("font_size",size_px);l.add_theme_color_override("font_color",color);return l

func build_ui() -> void:
	var root := MarginContainer.new();root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for k in ["margin_left","margin_right","margin_top","margin_bottom"]: root.add_theme_constant_override(k,20)
	add_child(root)
	var outer:=VBoxContainer.new();outer.add_theme_constant_override("separation",10);root.add_child(outer)
	outer.add_child(label("WOUFF  /  PRACTICE LAB",26));outer.add_child(label(map_name+"   •   CHECKPOINT BROWSER  /  RESEARCH PREVIEW",15,MUTED));outer.add_child(label(load_message,14,PAD))
	var controls:=HBoxContainer.new();controls.add_theme_constant_override("separation",12);outer.add_child(controls)
	search=LineEdit.new();search.placeholder_text="Search checkpoint, section or altitude";search.size_flags_horizontal=Control.SIZE_EXPAND_FILL;search.text_changed.connect(func(t):query=t.to_lower();refresh());controls.add_child(search)
	filters=OptionButton.new();for opt in ["All","Rescue points","Pads","Checkpoints"]:filters.add_item(opt)
	filters.item_selected.connect(func(i):category=filters.get_item_text(i);refresh());controls.add_child(filters)
	var reset:=Button.new();reset.text="Reset zoom";reset.pressed.connect(func():set_span(map_low,map_high);plot.queue_redraw());controls.add_child(reset)
	var tools_row:=HBoxContainer.new();tools_row.add_theme_constant_override("separation",10);outer.add_child(tools_row)
	tools_row.add_child(label("PRACTICE TOOLS",14,MUTED))
	var lab:=Button.new();lab.text="Movement Lab";lab.pressed.connect(func():save_view();get_tree().change_scene_to_file("res://Lab.tscn"));tools_row.add_child(lab)
	var library:=Button.new();library.text="Race saved ghosts";tools_row.add_child(library)
	var ghost_picker:=GhostLibrary.new();add_child(ghost_picker)
	library.pressed.connect(func():ghost_picker.open_library())
	ghost_picker.race_requested.connect(func(names: PackedStringArray,model: String):
		save_view();get_tree().set_meta("selected_ghost_names",names);get_tree().set_meta("selected_ghost_model",model)
		get_tree().change_scene_to_file("res://Lab.tscn"))
	geometry_button=Button.new();geometry_button.text="Inspect nearby 3D";geometry_button.disabled=true;geometry_button.pressed.connect(func():
		if not selected.is_empty():
			var p: Array=selected.actor_origin_cm
			get_tree().set_meta("collision_focus_cm",Vector3(float(p[0]),float(p[1]),float(p[2])))
			get_tree().set_meta("collision_focus_key",CatalogueData.identity(selected));save_view()
			get_tree().change_scene_to_file("res://CollisionPreview.tscn"))
	tools_row.add_child(geometry_button)
	var physics:=Button.new();physics.text="Rigid-body diagnostic";physics.pressed.connect(func():save_view();get_tree().change_scene_to_file("res://RigidLab.tscn"));tools_row.add_child(physics)
	var audio:=Button.new();audio.text="Import private Audio.zip";tools_row.add_child(audio)
	var audio_status:=label("Optional local jump/footstep effects. No audio bundled.",14,MUTED);outer.add_child(audio_status)
	var picker:=FileDialog.new();picker.title="Select the supplied private Audio.zip";picker.file_mode=FileDialog.FILE_MODE_OPEN_FILE
	picker.access=FileDialog.ACCESS_FILESYSTEM;picker.filters=PackedStringArray(["*.zip ; ZIP archives"]);add_child(picker)
	audio.pressed.connect(func():picker.popup_centered_ratio(0.75))
	picker.file_selected.connect(func(path):audio_status.text=PrivateAudio.import_pack(path))

	var replay_row:=HBoxContainer.new();replay_row.add_theme_constant_override("separation",10);outer.add_child(replay_row)
	replay_row.add_child(label("INPUT HISTORY",14,MUTED))
	replay_options=OptionButton.new();replay_options.size_flags_horizontal=Control.SIZE_EXPAND_FILL;replay_options.custom_minimum_size.x=200;replay_row.add_child(replay_options)
	load_replay_options()
	var play:=Button.new();play.text="Play selected";play.disabled=replay_paths.is_empty();replay_row.add_child(play)
	play.pressed.connect(func():
		var p:=selected_replay_path()
		if not p.is_empty():
			save_view();get_tree().set_meta("selected_replay_path",p);get_tree().change_scene_to_file("res://Lab.tscn"))
	var export_personal:=Button.new();export_personal.text="Export input CSV";export_personal.disabled=replay_paths.is_empty();replay_row.add_child(export_personal)
	export_personal.pressed.connect(func():begin_replay_export(ReplayArchive.read(selected_replay_path()),"personal_lab"))
	var export_tas:=Button.new();export_tas.text="Export TAS inputs";replay_row.add_child(export_tas)
	export_tas.pressed.connect(func():begin_replay_export(ReplayArchive.synthetic_reference_data(),"synthetic_tas"))
	var comparison_row:=HBoxContainer.new();comparison_row.add_theme_constant_override("separation",10);outer.add_child(comparison_row)
	replay_status=label("Recorded inputs and paired poses stay local.",14,MUTED);replay_status.size_flags_horizontal=Control.SIZE_EXPAND_FILL;replay_status.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART;comparison_row.add_child(replay_status)
	var compare:=Button.new();compare.text="Compare selected to TAS CSV";compare.disabled=replay_paths.is_empty();comparison_row.add_child(compare)
	compare.pressed.connect(func():begin_comparison_export(selected_replay_path()))
	replay_export=FileDialog.new();replay_export.title="Save local input CSV";replay_export.file_mode=FileDialog.FILE_MODE_SAVE_FILE
	replay_export.access=FileDialog.ACCESS_FILESYSTEM;replay_export.filters=PackedStringArray(["*.csv ; CSV files"]);add_child(replay_export)
	replay_export.file_selected.connect(func(path):
		var comparison:=pending_export_source=="comparison"
		var ok:=RunComparison.export_csv(path,pending_export) if comparison else ReplayArchive.export_csv(path,pending_export,pending_export_source)
		replay_status.text=("Saved equal-tick comparison; blank poses are unsampled or unavailable." if comparison else "Saved exact lab input ticks.") if ok else "Export failed or file exists. No existing file overwritten."
		pending_export.clear();pending_export_source="")
	replay_export.canceled.connect(func():pending_export.clear();pending_export_source="")

	var body:=HBoxContainer.new();body.size_flags_vertical=Control.SIZE_EXPAND_FILL;body.add_theme_constant_override("separation",14);outer.add_child(body)
	plot=MapPlot.new();plot.owner_browser=self;plot.size_flags_horizontal=Control.SIZE_EXPAND_FILL;plot.custom_minimum_size=Vector2(580,450);body.add_child(plot)
	var right:=VBoxContainer.new();right.custom_minimum_size.x=420;right.size_flags_vertical=Control.SIZE_EXPAND_FILL;body.add_child(right);right.add_child(label("LANDMARKS   /   INSPECT",16,MUTED))
	list=ItemList.new();list.size_flags_vertical=Control.SIZE_EXPAND_FILL;list.item_selected.connect(func(i):if not _syncing: choose(visible_rows[i]));right.add_child(list)
	details=RichTextLabel.new();details.bbcode_enabled=false;details.custom_minimum_size.y=128;right.add_child(details)
	outer.add_child(label("Scroll to zoom  •  Middle drag to pan  •  Click a point to inspect   |   X/height projection; no teleport or simulated routes yet",14,MUTED))

func load_replay_options() -> void:
	replay_paths=ReplayArchive.list_paths();replay_options.clear()
	for path in replay_paths:replay_options.add_item(ReplayArchive.label_for_path(path))
	if replay_paths.is_empty():replay_options.add_item("No saved input replays")
	else:replay_options.select(0)

func selected_replay_path() -> String:
	var index:=replay_options.selected
	return replay_paths[index] if index>=0 and index<replay_paths.size() else ""

func begin_replay_export(data: Dictionary,source: String) -> void:
	if data.is_empty():replay_status.text="No valid input sequence to export.";return
	pending_export=data;pending_export_source=source
	replay_export.current_file="synthetic_tas_inputs.csv" if source=="synthetic_tas" else "practice_inputs.csv"
	replay_export.popup_centered_ratio(0.75)

func begin_comparison_export(path: String) -> void:
	var comparison:=RunComparison.prepare(path)
	if comparison.has("error"):replay_status.text=str(comparison.error);return
	pending_export=comparison;pending_export_source="comparison"
	replay_status.text="Equal executed ticks, not equal position or progress. "+("Paired recorded poses." if comparison.pose_status=="paired_recorded_samples" else "No verified personal pose pair; input-only personal columns.")
	replay_export.current_file="personal_vs_synthetic_tas.csv"
	replay_export.popup_centered_ratio(0.75)

func run_ghost_library_smoke() -> void:
	var dir:="user://ghost_library_fixture_%d_%d" % [Time.get_ticks_usec(),randi()]
	var frames=[[0,0.0,1.0,0.0],[8,0.0,2.0,1.0]]
	var files:=PackedStringArray()
	for i in 11:
		var p:=GhostArchive.save(frames,dir,"legacy")
		if p.is_empty():get_tree().quit(48);return
		files.append(p)
	var other:=GhostArchive.save(frames,dir,"observed_vertical")
	var picker:=GhostLibrary.new();add_child(picker);picker.archive_directory=dir;picker.refresh()
	var ok:=picker.previews.size()==11 and picker.get_ok_button().disabled
	for i in 11:picker.rows.select(i,false)
	picker.update_selection()
	ok=ok and picker.get_ok_button().disabled
	picker.rows.deselect(10);picker.update_selection()
	var names:=picker.selected_names()
	ok=ok and names.size()==10 and not picker.get_ok_button().disabled
	ok=ok and GhostArchive.load_selected(dir,names,"legacy").size()==10
	var duplicate:=PackedStringArray([names[0],names[0]])
	ok=ok and GhostArchive.load_selected(dir,duplicate,"legacy").is_empty()
	ok=ok and GhostArchive.load_selected(dir,PackedStringArray([other.get_file()]),"legacy").is_empty()
	ok=ok and GhostArchive.read_named(dir,"../run_x.json").is_empty()
	var erased:=dir.path_join(names[0]);DirAccess.remove_absolute(erased)
	ok=ok and GhostArchive.load_selected(dir,names,"legacy").is_empty()
	picker.model_choice.select(2);picker.refresh()
	ok=ok and picker.previews.size()==1 and picker.get_ok_button().disabled
	picker.rows.select(0);picker.update_selection()
	ok=ok and not picker.get_ok_button().disabled
	var expected:=picker.selected_names()
	picker.race_requested.connect(func(picked: PackedStringArray,model: String):
		var matched:=picked==expected and model=="observed_vertical"
		get_tree().set_meta("ghost_library_fixture_dispatched",matched))
	picker.dispatch()
	ok=ok and get_tree().get_meta("ghost_library_fixture_dispatched",false)
	for p in files:
		if FileAccess.file_exists(p):DirAccess.remove_absolute(p)
	DirAccess.remove_absolute(other);DirAccess.remove_absolute(dir)
	print("GHOST_LIBRARY_SMOKE ","PASS" if ok else "FAIL"," model_filter=true max_ten=true stale_selection_rejected=true")
	get_tree().quit(0 if ok else 48)

func run_comparison_smoke() -> void:
	var dir:="user://comparison_fixture_%d"%Time.get_ticks_usec()
	var input_dir:=dir.path_join("inputs");var pose_dir:=dir.path_join("poses")
	var inputs=[{"move_x":0.0,"move_y":1.0,"jump":false,"mouse_x":0.0,"mouse_y":0.0},
		{"move_x":1.0,"move_y":0.0,"jump":true,"mouse_x":25.0,"mouse_y":-4.0}]
	var old:=ReplayArchive.save(inputs,"legacy",input_dir)
	var legacy:=RunComparison.prepare(old,pose_dir)
	var ok: bool=not old.is_empty() and not legacy.has("error") and legacy.pose_status=="unpaired_legacy" and legacy.personal_poses.is_empty()
	var csv_path:=dir.path_join("legacy.csv");ok=ok and RunComparison.export_csv(csv_path,legacy)
	if ok:
		var f:=FileAccess.open(csv_path,FileAccess.READ)
		f.get_csv_line();var first:=f.get_csv_line();f.close()
		ok=first.size()==20 and first[12].is_empty() and not first[15].is_empty() and first[18]=="unpaired_legacy"
	var pair:=RunComparison.save_pair(inputs,[[0,1.0,2.0,3.0]],"legacy",input_dir,pose_dir)
	var valid_pair:=RunComparison.prepare(pair.input_path,pose_dir)
	ok=ok and not valid_pair.has("error") and valid_pair.pose_status=="paired_recorded_samples"
	var different_model:=ReplayArchive.save(inputs,"projection_air",input_dir)
	ok=ok and RunComparison.prepare(different_model,pose_dir).has("error")
	# A renamed archive cannot be linked solely because it contains a run ID.
	var renamed:=input_dir.path_join("run_other.json")
	var copy_result:=DirAccess.copy_absolute(pair.input_path,renamed)
	ok=ok and copy_result==OK and ReplayArchive.read(renamed).is_empty()
	DirAccess.remove_absolute(renamed)
	DirAccess.remove_absolute(pair.pose_path)
	var missing:=RunComparison.prepare(pair.input_path,pose_dir)
	ok=ok and not missing.has("error") and missing.pose_status=="paired_pose_missing_or_invalid" and missing.personal_poses.is_empty()
	ok=ok and ReplayArchive.save(inputs,"legacy",input_dir,"../bad").is_empty()
	for path in [old,pair.input_path,different_model,csv_path]:
		if not path.is_empty() and FileAccess.file_exists(path):DirAccess.remove_absolute(path)
	for folder in [input_dir,pose_dir,dir]:DirAccess.remove_absolute(folder)
	print("RUN_COMPARISON_SMOKE ","PASS" if ok else "FAIL"," legacy_preserved=true incompatible_rejected=true missing_pair_blanks=true renamed_rejected=true")
	get_tree().quit(0 if ok else 54)

func run_replay_history_smoke() -> void:
	var dir:="user://replay_test_%d_%d" % [Time.get_ticks_usec(),randi()]
	var frames=[{"move_x":0.0,"move_y":1.0,"jump":false,"mouse_x":0.0,"mouse_y":0.0},
		{"move_x":1.0,"move_y":0.0,"jump":true,"mouse_x":25.0,"mouse_y":-4.0}]
	var a:=ReplayArchive.save(frames,"legacy",dir)
	var b:=ReplayArchive.save(frames,"projection_air",dir)
	var latest:=ReplayArchive.load_latest(dir,"")
	var exported:=dir.path_join("inputs.csv")
	var ok: bool=not a.is_empty() and not b.is_empty() and a!=b and ReplayArchive.list_paths(dir,"").size()==2 and latest.get("model")=="projection_air"
	ok=ok and ReplayArchive.read(a).get("inputs",[])==frames and ReplayArchive.export_csv(exported,latest,"personal_lab")
	var csv:=FileAccess.get_file_as_string(exported)
	ok=ok and csv.contains("mouse_delta_x") and csv.contains("1,0.004166667,1.0,0.0,1,25.0,-4.0")
	ok=ok and not ReplayArchive.export_csv(exported,latest,"personal_lab")
	var synthetic:=ReplayArchive.synthetic_reference_data()
	ok=ok and synthetic.get("inputs",[]).size()==712 and int(synthetic.inputs[318].mouse_x)==455
	var legacy:=dir.path_join("old_latest.json")
	var f:=FileAccess.open(legacy,FileAccess.WRITE)
	if not f:get_tree().quit(7);return
	f.store_string(JSON.stringify({"version":1,"tick_hz":240,"map":"primitive_lab","inputs":frames}));f.close()
	ok=ok and ReplayArchive.read(legacy).get("model")=="legacy" and ReplayArchive.list_paths(dir,legacy).size()==3
	print("REPLAY_ARCHIVE_SMOKE ", "PASS" if ok else "FAIL", " files=2 reference_ticks=",synthetic.get("inputs",[]).size()," preserved_existing=true legacy_compatible=true")
	get_tree().quit(0 if ok else 7)

func refresh() -> void:
	visible_rows.clear(); list.clear()
	for row in rows:
		var t: String=str(row.type);var alt: float=float(row.altitude_m)
		if category=="Rescue points" and t!="BP_RescuePoint_C":continue
		if category=="Pads" and t!="BP_Trampoline_C":continue
		if category=="Checkpoints" and t!="Checkpoint_BP_C":continue
		if not query.is_empty() and not (str(row.name)+" "+str(row.level)+" "+str(int(alt))).to_lower().contains(query):continue
		visible_rows.append(row);var kind: String="RESCUE" if t=="BP_RescuePoint_C" else "PAD" if t=="BP_Trampoline_C" else "CHECKPOINT"
		list.add_item("%7.1f m   |   %s   %s"%[alt,kind,row.name])
	plot.queue_redraw()
	if not selected.is_empty():
		for row in visible_rows:
			if CatalogueData.identity(row)==CatalogueData.identity(selected):choose(row);return
	selected={};geometry_button.disabled=true
	details.text="%d matching landmarks. Select one to inspect."%visible_rows.size()

func choose(row: Dictionary) -> void:
	selected=row;geometry_button.disabled=false;var pos_v: Array=row.actor_origin_cm
	details.text="%s\nAltitude: %.2f m  •  %s\nUE centre: %.1f, %.1f, %.1f cm\nCandidate only — verify collision and capsule clearance."%[row.name,float(row.altitude_m),row.level,float(pos_v[0]),float(pos_v[1]),float(pos_v[2])]
	if row.get("impulse_force_override") != null: details.text+="\nPad impulse override: %s cm/s"%str(row.impulse_force_override)
	var idx:=visible_rows.find(row)
	if idx>=0:_syncing=true;list.select(idx);list.ensure_current_is_visible();_syncing=false
	plot.queue_redraw()
