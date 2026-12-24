#!/usr/bin/env python3
"""Isolated native-inspired horizontal air-force diagnostic (cm / seconds).

Observed decoded branch: gate on projection of physics velocity along the
normalized desired vector; vertical fall speed maps -500..-5000 to 550..1000,
threshold and force are multiplied by AirControlShuffle. At or below the gate
the whole 2000 cm/s² acceleration is applied, rather than clamping the total
horizontal speed or replacing the current vector. This is not Chaos, not a
full ground/rolling-sphere simulation, and not a native input recipe.
"""
from dataclasses import dataclass
import math

@dataclass(frozen=True)
class AirResult:
    vx: float
    vy: float
    projection: float
    threshold: float
    accelerated: bool


def shuffle_recovery(elapsed_s: float) -> float:
    """The decoded embedded 1.25s track has zero endpoint cubic tangents.
    Use an explicit experimenter-supplied time since shuffle; do not assume
    which pad/jump event triggers it.
    """
    t=max(0.,min(1.,elapsed_s/1.25))
    return t*t*(3.-2.*t)


def projection_limit(vz_cm_s:float,shuffle:float=1.) -> float:
    if not math.isfinite(vz_cm_s) or not math.isfinite(shuffle) or not 0<=shuffle<=1:
        raise ValueError("finite velocity and shuffle in 0..1 required")
    t=max(0.,min(1.,(-vz_cm_s-500.)/4500.))
    return (550.+450.*t)*shuffle


def step_air(vx:float,vy:float,vz:float,dx:float,dy:float,dt:float,shuffle:float=1.) -> AirResult:
    if not all(math.isfinite(x) for x in (vx,vy,vz,dx,dy,dt,shuffle)) or not 0<dt<=.1:
        raise ValueError("finite state and bounded positive timestep required")
    threshold=projection_limit(vz,shuffle)
    length=math.hypot(dx,dy)
    if length<1e-8 or shuffle==0:
        return AirResult(vx,vy,0.0,threshold,False)
    ux,uy=dx/length,dy/length
    projection=vx*ux+vy*uy
    if projection>threshold:
        return AirResult(vx,vy,projection,threshold,False)
    force=2000.*shuffle*dt
    return AirResult(vx+ux*force,vy+uy*force,projection,threshold,True)
