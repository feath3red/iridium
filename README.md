<p align="center">
  <img src="logo.png" width="128" alt="Iridium Menu logo">
</p>

<h1 align="center">Iridium Menu</h1>

<p align="center">
  Liquid Glass &amp; Fluent Design MegaHack/Eclipse-style mod menu for Geometry Dash 2.2091
</p>

<p align="center">
  <a href="../../actions/workflows/build.yml"><img alt="Build" src="https://github.com/feath3red/iridium/actions/workflows/build.yml/badge.svg"></a>
  <img alt="Geometry Dash" src="https://img.shields.io/badge/Geometry%20Dash-2.2091-4cc2ff">
  <img alt="Geode" src="https://img.shields.io/badge/Geode-v6.1.0-7d5cff">
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Android-0b0d12">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599c">
</p>

---

## Features

The whole UI is drawn natively with Cocos2d-x (no ImGui). It uses an anti-aliased vector renderer for the glass panels, so it stays sharp on both PC and phones.

**Layout**
- **PC (default): MegaHack-style columns.** Each of the 9 categories is its own draggable, collapsible Liquid Glass column, with compact rows and descriptions on hover. A floating toolbar holds the logo, search, status and close button, and settings open in a draggable floating window. Positions are remembered. You can switch to the two-pane window in *Interface → Menu Layout & Size*.
- **Android: two-pane window** (below).
- **Size:** *Menu scale* (0.6x-1.6x), column width/height, and the two-pane window width/height are all adjustable.
- Left **category rail** (Global, Level, Bypass, Player, Bot, Creator, Labels, Shortcuts, Interface) with a Fluent pill highlight and a glowing 3px accent bar that slides with `CCEaseBackOut`.
- Right **two-column module grid**. Each row has a Fluent checkbox, the module name, an `(i)` tooltip and a gear button that opens the settings sheet (sliders with numeric input, switches, segmented choices, color pickers, key binds).
- **Header**: cube logo, title, `v1.0.0 • 2.2091` badge, live **search** across all 9 tabs, **status pill** (green Legit / yellow Cosmetic / red Modified) and a close button.
- **Themes**: Liquid Obsidian (default), Frosted Light Glass, Fluent Sapphire, or a custom accent with adjustable glass opacity.

**Activation**
- **Windows:** `Tab` by default, rebindable to any key (Right Shift, Insert, F1...).
- **Android:** a draggable **floating black glass button** (smoked `#0B0D12` glass, 1.5px luminous rim, cube logo). It snaps to edges, remembers its position, can be resized or locked, and auto-hides during runs. It can also be enabled on PC.

| Category | Modules |
|---|---|
| Global | Speedhack (0.05-10x, presets, audio pitch sync, classic/smooth), Safe Mode, Auto Safe Mode, FPS Bypass, Practice Music Sync, Instant Respawn (0-2000 ms), Auto Practice Checkpoints, Smart Checkpoint Fix |
| Player | Noclip (accuracy, hit flash, hit limit, ignore world), Jump Hack, AutoClicker (1-60 CPS, toggle/hold, P1/P2), Frame Stepper (240 Hz ticks, hold-step), No Spikes, No Solids, Freeze Player, Force Gamemode & Size (all 8 modes + mini), Hide Player, Ball Rotation Fix |
| Level | Show Hitboxes (on death, trail, fill, thickness, practice/editor), Show Trajectory (hold + release paths, all gamemodes), Layout Mode, Always/No Trail, Custom Wave Trail (solid, size, static/rainbow/gradient), Force/No Ghost Trail, No Pulse, Custom Wave Pulse, No Death Effect, No Respawn Flash, No Particles, No Shaders, No Glow, No Mirror Portal, No Hide Trigger, No Robot Fire, No Spider Dash, Hide/Custom Attempt Label, Transparent Pause, Mute on Death |
| Bot | 240 tps `.iridium` recorder/player, dual & platformer inputs, checkpoint truncate & append, Macro Manager (save/load/delete, inputs + duration), auto-load on level enter, frame-perfect delta alignment |
| Bypass | Icon Unlocker, Main Levels & Tower Unlocker, Copy Hack, Verify Unlocker, Character Limit & Filter Unlocker, Music Unlocker |
| Creator | Object Limit Unlocker, Infinite Editor Zoom, Slider Limit Unlocker, Free Scroll, Grid Snap, Keep Editor UI in playtest |
| Labels | Draggable glass HUD pills: FPS/TPS, CPS + clicks + peak, Noclip accuracy & hits, current/best %, clock + session time, level/song/object info, status dot |
| Shortcuts | Rebindable keys for menu, noclip, speedhack, hitboxes, frame step, save/load checkpoint, HUD, plus on-screen quick actions for Android |
| Interface | Profile manager (save/load/rename/duplicate/reset + Legit/Showcase/Bot-TAS/Mobile presets), theme & glass, floating button, toasts |

## Installation

1. Install [Geode](https://geode-sdk.org) for Geometry Dash **2.2091** (Geode **v6.1.0** or newer).
2. Download **`iridium.menu.geode`** from the latest [Actions run](../../actions/workflows/build.yml) (open the run and look under *Artifacts*). Unzip the downloaded artifact archive to get the `.geode` file.
3. Install it:
   - **Windows:** copy `iridium.menu.geode` into `Geometry Dash/geode/mods/`, or use *Geode → Mods → Install from file*.
   - **Android:** copy it to your phone, then open Geometry Dash → Geode → *Install from file*. You can also put it in the Geode mods folder (`Android/media/com.geode.launcher/game/geode/mods/`).
4. Restart the game. Press **Tab** on PC or tap the floating cube on Android.

The same `.geode` file contains both the Windows and Android binaries.

## Building locally

Requirements: [Geode CLI](https://docs.geode-sdk.org/getting-started/geode-cli) **v4+**, the Geode SDK **v6.1.0** (`geode sdk install`, then `geode sdk install-binaries`), CMake 3.21+, and Visual Studio 2022+ (Windows) or the Android NDK.

```bash
geode build
```

To target Android from any OS:

```bash
geode build -p android64
```

Output: `build/feath3red.iridium.geode`, which is the same package that CI renames to `iridium.menu.geode`.

## Project layout

```
src/
  core/    options (persistent), module registry, profiles, runtime state
  ui/      vector renderer, themes, widgets, menu window, floating button, toasts
  hacks/   trajectory predictor, shared hack helpers
  hooks/   PlayLayer, GJBaseGameLayer, PlayerObject, scheduler, bypass, creator, visual
  bot/     .iridium recorder / player + macro manager
  hud/     draggable HUD labels + quick actions
resources/ cube sprites used by the menu and floating button
```

Settings are stored through `Mod::get()->setSavedValue`. Profiles go to `<save dir>/profiles/*.json` and macros to `<save dir>/macros/*.iridium`.

## Safe Mode

**Auto Safe Mode** is on by default. While any gameplay-changing module is active (noclip, speedhack, bot playback, and so on), the level runs in test mode, so no progress, stars or completions are saved. The status pill turns red to show this.
