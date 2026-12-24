#!/usr/bin/env python3
"""Private collision dependency audit; never treats an exported shape as a validated walkable surface."""
import argparse
import collections
import json
import math
from pathlib import Path
import zipfile
from catalogue import Level, mul, vector


def quat_matrix(q):
    x,y,z,w=(float(q.get(k,1.0 if k=='W' else 0.0)) for k in ('X','Y','Z','W'))
    n=math.sqrt(x*x+y*y+z*z+w*w)
    if n<1e-8:raise ValueError('invalid quaternion')
    x,y,z,w=(x/n,y/n,z/n,w/n)
    return ((1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)),(2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)),(2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)))


def transformed_vertex(raw, element, owner_matrix, owner_position):
    v=vector(raw);t=element.get('Transform') or {};s=vector(t.get('Scale3D',{}),(1,1,1));r=quat_matrix(t.get('Rotation',{}));pos=vector(t.get('Translation',{}))
    v=tuple(a+b for a,b in zip(mul(r,tuple(a*b for a,b in zip(v,s))),pos))
    return tuple(round(a+b,4) for a,b in zip(mul(owner_matrix,v),owner_position))


def round_outer_vertices(element, kind, owner_matrix, owner_position):
    """Conservative outer box; never a walkable surface or exact native shape.
    A capsule is enclosed in a local sphere of radius r+L/2, independent of
    its rotation; the component transform maps that sphere to an ellipsoid.
    """
    if not isinstance(element.get('Center'),dict):raise ValueError('round shape missing centre')
    radius=float(element['Radius'])
    length=float(element['Length']) if kind=='SphylElems' else 0.0
    rest=float(element.get('RestOffset',0.0))
    if not all(math.isfinite(x) for x in (radius,length,rest)) or radius<=0 or length<0:
        raise ValueError('invalid round shape')
    r=radius+length/2+abs(rest)
    centre=tuple(a+b for a,b in zip(mul(owner_matrix,vector(element['Center'])),owner_position))
    extent=tuple(r*math.sqrt(sum(v*v for v in row)) for row in owner_matrix)
    if not all(math.isfinite(v) for v in (*centre,*extent)) or min(extent)<0:
        raise ValueError('invalid round world bounds')
    # Never round inward. Margin accounts only for numerical rounding.
    return [tuple(centre[k]+(extent[k]+1e-4 if bits&(1<<k) else -extent[k]-1e-4)
                  for k in range(3)) for bits in range(8)]


def level_collision(lev, world_space, *, include_round_bounds=False):
    meshes=collections.Counter();profiles=collections.Counter();shapes=[];unresolved=collections.Counter();shape_types=collections.Counter()
    for i,o in enumerate(lev.objects):
        p=o.get('Properties') or {}
        mesh=p.get('StaticMesh')
        if isinstance(mesh,dict) and str(mesh.get('ObjectName','')).startswith("StaticMesh'"):
            path=mesh.get('ObjectPath','').rsplit('.',1)[0]
            if path:meshes[path]+=1
        if o.get('Type')!='BodySetup':continue
        try:
            j=lev.index(o.get('Outer')); owner=lev.objects[j]; op=owner.get('Properties') or {}; instance=op.get('BodyInstance') or {}; profile=instance.get('CollisionProfileName','<inherited/default>');profiles[(owner.get('Type'),profile)]+=1
            agg=p.get('AggGeom') or {}
            for k,elems in agg.items():
                if isinstance(elems,list):shape_types[k]+=len(elems)
            if profile=='NoCollision' or str(instance.get('CollisionEnabled','')).endswith('::NoCollision'):
                unresolved['explicit_no_collision_body'] +=1;continue
            if not world_space:
                unresolved['unresolved_streaming_transform']+=1;continue
            m,t=lev.transform(j)
            for ix,e in enumerate(agg.get('ConvexElems',[])):
                if str(e.get('CollisionEnabled','')).endswith('::NoCollision'):
                    unresolved['explicit_no_collision_element']+=1;continue
                verts=e.get('VertexData') or []
                if len(verts)<4:unresolved['convex_without_vertices']+=1;continue
                points=[transformed_vertex(v,e,m,t) for v in verts]
                if not all(math.isfinite(x) for v in points for x in v):unresolved['nonfinite_vertices']+=1;continue
                indices=e.get('IndexData') or []
                valid_indices=all(isinstance(n,int) and 0<=n<len(points) for n in indices) and len(indices)%3==0
                shapes.append({'level':lev.name,'owner_type':owner.get('Type'),'owner':owner.get('Name'),'body_index':i,'element':ix,'profile':profile,'vertices_cm':points,'indices':indices if valid_indices else [],'validated':False})
            if include_round_bounds:
                for kind in ('SphereElems','SphylElems'):
                    for ix,e in enumerate(agg.get(kind,[])):
                        if str(e.get('CollisionEnabled','')).endswith('::NoCollision'):
                            unresolved['explicit_no_collision_element']+=1;continue
                        try:
                            points=round_outer_vertices(e,kind,m,t)
                            shapes.append({'level':lev.name,'owner_type':owner.get('Type'),'owner':owner.get('Name'),
                                           'body_index':i,'element':ix,'profile':profile,'vertices_cm':points,'indices':[],
                                           'shape_type':kind+'_outer_bounds','validated':False})
                        except (ValueError,TypeError,KeyError,OverflowError):
                            unresolved['invalid_round_shape']+=1
                unresolved['nonconvex_elements_not_exported']+=sum(len(v) for k,v in agg.items() if isinstance(v,list) and k not in ('ConvexElems','SphereElems','SphylElems'))
            else:
                unresolved['nonconvex_elements_not_exported']+=sum(len(v) for k,v in agg.items() if isinstance(v,list) and k!='ConvexElems')
        except (ValueError,TypeError,KeyError,IndexError) as err:unresolved[str(err)]+=1
    return meshes,profiles,shapes,unresolved,shape_types


def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('main',type=Path);ap.add_argument('--sublevels',type=Path);ap.add_argument('--output-dir',type=Path,required=True);ap.add_argument('--include-round-bounds',action='store_true',help='Optional outer blocker boxes for sphere/capsule elements. No faces.');a=ap.parse_args()
    prim=Level(a.main.stem,json.loads(a.main.read_text(encoding='utf-8-sig')));worlds=[prim]
    if a.sublevels:
        with zipfile.ZipFile(a.sublevels) as z:
            for f in sorted(z.namelist()):
                if f.endswith('.json'):worlds.append(Level(Path(f).stem,json.loads(z.read(f))))
    stream={}
    for o in prim.objects:
        if o.get('Type','').startswith('LevelStreaming'):
            p=o.get('Properties') or {};n=p.get('WorldAsset',{}).get('AssetPathName','').rsplit('/',1)[-1].split('.')[0]
            if n:stream[n]=p.get('LevelTransform')
    totals=collections.Counter();profiles=collections.Counter();shape_types=collections.Counter();unresolved=collections.Counter();shapes=[];counts=[]
    for lev in worlds:
        m,p,s,u,st=level_collision(lev,lev is prim or (lev.name in stream and stream[lev.name] is None),include_round_bounds=a.include_round_bounds);totals.update(m);profiles.update(p);shape_types.update(st);unresolved.update(u);shapes.extend(s);counts.append({'level':lev.name,'convex_candidates':sum(not x.get('shape_type') for x in s),'round_outer_bounds':sum(bool(x.get('shape_type')) for x in s),'unique_mesh_refs':len(m)})
    a.output_dir.mkdir(parents=True,exist_ok=True)
    summary={'map':prim.name,'units':'UE centimetres (Z up)','unique_mesh_packages':len(totals),'mesh_component_references':sum(totals.values()),'convex_candidates':sum(not x.get('shape_type') for x in shapes),'round_outer_bounds':sum(bool(x.get('shape_type')) for x in shapes),'shape_types':dict(shape_types),'collision_profiles':[{"owner_type":k[0],"profile":k[1],"count":v} for k,v in profiles.most_common()],'unresolved':dict(unresolved),'per_level':counts,'warning':'Convex candidates and optional outer blocker bounds only. Round bounds have no walkable faces. Collision responses and full StaticMesh body/complex data must be verified before use.'}
    (a.output_dir/'collision-audit-summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    (a.output_dir/'private-convex-candidates.json').write_text(json.dumps({'map':prim.name,'shapes':shapes,'validated':False},separators=(',',':')),encoding='utf-8')
    (a.output_dir/'private-mesh-dependencies.json').write_text(json.dumps(totals.most_common(),indent=2),encoding='utf-8')
    print(json.dumps({k:summary[k] for k in ['unique_mesh_packages','mesh_component_references','convex_candidates','round_outer_bounds','shape_types','unresolved']},indent=2))

if __name__=='__main__':main()
