# Cadence for Guild Wars 2

<img width="800" height="510" alt="Guild_Wars_2_d6c26ad6-922e-4c39-86db-5de45d2d6861-ezgif com-video-to-gif-converter (2)" src="https://github.com/user-attachments/assets/79f3c61c-4889-4de7-bec6-00a4d7ab3d10" />


Track your auto-attack chain with a crystal, an animated profession cursor, or both. Cadence starts in crystal-only mode and preserves your settings when you upgrade.

**[Download Cadence v0.6.3 for Windows x64](https://github.com/gabrielb357/Cadence/releases/download/v0.6.3/Cadence-v0.6.3-win64.zip)** | [Release notes](https://github.com/gabrielb357/Cadence/releases/tag/v0.6.3)

## New in v0.6.3

- **Update [Cadence Link.json](https://github.com/gabrielb357/Cadence/blob/main/Cadence%20Link.json)** if prompted. In Reffect Pending mode, Cadence checks for the required groups and skill IDs. Use **Open GitHub** and choose **Download raw file**. Close the reminder with **×** or **Close** for this session.
- Liquid Crystal and profession cursors share the same two-, three- and four-stage tracking, including Ranger dagger.
- **Exclusive Cursor Mode** replaces recognized cursor requests before display. If another addon owns the hooks, Cadence falls back to window messages. Turn this setting off if hover icons stop changing.

Choose **Main > Display** to show the crystal, profession cursor, or both. Open the **Profession cursor** and **Crystal** tabs to customize them separately.

- **Keep cursor visible during camera drag** shows the animated cursor where you pressed the left or right button while GW2 hides the pointer. This option starts off.
- **Cancel animation** shows four red arcs that shrink and fade over 320 ms. Restarts, skipped stages, weapon swaps and timeouts can break a chain. Use **Preview only > Cancel** to see the effect. It starts enabled and estimates interruptions from observed stages.
- Cadence responds to recognized pointer changes immediately to reduce flashes of the native cursor.

### Hammer and spear chains

Tracking follows the skill IDs, so specializations sharing these attacks use the same mapping. Standalone attacks and ambushes do not advance the chains below.

| Weapon | Three-stage attacks covered by offline tests |
| --- | --- |
| Hammer | Guardian, Warrior, Engineer, Ranger, Elementalist in Water |
| Land spear | Engineer, Ranger in melee, Mesmer, Necromancer |
| Underwater spear | Warrior, Ranger, Thief, Mesmer, Necromancer |

Ranger's ranged Bee's Sting no longer triggers stage three. The melee finisher is Cheetah's Strike. The current pack includes this correction.

### Profession cursor preview

![All nine profession cursors showing target readiness, combat, chain completion and interactions](media/profession-cursors.gif)

*Simulated sequence rendered with Cadence's cursor artwork. In game, you see one cursor at a time.*

Cadence recognizes 27 reference appearances automatically. Check **Profession cursor > Automatic context** to see what it detected. No additional cursor addon is needed.

| When you point at or use | What changes |
| --- | --- |
| Hostile or friendly target | Red or green outer glow with crossed swords or a shield. The cursor keeps its profession colors. |
| NPC, usable object or downed player | Speech bubble, rotating gear, hand or pulsing revive cross |
| Out-of-range or unavailable action | Muted colors and a red warning |
| Ground targeting | Centered crosshair with a distinct invalid state |
| Inventory and dye tools | Salvage, sample, apply and erase badges |
| Interface controls | Dismiss, inspect, drag and four resize directions |
| Unrecognized cursor | The native pointer remains visible |

Enable **Chain completion ring** and adjust **Finish pulse size** from 50% to 200%. Hover over the slider to preview the ring. At 100%, it matches the previous size. Cursor and crystal sizes are independent.

Cadence uses `settings-061.bin` and imports earlier settings.

## Installation

1. Install [Nexus](https://raidcore.gg/Nexus) and enable [Reffect](https://github.com/Zerthox/gw2-reffect). Launch GW2 once, then close it. The default mode needs no separate Mumble client, RealTime API or ArcDPS.
2. Extract the release ZIP outside the game directory. Copy `Cadence.dll` into `Guild Wars 2\addons`. Back up a previous version before replacing it.
3. Back up any older `Cadence Link.json` and copy the current file from the ZIP into `Guild Wars 2\addons\reffect\packs`. Keep marker positions and colors unchanged. If the update reminder appears after a DLL update, replace the pack manually and reload Reffect.
4. Launch the game and enable **Cadence** and the **Cadence Link** pack. In Cadence, choose **Live** and set **Live tracking → Attack detection → Reffect Pending**. Look for **Cadence Link connected** while playing.

## Automatic DLL updates

For versions earlier than v0.5.4, install v0.6.3 manually once. Leave updates enabled for Cadence in Nexus. Nexus can then download the standalone [Cadence.dll](https://github.com/gabrielb357/Cadence/releases/latest/download/Cadence.dll) from newer GitHub releases. The updater only replaces the DLL. Follow the in-game reminder if you need the new Cadence Link pack.

## Profession cursors

Choose **Main > Display > Cursor only** or **Crystal and cursor**. Either option replaces the native pointer inside GW2. **Crystal only** restores the game pointer. Under **Profession cursor**, leave **Profession** on Automatic or pick a design. Adjust size and animation speed and use the preview to compare states.

- Each profession has a distinct cursor, including Clawmark for Warrior and Living Flame for Elementalist.
- Outside combat, a detail lights up when Cadence Link reports a living target in weapon range. Friendly targets may qualify.
- The cursor changes with each attack stage. A ring in the selected cursor's color marks a complete ordered sequence. This follows the tracking signal and does not confirm damage.
- With camera drag visibility off, the cursor hides normally during camera movement. Crystal visibility and positioning are independent of cursor replacement.

## Nexus Quick Access

Click the blue crystal on the Nexus bar to open Cadence settings. Click again to close the window. You can also close it with Escape or the window close button. The icon is enabled by default and works even when the HUD crystal is hidden.

To hide or restore the shortcut, open **Nexus > Options > Cadence > Main > Settings** and switch **Show Nexus Quick Access icon** off or on. This leaves **Enable Cadence** unchanged. You can optionally assign a keyboard shortcut in Nexus. No default key is assigned.

## Reading the crystal

The default Reffect mode tracks skills by chain length and stage. A skill can register when queued, before its cast begins. The final-stage pulse means the last stage was signaled. A separate green ring requires ArcDPS or RealTime API to report a matching strike after an ordered sequence. Neither effect guarantees a safe cancel window.

- **Position** the crystal by dragging it or enable **Crystal position > Crystal follows mouse** and adjust the offsets.
- **Customize** each stage's color, size, morph, pulse and motion. Use the crystal preview to see changes.
- **Crystal visibility** lets you keep a dim crystal in combat, out of combat, or both. Both options start off. Mount and map visibility rules still apply.
- **Quickness and weapon changes** are detected automatically through Cadence Link. Cadence also watches for a weapon-swap cooldown starting in combat. This can detect identical weapon types when Reffect reports the cooldown. Identical swaps outside combat are ignored. Recoil is inferred from the sequence and the display timeout.
- **Crystal target ready** displays a dim crystal while a living target is within auto-attack range outside combat. Adjust visibility, color, height and opacity (45% by default) independently. Friendly targets can also qualify.
- **Hide on mounts** reads GW2 MumbleLink through Nexus. RealTime API is a fallback if MumbleLink is unavailable.
- **Alternative tracking** uses RealTime API or ArcDPS. Cast and strike coverage varies by skill. These modes support manual chains with one to five IDs.

## Troubleshooting

If the crystal is missing, enable **Enable Cadence** and try **Test loop**, then return to **Live**. Confirm Reffect and Cadence Link are enabled. If needed, choose **Settings → Repair Cadence Link** and reload Reffect. Repair backs up the old pack. For bug reports, include your profession, weapon, game mode, Cadence version and connection status. Omit account details and unrelated logs.

To uninstall, close the game, remove `addons\Cadence.dll` and disable or remove `addons\reffect\packs\Cadence Link.json`. Your settings remain in `addons\Cadence`.

## Build from source

Use a Windows x64 machine with the Visual Studio C++ desktop tools and Windows SDK, Node.js and Microsoft Edge. The build runs MakeCursors.js to render both embedded cursor resources from Cadence-AutoAttack.html and Cadence-Steel-Flame.html. Players do not need these build tools. Extract or clone the repository outside the game directory. In an **x64 Native Tools Command Prompt**, run the build script.

```bat
cd source
build.cmd
```

The script builds `Cadence.dll` and runs the mock Nexus and feature tests. Copy only the DLL to the game's addons folder. The Reffect pack is also included at the repository root. If you edit `stages.inc` or the pack generator, run `pwsh -File MakeLink.ps1` in the source directory before rebuilding. Keep the generated JSON and `Pack.inc` together. The two toolbar textures are embedded in `Icons.inc`. Regenerate them on Windows with `pwsh -File MakeIcons.ps1` if you change the glyph design.

## Credits

Cursor recognition uses shape and color measurements from [the archived GW2 cursor references by Archomeda](https://github.com/Archomeda/gw2-yolomouse-cursors/tree/master/originals). The stage ID mapping is based on [Tempo by stormalize](https://github.com/stormalize/tempo). Cadence also uses Nexus, Reffect, and Dear ImGui. Third-party license notices are included in the release archive.

Cadence is an independent community addon. It does not automate inputs. It is not affiliated with or endorsed by ArenaNet.
