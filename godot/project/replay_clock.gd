extends RefCounted
## Slows only the execution of explicit input ticks in the static primitive lab.
## Engine.time_scale, fixed physics delta and the saved input sequence are unchanged.
var stride:=1
var phase:=0
var paused:=false
var step_requested:=false

func reset() -> void:
	stride=1;phase=0;paused=false;step_requested=false

func slower() -> void:
	stride=mini(stride*2,8);phase=0

func faster() -> void:
	stride=maxi(stride/2,1);phase=0

func single_step() -> void:
	paused=true;step_requested=true

func admit() -> bool:
	if paused:
		if not step_requested:return false
		step_requested=false;return true
	var accepted:=phase==0
	phase=(phase+1)%stride
	return accepted
