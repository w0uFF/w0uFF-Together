extends RefCounted
## Local comparison of actual input rows at equal executed tick indices.
## Poses are present only for explicitly paired, recorded samples; no interpolation.
const RunIdentity=preload("res://run_identity.gd")
const ReplayArchive=preload("res://replay_archive.gd")
const GhostArchive=preload("res://ghost_archive.gd")
const RouteReference=preload("res://route_reference.gd")
const TICK_HZ:=240
const MAX_COMPARISON_TICKS:=240*1200

static func compatible_samples(inputs: Array,frames: Array) -> bool:
	if not ReplayArchive.valid_inputs(inputs) or not GhostArchive.valid_frames(frames):return false
	var last:=int(frames[-1][0])
	return last<inputs.size() and inputs.size()-1-last<GhostArchive.STRIDE

static func save_pair(inputs: Array,frames: Array,model: String,input_dir: String=ReplayArchive.DIRECTORY,pose_dir: String=GhostArchive.DIRECTORY) -> Dictionary:
	var id:=RunIdentity.create()
	var result={"input_path":"","pose_path":"","run_id":id}
	result.input_path=ReplayArchive.save(inputs,model,input_dir,id)
	if result.input_path.is_empty():return result
	if compatible_samples(inputs,frames):
		result.pose_path=GhostArchive.save(frames,pose_dir,model,id)
	# If poses failed, the valid inputs remain on disk. Never infer a different run.
	return result

static func prepare(path: String,pose_dir: String=GhostArchive.DIRECTORY) -> Dictionary:
	var personal:=ReplayArchive.read(path)
	var reference:=RouteReference.load_reference()
	var ref_inputs:=ReplayArchive.synthetic_reference_data(reference)
	if personal.is_empty() or reference.is_empty() or ref_inputs.is_empty():return {"error":"A valid recorded input run and TAS reference are required."}
	if personal.model!=reference.model:return {"error":"Comparison requires the same legacy movement model. Ordinary input export remains available."}
	if maxi(personal.inputs.size(),ref_inputs.inputs.size())>MAX_COMPARISON_TICKS:return {"error":"Comparison exceeds the 20-minute limit. Ordinary input export remains available."}
	var pose_frames: Array=[]
	var status: String="unpaired_legacy"
	if personal.has("run_id"):
		var pose:=GhostArchive.read_named(pose_dir,RunIdentity.filename(personal.run_id))
		status="paired_pose_missing_or_invalid"
		if not pose.is_empty() and pose.get("run_id")==personal.run_id and pose.model==personal.model and compatible_samples(personal.inputs,pose.frames):
			pose_frames=pose.frames
			status="paired_recorded_samples"
	return {"personal":personal,"personal_poses":pose_frames,"pose_status":status,"reference":reference,"reference_inputs":ref_inputs.inputs}

static func position_cells(poses: Dictionary,index: int) -> PackedStringArray:
	if not poses.has(index):return PackedStringArray(["","",""])
	var p: Array=poses[index]
	return PackedStringArray([str(p[0]),str(p[1]),str(p[2])])

static func input_cells(inputs: Array,index: int) -> PackedStringArray:
	if index>=inputs.size():return PackedStringArray(["","","","",""])
	var row: Dictionary=inputs[index]
	return PackedStringArray([str(row.move_x),str(row.move_y),str(int(row.jump)),str(row.mouse_x),str(row.mouse_y)])

static func export_csv(path: String,data: Dictionary) -> bool:
	if data.has("error") or path.get_extension().to_lower()!="csv" or FileAccess.file_exists(path):return false
	var parent:=DirAccess.open(path.get_base_dir())
	if not parent or parent.is_link(path.get_file()):return false
	var personal: Dictionary=data.get("personal",{})
	var ref: Dictionary=data.get("reference",{})
	var inputs: Array=data.get("reference_inputs",[])
	var poses: Array=data.get("personal_poses",[])
	var status: String=data.get("pose_status","")
	if personal.get("map")!="primitive_lab" or personal.get("tick_hz")!=TICK_HZ or personal.get("model")!="legacy":return false
	if not ReplayArchive.valid_inputs(personal.get("inputs")) or not ReplayArchive.valid_inputs(inputs):return false
	if not GhostArchive.valid_frames(ref.get("frames")) or not RouteReference.finite_point(ref.get("landing_position")):return false
	if not RouteReference.bounded_int(ref.get("landing_tick"),0,inputs.size()-1) or int(ref.landing_tick)!=inputs.size()-1:return false
	if status not in ["unpaired_legacy","paired_pose_missing_or_invalid","paired_recorded_samples"]:return false
	if status=="paired_recorded_samples":
		if not compatible_samples(personal.inputs,poses):return false
	elif not poses.is_empty():return false
	var count:=maxi(personal.inputs.size(),inputs.size())
	if count>MAX_COMPARISON_TICKS:return false
	var personal_samples: Dictionary={}
	for row in poses:personal_samples[int(row[0])]=row.slice(1,4)
	var reference_samples: Dictionary={}
	for row in ref.frames:reference_samples[int(row[0])]=row.slice(1,4)
	# The landing position is also an actual recorded reference observation.
	reference_samples[int(ref.landing_tick)]=ref.landing_position
	var stage:=path+".tmp."+RunIdentity.create()
	if FileAccess.file_exists(stage) or parent.is_link(stage.get_file()):return false
	var f:=FileAccess.open(stage,FileAccess.WRITE)
	if not f:return false
	f.store_csv_line(PackedStringArray(["executed_tick","completed_simulated_time_s",
		"personal_move_x","personal_move_y","personal_jump","personal_mouse_delta_x","personal_mouse_delta_y",
		"tas_move_x","tas_move_y","tas_jump","tas_mouse_delta_x","tas_mouse_delta_y",
		"personal_recorded_x_m","personal_recorded_y_m","personal_recorded_z_m",
		"tas_recorded_x_m","tas_recorded_y_m","tas_recorded_z_m",
		"personal_pose_status","comparison_basis"]))
	for i in count:
		var row:=PackedStringArray([str(i),"%.9f"%(float(i+1)/TICK_HZ)])
		row.append_array(input_cells(personal.inputs,i));row.append_array(input_cells(inputs,i))
		row.append_array(position_cells(personal_samples,i));row.append_array(position_cells(reference_samples,i))
		row.append(status);row.append("equal_executed_tick_not_equal_progress")
		f.store_csv_line(row)
	f.flush();var result:=f.get_error();f.close()
	if result!=OK or FileAccess.file_exists(path) or parent.is_link(path.get_file()):
		DirAccess.remove_absolute(stage);return false
	if DirAccess.rename_absolute(stage,path)!=OK:
		DirAccess.remove_absolute(stage);return false
	return true
