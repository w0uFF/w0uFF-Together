extends RefCounted
## Local catalogue validation; no private data is bundled with the project.
const MAX_BYTES:=64*1024*1024
const MAX_LANDMARKS:=5000
const TYPES:=["BP_RescuePoint_C","BP_Trampoline_C","Checkpoint_BP_C"]

static func number(v: Variant) -> bool:
	return (v is int or v is float) and is_finite(float(v))

static func point(v: Variant) -> bool:
	if not v is Array or v.size()!=3:return false
	for x in v:
		if not number(x) or absf(float(x))>100000000.0:return false
	return true

static func read(path: String) -> Dictionary:
	if path.is_empty():return {}
	var f:=FileAccess.open(path,FileAccess.READ)
	if not f:return {}
	var length:=f.get_length()
	if length<=0 or length>MAX_BYTES:f.close();return {}
	var value: Variant=JSON.parse_string(f.get_as_text());f.close()
	if not value is Dictionary or value.get("format_version")!=1:return {}
	if not value.get("map") is String or value.map.length()>200 or not number(value.get("height_origin_cm",0)):return {}
	return value

static func identity(row: Dictionary) -> String:
	return str(row.get("level",""))+"|"+str(row.get("actor",""))

static func landmarks(data: Dictionary) -> Array[Dictionary]:
	var result: Array[Dictionary]=[]
	var raw_rows: Variant=data.get("landmarks",[])
	if not raw_rows is Array or raw_rows.size()>MAX_LANDMARKS:return result
	for raw in raw_rows:
		if not raw is Dictionary:continue
		if raw.get("type","") not in TYPES or raw.get("coordinate_space","")!="main_world":continue
		if not number(raw.get("altitude_m")) or absf(float(raw.altitude_m))>100000:continue
		if not point(raw.get("actor_origin_cm")):continue
		var valid:=true
		for k in ["actor","name","level"]:
			var v: Variant=raw.get(k)
			if not v is String or v.is_empty() or v.length()>400:valid=false;break
		if valid:result.append(raw)
	result.sort_custom(func(a,b):return float(a.altitude_m)<float(b.altitude_m))
	return result
