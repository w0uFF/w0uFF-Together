extends RefCounted
## Deterministic finite input enumeration, not an AI decision-maker.
## Geometry is the original primitive lab only, never a native map route seed.
const DURATION := 960
const NO_JUMP := -1000
const ANGLE_OFFSETS := [-20,0,20]
const JUMP_OFFSETS := [NO_JUMP,1,3]
const HOLD_MIN := 180
const HOLD_MAX := 420
const HOLD_STEP := 60

static func candidates(contact: Vector3, target: Vector3) -> Array[Dictionary]:
	var direct:=atan2(target.x-contact.x,-(target.z-contact.z))
	var result: Array[Dictionary]=[]
	for deg in ANGLE_OFFSETS:
		var turn:=roundi((direct+deg_to_rad(deg))/0.0025)
		for jump in JUMP_OFFSETS:
			for hold in range(HOLD_MIN,HOLD_MAX+1,HOLD_STEP):
				result.append({"turn":turn,"jump_offset":jump,"hold":hold})
	return result

static func inputs(contact_tick: int, trial: Dictionary) -> Array[Dictionary]:
	var rows: Array[Dictionary]=[]
	for i in range(DURATION):
		var move:=1.0 if i<contact_tick+int(trial.hold) else 0.0
		rows.append({"move_x":0.0,"move_y":move,"jump":int(trial.jump_offset)!=NO_JUMP and i==contact_tick+int(trial.jump_offset),
			"mouse_x":float(trial.turn) if i==contact_tick else 0.0,"mouse_y":0.0})
	return rows

static func is_better(candidate: Dictionary,best: Dictionary) -> bool:
	if best.is_empty():return true
	if int(candidate.landing_tick)!=int(best.landing_tick):return int(candidate.landing_tick)<int(best.landing_tick)
	return float(candidate.error)<float(best.error)

static func refine(best: Dictionary, previous: Array[Dictionary]) -> Array[Dictionary]:
	var seen: Dictionary={}
	for trial in previous:seen[key(trial)]=true
	var result: Array[Dictionary]=[]
	var turn_base:=int(best.turn)
	var holds: Array[int]=[int(best.hold)-40,int(best.hold)-20,int(best.hold),int(best.hold)+20,int(best.hold)+40]
	var jumps: Array=[NO_JUMP] if int(best.jump_offset)==NO_JUMP else [0,1,2,3,NO_JUMP]
	for deg in [-10,-5,0,5,10]:
		var turn:=turn_base+roundi(deg_to_rad(deg)/0.0025)
		for hold in holds:
			if hold<100 or hold>520:continue
			for jump in jumps:
				var candidate={"turn":turn,"jump_offset":jump,"hold":hold}
				var k:=key(candidate)
				if seen.has(k):continue
				seen[k]=true;result.append(candidate)
	return result

static func key(trial: Dictionary) -> String:
	return "%d:%d:%d" % [trial.turn,trial.jump_offset,trial.hold]
