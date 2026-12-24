extends RefCounted
## Local pose history for the primitive lab only. Ghosts never drive physics.
const RunIdentity=preload("res://run_identity.gd")
const TICK_HZ := 240
const STRIDE := 8
const MAX_SAMPLES := 36000 # 20 minutes at 30 Hz
const MAX_GHOSTS := 10
const MAX_FILE_BYTES := 4000000
const MAX_SCANNED := 128
const MAX_SCAN_BYTES := 64*1024*1024
const MAX_PREVIEWS := 40
const DIRECTORY := "user://movement_lab_ghosts"
const MODELS := ["legacy","projection_air","observed_vertical"]
const COLOURS := ["ffb454","58dfba","9cb9ff","ef87b7","cae765","b394ff","65d7eb","ff8a75","f0de98","ccd5e2"]

static func valid_frames(frames: Variant) -> bool:
	if not frames is Array or frames.is_empty() or frames.size() > MAX_SAMPLES:
		return false
	for i in frames.size():
		var frame: Variant = frames[i]
		if not frame is Array or frame.size() != 4:
			return false
		for v in frame:
			if not (v is int or v is float) or not is_finite(float(v)):
				return false
		if float(frame[0]) != float(i * STRIDE):
			return false
		for axis in range(1,4):
			if absf(float(frame[axis])) > 10000.0:
				return false
	return true

static func decode(text: String) -> Dictionary:
	var data: Variant = JSON.parse_string(text)
	if not data is Dictionary or data.get("version") != 1 or data.get("tick_hz") != TICK_HZ or data.get("stride") != STRIDE or data.get("map") != "primitive_lab":
		return {}
	if data.get("model","legacy") not in MODELS or not valid_frames(data.get("frames")):
		return {}
	if data.has("run_id") and not RunIdentity.valid(data.run_id):return {}
	data["model"]=data.get("model","legacy")
	return data

static func sample(frames: Array, at_tick: int) -> Vector3:
	# The stored frames are validated once when loaded, so this is O(1).
	var index := clampi(at_tick / STRIDE, 0, frames.size()-1)
	var next := mini(index+1,frames.size()-1)
	var a: Array = frames[index]
	var b: Array = frames[next]
	var fraction := clampf(float(at_tick - index*STRIDE)/float(STRIDE),0.0,1.0)
	return Vector3(float(a[1]),float(a[2]),float(a[3])).lerp(Vector3(float(b[1]),float(b[2]),float(b[3])),fraction)

static func save(frames: Array, directory: String = DIRECTORY, model: String = "legacy",run_id: String="") -> String:
	if model not in MODELS or not valid_frames(frames):
		return ""
	if DirAccess.make_dir_recursive_absolute(directory) != OK:
		return ""
	if not run_id.is_empty() and not RunIdentity.valid(run_id):return ""
	var id:=RunIdentity.create() if run_id.is_empty() else run_id
	var name:=RunIdentity.filename(id)
	if name.is_empty():return ""
	var path:=directory.path_join(name)
	var scratch:=path+".tmp"
	var dir:=DirAccess.open(directory)
	if not dir or dir.is_link(name) or dir.is_link(scratch.get_file()) or FileAccess.file_exists(path) or FileAccess.file_exists(scratch):return ""
	var file := FileAccess.open(scratch,FileAccess.WRITE)
	if not file:
		return ""
	var record={"version":1,"tick_hz":TICK_HZ,"stride":STRIDE,"map":"primitive_lab","model":model,"frames":frames}
	if not run_id.is_empty():record["run_id"]=run_id
	var payload:=JSON.stringify(record)
	if payload.to_utf8_buffer().size() > MAX_FILE_BYTES:
		file.close()
		DirAccess.remove_absolute(scratch)
		return ""
	file.store_string(payload);file.flush();var result:=file.get_error();file.close()
	if result!=OK or FileAccess.file_exists(path):
		DirAccess.remove_absolute(scratch);return ""
	if DirAccess.rename_absolute(scratch,path)!=OK:
		DirAccess.remove_absolute(scratch);return ""
	return path

static func valid_name(name: String) -> bool:
	# A chosen archive must be a basename in the local ghost directory.
	return name.begins_with("run_") and name.ends_with(".json") and name.get_file()==name and not name.contains("\\") and not name.contains(":") and name.length()<=128

static func read_named(directory: String, filename: String) -> Dictionary:
	if not valid_name(filename):return {}
	var dir:=DirAccess.open(directory)
	if not dir or dir.is_link(filename):return {}
	var file:=FileAccess.open(directory.path_join(filename),FileAccess.READ)
	if not file or file.get_length()>MAX_FILE_BYTES:return {}
	var data:=decode(file.get_as_text())
	file.close()
	if not RunIdentity.matches(data,filename):return {}
	if not data.is_empty():data["name"]=filename
	return data

static func scan(directory: String, limit: int, model: String, previews_only: bool) -> Array[Dictionary]:
	var runs: Array[Dictionary]=[]
	var dir:=DirAccess.open(directory)
	if not dir or model not in MODELS:return runs
	var files:=dir.get_files();files.sort();files.reverse()
	var count:=0
	var bytes:=0
	for filename in files:
		if runs.size()>=limit or count>=MAX_SCANNED:break
		if not valid_name(filename) or dir.is_link(filename):continue
		count+=1
		var file:=FileAccess.open(directory.path_join(filename),FileAccess.READ)
		if not file or file.get_length()>MAX_FILE_BYTES:continue
		var size:=file.get_length()
		if bytes+size>MAX_SCAN_BYTES:break
		bytes+=size
		var data:=decode(file.get_as_text());file.close()
		if data.is_empty() or data.model!=model or not RunIdentity.matches(data,filename):continue
		if previews_only:
			runs.append({"name":filename,"model":model,"seconds":float(data.frames[-1][0])/TICK_HZ})
		else:
			data["name"]=filename;runs.append(data)
	return runs

static func list_previews(directory: String=DIRECTORY,model: String="legacy") -> Array[Dictionary]:
	return scan(directory,MAX_PREVIEWS,model,true)

static func load_recent(directory: String=DIRECTORY,limit: int=MAX_GHOSTS,model: String="legacy") -> Array[Dictionary]:
	return scan(directory,clampi(limit,0,MAX_GHOSTS),model,false)

static func load_selected(directory: String,names: PackedStringArray,model: String) -> Array[Dictionary]:
	var runs: Array[Dictionary]=[]
	if names.is_empty() or names.size()>MAX_GHOSTS or model not in MODELS:return runs
	var seen: Dictionary={}
	for name in names:
		if seen.has(name):return []
		seen[name]=true
		var data:=read_named(directory,name)
		if data.is_empty() or data.model!=model:return []
		runs.append(data)
	return runs

static func label_for_preview(preview: Dictionary) -> String:
	# New archive filenames begin with a fixed-width UNIX microsecond timestamp.
	var parts:=str(preview.name).split("_")
	var when:=parts[1] if parts.size()>2 else str(preview.name)
	if when.is_valid_int():
		var unix_seconds:=int(when)/1000000
		if unix_seconds>0 and unix_seconds<4102444800:
			when=Time.get_datetime_string_from_unix_time(unix_seconds,true)+" UTC"
	return "%s   •   %.2f s" % [when,float(preview.seconds)]
