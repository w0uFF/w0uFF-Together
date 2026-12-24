extends Control
## A local position-only view of the original synthetic practice course.
## Fixed projection, actual visible ghost positions, no input or physics control.
const PLAYER_COLOUR:=Color("e0d4ff")
const TAS_COLOUR:=Color("59d8ef")
const PANEL_COLOUR:=Color(0.055,0.09,0.14,0.90)
const TEXT_COLOUR:=Color("d4e5f3")
const MUTED_COLOUR:=Color("9fb4c9")
const ALTITUDE_MIN: float=-2.0
const ALTITUDE_MAX: float=20.0
var world_bounds:=Rect2(Vector2(-12,-20),Vector2(24,32))
var features: Array[Dictionary]=[]
var player_pos:=Vector3.ZERO
var player_yaw:=0.0
var ghosts: Array[Dictionary]=[]
var tas: Dictionary={}
var ready_frame:=false
var panel_style:=StyleBoxFlat.new()

func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_TOP_RIGHT)
	offset_left=-318;offset_top=18;offset_right=-18;offset_bottom=277
	panel_style.bg_color=PANEL_COLOUR;panel_style.set_corner_radius_all(10)
	queue_redraw()

func configure(arena_centre: Vector3,arena_size: Vector3,course_features: Array[Dictionary]) -> void:
	if arena_size.x<=0 or arena_size.z<=0:return
	world_bounds=Rect2(Vector2(arena_centre.x-arena_size.x/2,arena_centre.z-arena_size.z/2),Vector2(arena_size.x,arena_size.z))
	features=course_features.duplicate(true)
	queue_redraw()

func set_frame(pos: Vector3,view_yaw: float,personal: Array[Dictionary],reference: Dictionary) -> void:
	if not pos.is_finite() or not is_finite(view_yaw):return
	player_pos=pos;player_yaw=view_yaw
	ghosts=[]
	for marker in personal:
		if ghosts.size()>=10:break
		if marker.get("pos") is Vector3 and marker.pos.is_finite() and marker.get("colour") is Color:
			ghosts.append(marker.duplicate())
	tas=reference.duplicate() if reference.get("pos") is Vector3 and reference.pos.is_finite() else {}
	ready_frame=true
	if visible:queue_redraw()

func map_rect() -> Rect2:
	var available:=Rect2(Vector2(14,32),Vector2(181,190))
	var scale_factor:=minf(available.size.x/world_bounds.size.x,available.size.y/world_bounds.size.y)
	var map_size:=world_bounds.size*scale_factor
	return Rect2(available.get_center()-map_size*0.5,map_size)

func project(pos: Vector3) -> Dictionary:
	var source:=Vector2(pos.x,pos.z)
	var rel:=(source-world_bounds.position)/world_bounds.size
	var inside:=rel.x>=0 and rel.x<=1 and rel.y>=0 and rel.y<=1
	var area:=map_rect()
	return {"pixel":area.position+rel.clamp(Vector2.ZERO,Vector2.ONE)*area.size,"outside":not inside}

func altitude_y(y: float) -> float:
	var ratio:=clampf((y-ALTITUDE_MIN)/(ALTITUDE_MAX-ALTITUDE_MIN),0,1)
	return lerpf(216.0,41.0,ratio)

func draw_marker(pos: Vector3,colour: Color,radius: float) -> void:
	var p:=project(pos)
	var point: Vector2=p.pixel
	if p.outside:
		draw_circle(point,radius+2,Color("111b29"),true)
		draw_arc(point,radius,0,TAU,18,colour,2,true)
	else:
		draw_circle(point,radius+1.5,Color("111b29"),true)
		draw_circle(point,radius,colour,true)

func draw_altitude_marker(pos: Vector3,colour: Color,x_offset: float) -> void:
	var point:=Vector2(240+x_offset,altitude_y(pos.y))
	if pos.y<ALTITUDE_MIN or pos.y>ALTITUDE_MAX:
		draw_arc(point,4,0,TAU,16,colour,1.5,true)
	else:draw_circle(point,3.8,colour,true)

func _draw() -> void:
	draw_style_box(panel_style,Rect2(Vector2.ZERO,size))
	var font:=ThemeDB.fallback_font
	draw_string(font,Vector2(13,20),"PRACTICE MAP · X/Z",HORIZONTAL_ALIGNMENT_LEFT,-1,14,TEXT_COLOUR)
	var area:=map_rect()
	draw_rect(area,Color("1a2a3a"),true)
	draw_rect(area,Color("39526a"),false,1)
	for feature in features:
		var centre:Vector3=feature.centre
		var dimensions:Vector3=feature.size
		var lo:Vector2=project(centre-dimensions/2).pixel
		var hi:Vector2=project(centre+dimensions/2).pixel
		var r:=Rect2(lo,hi-lo)
		var colour:Color=feature.colour
		draw_rect(r,Color(colour,0.23),true)
		draw_rect(r,colour,false,1)
		draw_string(font,r.position+Vector2(2,11),str(feature.label),HORIZONTAL_ALIGNMENT_LEFT,-1,10,colour)
	draw_line(Vector2(240,41),Vector2(240,216),Color("536c83"),2,true)
	for h in [0.,5.,10.,15.,20.]:
		var y:=altitude_y(h)
		draw_line(Vector2(234,y),Vector2(245,y),MUTED_COLOUR,1)
		draw_string(font,Vector2(250,y+4),str(int(h))+"m",HORIZONTAL_ALIGNMENT_LEFT,-1,11,MUTED_COLOUR)
	if not ready_frame:return
	var outside_count:=0
	for i in ghosts.size():
		var marker:=ghosts[i]
		var pos:Vector3=marker.pos
		draw_marker(pos,marker.colour,3.3)
		draw_altitude_marker(pos,marker.colour,float(i%3-1)*6)
		if project(pos).outside:outside_count+=1
	if not tas.is_empty():
		draw_marker(tas.pos,TAS_COLOUR,4.4)
		draw_altitude_marker(tas.pos,TAS_COLOUR,-11)
		if project(tas.pos).outside:outside_count+=1
	var player_projection:=project(player_pos)
	draw_marker(player_pos,PLAYER_COLOUR,5)
	draw_altitude_marker(player_pos,PLAYER_COLOUR,11)
	if not player_projection.outside:
		var heading:=Vector2(-sin(player_yaw),-cos(player_yaw))
		draw_line(player_projection.pixel,player_projection.pixel+heading*13,PLAYER_COLOUR,2,true)
	else:outside_count+=1
	draw_string(font,Vector2(13,239),"You %.2f m  ·  %d ghosts%s" % [player_pos.y,ghosts.size()," + TAS" if not tas.is_empty() else ""],HORIZONTAL_ALIGNMENT_LEFT,-1,12,TEXT_COLOUR)
	if outside_count>0:draw_string(font,Vector2(13,253),"%d outside map (edge markers)"%outside_count,HORIZONTAL_ALIGNMENT_LEFT,-1,11,MUTED_COLOUR)
