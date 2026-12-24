"""Ideal rigid coupling / event-order reference, not a native Chaos prediction.

Static evidence: ordinary Jump resets vertical velocity of both bodies and
applies a velocity-change impulse to the 300 kg sphere; the delayed trampoline
handler resets both velocities, waits, then applies its velocity-change impulse
to the 76 kg capsule. Native gravity uses acceleration on the sphere only.
The pin joint, contact eligibility, effective mass and solver scheduling are
unverified. This model isolates the momentum arithmetic in a perfectly coupled,
collisionless pair. Never label its event offsets as playable native timings.
"""
from __future__ import annotations

from dataclasses import dataclass
from math import isfinite

SPHERE_MASS_KG = 300.0
CAPSULE_MASS_KG = 76.0
TOTAL_MASS_KG = SPHERE_MASS_KG + CAPSULE_MASS_KG
GRAVITY_M_S2 = 26.0
JUMP_DELTA_M_S = 12.75


def co_velocity(sphere_v: float, capsule_v: float) -> float:
    """Common velocity with conserved vertical momentum after ideal coupling."""
    if not (isfinite(sphere_v) and isfinite(capsule_v)):
        raise ValueError("finite velocities required")
    return (SPHERE_MASS_KG * sphere_v + CAPSULE_MASS_KG * capsule_v) / TOTAL_MASS_KG


def distributed_delta(sphere_delta: float = 0.0, capsule_delta: float = 0.0) -> float:
    return co_velocity(sphere_delta, capsule_delta)


@dataclass(frozen=True)
class Trial:
    label: str
    vertical_speed_m_s: float
    ideal_apex_m: float


def ideal_trial(pad_delta_m_s: float, jump_order: str) -> Trial:
    """Zero-delay momentum comparison of four explicit abstract event orders.

    Gravity/damping during real 10 ms latency are omitted deliberately, and
    jump eligibility is assumed solely to compare scheduling hypotheses.
    A passed force is the impulse delivered to the capsule, not a map override.
    """
    if not isfinite(pad_delta_m_s) or pad_delta_m_s <= 0.0:
        raise ValueError("positive finite capsule delta required")
    jump_v = distributed_delta(sphere_delta=JUMP_DELTA_M_S)
    pad_v = distributed_delta(capsule_delta=pad_delta_m_s)
    samples = {
        "pad_only": pad_v,
        "jump_before_pad_reset": pad_v,
        "jump_between_reset_and_impulse": jump_v + pad_v,
        "jump_after_pad_impulse": jump_v,
        "jump_only": jump_v,
    }
    if jump_order not in samples:
        raise ValueError("unknown event order")
    v = samples[jump_order]
    g = distributed_delta(sphere_delta=GRAVITY_M_S2)
    return Trial(jump_order, v, v * v / (2 * g))


if __name__ == "__main__":
    for capsule_delta in (30.0, 90.0):
        print(f"Hypothetical capsule velocity-change {capsule_delta:g} m/s")
        for order in ("pad_only", "jump_before_pad_reset", "jump_between_reset_and_impulse",
                      "jump_after_pad_impulse", "jump_only"):
            t = ideal_trial(capsule_delta, order)
            print(f"  {t.label:34s}: ideal v={t.vertical_speed_m_s:7.3f} m/s, apex={t.ideal_apex_m:7.3f} m")
