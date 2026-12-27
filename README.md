# Cadence for Guild Wars 2

<img width="800" height="510" alt="Guild_Wars_2_d6c26ad6-922e-4c39-86db-5de45d2d6861-ezgif com-video-to-gif-converter (2)" src="https://github.com/user-attachments/assets/79f3c61c-4889-4de7-bec6-00a4d7ab3d10" />


Cadence turns your auto-attack chain into one animated crystal. Each stage has a distinct shape and color, so you can track your next attack without looking down at the skill bar.

**[Download Cadence v0.4.7 for Windows x64](https://github.com/gabrielb357/Cadence/releases/download/v0.4.7/Cadence-v0.4.7-win64.zip)** | [Release notes](https://github.com/gabrielb357/Cadence/releases/tag/v0.4.7)

## Installation

1. Install [Nexus](https://raidcore.gg/Nexus) and enable [Reffect](https://github.com/Zerthox/gw2-reffect). Launch GW2 once, then close it. The default mode needs no separate Mumble client, RealTime API or ArcDPS.
2. Extract the release ZIP outside the game directory. Copy `Cadence.dll` into `Guild Wars 2\addons`. Back up a previous version before replacing it.
3. **Upgrading from v0.4.6?** Keep your current pack. For a new installation or an older version, back up any existing pack. Copy `Cadence Link.json` into `Guild Wars 2\addons\reffect\packs`. Keep the filename, marker positions and colors unchanged. If the file is missing, Cadence can install it when the packs folder exists.
4. Launch the game and enable **Cadence** and the **Cadence Link** pack. In Cadence, choose **Live** and set **Live tracking → Attack detection → Reffect Pending**. Look for **Cadence Link connected** while playing.

## Nexus Quick Access

Click the blue crystal on the Nexus bar to open Cadence settings. Click again to close the window. You can also close it with Escape or the window close button. The icon is enabled by default and works even when the HUD crystal is hidden.

To hide or restore the shortcut, open **Nexus > Options > Cadence > Settings** and switch **Show Nexus Quick Access icon** off or on. This leaves **Show crystal** unchanged. You can optionally assign a keyboard shortcut in Nexus. No default key is assigned.

## Reading the crystal

The default Reffect mode tracks 193 skill IDs across three stages. A skill can register when queued, before its cast begins. The final-stage pulse means the last stage was signaled. A separate green ring requires ArcDPS or RealTime API to report a matching strike after an ordered sequence. Neither effect guarantees a safe cancel window.

- **Position** the crystal by dragging it or enable **Follow mouse cursor** and adjust the offsets.
- **Customize** each stage's color, size, morph, pulse and motion. Use the crystal preview to see changes.
- **Visibility** lets you keep a dim crystal in combat, out of combat, or both. Both options start off. Mount and map visibility rules still apply.
- **Quickness and weapon changes** are detected automatically through Cadence Link. Cadence also watches for a weapon-swap cooldown starting in combat. This can detect identical weapon types when Reffect reports the cooldown. Identical swaps outside combat are ignored. Recoil is inferred from the sequence and the display timeout.
- **Target ready** displays a dim crystal while a living target is within auto-attack range outside combat. Adjust visibility, color, height and opacity (45% by default) independently. Friendly targets can also qualify.
- **Hide on mounts** reads GW2 MumbleLink through Nexus. RealTime API is a fallback if MumbleLink is unavailable.
- **Alternative tracking** uses RealTime API or ArcDPS. Cast and strike coverage varies by skill. These modes support manual chains with one to five IDs.

## Troubleshooting

If the crystal is missing, enable **Show crystal** and try **Test loop**, then return to **Live**. Confirm Reffect and Cadence Link are enabled. If needed, choose **Settings → Repair Cadence Link** and reload Reffect. Repair backs up the old pack. For bug reports, include your profession, weapon, game mode, Cadence version and connection status. Omit account details and unrelated logs.

To uninstall, close the game, remove `addons\Cadence.dll` and disable or remove `addons\reffect\packs\Cadence Link.json`. Your settings remain in `addons\Cadence`.

## Build from source

Use a Windows x64 machine with the Visual Studio C++ desktop tools and Windows SDK. Extract or clone the repository outside the game directory. In an **x64 Native Tools Command Prompt**, run the build script.

```bat
cd source
build.cmd
```

The script builds `Cadence.dll` and runs the mock Nexus and feature tests. Copy only the DLL to the game's addons folder. The Reffect pack is also included at the repository root. If you edit `stages.inc` or the pack generator, run `pwsh -File MakeLink.ps1` in the source directory before rebuilding. Keep the generated JSON and `Pack.inc` together. The two toolbar textures are embedded in `Icons.inc`. Regenerate them on Windows with `pwsh -File MakeIcons.ps1` if you change the glyph design.

## Credits

The stage ID mapping is based on [Tempo by stormalize](https://github.com/stormalize/tempo). Cadence also uses Nexus, Reffect, RealTime API, ArcDPS integration and Dear ImGui. Third-party license notices are included in the release archive.

Cadence is an independent community overlay. It does not automate inputs. It is not affiliated with or endorsed by ArenaNet.
