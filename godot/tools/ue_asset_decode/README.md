# Private UE5.3 geometry intake

This development tool is not included in the Godot preview. It reads only owner-provided, privately staged asset packages using UAssetAPI 1.1.0 and a matching owner-provided `.usmap`. It never downloads game content or changes a game installation.

From the repository root, with the original private selection lists:

```sh
python godot/tools/geometry_export_audit.py /private/owner-export.zip \
  --requested /private/mesh-selection.txt \
  --requested /private/blueprint-selection.txt \
  --stage-private /private/staging
```

Omit `--stage-private` for a no-write integrity and coverage check. Optional staging writes only the selected canonical package paths into a fresh private directory and removes that staging directory if validation fails. Keep the report and raw data private.

Compile the decoder locally:

```sh
dotnet build godot/tools/ue_asset_decode/UeAssetDecode.csproj -c Release
```

Use the reported private stage directory:

```sh
python godot/tools/decode_staged_geometry.py /private/staging/ct-verified-geometry-... \
  --host /path/to/dotnet \
  --program godot/tools/ue_asset_decode/bin/Release/net8.0/UeAssetDecode.dll \
  --mapping /private/ChainedTogether.usmap \
  --output-parent /private/decoded
```

The Python driver checks recorded package sizes and hashes before decoding and raw/mapping hashes afterward. Each decoded JSON is written to a new private directory. A failed or timed-out package is recorded, not silently counted as success. The decoder returns 0 for binary equality, 3 for a private diagnostic JSON without binary equality, and 2 for an error. Binary equality does **not** establish semantic collision fidelity; metadata only counts visible BodySetup/AggGeom properties and unresolved/raw exports. A real collider audit, native collision flags and movement calibration are still required.

Local validation: the exact single-file decoder source compiled warning-free in the cached .NET 8/UAssetAPI 1.1.0 project and round-tripped an already owner-provided Blueprint with 64 exports. The private end-to-end staging/decoding fixture used that existing package, not the pending CarRace geometry export. The standalone restore on the Linux sandbox hit a NuGet mutex restriction; [Windows CI](https://github.com/w0uFF/w0uFF-Together/actions/runs/51542109582) verified the standalone build with zero warnings/errors and all 91 Python tests, without game data.
