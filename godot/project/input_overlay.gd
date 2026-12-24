extends Control
## Compact indicator of the input row actually executed by the lab.
## Never samples the physical keyboard independently during replay.
const KEY_ACTIVE:=Color("58dfba")
const KEY_IDLE:=Color("25384d")
const TEXT_ACTIVE:=Color("10202a")
const TEXT_IDLE:=Color("d4e5f3")
var buttons: Array[Label]=[]
var styles: Array[StyleBoxFlat]=[]
var mouse_status: Label
var source_status: Label
var last_pressed: Array[bool]=[false,false,false,false,false]

func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_RIGHT)
	offset_left=-298;offset_top=-184;offset_right=-18;offset_bottom=-18
	var panel:=PanelContainer.new();panel.mouse_filter=Control.MOUSE_FILTER_IGNORE;panel.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT);add_child(panel)
	var background:=StyleBoxFlat.new();background.bg_color=Color(0.055,0.09,0.14,0.90)
	background.set_corner_radius_all(10);background.content_margin_left=12;background.content_margin_right=12;background.content_margin_top=10;background.content_margin_bottom=10
	panel.add_theme_stylebox_override("panel",background)
	var column:=VBoxContainer.new();column.mouse_filter=Control.MOUSE_FILTER_IGNORE;column.add_theme_constant_override("separation",4);panel.add_child(column)
	source_status=Label.new();source_status.text="INPUTS · LIVE";source_status.add_theme_font_size_override("font_size",14);source_status.add_theme_color_override("font_color",Color("9fb4c9"));column.add_child(source_status)
	var top:=HBoxContainer.new();top.mouse_filter=Control.MOUSE_FILTER_IGNORE;top.alignment=BoxContainer.ALIGNMENT_CENTER;column.add_child(top)
	top.add_child(keycap("W",48))
	var middle:=HBoxContainer.new();middle.mouse_filter=Control.MOUSE_FILTER_IGNORE;middle.alignment=BoxContainer.ALIGNMENT_CENTER;middle.add_theme_constant_override("separation",6);column.add_child(middle)
	for n in ["A","S","D"]:middle.add_child(keycap(n,48))
	var bottom:=HBoxContainer.new();bottom.mouse_filter=Control.MOUSE_FILTER_IGNORE;bottom.alignment=BoxContainer.ALIGNMENT_CENTER;column.add_child(bottom)
	bottom.add_child(keycap("SPACE",150))
	mouse_status=Label.new();mouse_status.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER;mouse_status.add_theme_font_size_override("font_size",13);column.add_child(mouse_status)
	reset()

func keycap(name: String,width: int) -> PanelContainer:
	var panel:=PanelContainer.new();panel.mouse_filter=Control.MOUSE_FILTER_IGNORE;panel.custom_minimum_size=Vector2(width,27)
	var style:=StyleBoxFlat.new();style.bg_color=KEY_IDLE;style.set_corner_radius_all(5);panel.add_theme_stylebox_override("panel",style)
	var caption:=Label.new();caption.text=name;caption.horizontal_alignment=HORIZONTAL_ALIGNMENT_CENTER;caption.vertical_alignment=VERTICAL_ALIGNMENT_CENTER;caption.add_theme_font_size_override("font_size",14);caption.add_theme_color_override("font_color",TEXT_IDLE)
	panel.add_child(caption);styles.append(style);buttons.append(caption)
	return panel

func set_row(movement: Vector2,jump: bool,mouse_delta: Vector2,yaw_degrees: float,scripted: bool,recording: bool) -> void:
	var now: Array[bool]=[movement.y>0.0,movement.x<0.0,movement.y<0.0,movement.x>0.0,jump]
	for i in now.size():
		if now[i]==last_pressed[i]:continue
		styles[i].bg_color=KEY_ACTIVE if now[i] else KEY_IDLE
		buttons[i].add_theme_color_override("font_color",TEXT_ACTIVE if now[i] else TEXT_IDLE)
	last_pressed=now
	source_status.text="INPUTS · REPLAY/TAS" if scripted else "INPUTS · RECORDING" if recording else "INPUTS · LIVE"
	mouse_status.text="Mouse Δ %+.1f / %+.1f   ·   yaw %.1f°" % [mouse_delta.x,mouse_delta.y,yaw_degrees]

func reset() -> void:
	set_row(Vector2.ZERO,false,Vector2.ZERO,0.0,false,false)
	source_status.text="INPUTS · READY"
