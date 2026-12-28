# Installation and Updates

[← Home](Home.md)

## Requirements

- Windows x64, Steam version of Chained Together.
- DirectX 12.
- The current supported Steam build is **27499314**.

## Recommended: full setup

1. Close Chained Together.
2. Download the recommended **Setup EXE** from the [Public download section](https://github.com/w0uFF/w0uFF-Together#downloads).
3. Open it and choose **Install / Update**. The installer finds Steam and the game and verifies the files. Steam may close and reopen.
4. Launch Chained Together from Steam. The startup launcher opens before the game.
5. Choose the components you want, then click **Play**.
6. Press **Insert** to open Practice Studio.

If detection fails, select your Chained Together installation folder when prompted.

## Startup launcher

| Component | Purpose |
| --- | --- |
| DLL | Practice Studio, ghosts, training, timer, HUD and other tools |
| Race Unlock | Native Race for 1–4 players |
| B-Hop profile | Optional movement profile; only one at a time |

The components are independent. **Vanilla (all off)** disables all managed components without deleting your settings or recordings. **Full (GPT B-Hop)** and **Full (Claude B-Hop)** enable the DLL, Race Unlock and the selected B-Hop profile. The launcher opens each Steam launch.

B-Hop changes require a game restart. See [Race and B-Hop](Race-and-B-Hop.md) for the differences.

## Updates

- Open the startup launcher and choose **Check for updates**.
- **Public** is the default channel; **Dev** contains test builds. Your selection is saved.
- Read the update summary, then choose **Update** or **Keep this version**.
- The launcher only selects updates compatible with your installed game build. Do not mix builds after a game patch.
- The installer keeps up to three recent DLL backups. To repair an installation, close the game and use **Install / Update** in the recommended setup.

## Manual installation

The full setup is recommended. Manual files are available in the [Public download section](https://github.com/w0uFF/w0uFF-Together#downloads).

**DLL only**

1. Close the game.
2. Download `d3d12.dll` and `SHA256SUMS.txt`.
3. In Steam, select **Chained Together → Properties → Installed Files → Browse**.
4. Back up any existing DLL of the same name. Copy the new DLL into the folder below.
5. Set the Steam launch option to `-dx12`, then launch and press **Insert**.

```text
ChainedTogether\Binaries\Win64\d3d12.dll
```

Check the DLL in PowerShell against the release checksum:

```powershell
Get-FileHash -LiteralPath .\d3d12.dll -Algorithm SHA256
```

A matching hash confirms integrity, not trustworthiness. Investigate any security warning.

**PAKs only**

Close the game. Place the selected Race Unlock or B-Hop `*_P.pak` under `ChainedTogether\Content\Paks`, then restart the game. Install only one B-Hop variant. PAKs alone do not provide the Practice Studio menu. Remove old standalone Full Reset PAKs if using the native DLL's full map reload.

[Next: Training and Flight →](Training-and-Flight.md)
