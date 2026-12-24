#!/usr/bin/env python3
"""Decode independently audited private package files and report evidence coverage.

All UE inputs must come from the supplied local staging folder. No extraction
from the game, remote requests, asset sharing, or collision certification.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

from geometry_export_audit import EXTENSIONS, MAX_PACKAGES, MAX_TOTAL_BYTES, MAX_META_BYTES, SHA256, package_name, require

MAX_DECODE_JSON = 128 * 1024 * 1024
ROUNDTRIP_LINE = re.compile(r'^SINGLE_ASSET_DECODE roundtrip=(True|False) exports=(\d+)$', re.M)


def hash_file(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def verified_paths(stage, record):
    require(isinstance(record,dict),'invalid staged package record')
    package=package_name(record.get('package'))
    sizes=record.get('verified_assets')
    hashes=record.get('asset_sha256')
    require(isinstance(sizes,dict) and isinstance(hashes,dict) and set(sizes)==set(hashes) and
            '.uasset' in sizes and set(sizes)<=EXTENSIONS,'invalid staged asset set')
    files=[]
    for ext,size in sizes.items():
        path=stage/(package+ext)
        require(not path.is_symlink() and path.resolve().is_relative_to(stage.resolve()) and path.is_file(),
                'staged asset must remain a regular file under the private directory')
        digest=hashes[ext]
        require(type(size) is int and 0<=size<=MAX_TOTAL_BYTES and path.stat().st_size==size and
                isinstance(digest,str) and SHA256.fullmatch(digest) is not None and
                hash_file(path)==digest.lower(),'staged asset failed re-verification')
        files.append((path,size,digest.lower()))
    return package,files


def metadata(path):
    if not path.is_file() or path.stat().st_size>MAX_DECODE_JSON:
        return {'metadata_available':False}
    data=json.loads(path.read_text(encoding='utf-8-sig'))
    if not isinstance(data,dict) or not isinstance(data.get('Exports'),list) or not isinstance(data.get('Imports'),list):
        raise ValueError('decoded export/import arrays missing')
    exports,imports=data['Exports'],data['Imports']
    classes=Counter()
    bodies=raw=aggregate=0
    for e in exports:
        if not isinstance(e,dict):continue
        class_id=e.get('ClassIndex')
        name='unresolved'
        if type(class_id) is int:
            if class_id<0 and -class_id<=len(imports) and isinstance(imports[-class_id-1],dict):
                name=str(imports[-class_id-1].get('ObjectName','unresolved'))
            elif class_id>0 and class_id<=len(exports) and isinstance(exports[class_id-1],dict):
                name=str(exports[class_id-1].get('ObjectName','unresolved'))
        classes[name]+=1
        if 'RawExport' in str(e.get('$type','')):raw+=1
        if name=='BodySetup':
            bodies+=1
            if isinstance(e.get('Data'),list) and any(isinstance(v,dict) and v.get('Name')=='AggGeom' for v in e['Data']):
                aggregate+=1
    return {'metadata_available':True,'export_count':len(exports),'class_counts':dict(classes),
            'body_setup_exports':bodies,'body_setup_agggeom_properties':aggregate,
            'raw_exports':raw,'collision_geometry_verified':False}


def decode_stage(stage,output_parent,host,program,mapping,timeout_s=90):
    stage,output_parent,host,program,mapping=map(Path,(stage,output_parent,host,program,mapping))
    manifest=stage/'audit-report.json'
    require(stage.is_dir() and output_parent.is_dir() and manifest.is_file() and manifest.stat().st_size<=MAX_META_BYTES,
            'expected a verified private stage and existing output parent')
    require(all(p.is_file() for p in (host,program,mapping)),'decoder host, program and mapping must exist locally')
    require(1<=timeout_s<=300,'invalid decode timeout')
    report=json.loads(manifest.read_text(encoding='utf-8-sig'))
    records=report.get('verified_packages') if isinstance(report,dict) else None
    require(isinstance(records,list) and 1<=len(records)<=MAX_PACKAGES,'verified package records missing')
    checked=[verified_paths(stage,record) for record in records]
    require(len({package.casefold() for package,_ in checked})==len(checked),'duplicate staged packages')
    require(sum(size for _,files in checked for _,size,_ in files)<=MAX_TOTAL_BYTES,'private staging exceeds budget')
    mapping_digest=hash_file(mapping)
    output=Path(tempfile.mkdtemp(prefix='ct-decoded-private-',dir=output_parent))
    results=[]
    for package,files in checked:
        item={'package':package,'roundtrip_binary_equal':False,'collision_geometry_verified':False}
        dest=output/(package+'.json');dest.parent.mkdir(parents=True,exist_ok=True)
        path=stage/(package+'.uasset')
        try:
            completed=subprocess.run([str(host.resolve()),str(program.resolve()),'--single',
                          str(path.resolve()),str(mapping.resolve()),str(dest.resolve())],
                         capture_output=True,text=True,timeout=timeout_s,check=False)
            match=ROUNDTRIP_LINE.search(completed.stdout)
            readable=dest.is_file() and match is not None and completed.returncode in (0,3)
            if readable:
                item['roundtrip_binary_equal']=completed.returncode==0 and match.group(1)=='True'
                item['status']='decoded_binary_equal' if item['roundtrip_binary_equal'] else 'decoded_roundtrip_unverified'
                item.update(metadata(dest))
            else:item['status']='decoder_failed'
        except subprocess.TimeoutExpired:
            item['status']='decoder_timeout'
        except (ValueError,OSError) as exc:
            item['status']='decode_or_metadata_error'
            item['error_type']=type(exc).__name__
        # Also recheck after a timeout or decoder failure.
        try:
            unchanged=all(p.is_file() and p.stat().st_size==size and hash_file(p)==digest for p,size,digest in files)
        except OSError:
            unchanged=False
        item['input_bytes_unchanged']=unchanged
        try:mapping_unchanged=mapping.is_file() and hash_file(mapping)==mapping_digest
        except OSError:mapping_unchanged=False
        item['mapping_bytes_unchanged']=mapping_unchanged
        if not mapping_unchanged:
            item['status']='mapping_integrity_failed'
            item['roundtrip_binary_equal']=False
        if not unchanged:
            item['status']='input_integrity_failed'
            item['roundtrip_binary_equal']=False
        results.append(item)
        if not unchanged or not mapping_unchanged:break
    result={'private_decoded_output':str(output),'package_results':results,'requested_verified_packages':len(checked),
            'all_packages_attempted':len(results)==len(checked),'native_collision_or_walkability_certified':False}
    with (output/'decode-report.json').open('x',encoding='utf-8') as f:json.dump(result,f,indent=2,allow_nan=False)
    return result


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stage',type=Path)
    parser.add_argument('--output-parent',type=Path,required=True)
    parser.add_argument('--host',type=Path,required=True,help='local dotnet executable')
    parser.add_argument('--program',type=Path,required=True,help='compiled local UeAssetDecode DLL')
    parser.add_argument('--mapping',type=Path,required=True,help='owner-provided matching usmap')
    parser.add_argument('--timeout-s',type=int,default=90)
    a=parser.parse_args()
    try:print(json.dumps(decode_stage(a.stage,a.output_parent,a.host,a.program,a.mapping,a.timeout_s),indent=2))
    except (ValueError,OSError) as e:parser.exit(2,f'PRIVATE DECODE FAILED: {e}\n')


if __name__=='__main__':main()
