#!/usr/bin/env python3
"""Index local FModel World JSON without publishing original assets.

Input positions are UE centimetres; outputs retain UE coordinates. Native
rescue destinations are candidates, not verified character capsule positions.
"""
import argparse
import collections
import json
import math
from pathlib import Path
import zipfile


def vector(p, default=(0., 0., 0.)):
    return tuple(float(p.get(k, default[i])) for i, k in enumerate('XYZ'))


def matrix(p):
    """UE FRotator axes as column vectors, then apply component scale."""
    r = p.get('RelativeRotation', {})
    pitch, yaw, roll = (math.radians(float(r.get(k, 0))) for k in ('Pitch', 'Yaw', 'Roll'))
    sp, cp, sy, cy, sr, cr = math.sin(pitch), math.cos(pitch), math.sin(yaw), math.cos(yaw), math.sin(roll), math.cos(roll)
    axes = ((cp*cy, cp*sy, sp), (sr*sp*cy-cr*sy, sr*sp*sy+cr*cy, -sr*cp), (-(cr*sp*cy+sr*sy), cy*sr-cr*sp*sy, cr*cp))
    scale = vector(p.get('RelativeScale3D', {}), (1., 1., 1.))
    return tuple(tuple(axes[j][i]*scale[j] for j in range(3)) for i in range(3))


def mul(m, v):
    return tuple(sum(a*b for a, b in zip(row, v)) for row in m)


def compose(m, n):
    return tuple(tuple(sum(m[i][k]*n[k][j] for k in range(3)) for j in range(3)) for i in range(3))


class Level:
    def __init__(self, name, objects):
        self.name = name
        self.objects = objects
        self.cache = {}

    def index(self, ref):
        if not isinstance(ref, dict):
            raise ValueError('missing object reference')
        path = ref.get('ObjectPath', '')
        package, _, idx = path.rpartition('.')
        if not idx.isdigit() or package.rsplit('/', 1)[-1] != self.name:
            raise ValueError('reference is not local to the level')
        i = int(idx)
        if i >= len(self.objects):
            raise ValueError('invalid export index')
        obj = self.objects[i]
        if not ref.get('ObjectName', '').endswith(obj.get('Name', '') + "'"):
            raise ValueError('reference name does not match export')
        return i

    def transform(self, i, seen=frozenset()):
        if i in self.cache:
            return self.cache[i]
        if i in seen:
            raise ValueError('cyclic attachment')
        p = self.objects[i].get('Properties') or {}
        m, t = matrix(p), vector(p.get('RelativeLocation', {}))
        if p.get('AttachParent'):
            if any(p.get(f) for f in ('bAbsoluteLocation','bAbsoluteRotation','bAbsoluteScale')):
                raise ValueError('absolute attachment flags need explicit handling')
            pm, pt = self.transform(self.index(p['AttachParent']), seen | {i})
            m, t = compose(pm, m), tuple(a+b for a,b in zip(pt, mul(pm,t)))
        self.cache[i] = m,t
        return m,t

    def component(self, actor, key):
        return self.transform(self.index(actor['Properties'][key]))

    def items(self):
        for o in self.objects:
            typ = o.get('Type','')
            if typ not in {'BP_RescuePoint_C', 'Checkpoint_BP_C', 'BP_Trampoline_C', 'BP_Height0_C', 'BP_Height1_C'}:
                continue
            ident = o.get('ActorLabel',o['Name'])
            row = {'level':self.name,'type':typ,'name':ident,'actor':o['Name'],'validated':False}
            try:
                _,xyz=self.component(o, 'RootComponent')
                row['actor_origin_cm']=xyz
                if typ=='BP_RescuePoint_C':
                    # Blueprint TeleportAll: sphere slot world X/Y, arrow world Z+20.
                    am, at = self.component(o,'Arrow')
                    row['rescue_yaw_deg']=math.degrees(math.atan2(am[1][0],am[0][0]))
                    row['native_input_candidates_cm'] = [(*self.component(o,k)[1][:2],at[2]+20.0) for k in ('Sphere1','Sphere2','Sphere3','Sphere')]
                if typ=='BP_Trampoline_C':
                    p=o['Properties'];row['impulse_force_override']=p.get('ImpulseForce');row['just_z_override']=p.get('JustZ')
            except (ValueError, KeyError, TypeError) as err:
                row['unresolved']=str(err)
            yield row


def parse(main, sublevels):
    primary=Level(main.stem,json.loads(main.read_text(encoding='utf-8-sig')))
    worlds=[primary]
    if sublevels:
        with zipfile.ZipFile(sublevels) as z:
            for f in sorted(z.namelist()):
                if f.endswith('.json'):
                    worlds.append(Level(Path(f).stem,json.loads(z.read(f))))
    stream={}
    for o in primary.objects:
        if o.get('Type','').startswith('LevelStreaming'):
            p=o.get('Properties') or {}; path=p.get('WorldAsset',{}).get('AssetPathName','')
            name=path.rsplit('/',1)[-1].split('.')[0]
            if name:stream[name]=p.get('LevelTransform')
    items=[]; audit=[]
    for lev in worlds:
        types=collections.Counter(o.get('Type','') for o in lev.objects)
        geom=sum(bool((o.get('Properties') or {}).get('AggGeom')) for o in lev.objects if o.get('Type')=='BodySetup')
        audit.append({'level':lev.name,'object_count':len(lev.objects),'body_setup':types['BodySetup'],'aggregate_geometry':geom,'static_mesh_components':types['StaticMeshComponent'],'streaming_transform':stream.get(lev.name),'streaming_reference_found':lev.name in stream or lev is primary})
        for row in lev.items():
            # Never silently apply identity for unknown or explicitly transformed sublevels.
            row['coordinate_space']='main_world' if lev is primary or (lev.name in stream and stream[lev.name] is None) else 'level_local_unresolved'
            items.append(row)
    origins=[x['actor_origin_cm'][2] for x in items if x['type']=='BP_Height0_C' and x['level']==primary.name and 'actor_origin_cm' in x]
    origin=origins[0] if len(origins)==1 else None
    for row in items:
        if origin is not None and row['coordinate_space']=='main_world' and 'actor_origin_cm' in row:
            row['altitude_m']=(row['actor_origin_cm'][2]-origin)/100.0
    return {'format_version':1,'map':primary.name,'height_origin_cm':origin,'units':'UE centimetres (Z up)','total_objects':sum(x['object_count'] for x in audit),'level_audit':audit,'landmarks':items,'warning':'Private derived catalogue. Native inputs are not validated capsule positions; check clearance and loaded map before TP.'}


def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('main',type=Path);ap.add_argument('--sublevels',type=Path);ap.add_argument('--output',type=Path,required=True);a=ap.parse_args()
    result=parse(a.main,a.sublevels);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2),encoding='utf-8')
    print('levels:',len(result['level_audit']),'objects:',result['total_objects'],'origin:',result['height_origin_cm'])
    print('landmarks:',dict(collections.Counter(x['type'] for x in result['landmarks'])), 'unresolved:',sum('unresolved'in x for x in result['landmarks']))

if __name__=='__main__':
    main()
