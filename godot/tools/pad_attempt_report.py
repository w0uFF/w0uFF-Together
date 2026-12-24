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


def flag(row, key):
    value = row[key]
    if value not in ("0", "1"):
        raise ValueError(f"invalid {key}")
    return value == "1"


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
                  flag(r, "grounded"), z, vz)
        frames.append(f)
    return frames


def consecutive(a, b):
    return (a.valid and b.valid and a.focused and b.focused and
            (a.world, a.pawn) == (b.world, b.pawn) and
            b.tick == a.tick + 1 and 0 < b.us - a.us <= MAX_GAP_US)


def inspect(frames):
    episodes = []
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
        episodes.append({"bounce_sample_tick":f.tick,"mode":mode,
                         "native_jump_edge_offset_ms":[v/1000 for v in edges],
                         "observed_apex_gain_m":round((highest-f.z)/100,4),
                         "observed_time_to_apex_ms":(apex.us-f.us)/1000})
    groups = {}
    for mode in ("no_observed_jump","single_observed_edge","held_without_edge","multiple_edges"):
        gains = [x["observed_apex_gain_m"] for x in episodes if x["mode"]==mode]
        if gains:
            groups[mode]={"n":len(gains),"median_observed_gain_m":median(gains),"range_m":[min(gains),max(gains)]}
    return {"status":"observational_only", "same_pad_verified":False,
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
