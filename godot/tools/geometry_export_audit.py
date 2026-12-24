#!/usr/bin/env python3
"""Verify a targeted, owner-supplied geometry export; optionally stage verified files privately.

This confirms the exporter manifest, package coverage, sizes, and hashes. It
cannot establish provenance of a self-reported Steam build, decode UE meshes,
resolve collision channels, or certify walkability. The default audit writes no files; optional staging creates
a unique directory only and never modifies game files.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import stat
import shutil
import tempfile
from contextlib import nullcontext
import zipfile

MAX_TOTAL_BYTES = 450 * 1024 * 1024
MAX_META_BYTES = 2 * 1024 * 1024
MAX_ENTRIES = 512
MAX_PACKAGES = 21
EXTENSIONS = {'.uasset', '.uexp', '.ubulk', '.uptnl'}
SOURCE = 'Original PAK only; targeted calibration meshes'
PAK = re.compile(r'ChainedTogether-Windows[A-Za-z0-9_.-]*\.pak', re.I)
SHA256 = re.compile(r'[0-9a-f]{64}', re.I)
PACKAGE = re.compile(r'(?:ChainedTogether|Engine)/Content/[A-Za-z0-9_ /.-]+')


class AuditError(ValueError):
    pass


def require(condition, message):
    if not condition:
        raise AuditError(message)


def normalized(value):
    require(isinstance(value, str) and 0 < len(value) <= 1024, 'invalid archive path')
    value = value.replace('\\', '/')
    require(not value.startswith('/') and ':' not in value and all(ord(ch)>=32 for ch in value),
            'absolute or unsafe archive path')
    parts = value.rstrip('/').split('/')
    require(all(p not in ('', '.', '..') and p == p.rstrip(' .') for p in parts),
            'invalid archive path segment')
    require(all(re.fullmatch(r'(?i)(?:con|prn|aux|nul|com[1-9]|lpt[1-9])',p.split('.')[0]) is None for p in parts),
            'reserved Windows path segment')
    return '/'.join(parts)


def package_name(value):
    require(isinstance(value, str) and PACKAGE.fullmatch(value) is not None, 'invalid requested package')
    return normalized(value)


def pak_name(value):
    require(isinstance(value, str) and PAK.fullmatch(value) is not None and not value.lower().endswith('_p.pak'),
            'not an original game archive name')
    return value


def unique_list(values, field):
    require(isinstance(values, list), f'{field} must be a list')
    names = [package_name(v) for v in values]
    require(len({v.casefold() for v in names}) == len(names), f'duplicate {field}')
    return names


def metadata(z, item):
    require(item.file_size <= MAX_META_BYTES, 'metadata exceeds size limit')
    try:
        return z.read(item).decode('utf-8-sig')
    except UnicodeError as exc:
        raise AuditError('invalid metadata encoding') from exc


def unique_object(items):
    result = {}
    for key, value in items:
        require(key not in result, 'duplicate JSON field')
        result[key] = value
    return result


def audit(archive, expected, *, _stage=None):
    expected = unique_list(list(expected), 'expected packages')
    require(1 <= len(expected) <= MAX_PACKAGES, 'invalid expected package count')
    expected_names = {p.casefold():p for p in expected}
    expected_keys = set(expected_names)
    with zipfile.ZipFile(archive) as z:
        infos = z.infolist()
        require(len(infos) <= MAX_ENTRIES, 'too many ZIP entries')
        require(sum(i.file_size for i in infos) <= MAX_TOTAL_BYTES, 'ZIP exceeds declared uncompressed budget')
        members, all_names = {}, set()
        for item in infos:
            path = normalized(item.orig_filename)
            key = path.casefold()
            require(key not in all_names, 'duplicate ZIP member')
            all_names.add(key)
            mode = (item.external_attr >> 16) & 0xFFFF
            require(not stat.S_ISLNK(mode), 'symlink archive member')
            require(not item.flag_bits & 1, 'encrypted archive member')
            require(item.compress_type in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED), 'unsupported compression')
            if not item.is_dir() and not item.filename.endswith('\\'):
                members[key] = item
        require('manifest.json' in members and 'map-package-inventory.txt' in members, 'required metadata missing')
        try:
            manifest = json.loads(metadata(z, members['manifest.json']), object_pairs_hook=unique_object)
        except json.JSONDecodeError as exc:
            raise AuditError('invalid manifest JSON') from exc
        require(isinstance(manifest, dict) and manifest.get('Source') == SOURCE, 'unknown export format')
        build = manifest.get('SteamBuild')
        require(isinstance(build, str) and (build == 'Unknown' or re.fullmatch(r'[0-9]{1,20}', build)), 'invalid reported Steam build')
        packages = manifest.get('Packages')
        require(isinstance(packages, list) and 1 <= len(packages) <= MAX_PACKAGES, 'invalid found package count')
        missing = unique_list(manifest.get('Missing'), 'missing packages')
        missing_keys = {p.casefold() for p in missing}
        verified, used = {}, {'manifest.json', 'map-package-inventory.txt'}
        for record in packages:
            require(isinstance(record, dict), 'invalid package record')
            package = package_name(record.get('Package'))
            key = package.casefold()
            require(key in expected_keys and key not in verified and key not in missing_keys, 'unexpected or duplicate found package')
            pak = pak_name(record.get('Archive'))
            folder = pak[:-4]
            assets = record.get('Assets')
            require(isinstance(assets, list) and 1 <= len(assets) <= 4, 'invalid asset list')
            extensions, stems, sizes, digests = set(), set(), {}, {}
            for asset in assets:
                require(isinstance(asset, dict), 'invalid asset record')
                path = normalized(asset.get('Path'))
                stem, ext = str(Path(path).with_suffix('')), Path(path).suffix.lower()
                stem = stem.replace('\\', '/')
                require(ext in EXTENSIONS and ext not in extensions, 'unexpected or duplicate sidecar')
                require(stem.casefold() == key or stem.casefold().endswith('/' + key), 'asset does not belong to selected package')
                extensions.add(ext)
                stems.add(stem.casefold())
                member_key = f'{folder}/{path}'.casefold()
                require(member_key in members and member_key not in used, 'missing or duplicated manifest member')
                used.add(member_key)
                info = members[member_key]
                size, digest = asset.get('Bytes'), asset.get('SHA256')
                require(type(size) is int and size >= 0 and size == info.file_size, 'declared asset size mismatch')
                require(isinstance(digest, str) and SHA256.fullmatch(digest) is not None, 'invalid asset hash')
                hash_reader = hashlib.sha256()
                read_bytes = 0
                output = nullcontext(None)
                if _stage is not None:
                    # Only the independently supplied canonical package path, never
                    # the ZIP's raw path, is used as the extraction destination.
                    dest = _stage / (expected_names[key] + ext)
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    output = dest.open('xb')
                with output as staged_file, z.open(info) as handle:
                    while chunk := handle.read(1024 * 1024):
                        read_bytes += len(chunk)
                        require(read_bytes <= size, 'asset exceeded declared size')
                        hash_reader.update(chunk)
                        if staged_file is not None:
                            staged_file.write(chunk)
                require(read_bytes == size and hash_reader.hexdigest() == digest.lower(), 'asset hash mismatch')
                sizes[ext] = size
                digests[ext] = digest.lower()
            require('.uasset' in extensions and sizes['.uasset'] > 0 and len(stems) == 1, 'missing primary asset or sidecar stem mismatch')
            verified[key] = {'package': expected_names[key], 'archive': pak, 'verified_assets': sizes, 'asset_sha256': digests}
        require(set(verified) | missing_keys == expected_keys, 'manifest does not account for expected package set')
        require(set(members) == used, 'unlisted ZIP member')
        inventory = []
        for row in metadata(z, members['map-package-inventory.txt']).splitlines():
            if not row.strip():
                continue
            pieces = row.split(' | ', 1)
            require(len(pieces) == 2, 'invalid map inventory row')
            pak = pak_name(pieces[0]); path = normalized(pieces[1])
            require(path.lower().endswith('.umap'), 'inventory contains a non-map entry')
            inventory.append((pak, path))
        return {'format': 1, 'reported_steam_build': build, 'build_provenance_verified': False,
                'coverage': 'complete' if not missing else 'partial', 'expected_packages': len(expected),
                'verified_packages': list(verified.values()), 'missing_packages': missing,
                'map_inventory_entries': len(inventory), 'unique_map_names': len({p.casefold() for _, p in inventory}),
                'collision_or_blueprints_decoded': False, 'native_walkability_verified': False}


def stage_export(archive, expected, private_parent):
    """Optional verified private staging; no arbitrary extractall or overwrite."""
    parent = Path(private_parent)
    require(parent.is_dir(), 'private staging parent must already exist')
    stage = Path(tempfile.mkdtemp(prefix='ct-verified-geometry-', dir=parent))
    try:
        report = audit(archive, expected, _stage=stage)
        # No proprietary bytes from the ZIP are copied outside this fresh folder.
        report['private_stage'] = str(stage)
        with (stage / 'audit-report.json').open('x', encoding='utf-8') as f:
            json.dump(report, f, indent=2, allow_nan=False)
        return report
    except BaseException:
        shutil.rmtree(stage)
        raise


def read_expected(paths):
    return [line for p in paths for line in p.read_text(encoding='utf-8-sig').splitlines() if line.strip()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--requested', type=Path, action='append', required=True,
                        help='exact original selection TXT; repeat for optional Blueprint list')
    parser.add_argument('--stage-private', type=Path, help='optional existing private parent; create a unique verified staging directory')
    args = parser.parse_args()
    try:
        expected = read_expected(args.requested)
        report = stage_export(args.archive, expected, args.stage_private) if args.stage_private else audit(args.archive, expected)
        print(json.dumps(report, indent=2))
    except (ValueError, zipfile.BadZipFile, OSError, RuntimeError) as exc:
        parser.exit(2, f'EXPORT AUDIT FAILED: {exc}\n')


if __name__ == '__main__':
    main()
