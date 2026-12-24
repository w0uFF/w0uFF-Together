#!/usr/bin/env python3
"""Region-local support geometry and optimistic reachability research.
A convex candidate is not a certified collider. Edges are ballistic bounds,
not collision-checked routes or claims that a cut can be performed.
"""
import argparse
from collections import defaultdict, Counter
import heapq
import json
import math
from pathlib import Path

# Unreal world coordinates are centimetres and Z up. Shape winding may flip.
NORMAL_Z_MIN = 0.699999988079071
NONBLOCKING_PROFILES = {"nocollision", "trigger", "overlapall", "overlapalldynamic", "overlaponlypawn", "ignoreonlypawn", "spectator", "ui"}


def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def add(a,b): return tuple(x+y for x,y in zip(a,b))
def scale(a,s): return tuple(x*s for x in a)
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(a): return math.sqrt(dot(a,a))
def mean(points): return tuple(sum(v[k] for v in points)/len(points) for k in range(3))


def plane_edges(triangle):
    a,b,c=triangle
    return tuple(tuple(sorted(edge)) for edge in ((a,b),(b,c),(c,a)))


def projected_edge_distance(p,a,b):
    # The radius is a projected planar support heuristic, not capsule clearance.
    x,y=p[0]-a[0],p[1]-a[1]
    dx,dy=b[0]-a[0],b[1]-a[1]
    length=dx*dx+dy*dy
    t=max(0.0,min(1.0,(x*dx+y*dy)/length)) if length>1e-12 else 0.0
    return math.hypot(x-dx*t,y-dy*t)


def top_faces(shape, min_support_cm=35.0):
    """Merge contiguous coplanar top triangles of a convex hull into support faces."""
    if shape.get("profile","").lower() in NONBLOCKING_PROFILES:
        return []
    vertices=shape.get("vertices_cm",[])
    indices=shape.get("indices",[])
    if len(vertices)<4 or len(indices)%3 or not all(isinstance(i,int) and 0<=i<len(vertices) for i in indices):
        return []
    if not all(len(v)==3 and all(isinstance(x,(int,float)) and math.isfinite(x) for x in v) for v in vertices):
        return []
    centre=mean(vertices)
    tris=[]
    edge_to_tri=defaultdict(list)
    for k in range(0,len(indices),3):
        triangle=tuple(indices[k:k+3])
        v=[vertices[i] for i in triangle]
        n=cross(sub(v[1],v[0]),sub(v[2],v[0]))
        twice=norm(n)
        if twice<1e-5:continue
        n=scale(n,1/twice)
        p=mean(v)
        sign=dot(n,sub(p,centre))
        if abs(sign)<1e-5:continue
        if sign<0:n=scale(n,-1)
        if n[2]<=NORMAL_Z_MIN:continue
        tri_i=len(tris)
        tris.append((triangle,n,p,twice/2))
        for edge in plane_edges(triangle):edge_to_tri[edge].append(tri_i)
    seen=set()
    out=[]
    for seed,(_,normal,point,_) in enumerate(tris):
        if seed in seen:continue
        stack=[seed]
        seen.add(seed)
        group=[]
        while stack:
            i=stack.pop()
            group.append(i)
            for edge in plane_edges(tris[i][0]):
                for j in edge_to_tri[edge]:
                    if j in seen:continue
                    other=tris[j]
                    if dot(normal,other[1])<.99999 or abs(dot(normal,sub(other[2],point)))>.1:continue
                    seen.add(j);stack.append(j)
        area=sum(tris[i][3] for i in group)
        if area<=0:continue
        p=tuple(sum(tris[i][2][axis]*tris[i][3] for i in group)/area for axis in range(3))
        edges=Counter(edge for i in group for edge in plane_edges(tris[i][0]))
        boundaries=[(vertices[a],vertices[b]) for (a,b),count in edges.items() if count==1]
        if not boundaries:continue
        radius=min(projected_edge_distance(p,a,b) for a,b in boundaries)
        if radius<min_support_cm:continue
        out.append({"centre_cm":p,"normal_z":normal[2],"area_cm2":area,"projected_support_radius_cm":radius,"profile":shape.get("profile","unknown"),
                    "source":{"level":shape.get("level"),"body_index":shape.get("body_index"),"element":shape.get("element"),"owner":shape.get("owner")},"validated":False})
    return out


def region_faces(shapes, centre, radius_cm, min_support_cm=35.0):
    faces=[]
    examined=0
    for shape in shapes:
        vs=shape.get("vertices_cm",[])
        if not vs:continue
        # AABB distance rejects hulls outside the requested spherical region.
        if not all(len(v)==3 for v in vs):continue
        d2=0.0
        for axis in range(3):
            lower=min(v[axis] for v in vs)
            upper=max(v[axis] for v in vs)
            d=max(lower-centre[axis],centre[axis]-upper,0.0)
            d2+=d*d
        if d2>radius_cm*radius_cm:continue
        examined+=1
        for face in top_faces(shape,min_support_cm):
            if norm(sub(face["centre_cm"],centre))<=radius_cm:
                faces.append(face)
    for i,f in enumerate(faces):f["id"]=i
    return faces,examined


def optimistic_time(a,b,vertical_speed=1275.0,gravity=2600.0,horizontal_speed=700.0):
    """Necessary ballistic distance condition with provisional instant horizontal speed."""
    if gravity<=0 or vertical_speed<=0 or horizontal_speed<=0:raise ValueError("positive physics limits required")
    dx,dy,dz=sub(b,a)
    discriminant=vertical_speed*vertical_speed-2*gravity*dz
    if discriminant<0:return None
    t=(vertical_speed+math.sqrt(discriminant))/gravity
    if math.hypot(dx,dy)>horizontal_speed*t:return None
    return t


def build_reachability(faces, vertical_speed=1275.0,gravity=2600.0,horizontal_speed=700.0):
    # This regional diagnostic deliberately omits obstacles, acceleration and contact.
    # Spatial bins bound candidate target comparisons to a conservative XY radius.
    if not faces:return []
    max_drop=max(f["centre_cm"][2] for f in faces)-min(f["centre_cm"][2] for f in faces)
    max_time=(vertical_speed+math.sqrt(vertical_speed**2+2*gravity*max_drop))/gravity
    width=max(1.0,horizontal_speed*max_time)
    cell=lambda p:(math.floor(p[0]/width),math.floor(p[1]/width))
    bins=defaultdict(list)
    for i,f in enumerate(faces):bins[cell(f["centre_cm"])].append(i)
    adjacency=[[] for _ in faces]
    for i,f in enumerate(faces):
        a=f["centre_cm"]
        cx,cy=cell(a)
        for ox in (-1,0,1):
            for oy in (-1,0,1):
                for j in bins[cx+ox,cy+oy]:
                    if i==j:continue
                    b=faces[j]["centre_cm"]
                    if norm(sub(a,b))<20.0:continue
                    t=optimistic_time(a,b,vertical_speed,gravity,horizontal_speed)
                    if t is not None:adjacency[i].append((j,t))
        adjacency[i].sort()
    return adjacency


def candidate_path(faces,adjacency,origin,max_start_distance_cm=250.0):
    """Select the highest geometrically reachable face, then lowest bound time.
    No route is certified playable; a graph edge can pass through geometry.
    """
    if not faces:return []
    start=min(range(len(faces)),key=lambda i:(norm(sub(faces[i]["centre_cm"],origin)),i))
    if norm(sub(faces[start]["centre_cm"],origin))>max_start_distance_cm:return []
    times={start:0.0}
    prev={}
    queue=[(0.0,start)]
    while queue:
        cost,i=heapq.heappop(queue)
        if cost>times[i]:continue
        for j,t in adjacency[i]:
            c=cost+t
            if c<times.get(j,math.inf):times[j]=c;prev[j]=i;heapq.heappush(queue,(c,j))
    target=max(times,key=lambda i:(faces[i]["centre_cm"][2],-times[i],-i))
    route=[target]
    while route[-1]!=start:route.append(prev[route[-1]])
    return list(reversed(route))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('collision',type=Path)
    parser.add_argument('--centre-cm',type=float,nargs=3,required=True)
    parser.add_argument('--radius-m',type=float,default=65.0)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    if not 0<args.radius_m<=150:parser.error('research region radius must be 0–150 m')
    geometry=json.loads(args.collision.read_text(encoding="utf-8"))
    faces,examined=region_faces(geometry["shapes"],args.centre_cm,args.radius_m*100)
    adjacency=build_reachability(faces)
    route=candidate_path(faces,adjacency,args.centre_cm)
    nearest=min((norm(sub(f["centre_cm"],args.centre_cm)) for f in faces),default=None)
    result={"format_version":1,"validated":False,"warning":"Unverified collision surfaces and optimistic ballistic bounds only; no clearance, obstacles, exact movement or usable route certified.",
            "shapes_examined":examined,"nearest_face_distance_cm":nearest,"max_start_distance_cm":250.0,"faces":faces,"optimistic_edges":sum(map(len,adjacency)),
            "candidate_path_face_ids":route,"candidate_path_cm":[faces[i]["centre_cm"] for i in route],
            "assumed_horizontal_speed_cm_s":700,"observed_jump_delta_cm_s":1275,"observed_gravity_cm_s2":2600}
    args.output.write_text(json.dumps(result,separators=(',',':')),encoding='utf-8')
    print("SHAPES",examined,"SURFACES",len(faces),"OPTIMISTIC_EDGES",result["optimistic_edges"],"CANDIDATE_PATH_POINTS",len(route),"NEAREST_SURFACE_CM",nearest)

if __name__=="__main__":main()
