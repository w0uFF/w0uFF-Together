extends RefCounted
## Isolated horizontal force branch from decoded character logic.
## Ground handling, contact traces, Chaos and shuffle triggers are not reproduced.
static func limit(vz: float, shuffle: float = 1.0) -> float:
	var t := clampf((-vz-5.0)/45.0,0.0,1.0)
	return (5.5+4.5*t)*clampf(shuffle,0.0,1.0)

static func acceleration(velocity: Vector2, vz: float, wish: Vector2, shuffle: float = 1.0) -> Vector2:
	if wish.length_squared()<1e-8 or shuffle<=0.0:
		return Vector2.ZERO
	var direction:=wish.normalized()
	if velocity.dot(direction)>limit(vz,shuffle):
		return Vector2.ZERO
	return direction*20.0*clampf(shuffle,0.0,1.0)

static func recovery(elapsed: float) -> float:
	var t:=clampf(elapsed/1.25,0.0,1.0)
	return t*t*(3.0-2.0*t)
