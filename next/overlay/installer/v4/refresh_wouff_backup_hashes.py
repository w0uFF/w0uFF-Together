"""Build-time only: refresh the installer allowlist from pinned official V1 files."""
import argparse
import pathlib
import re

BEGIN = b"    # WOUFF_KNOWN_DLL_HASHES_BEGIN\n"
END = b"    # WOUFF_KNOWN_DLL_HASHES_END\n"
ROW = re.compile(r"DEV-[0-9]{1,6}-[0-9]{1,6}")
HASH = re.compile(r"[0-9a-f]{64}")
BUILD = re.compile(r"[1-9][0-9]{0,11}")
LENGTH = re.compile(r"[1-9][0-9]{0,8}")


def parse_manifest(data: bytes):
    if len(data) > 65536:
        raise ValueError("update history too large")
    lines = data.decode("utf-8", "strict").splitlines()
    if not lines or lines[0] != "WOUFF_UPDATES_V1" or len(lines) > 257:
        raise ValueError("invalid V1 update history")
    rows = {}
    for line in lines[1:]:
        if not line or line.startswith("#"):
            continue
        fields = line.split("\t")
        if len(fields) != 5:
            raise ValueError("invalid V1 row")
        version, build, dll, setup, size = fields
        if not (ROW.fullmatch(version) and BUILD.fullmatch(build) and
                HASH.fullmatch(dll) and HASH.fullmatch(setup) and
                LENGTH.fullmatch(size) and int(size) <= 64 * 1024 * 1024):
            raise ValueError("invalid V1 row")
        identity = (build, dll, setup, size)
        if version in rows and rows[version] != identity:
            raise ValueError("conflicting V1 identity")
        rows[version] = identity
    return rows


def next_build_id(public: bytes, dev: bytes):
    """Historic rows remain valid; new IDs always use minor 1..99."""
    versions = set(parse_manifest(public)) | set(parse_manifest(dev))
    if not versions:
        raise ValueError("no prior official build identities")
    major, minor = max(tuple(map(int, version.split("-")[1:])) for version in versions)
    if minor >= 99:
        major, minor = major + 1, 1
    else:
        minor += 1
    if major > 999999:
        raise ValueError("build major exceeds supported range")
    return f"DEV-{major}-{minor}"


def validate_next_build(expected: str, public: bytes, dev: bytes):
    if not re.fullmatch(r"DEV-[1-9][0-9]{0,5}-[1-9][0-9]?", expected):
        raise ValueError("new build minor must be 1..99")
    actual = next_build_id(public, dev)
    if expected != actual:
        raise ValueError(f"expected next build {actual}, not {expected}")


def refresh(installer: bytes, public: bytes, dev: bytes):
    # Work with exact source bytes; only the marked literal list may change.
    newline = b"\r\n" if BEGIN.replace(b"\n", b"\r\n") in installer else b"\n"
    begin, end = BEGIN.replace(b"\n", newline), END.replace(b"\n", newline)
    if installer.count(begin) != 1 or installer.count(end) != 1:
        raise ValueError("installer allowlist markers missing")
    left, rest = installer.split(begin)
    existing, right = rest.split(end)
    known = set()
    for line in existing.splitlines():
        match = re.fullmatch(rb"    '([0-9a-f]{64})',?", line)
        if not match:
            raise ValueError("invalid embedded installer identity")
        known.add(match.group(1).decode("ascii"))
    combined = {}
    for records in (parse_manifest(public), parse_manifest(dev)):
        for version, identity in records.items():
            if version in combined and combined[version] != identity:
                raise ValueError("conflicting official channel identity")
            combined[version] = identity
    known.update(row[1] for row in combined.values())
    if not known:
        raise ValueError("no verified Wouff DLL identities")
    generated = newline.join(("    '" + item + "',").encode("ascii") for item in sorted(known)) + newline
    return left + begin + generated + end + right


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--installer", required=True, type=pathlib.Path)
    parser.add_argument("--public", required=True, type=pathlib.Path)
    parser.add_argument("--dev", required=True, type=pathlib.Path)
    parser.add_argument("--expected-build", help="Validate a new release build ID against numeric official history")
    args = parser.parse_args()
    original = args.installer.read_bytes()
    public, dev = args.public.read_bytes(), args.dev.read_bytes()
    if args.expected_build:
        validate_next_build(args.expected_build, public, dev)
    updated = refresh(original, public, dev)
    # No write until BOTH manifests and original marker block validate.
    args.installer.write_bytes(updated)
    print("Verified Wouff backup identity snapshot refreshed.")


if __name__ == "__main__":
    main()
