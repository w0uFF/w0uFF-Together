#!/usr/bin/env python3
"""Deterministic *diagnostic* model of the observed vertical event ordering.

This is not Chaos, the full character controller, or a valid TAS. It isolates
Blueprint default values (Sphere AddForce acceleration-change and AddImpulse
velocity-change). It omits constraints, floor-normal changes, JumpForceFix,
wing forces, actual collision tracing, damping and engine frame scheduling.
The optional fall-probe event requires a separately supplied interface-returned
force, not the landscape actor override; do not treat its apex as observed.
Explicit contact/jump events are supplied by the experimenter (never a run).
"""
from dataclasses import dataclass
import argparse
import csv
import math
from pathlib import Path


@dataclass(frozen=True)
class Params:
    gravity_cm_s2: float = 2600.0
    jump_delta_v_cm_s: float = 1275.0
    pad_delta_v_cm_s: float = 3000.0
    pad_delay_s: float = 0.01
    pad_cooldown_s: float = 0.3
    tick_hz: int = 240
    trace_query_force_cm_s: float | None = None
    trace_velocity_threshold_cm_s: float = -200.0
    trace_force_multiplier: float = 3.0
    max_walkable_normal_z: float = 0.699999988079071


@dataclass(frozen=True)
class Event:
    tick: int
    kind: str


def should_probe_trampoline(vz_cm_s, *, locally_controlled, dead=False, climbing=False, params=Params()):
    """Observed gate before the downward native sphere query; it does not certify a hit."""
    return locally_controlled and not dead and not climbing and vz_cm_s < params.trace_velocity_threshold_cm_s


def jump_trace_accepts(*, blocking, initial_overlap, impact_normal_z, params=Params()):
    """Observed positive ground-trace condition; normal is the native hit normal."""
    return blocking and not initial_overlap and impact_normal_z > params.max_walkable_normal_z


def simulate(events, params=Params(), seconds=3.0):
    if params.tick_hz <= 0 or seconds <= 0:
        raise ValueError('positive duration and tick rate required')
    dt=1.0/params.tick_hz
    delay=math.ceil(params.pad_delay_s*params.tick_hz)
    cooldown=math.ceil(params.pad_cooldown_s*params.tick_hz)
    by_tick={}
    for ev in events:
        if ev.tick<0 or ev.kind not in {'pad_contact','trace_pad_contact','jump'}:raise ValueError('invalid event')
        if ev.kind=='trace_pad_contact' and (params.trace_query_force_cm_s is None or not math.isfinite(params.trace_query_force_cm_s) or params.trace_query_force_cm_s <= 0):
            raise ValueError('fall-probe simulation needs the independently supplied interface return')
        by_tick.setdefault(ev.tick,[]).append(ev.kind)
    pending=[];next_pad=0;z=0.0;v=0.0;data=[]
    for tick in range(math.ceil(seconds*params.tick_hz)):
        labels=[]
        for kind in by_tick.get(tick,[]):
            if kind=='jump':
                # Observed Jump explicitly zeroes vertical velocity before impulse.
                v=params.jump_delta_v_cm_s;labels.append('jump_impulse')
            elif tick>=next_pad:
                if kind=='trace_pad_contact' and not should_probe_trampoline(v, locally_controlled=True, params=params):
                    labels.append('trace_rejected')
                    continue
                # A trace event means the experimenter supplied a successful native-like pad hit.
                # The interface return is explicitly independent of map property override.
                force=params.pad_delta_v_cm_s if kind=='pad_contact' else params.trace_query_force_cm_s*params.trace_force_multiplier
                v=0.0;pending.append((tick+delay,force));next_pad=tick+cooldown
                labels.append('pad_reset' if kind=='pad_contact' else 'trace_pad_reset')
        for due,force in list(pending):
            if tick==due:
                v+=force;pending.remove((due,force));labels.append('pad_impulse')
        data.append((tick,tick*dt,z,v,'+'.join(labels)))
        # Semi-implicit isolated ballistic approximation, not the native solver.
        v -= params.gravity_cm_s2*dt;z += v*dt
    return data


def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--output',type=Path,required=True);ap.add_argument('--hz',type=int,default=240);ap.add_argument('--pad-force',type=float,default=3000);a=ap.parse_args()
    p=Params(tick_hz=a.hz,pad_delta_v_cm_s=a.pad_force);delay=math.ceil(p.pad_delay_s*p.tick_hz)
    cases={'pad_only':[Event(0,'pad_contact')], 'jump_before_reset':[Event(0,'jump'),Event(1,'pad_contact')], 'jump_between_reset_and_impulse':[Event(0,'pad_contact'),Event(max(1,delay-1),'jump')], 'jump_after_impulse':[Event(0,'pad_contact'),Event(delay+1,'jump')]}
    with a.output.open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['case','tick','seconds','z_cm','vz_cm_s','event'])
        for name,events in cases.items():
            rows=simulate(events,p); w.writerows((name,*row) for row in rows);print(name,'approx apex m',round(max(r[2] for r in rows)/100,3))

if __name__=='__main__':main()
