#!/usr/bin/env python3
"""Private native-capture intake: independent evidence reports, never a native substep trace."""
from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path
from statistics import median

import calibration_diagnostics
import pad_attempt_report
from telemetry_fit import MAX_FILE_BYTES, MAX_ROWS


def read_capture(path):
    if not path.is_file() or path.stat().st_size>MAX_FILE_BYTES:
        raise ValueError("expected a bounded local telemetry file")
    with path.open(encoding="utf-8-sig",newline="") as stream:
        reader=csv.DictReader(stream)
        if not reader.fieldnames or len(reader.fieldnames)>256 or len(set(reader.fieldnames))!=len(reader.fieldnames) or any(not x for x in reader.fieldnames):
            raise ValueError("invalid or duplicate CSV columns")
        rows=[]
        for row in reader:
            if len(rows)>=MAX_ROWS:raise ValueError("too many telemetry rows")
            if None in row or any(v is None for v in row.values()):raise ValueError("malformed CSV record")
            rows.append(row)
        if not rows:raise ValueError("empty telemetry capture")
        return rows


def overview(rows):
    report={"rows":len(rows),
            "valid_rows":sum(r.get("valid")=="1" for r in rows),
            "fly_or_wings_rows":sum(r.get("fly")=="1" or r.get("wings")=="1" for r in rows),
            "native_jump_and_bouncing_columns":all(k in rows[0] for k in ("native_jump_valid","native_jump_down","bouncing")),
            "native_detailed_fields":all(k in rows[0] for k in ("physics_details_valid","world_dt_s","sphere_mass_kg","capsule_mass_kg")),
            "world_pawn_transitions":sum((a.get("world_index"),a.get("pawn_index"))!=(b.get("world_index"),b.get("pawn_index")) for a,b in zip(rows,rows[1:]))}
    try:
        times=[int(r["elapsed_us"]) for r in rows]
        if times and min(times)>=0 and all(a<b for a,b in zip(times,times[1:])):
            report["observed_wall_duration_s"]=(times[-1]-times[0])/1e6
            if len(times)>1:report["median_sample_interval_ms"]=median(b-a for a,b in zip(times,times[1:]))/1000
    except (ValueError,KeyError,TypeError):pass
    return report


def analyze(rows):
    # Independent analyses: a pad-only capture can be valuable even if there
    # are too few uninterrupted airborne windows for a global gravity fit.
    summary=overview(rows)
    try:calibration=calibration_diagnostics.inspect_capture(rows)
    except (ValueError,KeyError,TypeError,OverflowError):
        calibration={"status":"not_available","reason":"required valid physical sample fields or timing unavailable"}
    try:
        if not summary["native_jump_and_bouncing_columns"]:raise ValueError("old capture")
        pad=pad_attempt_report.inspect(pad_attempt_report.parse(rows))
    except (ValueError,KeyError,TypeError,OverflowError):
        pad={"status":"not_available","reason":"detailed jump and bounce observations unavailable or invalid"}
    return {"format":1,"capture":summary,"vertical_calibration":calibration,"pad_attempts":pad,
            "native_substeps_verified":False,"vanilla_profile_verified":False,"native_route_certified":False,
            "notice":"Observed local frame samples only. No raw positions, player IDs or claimed pad identity are reported."}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("telemetry",type=Path)
    parser.add_argument("--output",type=Path,help="optional new local report JSON; never overwrite")
    a=parser.parse_args()
    try:
        result=analyze(read_capture(a.telemetry))
        text=json.dumps(result,indent=2,allow_nan=False)
        if a.output:
            with a.output.open("x",encoding="utf-8") as f:f.write(text+"\n")
        print(text)
    except (ValueError,OSError,csv.Error) as e:
        parser.exit(2,f"CAPTURE AUDIT FAILED: {e}\n")


if __name__=="__main__":main()
