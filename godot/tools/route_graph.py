"""Bounded deterministic graph hypotheses to an explicit geometric goal.

The graph contains already-screened candidate arcs, not executed native
movement. Graph weights are provisional model costs. A route is never
certified playable and missing collision coverage suppresses candidates.
"""
from __future__ import annotations

import heapq
import math

MAX_FACES = 2000
MAX_EDGES = 200_000
MAX_EXPANSIONS = 100_000
MAX_DEVIATIONS = 32


def point(value):
    if not isinstance(value,(list,tuple)) or len(value)!=3 or not all(
            type(x) in (int,float) and math.isfinite(x) for x in value):
        raise ValueError("finite three-dimensional point required")
    return tuple(value)


def validate_graph(faces,adjacency):
    if len(faces)!=len(adjacency) or len(faces)>MAX_FACES:
        raise ValueError("invalid or oversized route graph")
    positions=[point(f["centre_cm"]) for f in faces]
    edges=0
    for i,neighbors in enumerate(adjacency):
        seen=set()
        for j,cost in neighbors:
            if type(j) is not int or not 0<=j<len(faces) or j==i or j in seen or type(cost) not in (int,float) or not math.isfinite(cost) or cost<=0:
                raise ValueError("invalid or duplicate directed edge")
            seen.add(j);edges+=1
            if edges>MAX_EDGES:raise ValueError("route graph edge budget exceeded")
    return positions


def shortest(adjacency,starts,goals,excluded,budget):
    """Multi-source Dijkstra; deterministic ties, no repeated nodes."""
    costs={i:0.0 for i in starts}
    prev={}
    queue=[(0.0,i) for i in starts];heapq.heapify(queue)
    found=None
    while queue and budget[0]>0:
        cost,i=heapq.heappop(queue)
        if cost>costs[i]:continue
        budget[0]-=1
        if i in goals:
            found=i;break
        for j,weight in sorted(adjacency[i]):
            if (i,j) in excluded:continue
            candidate=cost+weight
            if candidate<costs.get(j,math.inf):
                costs[j]=candidate;prev[j]=i;heapq.heappush(queue,(candidate,j))
    if found is None:return None
    ids=[found]
    while ids[-1] in prev:ids.append(prev[ids[-1]])
    ids.reverse()
    return ids,costs[found]


def goal_candidates(faces,adjacency,origin,goal,*,missing_geometry=0,
                    anchor_radius_cm=250.0,max_routes=3,expansion_budget=MAX_EXPANSIONS):
    """Find best screened graph path, then limited single-edge exclusion alternatives.

    Costs exclude unmodeled movement from the requested positions to their face
    centers. Alternative enumeration is deliberately not global K-shortest.
    """
    origin,goal=point(origin),point(goal)
    if type(missing_geometry) is not int or missing_geometry<0 or type(max_routes) is not int or not 1<=max_routes<=8 or type(expansion_budget) is not int or not 1<=expansion_budget<=MAX_EXPANSIONS or not math.isfinite(anchor_radius_cm) or not 0<anchor_radius_cm<=1000:
        raise ValueError("invalid path-search limits")
    positions=validate_graph(faces,adjacency)
    report={"native_route_certified":False,"missing_geometry":missing_geometry,
            "anchor_radius_cm":anchor_radius_cm,"routes":[],
            "method":"shortest model-cost graph path plus bounded single-edge exclusions"}
    if missing_geometry:
        report["status"]="coverage_incomplete";return report
    if not positions:
        report["status"]="no_candidate_faces";return report
    starts=[i for i,p in enumerate(positions) if math.dist(p,origin)<=anchor_radius_cm]
    goals={i for i,p in enumerate(positions) if math.dist(p,goal)<=anchor_radius_cm}
    report["start_anchors"]=len(starts);report["goal_anchors"]=len(goals)
    report["nearest_start_cm"]=min(math.dist(p,origin) for p in positions)
    report["nearest_goal_cm"]=min(math.dist(p,goal) for p in positions)
    if not starts or not goals:
        report["status"]="missing_start_or_goal_anchor";return report
    budget=[expansion_budget]
    best=shortest(adjacency,starts,goals,set(),budget)
    if best is None:
        report["status"]="search_budget_exhausted" if budget[0]<=0 else "no_screened_graph_path"
        report["expanded"]=expansion_budget-budget[0];return report
    if len(best[0])==1:
        report["status"]="overlapping_anchor_neighborhoods"
        report["expanded"]=expansion_budget-budget[0]
        return report
    distinct={tuple(best[0]):best[1]}
    deviations=list(zip(best[0],best[0][1:]))
    if max_routes>1:
        for edge in deviations[:MAX_DEVIATIONS]:
            if budget[0]<=0:break
            alternative=shortest(adjacency,starts,goals,{edge},budget)
            if alternative is not None and len(alternative[0])>1:
                distinct[tuple(alternative[0])]=alternative[1]
    ranked=sorted(distinct.items(),key=lambda x:(x[1],len(x[0]),x[0]))[:max_routes]
    report["routes"]=[{"face_ids":list(ids),"model_arc_cost_s":cost,
                        "start_anchor_gap_cm":math.dist(positions[ids[0]],origin),
                        "goal_anchor_gap_cm":math.dist(positions[ids[-1]],goal)}
                       for ids,cost in ranked]
    report["status"]="candidate_graph_paths"
    report["expanded"]=expansion_budget-budget[0]
    report["alternative_budget_limited"]=max_routes>1 and (len(deviations)>MAX_DEVIATIONS or budget[0]<=0)
    return report
