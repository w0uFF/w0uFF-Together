"""Fit observed airborne vertical dynamics from a local Wouff telemetry CSV.

No raw telemetry is bundled. The fit is in wall-clock time, not native simulation
substeps; it cannot identify exact contact timing, a PAK profile or causal impulses.
"""
from __future__ import annotations

import argparse
import csv
import json
import math
import statistics
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Iterable, Mapping

MAX_ROWS = 120_000
WINDOW_STEPS = 15
MAX_FILE_BYTES = 100 * 1024 * 1024


@dataclass(frozen=True)
class Sample:
    elapsed_us: int
    sphere_cm_s: float
    capsule_cm_s: float
    world: int
    pawn: int
    airborne: bool
    tick: int | None = None


@dataclass(frozen=True)
class Fit:
    windows: int
    gravity_m_s2: float
    damping_s_inv: float
    median_residual_m_s2: float
    p90_residual_m_s2: float
    even_gravity_m_s2: float
    odd_gravity_m_s2: float


def samples_from_rows(rows: Iterable[Mapping[str, str]]) -> list[Sample]:
    result = []
    for row in rows:
        if len(result) >= MAX_ROWS:
            raise ValueError("telemetry exceeds bounded row count")
        t = int(row["elapsed_us"])
        sphere = float(row["sphere_velocity_z"])
        capsule = float(row["capsule_velocity_z"])
        if t < 0 or (result and t <= result[-1].elapsed_us):
            raise ValueError("telemetry timestamps must be strictly increasing")
        if not math.isfinite(sphere) or not math.isfinite(capsule):
            raise ValueError("nonfinite telemetry velocity")
        airborne = (row["valid"] == "1" and row["grounded"] == "0"
                    and row["fly"] == "0" and row.get("wings", "0") == "0")
        tick=int(row["tick"]) if row.get("tick") not in (None,"") else None
        if tick is not None and tick<0:raise ValueError("invalid telemetry tick")
        result.append(Sample(t, sphere, capsule, int(row["world_index"]),
                             int(row["pawn_index"]), airborne,tick))
    return result


def read_samples(path: Path) -> list[Sample]:
    if not path.is_file() or path.stat().st_size > MAX_FILE_BYTES:
        raise ValueError("expected a bounded local telemetry file")
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return samples_from_rows(csv.DictReader(stream))


def airborne_windows(samples: list[Sample]) -> list[tuple[float, float]]:
    """OLS acceleration over disjoint 15-step, roughly 75–180 ms windows."""
    windows = []
    for start in range(0, len(samples) - WINDOW_STEPS, WINDOW_STEPS):
        group = samples[start:start + WINDOW_STEPS + 1]
        span = (group[-1].elapsed_us - group[0].elapsed_us) / 1e6
        if not 0.075 <= span <= 0.18:
            continue
        if any(not x.airborne or x.world != group[0].world or x.pawn != group[0].pawn
               or abs(x.sphere_cm_s - x.capsule_cm_s) >= 50 for x in group):
            continue
        if any(abs(a.sphere_cm_s - b.sphere_cm_s) > 100 or
               not 1000 <= b.elapsed_us - a.elapsed_us <= 20_000 or
               ((a.tick is None)!=(b.tick is None)) or
               (a.tick is not None and b.tick is not None and b.tick-a.tick!=1)
               for a, b in zip(group, group[1:])):
            continue
        times = [(x.elapsed_us - group[0].elapsed_us) / 1e6 for x in group]
        velocities = [x.sphere_cm_s for x in group]
        tm, vm = statistics.mean(times), statistics.mean(velocities)
        slope = (sum((t - tm) * (v - vm) for t, v in zip(times, velocities))
                 / sum((t - tm) ** 2 for t in times))
        windows.append((vm, slope))
    return windows


def robust_line(windows: list[tuple[float, float]]) -> tuple[float, float]:
    # Theil–Sen over separated velocity bins, with a deterministic cap on
    # pair count for long captures. This is diagnostic, not system ID proof.
    if len(windows) < 8:
        raise ValueError("insufficient uninterrupted airborne windows")
    if len(windows) > 256:
        windows = [windows[(i * len(windows)) // 256] for i in range(256)]
    slopes = [(b[1] - a[1]) / (b[0] - a[0])
              for i, a in enumerate(windows)
              for b in windows[i + 1:] if abs(b[0] - a[0]) >= 100]
    if not slopes:
        raise ValueError("insufficient airborne velocity variation")
    slope = statistics.median(slopes)
    intercept = statistics.median(y - slope*x for x, y in windows)
    return intercept, slope


def fit_samples(samples: list[Sample]) -> Fit:
    windows = airborne_windows(samples)
    if len(windows) < 16:
        raise ValueError("need at least sixteen uninterrupted airborne windows")
    intercept, slope = robust_line(windows)
    even, _ = robust_line(windows[::2])
    odd, _ = robust_line(windows[1::2])
    errors = sorted(abs(y - (intercept + slope*x)) for x, y in windows)
    return Fit(len(windows), -intercept / 100, -slope,
               statistics.median(errors) / 100,
               errors[min(len(errors) - 1, int(0.9*len(errors)))] / 100,
               -even / 100, -odd / 100)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("telemetry", type=Path)
    print(json.dumps(asdict(fit_samples(read_samples(parser.parse_args().telemetry))),
                     indent=2, allow_nan=False))
