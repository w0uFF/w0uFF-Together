extends RefCounted
## Local pose history for the primitive lab only. Ghosts never drive physics.
const TICK_HZ := 240
const STRIDE := 8
const MAX_SAMPLES := 36000 # 20 minutes at 30 Hz
const MAX_GHOSTS := 10
const MAX_FILE_BYTES := 4000000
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

static func save(frames: Array, directory: String = DIRECTORY, model: String = "legacy") -> String:
	if model not in MODELS or not valid_frames(frames):
		return ""
	if DirAccess.make_dir_recursive_absolute(directory) != OK:
		return ""
	var stamp := "%020d" % int(Time.get_unix_time_from_system()*1000000.0)
	var nonce := "%020d_%010d" % [Time.get_ticks_usec(),randi()]
	var name := "run_%s_%s.json" % [stamp,nonce]
	var path := directory.path_join(name)
	if FileAccess.file_exists(path):
		return ""
	var scratch := path + ".tmp"
	var file := FileAccess.open(scratch,FileAccess.WRITE)
	if not file:
		return ""
	var payload := JSON.stringify({"version":1,"tick_hz":TICK_HZ,"stride":STRIDE,"map":"primitive_lab","model":model,"frames":frames})
	if payload.to_utf8_buffer().size() > MAX_FILE_BYTES:
		file.close()
		DirAccess.remove_absolute(scratch)
		return ""
	file.store_string(payload)
	file.close()
	if DirAccess.rename_absolute(scratch,path) != OK:
		return ""
	return path

static func load_recent(directory: String = DIRECTORY, limit: int = MAX_GHOSTS, model: String = "legacy") -> Array[Dictionary]:
	var runs: Array[Dictionary] = []
	var dir := DirAccess.open(directory)
	if not dir:
		return runs
	var files := dir.get_files()
	files.sort()
	files.reverse()
	for filename in files:
		if runs.size() >= clampi(limit,0,MAX_GHOSTS):
			break
		if not filename.begins_with("run_") or not filename.ends_with(".json"):
			continue
		var file := FileAccess.open(directory.path_join(filename),FileAccess.READ)
		if not file or file.get_length() > MAX_FILE_BYTES:
			continue
		var data := decode(file.get_as_text())
		file.close()
		if data.is_empty() or data.model!=model:
			continue
		data["name"] = filename
		runs.append(data)
	return runs
