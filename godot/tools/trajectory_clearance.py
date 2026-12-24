"""Conservative swept-volume screening for a *candidate* ballistic arc.

This is not an authoritative Chaos collision query. Bounding boxes are inflated
around an upright capsule (a conservative superset of the exact shape). Optional
support-plane refinement still encloses the exported convex vertices, and each
chord is expanded by its ballistic sagitta. A clear result only means no tested
candidate bounds intersect the assumed trajectory; incomplete native geometry,
dynamic obstacles, acceleration and contact mechanics can still invalidate it.
"""
from __future__ import annotations

from dataclasses import dataclass
import math
from typing import Iterable, Sequence

from surface_candidates import NONBLOCKING_PROFILES, optimistic_time

Vec = tuple[float, float, float]
Plane = tuple[Vec, float]
CAPSULE_RADIUS_CM = 26.0
CAPSULE_HALFHEIGHT_CM = 85.0


@dataclass(frozen=True)
class Bounds:
    lo: Vec
    hi: Vec
    source: str = ""
    planes: tuple[Plane, ...] = ()

    def __post_init__(self):
        if len(self.lo) != 3 or len(self.hi) != 3:
            raise ValueError("three-dimensional bounds required")
        if not all(math.isfinite(a) and math.isfinite(b) and a <= b for a,b in zip(self.lo,self.hi)):
            raise ValueError("invalid bounds")


@dataclass(frozen=True)
class Screen:
    status: str
    time_s: float | None
    tested_bounds: int
    blocked_by: tuple[str, ...]
    certified_native: bool = False


def dot(a: Vec, b: Vec) -> float:
    return sum(x*y for x,y in zip(a,b))


def supporting_planes(vertices, indices) -> tuple[Plane, ...]:
    """Outer halfspaces of the vertex hull, not a reconstruction of mesh topology.

    Every retained plane is positioned by the maximum projection over *all*
    vertices. Even incomplete triangles can only make the enclosure looser.
    The winding is irrelevant because both normal directions are retained.
    Degenerate/oversized data falls back to the bounding box.
    """
    if not (4<=len(vertices)<=256 and isinstance(indices,list) and
            3<=len(indices)<=1536 and len(indices)%3==0 and
            all(type(i) is int and 0<=i<len(vertices) for i in indices)):
        return ()
    result: list[Plane] = []
    seen = set()
    for i in range(0,len(indices),3):
        a,b,c=(vertices[indices[i+k]] for k in range(3))
        u=tuple(y-x for x,y in zip(a,b));v=tuple(y-x for x,y in zip(a,c))
        cross=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        length=math.hypot(*cross)
        if not math.isfinite(length) or length<=1e-9:continue
        for sign in (-1.0,1.0):
            n=tuple(sign*x/length for x in cross)
            key=tuple(round(x,6) for x in n)
            if key in seen:continue
            seen.add(key)
            limit=max(dot(n,p) for p in vertices)
            if math.isfinite(limit):result.append((n,limit))
            if len(result)>=128:return tuple(result)
    return tuple(result)


def segment_planes(a: Vec,b: Vec,planes: Sequence[Plane], radius: float,halfheight: float,sagitta: float) -> bool:
    """Clip the capsule-centre chord against outward support halfspaces.

    Capsule support in a unit-normal direction is r+(h-r)|n_z|;
    the true parabola is within sagitta of the chord. An empty interval is
    sufficient to rule out contact with this vertex enclosure. A nonempty
    interval is deliberately not called a proven collision.
    """
    lo,hi=0.0,1.0
    coord_scale=max(1.0,*(abs(x) for x in (*a,*b)))
    for n,d in planes:
        nz=abs(n[2])
        margin=radius+(halfheight-radius)*nz+sagitta*nz
        margin+=1e-6+max(coord_scale,abs(d))*1e-12
        pa=dot(n,a);pb=dot(n,b);limit=d+margin
        if not all(math.isfinite(x) for x in (pa,pb,limit)):
            continue
        if pa<=limit and pb<=limit:continue
        if pa>limit and pb>limit:return False
        t=(limit-pa)/(pb-pa)
        if pb>pa:hi=min(hi,t)
        else:lo=max(lo,t)
        if lo>hi:return False
    return True


def from_candidates(shapes: Iterable[dict], *, refine_convex: bool=False) -> tuple[list[Bounds], int]:
    """Untrusted or malformed unknown collision data is counted, never skipped silently."""
    bounds, unknown = [], 0
    for i, shape in enumerate(shapes):
        if not isinstance(shape, dict):
            unknown += 1
            continue
        if str(shape.get("profile", "")).lower() in NONBLOCKING_PROFILES:
            continue
        v = shape.get("vertices_cm")
        if not isinstance(v, list) or not v or not all(
            isinstance(p, (list, tuple)) and len(p) == 3 and
            all(isinstance(x, (int,float)) and math.isfinite(x) for x in p) for p in v
        ):
            unknown += 1
            continue
        lo = tuple(min(p[k] for p in v) for k in range(3))
        hi = tuple(max(p[k] for p in v) for k in range(3))
        source = f"{shape.get('level','?')}:{shape.get('body_index',i)}:{shape.get('element',0)}:{i}"
        planes=supporting_planes(v,shape.get("indices")) if refine_convex else ()
        bounds.append(Bounds(lo, hi, source, planes))
    return bounds, unknown


def segment_box(a: Vec, b: Vec, box: Bounds) -> bool:
    """Continuous line-segment/AABB intersection via closed slab intervals."""
    lo, hi = 0.0, 1.0
    for x, y, lower, upper in zip(a,b,box.lo,box.hi):
        d = y-x
        if abs(d)<1e-12:
            if x<lower or x>upper:
                return False
            continue
        t0,t1 = (lower-x)/d, (upper-x)/d
        if t0>t1:t0,t1=t1,t0
        lo,hi = max(lo,t0),min(hi,t1)
        if lo>hi:return False
    return True


def overlap(a: Bounds, b: Bounds) -> bool:
    return all(x<=v and u<=y for x,y,u,v in zip(a.lo,a.hi,b.lo,b.hi))


def screen_arc(start: Vec, target: Vec, bounds: Sequence[Bounds], *,
               jump_cm_s: float=1275.0, gravity_cm_s2: float=2600.0,
               horizontal_limit_cm_s: float=700.0, radius_cm: float=CAPSULE_RADIUS_CM,
               halfheight_cm: float=CAPSULE_HALFHEIGHT_CM,
               max_chord_s: float=1/120, unknown_bounds: int=0) -> Screen:
    """Screen a start/landing ground point pair with constant-horizontal-speed flight.

    Top-surface tangency is allowed when the entire concave arc segment is above
    the box's top; otherwise contact is conservatively considered blocked.
    """
    if len(start)!=3 or len(target)!=3 or not all(math.isfinite(v) for v in (*start,*target)):
        raise ValueError("finite start and target required")
    if not all(math.isfinite(v) and v>0 for v in
               (jump_cm_s,gravity_cm_s2,horizontal_limit_cm_s,radius_cm,halfheight_cm,max_chord_s)):
        raise ValueError("positive finite physics required")
    if radius_cm>halfheight_cm or max_chord_s>0.1 or unknown_bounds<0:
        raise ValueError("invalid capsule/chord/data count")
    duration=optimistic_time(start,target,jump_cm_s,gravity_cm_s2,horizontal_limit_cm_s)
    if duration is None or duration<=0:
        return Screen("unreachable_under_assumptions",None,0,())
    if duration>30 or not bounds:
        return Screen("insufficient_geometry_or_duration",duration,0,())
    # Endpoints are ground locations; sweep the capsule centre.
    apex_t=min(duration,jump_cm_s/gravity_cm_s2)
    def position(t):
        f=t/duration
        return (start[0]+(target[0]-start[0])*f,start[1]+(target[1]-start[1])*f,
                start[2]+halfheight_cm+jump_cm_s*t-0.5*gravity_cm_s2*t*t)
    a0=position(0.0);a1=position(duration);peak=position(apex_t)
    ext=(radius_cm,radius_cm,halfheight_cm)
    arc_aabb=Bounds(tuple(min(a0[i],a1[i],peak[i])-ext[i] for i in range(3)),
                    tuple(max(a0[i],a1[i],peak[i])+ext[i] for i in range(3)))
    nearby=[b for b in bounds if overlap(b,arc_aabb)]
    if not nearby:
        return Screen("insufficient_geometry_or_duration",duration,0,())
    count=max(1,math.ceil(duration/max_chord_s))
    if count>5000:return Screen("insufficient_geometry_or_duration",duration,len(nearby),())
    dt=duration/count
    sagitta=gravity_cm_s2*dt*dt/8.0
    # Extra margin accounts only for numerical roundoff, not unknown native physics.
    eps=1e-6
    inflated=[(b,Bounds(tuple(b.lo[i]-ext[i]-(sagitta if i==2 else 0)-eps for i in range(3)),
                        tuple(b.hi[i]+ext[i]+(sagitta if i==2 else 0)+eps for i in range(3)),b.source))
              for b in nearby]
    blockers=set()
    a=a0
    for k in range(1,count+1):
        p=position(k*dt)
        for original,box in inflated:
            # Ballistic z is concave, hence min z occurs at one endpoint.
            if min(a[2],p[2])>=original.hi[2]+halfheight_cm-eps:continue
            if segment_box(a,p,box) and (not original.planes or
                    segment_planes(a,p,original.planes,radius_cm,halfheight_cm,sagitta)):
                blockers.add(original.source or "<unnamed>")
        a=p
    if blockers:return Screen("candidate_bounds_blocked",duration,len(nearby),tuple(sorted(blockers)))
    status="unknown_geometry" if unknown_bounds else "clear_of_tested_bounds"
    return Screen(status,duration,len(nearby),())


def screen_graph(faces: Sequence[dict], adjacency: Sequence[list[tuple[int,float]]],
                 bounds: Sequence[Bounds], *, unknown_bounds: int=0, **physics):
    """Filter optimistic edges only; unknown geometry never becomes an accepted edge."""
    from collections import Counter
    if len(faces)!=len(adjacency):
        raise ValueError("graph/face count mismatch")
    screened=[[] for _ in faces]
    stats=Counter()
    for i,edges in enumerate(adjacency):
        for j,_ in edges:
            if not 0<=j<len(faces) or j==i:
                raise ValueError("invalid graph edge")
            result=screen_arc(tuple(faces[i]["centre_cm"]),tuple(faces[j]["centre_cm"]),
                              bounds,unknown_bounds=unknown_bounds,**physics)
            stats[result.status]+=1
            if result.status=="clear_of_tested_bounds" and result.time_s is not None:
                screened[i].append((j,result.time_s))
    return screened,dict(stats)


def main():
    import argparse
    import json
    from pathlib import Path
    from surface_candidates import build_reachability, candidate_path
    from route_graph import goal_candidates

    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--geometry",type=Path,required=True)
    parser.add_argument("--region",type=Path,required=True)
    parser.add_argument("--start-cm",type=float,nargs=3,required=True)
    parser.add_argument("--goal-cm",type=float,nargs=3,help="optional explicit geometric goal, not a known route seed")
    parser.add_argument("--anchor-radius-cm",type=float,default=250.0)
    parser.add_argument("--route-alternatives",type=int,default=3)
    parser.add_argument("--missing-mesh-packages",type=int,required=True,
                        help="Explicit count of unresolved mesh packages; nonzero means no accepted edges.")
    parser.add_argument("--jump-cm-s",type=float,default=1275.0)
    parser.add_argument("--gravity-cm-s2",type=float,default=2600.0)
    parser.add_argument("--horizontal-limit-cm-s",type=float,default=700.0)
    parser.add_argument("--refine-convex",action="store_true",help="Refine broad bounds using conservative support planes.")
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    if args.missing_mesh_packages<0 or any(not math.isfinite(v) or v<=0 for v in
                                         (args.jump_cm_s,args.gravity_cm_s2,args.horizontal_limit_cm_s)):
        parser.error("nonnegative missing count and finite positive physics required")
    if not all(math.isfinite(x) for x in args.start_cm):parser.error("finite start required")
    if args.goal_cm is not None and not all(math.isfinite(x) for x in args.goal_cm):parser.error("finite goal required")
    if not math.isfinite(args.anchor_radius_cm) or not 0<args.anchor_radius_cm<=1000 or not 1<=args.route_alternatives<=8:parser.error("invalid anchor radius or alternatives count")
    if args.output.resolve() in (args.geometry.resolve(),args.region.resolve()):
        parser.error("output must not overwrite an input")
    for p in (args.geometry,args.region):
        if not p.is_file() or p.stat().st_size>128*1024*1024:parser.error("expected bounded local JSON inputs")
    with args.geometry.open(encoding="utf-8") as f:geometry=json.load(f)
    with args.region.open(encoding="utf-8") as f:region=json.load(f)
    shapes=geometry.get("shapes")
    faces=region.get("faces")
    if not isinstance(shapes,list) or len(shapes)>100000 or not isinstance(faces,list) or len(faces)>2000:
        parser.error("geometry/region exceeds diagnostic limits or is malformed")
    bounds,unknown=from_candidates(shapes,refine_convex=args.refine_convex)
    missing=unknown+args.missing_mesh_packages
    edges=build_reachability(faces,args.jump_cm_s,args.gravity_cm_s2,args.horizontal_limit_cm_s)
    clear,stats=screen_graph(faces,edges,bounds,unknown_bounds=missing,
                             jump_cm_s=args.jump_cm_s,gravity_cm_s2=args.gravity_cm_s2,
                             horizontal_limit_cm_s=args.horizontal_limit_cm_s)
    # This route is still a static-candidate sequence, never a playable TAS.
    goal_report=None
    if args.goal_cm is not None:
        goal_report=goal_candidates(faces,clear,tuple(args.start_cm),tuple(args.goal_cm),
                                    missing_geometry=missing,anchor_radius_cm=args.anchor_radius_cm,
                                    max_routes=args.route_alternatives)
        route=goal_report["routes"][0]["face_ids"] if goal_report["routes"] else []
    else:
        route=candidate_path(faces,clear,tuple(args.start_cm),args.anchor_radius_cm) if missing==0 else []
    report={"format_version":1,"certified_native":False,"known_bounds":len(bounds),
            "unresolved":missing,"faces":len(faces),
            "refined_bounds":sum(bool(b.planes) for b in bounds),
            "method":"support-plane outer enclosures plus bounds" if args.refine_convex else "bounds only","optimistic_edges":sum(map(len,edges)),
            "screen_status_counts":stats,"accepted_static_edges":sum(map(len,clear)),
            "candidate_path_face_ids":route,
            "note":"Conservative outer volumes only; no native collision, acceleration, contact or dynamic obstacle guarantee."}
    if goal_report is not None:report["goal_report"]=goal_report
    with args.output.open("x",encoding="utf-8") as f:json.dump(report,f,indent=2,allow_nan=False)
    print(json.dumps(report,indent=2,allow_nan=False))


if __name__=="__main__":main()
