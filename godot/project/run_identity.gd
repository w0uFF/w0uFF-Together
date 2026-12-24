extends RefCounted
## Stable pairing identity for new local input/pose archives only.
## Existing independent archives are never guessed or renamed.

static func create() -> String:
	return "%020d_%020d_%010d" % [int(Time.get_unix_time_from_system()*1000000.0),Time.get_ticks_usec(),randi()]

static func valid(value: Variant) -> bool:
	if not value is String:return false
	var parts: PackedStringArray=value.split("_")
	if parts.size()!=3 or parts[0].length()!=20 or parts[1].length()!=20 or parts[2].length()!=10:return false
	for part in parts:
		for ch in part:
			if ch not in "0123456789":return false
	return true

static func filename(id: String) -> String:
	return "run_%s.json"%id if valid(id) else ""

static func matches(data: Dictionary,name: String) -> bool:
	return not data.has("run_id") or (valid(data.run_id) and filename(data.run_id)==name)
