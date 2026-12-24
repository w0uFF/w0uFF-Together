"""Aggregate optional native calibration CSV fields, without publishing positions.
World-time comparisons use consecutive sample ticks and observed delta seconds;
they are still frame observations, not a substep trace or proof of cause.
"""
from __future__ import annotations

import argparse
import csv
import json
import math
import statistics
from dataclasses import asdict
from pathlib import Path
from typing import Mapping, Sequence

from telemetry_fit import MAX_FILE_BYTES, MAX_ROWS, WINDOW_STEPS, fit_samples, robust_line, samples_from_rows


def detail_number(row: Mapping[str,str], key: str) -> float | None:
    try:v=float(row[key])
    except (KeyError,ValueError,TypeError):return None
    return v if math.isfinite(v) else None


def inspect_capture(rows: Sequence[Mapping[str,str]]) -> dict:
    samples=samples_from_rows(rows)
    try:
        wall=asdict(fit_samples(samples))
    except ValueError:
        wall=None
    report={"wall_clock_fit":wall,"wall_clock_fit_available":wall is not None,"native_substeps_verified":False,
            "detailed_rows":0,"world_time_windows":0}
    details=[]
    for i,(row,s) in enumerate(zip(rows,samples)):
        if row.get("physics_details_valid")!="1" or row["valid"]!="1" or row["fly"]!="0" or row.get("wings","0")!="0":continue
        keys=("world_dt_s","sphere_mass_kg","capsule_mass_kg","gravity_force","gravity_error_scale","floor_normal_z")
        v=[detail_number(row,k) for k in keys]
        if any(a is None for a in v):continue
        dt,ms,mc,force,scale,normal_z=v
        if not (0<dt<=0.1 and 0<ms<=100000 and 0<mc<=100000 and abs(normal_z)<=1.01):continue
        details.append((i,dt,ms,mc,force,scale,normal_z))
    report["detailed_rows"]=len(details)
    if not details:
        report["status"]="historical_wall_clock_only" if wall is not None else "insufficient_wall_clock_windows";return report
    report["sphere_mass_kg_median"]=statistics.median(d[2] for d in details)
    report["capsule_mass_kg_median"]=statistics.median(d[3] for d in details)
    report["sphere_mass_kg_range"]=[min(d[2] for d in details),max(d[2] for d in details)]
    report["capsule_mass_kg_range"]=[min(d[3] for d in details),max(d[3] for d in details)]
    report["gravity_force_cm_s2_median"]=statistics.median(d[4] for d in details)
    report["gravity_error_scale_median"]=statistics.median(d[5] for d in details)
    report["ideal_coupled_vertical_gravity_m_s2_median"]=statistics.median(
        d[4]*d[5]*d[6]*d[2]/(d[2]+d[3])/100 for d in details
    )
    by_index={d[0]:d for d in details}
    world_windows=[];ratios=[]
    for start in range(0,len(samples)-WINDOW_STEPS,WINDOW_STEPS):
        end=start+WINDOW_STEPS;group=samples[start:end+1]
        span=(group[-1].elapsed_us-group[0].elapsed_us)/1e6
        if not .075<=span<=.18 or any(k not in by_index for k in range(start,end+1)):continue
        if any(not x.airborne or x.world!=group[0].world or x.pawn!=group[0].pawn
               or abs(x.sphere_cm_s-x.capsule_cm_s)>=50 for x in group):continue
        if any(abs(a.sphere_cm_s-b.sphere_cm_s)>100
               or not 1000<=b.elapsed_us-a.elapsed_us<=20000 for a,b in zip(group,group[1:])):continue
        try:
            ticks=[int(rows[k]["tick"]) for k in range(start,end+1)]
        except (KeyError,ValueError):continue
        if any(b-a!=1 for a,b in zip(ticks,ticks[1:])):continue
        world=[0.0]
        for k in range(start+1,end+1):world.append(world[-1]+by_index[k][1])
        if not .025<=world[-1]<=.3:continue
        velocities=[s.sphere_cm_s for s in group]
        tm,vm=statistics.mean(world),statistics.mean(velocities)
        slope=sum((t-tm)*(v-vm) for t,v in zip(world,velocities))/sum((t-tm)**2 for t in world)
        world_windows.append((vm,slope));ratios.append(world[-1]/span)
    report["world_time_windows"]=len(world_windows)
    report["status"]="detailed_but_insufficient_world_time"
    if len(world_windows)>=16:
        try:
            intercept,slope=robust_line(world_windows)
            report["world_time_gravity_m_s2"]=-intercept/100
            report["world_time_damping_s_inv"]=-slope
            report["world_to_wall_time_ratio_median"]=statistics.median(ratios)
            report["status"]="detailed_observational_fit"
        except ValueError:pass
    return report


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("telemetry",type=Path)
    p=parser.parse_args().telemetry
    if not p.is_file() or p.stat().st_size>MAX_FILE_BYTES:parser.error("expected a bounded local CSV")
    rows=[]
    with p.open(encoding="utf-8-sig",newline="") as stream:
        for row in csv.DictReader(stream):
            if len(rows)>=MAX_ROWS:parser.error("too many telemetry rows")
            rows.append(row)
    print(json.dumps(inspect_capture(rows),indent=2,allow_nan=False))


if __name__=="__main__":main()
