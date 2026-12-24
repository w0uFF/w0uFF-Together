"""Observational pad-attempt timing from a local detailed Wouff telemetry CSV.

A rising Bouncing flag is not an exact pad-contact/physics-substep timestamp.
Do not identify a cut, causality or the same pad from this report alone.
"""
from __future__ import annotations

import argparse
import csv
import json
import math
from dataclasses import dataclass
from pathlib import Path
from statistics import median

MAX_ROWS = 120_000
MAX_FILE_BYTES = 100 * 1024 * 1024
WINDOW_US = 150_000
MAX_GAP_US = 50_000
MAX_APEX_US = 8_000_000
MAX_GROUPS = 128
GROUP_RADIUS_CM = 100.0


@dataclass(frozen=True)
class Frame:
    tick: int
    us: int
    world: int
    pawn: int
    valid: bool
    bouncing: bool
    jump: bool
    focused: bool
    grounded: bool
    z: float
    vz: float
    x: float | None = None
    y: float | None = None
    capsule_vz: float | None = None
    ground_component: int | None = None


def flag(row, key):
    value = row[key]
    if value not in ("0", "1"):
        raise ValueError(f"invalid {key}")
    return value == "1"


def optional_float(row,key):
    if key not in row or not row[key]:return None
    value=float(row[key])
    return value if math.isfinite(value) else None


def parse(rows):
    frames = []
    for r in rows:
        if len(frames) >= MAX_ROWS:
            raise ValueError("too many rows")
        tick, us, world, pawn = (int(r[k]) for k in ("tick", "elapsed_us", "world_index", "pawn_index"))
        z, vz = (float(r[k]) for k in ("location_z", "sphere_velocity_z"))
        if min(tick, us) < 0 or not math.isfinite(z) or not math.isfinite(vz):
            raise ValueError("invalid frame")
        if frames and (tick <= frames[-1].tick or us <= frames[-1].us):
            raise ValueError("unordered telemetry")
        f = Frame(tick, us, world, pawn,
                  flag(r, "valid") and flag(r, "native_jump_valid") and not flag(r, "fly") and not flag(r, "wings"),
                  flag(r, "bouncing"), flag(r, "native_jump_down"), flag(r, "input_focused"),
                  flag(r, "grounded"), z, vz,
                  optional_float(r,"location_x"),optional_float(r,"location_y"),
                  optional_float(r,"capsule_velocity_z"),
                  int(r["ground_component_index"]) if r.get("ground_component_index") else None)
        frames.append(f)
    return frames


def consecutive(a, b):
    return (a.valid and b.valid and a.focused and b.focused and
            (a.world, a.pawn) == (b.world, b.pawn) and
            b.tick == a.tick + 1 and 0 < b.us - a.us <= MAX_GAP_US)


def strongest_positive_delta(window, marker_us, field):
    candidates=[]
    for a,b in zip(window,window[1:]):
        if abs(b.us-marker_us)>WINDOW_US:continue
        va,vb=getattr(a,field),getattr(b,field)
        if va is None or vb is None:continue
        change=vb-va
        if change>0 and math.isfinite(change):
            candidates.append((change,b.us-marker_us,b.us-a.us))
    if not candidates:return None
    change,offset,dt=max(candidates,key=lambda x:x[0])
    return {"delta_cm_s":round(change,4),"offset_ms":offset/1000,"sample_interval_ms":dt/1000}


def local_group(groups, f):
    # Anonymous spatial comparison groups, NOT confirmed pad identity.
    if f.x is None or f.y is None:return None
    pos=(f.x,f.y,f.z)
    component=f.ground_component if f.ground_component is not None and f.ground_component>=0 else None
    for i,group in enumerate(groups):
        if group["world"]!=f.world or group["pawn"]!=f.pawn or group["component"]!=component:continue
        if math.dist(pos,group["anchor"])<=GROUP_RADIUS_CM:return i+1
    if len(groups)>=MAX_GROUPS:return None
    groups.append({"world":f.world,"pawn":f.pawn,"component":component,"anchor":pos})
    return len(groups)


def inspect(frames):
    episodes = []
    spatial_groups=[]
    rejected = {"incomplete_window": 0, "discontinuity": 0, "no_observed_apex": 0, "second_bounce": 0, "later_jump": 0}
    left = right = 0
    for i in range(1, len(frames)):
        f = frames[i]
        if frames[i-1].bouncing or not f.bouncing:
            continue
        while left < i and frames[left+1].us <= f.us-WINDOW_US:
            left += 1
        right = max(right, i)
        while right < len(frames)-1 and frames[right].us < f.us+WINDOW_US:
            right += 1
        if frames[left].us > f.us-WINDOW_US or frames[right].us < f.us+WINDOW_US:
            rejected["incomplete_window"] += 1
            continue
        if not all(consecutive(a,b) for a,b in zip(frames[left:right], frames[left+1:right+1])):
            rejected["discontinuity"] += 1
            continue
        edges = [b.us-f.us for a,b in zip(frames[left:right],frames[left+1:right+1])
                 if not a.jump and b.jump and abs(b.us-f.us)<=WINDOW_US]
        held = any(x.jump for x in frames[left:right+1])
        mode = "single_observed_edge" if len(edges)==1 else "multiple_edges" if edges else "held_without_edge" if held else "no_observed_jump"
        highest = f.z
        seen_up = False
        apex = None
        rejected_reason = "no_observed_apex"
        for j in range(i+1, len(frames)):
            prev, cur = frames[j-1], frames[j]
            if cur.us-f.us > MAX_APEX_US:
                break
            if not consecutive(prev,cur):
                rejected_reason = "discontinuity"; break
            if not prev.bouncing and cur.bouncing:
                rejected_reason = "second_bounce"; break
            if cur.us-f.us>WINDOW_US and not prev.jump and cur.jump:
                rejected_reason = "later_jump"; break
            highest = max(highest,cur.z)
            if not cur.grounded and cur.vz > 0:
                seen_up = True
            if seen_up and not cur.grounded and prev.vz > 0 >= cur.vz:
                apex = cur; break
            if seen_up and cur.grounded:
                break
        if apex is None:
            rejected[rejected_reason] += 1
            continue
        window=frames[left:right+1]
        episodes.append({"bounce_sample_tick":f.tick,"mode":mode,
                         "local_comparison_group":local_group(spatial_groups,f),
                         "largest_observed_sphere_vz_gain":strongest_positive_delta(window,f.us,"vz"),
                         "largest_observed_capsule_vz_gain":strongest_positive_delta(window,f.us,"capsule_vz"),
                         "native_jump_edge_offset_ms":[v/1000 for v in edges],
                         "observed_apex_gain_m":round((highest-f.z)/100,4),
                         "observed_time_to_apex_ms":(apex.us-f.us)/1000})
    groups = {}
    for mode in ("no_observed_jump","single_observed_edge","held_without_edge","multiple_edges"):
        gains = [x["observed_apex_gain_m"] for x in episodes if x["mode"]==mode]
        if gains:
            groups[mode]={"n":len(gains),"median_observed_gain_m":median(gains),"range_m":[min(gains),max(gains)]}
    local_comparisons=[]
    for i,_ in enumerate(spatial_groups,1):
        selected=[x for x in episodes if x["local_comparison_group"]==i]
        baseline=[x["observed_apex_gain_m"] for x in selected if x["mode"]=="no_observed_jump"]
        with_edge=[x["observed_apex_gain_m"] for x in selected if x["mode"]=="single_observed_edge"]
        item={"group":i,"episode_count":len(selected),"baseline_count":len(baseline),"single_edge_count":len(with_edge)}
        if baseline and with_edge:
            item["baseline_median_m"]=median(baseline)
            item["single_edge_median_m"]=median(with_edge)
            item["observed_median_difference_m"]=round(median(with_edge)-median(baseline),4)
        local_comparisons.append(item)
    return {"status":"observational_only", "same_pad_verified":False,
            "local_comparison_radius_cm":GROUP_RADIUS_CM,"local_comparisons":local_comparisons,
            "sample_deltas_are_not_impulse_measurements":True,
            "exact_contact_or_substep_verified":False, "accepted_episodes":episodes,
            "rejected":rejected,"unmatched_groups":groups}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("telemetry",type=Path)
    p=parser.parse_args().telemetry
    if not p.is_file() or p.stat().st_size>MAX_FILE_BYTES:
        parser.error("expected a bounded local CSV")
    try:
        with p.open(encoding="utf-8-sig",newline="") as stream:
            report=inspect(parse(csv.DictReader(stream)))
    except (ValueError, KeyError) as err:
        parser.error(f"detailed native telemetry required: {err}")
    print(json.dumps(report,indent=2,allow_nan=False))


if __name__=="__main__":
    main()
