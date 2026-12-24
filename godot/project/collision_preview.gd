extends Node3D
## Private convex candidates: draw only, with no physics bodies. Missing static-mesh
## collision must be exported/validated before a usable course can be reconstructed.
var catalogue: Dictionary = {}
var focus_cm := Vector3.ZERO
var surface: MeshInstance3D
var lines: MeshInstance3D
var camera: Camera3D
var info: Label
var radius := 80.0
var orbit_yaw := 0.6
var orbit_pitch := 0.45
var distance := 110.0
var shape_count := 0
var triangles := 0
var private_loaded := false
var vertices_emitted := 0
const MAX_VERTICES := 750000

func _ready() -> void:
	var path := ""
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--catalogue="):path=arg.trim_prefix("--catalogue=")
	if not path.is_empty() and FileAccess.file_exists(path):
		var value: Variant=JSON.parse_string(FileAccess.get_file_as_string(path))
		if value is Dictionary and value.get("format_version")==1:catalogue=value
	var requested: Variant=get_tree().get_meta("collision_focus_cm",Vector3.ZERO)
	if requested is Vector3:focus_cm=requested
	private_loaded=catalogue.get("convex_candidates",[]) is Array and not catalogue.get("convex_candidates",[]).is_empty()
	var smoke: bool="--smoke-collision" in OS.get_cmdline_user_args()
	if smoke and private_loaded:
		# Smoke only: choose a real convex vertex to exercise the local renderer.
		# This is not a predetermined cut or a safe checkpoint.
		var first: Dictionary=catalogue.convex_candidates[0];var v: Array=first.vertices_cm[0];focus_cm=Vector3(float(v[0]),float(v[1]),float(v[2]))
	build_view();refresh_geometry()
	if smoke:
		print("COLLISION_PREVIEW_SMOKE real_data=",private_loaded," shapes=",shape_count," triangles=",triangles," vertices=",vertices_emitted)
		get_tree().quit(0 if (not private_loaded or (shape_count>0 and triangles>0)) else 2)

func build_view() -> void:
	var env:=WorldEnvironment.new();env.environment=Environment.new();env.environment.background_mode=Environment.BG_COLOR;env.environment.background_color=Color("101a28");env.environment.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR;env.environment.ambient_light_color=Color("b6c4df");env.environment.ambient_light_energy=0.8;add_child(env)
	var light:=DirectionalLight3D.new();light.rotation_degrees=Vector3(-50,-45,0);light.light_energy=0.85;add_child(light)
	surface=MeshInstance3D.new();add_child(surface)
	lines=MeshInstance3D.new();add_child(lines)
	var marker:=MeshInstance3D.new();var marker_mesh:=SphereMesh.new();marker_mesh.radius=0.5;marker_mesh.height=1.0;marker.mesh=marker_mesh;var amber:=StandardMaterial3D.new();amber.albedo_color=Color("ffcb6b");amber.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED;marker.material_override=amber;add_child(marker)
	camera=Camera3D.new();camera.current=true;camera.far=5000;add_child(camera);update_camera()
	var canvas:=CanvasLayer.new();add_child(canvas)
	var panel:=PanelContainer.new();panel.position=Vector2(20,20);panel.custom_minimum_size.x=530;canvas.add_child(panel)
	var margin:=MarginContainer.new();for k in ["margin_top","margin_bottom","margin_left","margin_right"]:margin.add_theme_constant_override(k,12)
	panel.add_child(margin);var box:=VBoxContainer.new();margin.add_child(box)
	var title:=Label.new();title.text="WOUFF / PRIVATE COLLISION RESEARCH";title.add_theme_font_size_override("font_size",22);box.add_child(title)
	info=Label.new();info.add_theme_font_size_override("font_size",15);box.add_child(info)
	var controls:=HBoxContainer.new();box.add_child(controls)
	var slider:=HSlider.new();slider.min_value=20;slider.max_value=200;slider.step=10;slider.value=radius;slider.custom_minimum_size.x=250;slider.value_changed.connect(func(v):radius=v;refresh_geometry());controls.add_child(slider)
	var back:=Button.new();back.text="Back to checkpoints";back.pressed.connect(func():get_tree().change_scene_to_file("res://Main.tscn"));controls.add_child(back)
	var hint:=Label.new();hint.text="Right drag: orbit  •  wheel: zoom  •  amber marker: selected origin\nGeometry candidates only; no collision or teleport validation.";box.add_child(hint)

func local_point(v: Array) -> Vector3:
	return Vector3((float(v[0])-focus_cm.x)/100.0,(float(v[2])-focus_cm.z)/100.0,-(float(v[1])-focus_cm.y)/100.0)

func refresh_geometry() -> void:
	shape_count=0;triangles=0;vertices_emitted=0
	var draw_mesh:=ImmediateMesh.new();var wire_mesh:=ImmediateMesh.new()
	var mat:=StandardMaterial3D.new();mat.vertex_color_use_as_albedo=true;mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED;mat.cull_mode=BaseMaterial3D.CULL_DISABLED
	var wire_mat:=StandardMaterial3D.new();wire_mat.vertex_color_use_as_albedo=true;wire_mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	var faces:=PackedVector3Array();var colors:=PackedColorArray();var edges:=PackedVector3Array()
	for raw in catalogue.get("convex_candidates",[]):
		if not raw is Dictionary:continue
		var verts: Variant=raw.get("vertices_cm",[]);var ids: Variant=raw.get("indices",[])
		if not verts is Array or not ids is Array or verts.size()<4 or ids.size()%3!=0 or ids.is_empty():continue
		var points:=PackedVector3Array();var near:=false;var bounds_low:=Vector3(INF,INF,INF);var bounds_high:=Vector3(-INF,-INF,-INF)
		for v in verts:
			if not v is Array or v.size()!=3:continue
			var p:=local_point(v);if not p.is_finite():continue
			points.append(p);bounds_low=bounds_low.min(p);bounds_high=bounds_high.max(p)
		if points.size()!=verts.size():continue
		var closest:=Vector3(clampf(0,bounds_low.x,bounds_high.x),clampf(0,bounds_low.y,bounds_high.y),clampf(0,bounds_low.z,bounds_high.z))
		near=closest.length()<=radius
		if not near:continue
		if vertices_emitted+ids.size()>MAX_VERTICES:break
		var col:=Color("456d85") if raw.get("profile","")=="Custom" else Color("626a8c")
		var valid_face_count:=0
		for j in range(0,ids.size(),3):
			var ia:=int(ids[j]);var ib:=int(ids[j+1]);var ic:=int(ids[j+2]);if mini(ia,mini(ib,ic))<0 or maxi(ia,maxi(ib,ic))>=points.size():continue
			var a:=points[ia];var b:=points[ib];var c:=points[ic]
			if (b-a).cross(c-a).length_squared()<0.000000001:continue
			faces.append_array(PackedVector3Array([a,b,c]));colors.append_array(PackedColorArray([col,col,col]));edges.append_array(PackedVector3Array([a,b,b,c,c,a]));valid_face_count+=1
		if valid_face_count>0:shape_count+=1;triangles+=valid_face_count;vertices_emitted+=valid_face_count*3
	if not faces.is_empty():
		draw_mesh.surface_begin(Mesh.PRIMITIVE_TRIANGLES,mat)
		for i in faces.size():draw_mesh.surface_set_color(colors[i]);draw_mesh.surface_add_vertex(faces[i])
		draw_mesh.surface_end()
	if not edges.is_empty():
		wire_mesh.surface_begin(Mesh.PRIMITIVE_LINES,wire_mat);wire_mesh.surface_set_color(Color("8aa4bb"))
		for p in edges:wire_mesh.surface_add_vertex(p)
		wire_mesh.surface_end()
	surface.mesh=draw_mesh;lines.mesh=wire_mesh
	var origin:float=float(catalogue.get("height_origin_cm",0))
	info.text="Focus: %.1f m | %.0f cm / %.0f cm / %.0f cm\nRadius: %.0f m • %d convex candidates • %d triangles\n%s"%[(focus_cm.z-origin)/100,focus_cm.x,focus_cm.y,focus_cm.z,radius,shape_count,triangles,"Coverage is incomplete; static mesh dependencies remain." if private_loaded else "Private collision geometry not loaded. Update the private catalogue when supplied."]

func update_camera() -> void:
	var horizontal:=cos(orbit_pitch)*distance;camera.position=Vector3(sin(orbit_yaw)*horizontal,sin(orbit_pitch)*distance,cos(orbit_yaw)*horizontal);camera.look_at(Vector3.ZERO)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT):orbit_yaw-=event.relative.x*0.005;orbit_pitch=clampf(orbit_pitch+event.relative.y*0.005,-1.2,1.2);update_camera()
	if event is InputEventMouseButton and event.pressed:
		if event.button_index==MOUSE_BUTTON_WHEEL_UP:distance=clampf(distance*0.85,4,1000);update_camera()
		elif event.button_index==MOUSE_BUTTON_WHEEL_DOWN:distance=clampf(distance*1.18,4,1000);update_camera()
