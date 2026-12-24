extends RefCounted
## Local lab input history. The old single replay is read for compatibility;
## new runs are unique files so recording another run cannot erase earlier inputs.
const GhostArchive=preload("res://ghost_archive.gd")
const RunIdentity=preload("res://run_identity.gd")
const RouteReference=preload("res://route_reference.gd")
const RouteSearch=preload("res://route_search.gd")
const DIRECTORY:="user://movement_lab_replays"
const LEGACY_FILE:="user://movement_lab_replay.json"
const MAX_BYTES:=128*1024*1024
const MAX_TICKS:=240*7200
const MAX_LISTED:=128
const KEYS:=["move_x","move_y","jump","mouse_x","mouse_y"]

static func valid_inputs(frames: Variant) -> bool:
	if not frames is Array or frames.is_empty() or frames.size()>MAX_TICKS:return false
	for row in frames:
		if not row is Dictionary or not row.has_all(KEYS) or not row.jump is bool:return false
		for k in ["move_x","move_y","mouse_x","mouse_y"]:
			if not (row[k] is float or row[k] is int) or not is_finite(float(row[k])):return false
		if absf(float(row.move_x))>1 or absf(float(row.move_y))>1 or absf(float(row.mouse_x))>100000 or absf(float(row.mouse_y))>100000:return false
	return true

static func decode(text: String) -> Dictionary:
	var d: Variant=JSON.parse_string(text)
	if not d is Dictionary or d.get("version")!=1 or d.get("tick_hz")!=240 or d.get("map")!="primitive_lab":return {}
	var model: Variant=d.get("model","legacy")
	if model not in GhostArchive.MODELS or not valid_inputs(d.get("inputs")):return {}
	if d.has("run_id") and not RunIdentity.valid(d.run_id):return {}
	d["model"]=model
	return d

static func read(path: String) -> Dictionary:
	var dir:=DirAccess.open(path.get_base_dir())
	if not dir or dir.is_link(path.get_file()):return {}
	var f:=FileAccess.open(path,FileAccess.READ)
	if not f:return {}
	var length:=f.get_length()
	if length<=0 or length>MAX_BYTES:f.close();return {}
	var d:=decode(f.get_as_text());f.close()
	return d if RunIdentity.matches(d,path.get_file()) else {}

static func save(frames: Array,model: String,directory: String=DIRECTORY,run_id: String="") -> String:
	if model not in GhostArchive.MODELS or not valid_inputs(frames):return ""
	if DirAccess.make_dir_recursive_absolute(directory)!=OK:return ""
	if not run_id.is_empty() and not RunIdentity.valid(run_id):return ""
	var id:=RunIdentity.create() if run_id.is_empty() else run_id
	var name:=RunIdentity.filename(id)
	if name.is_empty():return ""
	var destination:=directory.path_join(name)
	var stage:=destination+".tmp"
	var dir:=DirAccess.open(directory)
	if not dir or dir.is_link(name) or dir.is_link(stage.get_file()) or FileAccess.file_exists(destination) or FileAccess.file_exists(stage):return ""
	var record={"version":1,"tick_hz":240,"map":"primitive_lab","model":model,"inputs":frames}
	if not run_id.is_empty():record["run_id"]=run_id
	var payload:=JSON.stringify(record)
	if payload.to_utf8_buffer().size()>MAX_BYTES:return ""
	var f:=FileAccess.open(stage,FileAccess.WRITE)
	if not f:return ""
	f.store_string(payload);f.flush();var result:=f.get_error();f.close()
	if result!=OK or FileAccess.file_exists(destination):
		DirAccess.remove_absolute(stage);return ""
	if DirAccess.rename_absolute(stage,destination)!=OK:
		DirAccess.remove_absolute(stage);return ""
	return destination

static func list_paths(directory: String=DIRECTORY,legacy_path: String=LEGACY_FILE) -> PackedStringArray:
	var result:=PackedStringArray()
	var dir:=DirAccess.open(directory)
	if dir:
		var files:=dir.get_files();files.sort();files.reverse()
		for name in files:
			if result.size()>=MAX_LISTED:break
			if not name.begins_with("run_") or not name.ends_with(".json") or name.length()>120 or dir.is_link(name):continue
			result.append(directory.path_join(name))
	if not legacy_path.is_empty() and FileAccess.file_exists(legacy_path):result.append(legacy_path)
	return result

static func load_latest(directory: String=DIRECTORY,legacy_path: String=LEGACY_FILE) -> Dictionary:
	for path in list_paths(directory,legacy_path):
		var data:=read(path)
		if not data.is_empty():
			data["path"]=path;return data
	return {}

static func label_for_path(path: String) -> String:
	if path==LEGACY_FILE:return "Legacy latest replay (preserved)"
	var name:=path.get_file().get_basename().split("_")
	if name.size()>=4 and name[1].is_valid_int():
		var stamp:=int(name[1])/1000000
		return Time.get_datetime_string_from_unix_time(stamp,true)+" UTC · "+name[-1].right(4)
	return path.get_file()

static func synthetic_reference_data(reference: Dictionary={}) -> Dictionary:
	var r:=RouteReference.load_reference() if reference.is_empty() else reference
	if r.is_empty():return {}
	var frames:=RouteSearch.inputs(int(r.contact_tick),r.parameters)
	# Exact executed input prefix; no fabricated per-tick positions.
	frames.resize(int(r.landing_tick)+1)
	return {"version":1,"tick_hz":240,"map":"primitive_lab","model":"legacy","inputs":frames}

static func export_csv(path: String,data: Dictionary,source: String) -> bool:
	if source not in ["personal_lab","synthetic_tas"] or data.get("map")!="primitive_lab" or data.get("tick_hz")!=240 or data.get("model") not in GhostArchive.MODELS:return false
	if not valid_inputs(data.get("inputs")) or path.get_extension().to_lower()!="csv" or FileAccess.file_exists(path):return false
	var stage:=path+".tmp."+str(Time.get_ticks_usec())
	if FileAccess.file_exists(stage):return false
	var f:=FileAccess.open(stage,FileAccess.WRITE)
	if not f:return false
	f.store_csv_line(PackedStringArray(["tick","simulated_time_s","move_x","move_y","jump","mouse_delta_x","mouse_delta_y","model","source"]))
	for i in data.inputs.size():
		var row: Dictionary=data.inputs[i]
		f.store_csv_line(PackedStringArray([str(i),"%.9f"%(float(i)/240),str(row.move_x),str(row.move_y),str(int(row.jump)),str(row.mouse_x),str(row.mouse_y),str(data.model),source]))
	f.flush();var result:=f.get_error();f.close()
	if result!=OK or FileAccess.file_exists(path):
		DirAccess.remove_absolute(stage);return false
	if DirAccess.rename_absolute(stage,path)!=OK:
		DirAccess.remove_absolute(stage);return false
	return true
