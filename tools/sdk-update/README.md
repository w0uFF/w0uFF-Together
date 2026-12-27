# Chained Together SDK updater

Developer-only tool for the owned Steam installation (App ID 2567870). It is not part of the player installer.

## Run

1. Open `Update-SDK.bat`. The tool detects the Steam install and build ID.
2. On the first run, it builds the pinned [Dumper-7 source](https://github.com/Encryqed/Dumper-7/tree/a028f65f6250cf8408f5afb84aa6e3221bce93b4) locally. Git, Python 3.11+ and Visual Studio C++ Build Tools are required. No upstream DLL is redistributed.
3. Launch Vanilla and stay at the main menu. Type `DUMP` to capture. The adapted dumper refuses other executables and reads only its session configuration. No protected-session bypass, game file changes, or Steam credentials.
4. The tool compares the generated SDK with the checksum-verified current baseline. It checks that the build and executable hash remain unchanged through the capture, then checks globals against the installed x64 executable, critical member layouts, and package identity. It creates a candidate SDK archive and JSON report; the game executable never leaves the PC.
5. Type `UPLOAD` if you want to send the generated SDK and manifest to the public `dev/sdk-update-pipeline` branch for CI. It rebuilds a candidate, not a Public release.

For an unchanged Steam build, type `TEST` to test capture without waiting for a patch. `Update-SDK.bat -CheckOnly` checks the installed build without loading anything.

## Safety gates

- The mod consumes the generated SDK symbols; no guessing offset changes or blindly replacing numbers. Critical missing or ambiguous layouts stop the process.
- The candidate build uses the detected Steam build ID for ghost compatibility. Previous ghost files remain intact.
- A different game build requires separate validation of the Race and B-Hop PAKs. SDK generation cannot prove cooked Blueprint compatibility.
- CI compilation and actual game verification are separate. No candidate is installed or published automatically. Public promotion still requires explicit approval.
- The Windows runner can build the local dumper and compile the loader but cannot run the owned game. The first live capture needs a local Vanilla main-menu test.

Outputs are stored in the user's local SDKUpdater folder; the capture report includes only generation provenance, build and offsets, not credentials or the original executable.
