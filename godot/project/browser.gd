extends Control
const PrivateAudio=preload("res://private_audio.gd")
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
		var min_x := INF; var max_x := -INF
		for row in b.visible_rows:
			var x: float = float(row.actor_origin_cm[0]);min_x=minf(min_x,x);max_x=maxf(max_x,x)
		for row in b.visible_rows:
			var alt: float = float(row.altitude_m)
			if alt < b.span_low or alt > b.span_high: continue
			var x: float = float(row.actor_origin_cm[0]);var p := Vector2(inset.position.x+((x-min_x)/maxf(1.0,max_x-min_x))*inset.size.x,inset.end.y-(alt-b.span_low)/range_m*inset.size.y)
			points.append(p); entries.append(row)
			var col := RESCUE if row.type=="BP_RescuePoint_C" else PAD if row.type=="BP_Trampoline_C" else CHECKPOINT
			var is_selected: bool = b.selected.get("actor", "") == row.get("actor", "-")
			if is_selected: draw_circle(p, 9.0, TEXT, false, 2.0)
			draw_circle(p,4.0 if is_selected else 3.0,col)
	func _gui_input(event: InputEvent) -> void:
		var b = owner_browser
		if event is InputEventMouseButton and event.pressed:
			if event.button_index==MOUSE_BUTTON_WHEEL_UP or event.button_index==MOUSE_BUTTON_WHEEL_DOWN:
				var ratio := clampf(1.0-event.position.y/maxf(size.y,1.0),0,1)
				var old: float = b.span_high-b.span_low;var new: float=clampf(old*(0.78 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1.28),100,6000)
				var centre: float=b.span_low+old*ratio;b.span_low=centre-new*ratio;b.span_high=b.span_low+new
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
			b.span_low+=delta;b.span_high+=delta;drag_y=event.position.y;queue_redraw()

func _ready() -> void:
	var catalogue_path := ""
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--catalogue="): catalogue_path=arg.trim_prefix("--catalogue=")
	if not catalogue_path.is_empty(): load_catalogue(catalogue_path)
	if rows.is_empty():
		for i in range(18):
			rows.append({"actor":"demo_%d"%i,"name":"Demo checkpoint %02d"%(i+1),"level":"Synthetic","type":"BP_RescuePoint_C" if i%4!=3 else "BP_Trampoline_C","actor_origin_cm":[sin(i)*4000,0,i*20000],"altitude_m":i*200.0,"validated":false})
	build_ui(); refresh()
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
	if not FileAccess.file_exists(path): load_message="Catalogue not found — demo only.";return
	var v: Variant=JSON.parse_string(FileAccess.get_file_as_string(path))
	if not v is Dictionary or v.get("format_version")!=1: load_message="Unsupported catalogue — demo only.";return
	map_name=str(v.get("map","Unknown map"));origin=float(v.get("height_origin_cm",0))
	for raw in v.get("landmarks",[]):
		if not raw is Dictionary: continue
		if raw.get("type", "") not in ["BP_RescuePoint_C","BP_Trampoline_C","Checkpoint_BP_C"]: continue
		if raw.get("coordinate_space","")!="main_world" or not raw.has("altitude_m") or not raw.has("actor_origin_cm"): continue
		rows.append(raw)
	rows.sort_custom(func(a,b):return float(a.altitude_m)<float(b.altitude_m))
	if not rows.is_empty(): span_low=floor(float(rows[0].altitude_m)/100)*100;span_high=ceil(float(rows[-1].altitude_m)/100)*100
	load_message="Private catalogue loaded. All teleport points remain unverified."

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
	var reset:=Button.new();reset.text="Reset zoom";reset.pressed.connect(func():span_low=0;span_high=maxf(3600,float(rows[-1].altitude_m)+100);plot.queue_redraw());controls.add_child(reset)
	var tools_row:=HBoxContainer.new();tools_row.add_theme_constant_override("separation",10);outer.add_child(tools_row)
	tools_row.add_child(label("PRACTICE TOOLS",14,MUTED))
	var lab:=Button.new();lab.text="Movement Lab";lab.pressed.connect(func():get_tree().change_scene_to_file("res://Lab.tscn"));tools_row.add_child(lab)
	var geometry:=Button.new();geometry.text="Inspect nearby 3D";geometry.pressed.connect(func():
		if not selected.is_empty():
			var p: Array=selected.actor_origin_cm
			get_tree().set_meta("collision_focus_cm",Vector3(float(p[0]),float(p[1]),float(p[2])))
			get_tree().change_scene_to_file("res://CollisionPreview.tscn"))
	tools_row.add_child(geometry)
	var physics:=Button.new();physics.text="Rigid-body diagnostic";physics.pressed.connect(func():get_tree().change_scene_to_file("res://RigidLab.tscn"));tools_row.add_child(physics)
	var audio:=Button.new();audio.text="Import private Audio.zip";tools_row.add_child(audio)
	var audio_status:=label("Optional local jump/footstep effects. No audio bundled.",14,MUTED);outer.add_child(audio_status)
	var picker:=FileDialog.new();picker.title="Select the supplied private Audio.zip";picker.file_mode=FileDialog.FILE_MODE_OPEN_FILE
	picker.access=FileDialog.ACCESS_FILESYSTEM;picker.filters=PackedStringArray(["*.zip ; ZIP archives"]);add_child(picker)
	audio.pressed.connect(func():picker.popup_centered_ratio(0.75))
	picker.file_selected.connect(func(path):audio_status.text=PrivateAudio.import_pack(path))

	var body:=HBoxContainer.new();body.size_flags_vertical=Control.SIZE_EXPAND_FILL;body.add_theme_constant_override("separation",14);outer.add_child(body)
	plot=MapPlot.new();plot.owner_browser=self;plot.size_flags_horizontal=Control.SIZE_EXPAND_FILL;plot.custom_minimum_size=Vector2(580,450);body.add_child(plot)
	var right:=VBoxContainer.new();right.custom_minimum_size.x=420;right.size_flags_vertical=Control.SIZE_EXPAND_FILL;body.add_child(right);right.add_child(label("LANDMARKS   /   INSPECT",16,MUTED))
	list=ItemList.new();list.size_flags_vertical=Control.SIZE_EXPAND_FILL;list.item_selected.connect(func(i):if not _syncing: choose(visible_rows[i]));right.add_child(list)
	details=RichTextLabel.new();details.bbcode_enabled=false;details.custom_minimum_size.y=128;right.add_child(details)
	outer.add_child(label("Scroll to zoom  •  Middle drag to pan  •  Click a point to inspect   |   Position previews only; no teleport or simulated routes yet",14,MUTED))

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
	details.text="%d matching landmarks. Select one to inspect."%visible_rows.size()

func choose(row: Dictionary) -> void:
	selected=row;var pos_v: Array=row.actor_origin_cm
	details.text="%s\nAltitude: %.2f m  •  %s\nUE centre: %.1f, %.1f, %.1f cm\nCandidate only — verify collision and capsule clearance."%[row.name,float(row.altitude_m),row.level,float(pos_v[0]),float(pos_v[1]),float(pos_v[2])]
	if row.get("impulse_force_override") != null: details.text+="\nPad impulse override: %s cm/s"%str(row.impulse_force_override)
	var idx:=visible_rows.find(row)
	if idx>=0:_syncing=true;list.select(idx);list.ensure_current_is_visible();_syncing=false
	plot.queue_redraw()
