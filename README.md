[English](README.md) | [Русский](README.ru.md)

# OpenChaos (Basov Works Fork)

<div align="center">
  <img src="./docs/assets/header_en.png" alt="Basov Works: Urban Chaos">
</div>

> I'm **@!!ex**, 20 years in game development. Right now I restore and modernize classic games. This is one of those projects.
>
> Follow the work, contribute, or support the project: [YouTube](https://www.youtube.com/@basovav) · [Boosty](https://boosty.to/gamesdev) · [All projects on GitHub](https://github.com/GamesDevProjects)

Unofficial modernization of Urban Chaos (1999, Mucky Foot Productions), forked from [UltimaBeaR/OpenChaos](https://github.com/UltimaBeaR/OpenChaos) (v1.0.2 base) on top of the [original MIT source release](https://github.com/dizzy2003/MuckyFoot-UrbanChaos).

Prebuilt binaries are provided for **Windows x64**; macOS (Apple Silicon) and Linux (Steam Deck) can be built from source.

## How to play

1. Get a legal, unmodified original English copy of Urban Chaos (Steam, GOG, or a retail English disc / disc image). Game assets are not included. An unmodified original English retail base is required so modernized menus, achievements, and non-destructive localization mods render properly (translations and voice-overs are added cleanly on top as localization mods or imported via the launcher's voice-over importer).
2. Download the latest `OpenChaos-v<version>-windows-x64.zip` from [Releases](https://github.com/GamesDevProjects/OpenChaos/releases/latest).
3. The archive uses a **flat root layout** (no top-level wrapper folder, compatible with in-launcher auto-updates). Extract **all contents** (`fallen.exe`, `OpenChaos.exe`, `OpenChaos-readme.txt`, `bw_launcher/`, `mission/`, and `localizations/`) directly into either:
   - your existing clean English Urban Chaos game folder, replacing the original `fallen.exe` (back it up first if you want to keep the 1999 executable), or
   - any empty folder of your choice, then run `fallen.exe` so the Setup Wizard can copy or extract clean English assets from Steam, GOG, or a retail CD.
4. Launch via Steam, GOG, or `fallen.exe` to open **BWLauncher** (auto-updates, Setup Wizard, Localizations Text+Voice manager, Achievements browser, `EN | RU` switcher, Additional Materials), or run `OpenChaos.exe` directly for immediate launch with no launcher.

Useful command-line flags:

```text
OpenChaos.exe --windowed --width 1280 --height 720
OpenChaos.exe --extra-mission hidden_missions:jung3
```

## What this fork adds and fixes

Everything from upstream OpenChaos 1.0.2 is included (64-bit OpenGL renderer, unlocked framerate, any resolution, modern controls, Xbox and DualSense support, audio/video modernization), plus our additions and fixes on branch `gamesdev/build`:

- **Open-Source BWLauncher (`fallen.exe`):** replaces the old duplicate `fallen.exe` copy on Windows with our lightweight, open-source [BWLauncher](https://github.com/GamesDevProjects/bw-launcher) (MIT), while `OpenChaos.exe` remains available for direct launch with no launcher. Includes:
  - **`EN | RU` Language Switcher:** automatically follows your active text localization (or OS locale) and lets you switch the launcher UI between English and Russian at any time.
  - **Verified Auto-Updates:** checks GitHub Releases, verifies SHA-256 checksums, and applies flat-root updates in-place with automatic rollback (preserving `config.ini`).
  - **Clean-Room Setup Wizard:** boots straight to the Hub when dropped into a valid clean English folder, or auto-detects Steam, GOG, and 1999 InstallShield retail CDs (`DATA1.CAB` + `data1.hdr`) from an empty folder while skipping legacy `.exe`, `.dll`, and disc copy-protection files.
  - **Localizations Hub Menu (`Localizations`):** native split **Text** and **Voice** selection (for example, Russian text with original English voice, or any combination of installed mods written cleanly to `OpenChaos.config.json` without copying or modifying source mods), plus an **Import Voice...** wizard to extract spoken audio (`talk2/`, `data/sfx/1622/`, `bink/`) from another disc or folder into a standalone voice-only mod.
  - **Achievements Hub Menu (`Achievements`):** browse all 41 achievements directly from the launcher with live unlock counter, **All / Missions / General / Unlocked** tabs, progress bars, 64x64 Field Manual / PS Magazine icons, and automatic text localization from your active text mod.
  - **Additional Materials:** quick Hub links to Interactive Mission Maps, OpenChaos Block Editor, Darcis Shield, and (on Russian Windows or Russian UI) the clean Russian Localization & Voice-Over release.

- **Unified In-Game Settings Menu, Configurable FOV & About:** a 5-tab **Settings** screen (**Video**, **Graphics**, **Controls**, **Audio**, **Game**) accessible from both the **Main Menu** (`Options`) and the **Pause Menu** (`Settings`). Supports live tuning with instant preview for **Field of View** (`0.75x`–`1.40x`), optional **Ultrawide** aspect unlock (removes the 18:9 pillarbox cap), **FPS Limit** (`30`–`300` or Unlimited), Render Scale, VSync, FXAA, CRT effect, 11 Graphics detail toggles, **Control Scheme** (`Modern` / `Classic`), **Key Bindings...**, Mouse/Gamepad sensitivity, Y-invert and stick deadzones, live Audio volumes (SFX, Ambient, Music), and a **Game -> About...** screen (version info plus clickable project and upstream/original source links), plus a safe **Apply & Restart** staging flow in the Main Menu for **Display Modes** (`Borderless` / Windows-only `Borderless (Live)` for OS screenshots & live capture / `Fullscreen` / `Windowed`), independent **Resolution** selection (hardware modes in Fullscreen, hardware modes + presets in Windowed), and Language. *(Tip for Windows 11 + NVIDIA users: choose **Borderless (Live)** for instant OS PrintScreen / Snipping Tool / Discord capture without driver changes, or keep clean **Borderless** and set **Vulkan/OpenGL present method → Prefer layered on DXGI Swapchain** in NVIDIA Control Panel.)* Settings are stored in `%APPDATA%\OpenChaos\OpenChaos.config.json` on Windows (`~/Library/Application Support/OpenChaos/OpenChaos.config.json` on macOS, `~/.local/share/OpenChaos/OpenChaos.config.json` on Linux). Details: [docs/topics/settings_menu.md](docs/topics/settings_menu.md).

  <div align="center">
    <img src="./docs/screenshots/settings_menu.jpg" alt="OpenChaos Unified In-Game Settings Menu" width="680">
  </div>

- **Key Rebinding & Authentic Classic 1999 Controls:** full live keyboard & mouse rebinding in `Settings -> Controls -> Key Bindings` (3-column layout with read-only Xbox/PlayStation button icons and action footer hints, replacing the removed Pause Menu `Help` screen). Supports **24 Modern KBM actions** (18 On-Foot + 6 independent In-Vehicle actions with decoupled vehicle steering, keyboard keys including ISO `<>|`, and Mouse 1–5 including **Mouse 4 / Mouse 5**), context-scoped conflict swapping, and per-scheme `Reset to Defaults`. Switching **Control Scheme** to **Classic** enables **100% authentic 1999 PC controls** with **16 rebindable keyboard keys** (including `F5`/`F6`/`F7` camera presets alongside `End`/`Del`/`PgDn`), tank movement, auto-follow camera, unified `Action` (use/sprint/crouch), 1st-person arrow look, body-cone melee targeting, `Enter` inventory cycle, digital steering, and the original combined brake-to-reverse pedal — while gamepads hot-switch seamlessly to modern analog controls at any time. Details: [docs/topics/controls_and_keybinds.md](docs/topics/controls_and_keybinds.md).

- **In-Game Achievements System:** 41 curated, non-filler achievements highlighting non-obvious gameplay mechanics (**General**, including Bench Sit and Flying Kick) and genuine campaign secrets, Easter eggs, and alternate branches (**Missions**), designed as a hint-driven exploration guide rather than a checklist. Accessible from both the **Main Menu** and the **Pause Menu** (which opens on **Current Mission** by default), featuring custom UCPD Field Manual / PS Magazine icons, bottom-right unlock toasts with a custom chime, quicksave support, cheat protection, full localization mod support, and a Steamworks-ready backend abstraction.

  <div align="center">
    <img src="./docs/screenshots/achievements_menu.jpg" alt="OpenChaos In-Game Achievements Menu" width="680">
  </div>

- **Extra Missions and Custom Campaign Packs:** a new **Extra Mission** selector in the main menu, bundled with all 63 cut, demo, and prototype `.ucm` levels from the retail game data (`mission/hidden_missions/pack.json`) plus the custom **Counter-Strike** campaign pack (`mission/counter_strike/`, featuring `CS Assault (CT)` with 5 weapon tiers and hostage rescue). Custom campaigns can be created in **two ways** without touching any vanilla files:
  1. **`pack.json` manifest** (`mission/<pack_id>/pack.json`): a simple JSON list of missions with `parent`-based progression, isolated saves and quick saves, automatic texture clump fallback, and an optional `"show_metadata": true` flag when live `.ucm` inspection is useful (used by `hidden_missions`; off by default so story campaigns show clean briefings).
  2. **Native `.sty` storyboard campaigns (Urban Chaos / Darcis Shield format):** drop a standard mod tree (`data/urban.sty` or any `*.sty`, `levels/*.ucm`, `data/*.iam` + `.map`, `data/Lighting/*.lgt`, custom texture worlds `server/textures/world22..255/` with `sky.tga` and `soundfx.ini`, `server/prims/`, `talk2/*.wav`) straight into `mission/<pack_id>/` — no `pack.json` required (or pair with `pack.json` via `"storyboard": "data/urban.sty"` for custom title/description/overrides). Storyboard campaigns automatically play on the native Union City overworld district map with clean briefings and isolated per-pack saves.
  Guide: [docs/topics/extra_missions.md](docs/topics/extra_missions.md).
- **In-Mission Quick Save and Load:** save and load inside any mission from the pause menu, with separate slots per level and per campaign pack. Details: [docs/topics/in_mission_saves.md](docs/topics/in_mission_saves.md).
- **Localization Mod Support:** switch translations directly in `Options -> Game -> Language` (with instant `Apply & Restart`) or choose **Text** and **Voice** independently in `fallen.exe` (`Localizations`) without replacing any original files, with custom font and voice/video overlay support. How to make a localization mod: [docs/topics/localization_mods.md](docs/topics/localization_mods.md).
- **Restored Campaign Cutscenes and Dialogues:** fixed broken and cut-off campaign scenes that never played properly even in retail (`police1` witness argument and Deeks opener, `police2` rooftop ending and park lines, `police4` basketball argument and post-argument fight, `factory1` intro and fleeing cop, `mission2` 99% crime fail line, `Gangorder2` rat surrender and ending dialogue), plus a fix for waiting conversations cutting off playing voice lines (`police3`).
- **Vanilla 1999 Melee Combat Restored:** reverted upstream OpenChaos's probabilistic combo hit chances (`combo_gate`), grapple throw RNG, melee/arrest/block cooldowns, 1-second block hold cap, and attack-step lock back to original retail 1999 behavior (`COMBO_ACCURACY = 300` ms, verified against retail GOG `fallen.exe`). Keeps upstream's `KICK_COMBO3` loop bugfix, camera-relative targeting, forgiving front grapples and downed stomps, combat camera, and gamepad haptics.
- **Visual and UI Fixes:** restored street pedestrian model variety, camera-facing falling snowflakes, and text overflow fixes.

## Related projects and community

- **Casual Mission Editor (OpenChaos Block Editor):** [GamesDevProjects/OpenChaos-BlockEditor](https://github.com/GamesDevProjects/OpenChaos-BlockEditor) — our lightweight, intentionally limited casual 3D editor for quickly putting together simple custom missions and `pack.json` campaigns
- **Full Modding Suite (Darcis Shield):** [SirSwish/Darcis-Shield](https://github.com/SirSwish/Darcis-Shield) — full-featured Urban Chaos editor suite (Storyboard `.sty`, Map `.iam`/`.map`, Mission `.ucm`, Light `.lgt`, Style `World0..255`, PRM `.prm`). Much more powerful than our block editor, though noticeably more complex to learn; campaigns built with it drop straight into `mission/<pack_id>/`
- **Interactive Mission Maps (all 33 campaign missions):** [get-aide.org/public/urban-chaos-maps](https://get-aide.org/public/urban-chaos-maps/) (characters, dialogue lines, weapons, vehicles, hidden badges, and briefings)
- **Russian Localization Mod (full translation + 1500+ voiced lines):** [GamesDevProjects/UrbanChaos-Russian](https://github.com/GamesDevProjects/UrbanChaos-Russian)
- **YouTube:** [youtube.com/@basovav](https://www.youtube.com/@basovav)
- **Boosty:** [boosty.to/gamesdev](https://boosty.to/gamesdev) (all code and game builds are free for everyone; no paid early access)

## Reference documentation

- **Gameplay changes:** [GAMEPLAY_CHANGES.md](GAMEPLAY_CHANGES.md)
- **Technical changes:** [TECHNICAL_CHANGES.md](TECHNICAL_CHANGES.md)
- **Controls, key rebinding & Classic 1999 mode:** [docs/topics/controls_and_keybinds.md](docs/topics/controls_and_keybinds.md)
- **Config file keys and location:** [CONFIG_REFERENCE.md](CONFIG_REFERENCE.md)
- **Compile-time feature flags:** [FEATURE_FLAGS.md](FEATURE_FLAGS.md)

## Mods and compatibility

- **Asset mods:** mods for the original game that only change game data should work.
- **Executable / DLL mods:** mods that patch `fallen.exe` or inject `.dll` files do not apply, because OpenChaos runs its own executable. Removing leftover mod `.dll` files from the game folder is recommended.
- **Localizations:** use the non-destructive localization mod system (`localizations/`) or pick Text and Voice independently in `fallen.exe` (`Localizations`) on top of an unmodified English retail base. Standard retail `language=` selections in `config.ini` remain supported alongside localization mods.

## Bugs and development

Report bugs for this fork on [GitHub Issues](https://github.com/GamesDevProjects/OpenChaos/issues).

### Branches

- `gamesdev/build` (default): main integration branch of this fork and source of releases.
- `main`: clean mirror of `UltimaBeaR/OpenChaos` (`upstream/main`).

### Build from source

- **New game (Windows, macOS, Linux):** [`new_game/SETUP.md`](new_game/SETUP.md)
- **Original 1999 reference source:** [`original_game/SETUP.md`](original_game/SETUP.md)

### Repository layout

```text
new_game/                 modernized game engine and gameplay code
original_game/            original 1999 source code (read-only reference)
libDualsense/             standalone DualSense support library
bw_launcher/              open-source BWLauncher binary, Lua manifest, catalog, and backdrop (Windows)
docs/topics/              technical guides (extra missions, saves, localization, formats)
release/                  release packaging assets and scripts
make/                     Makefile build helpers
tools/                    development utilities
legal/                    rights history and attribution
```

## Legal

> **Urban Chaos** is a trademark of [My Little Planet Ltd](https://store.steampowered.com/app/243060/Urban_Chaos/).
> Original game (c) 1999 Mucky Foot Productions Ltd.

This is an unofficial, non-commercial fan project. No ownership is claimed over the Urban Chaos IP, trademark, or original game assets.

- **Source code:** [MIT license](LICENSE) (based on the [original release](https://github.com/dizzy2003/MuckyFoot-UrbanChaos) by Mike Diskett), code only.
- **Game assets:** property of the rights holder, not included. Bring your own [legal copy](https://store.steampowered.com/app/243060/Urban_Chaos/).

See [`legal/`](legal/) for full rights history and details.

## Credits

This fork builds on the work of:

| Project / Author | Contribution |
|---|---|
| **UltimaBeaR** ([UltimaBeaR/OpenChaos](https://github.com/UltimaBeaR/OpenChaos)) | OpenChaos modernization base (64-bit OpenGL, SDL3, OpenAL, FFmpeg, unlocked FPS, modern controls, DualSense, macOS/Linux ports) |
| **Mike Diskett** ([dizzy2003/MuckyFoot-UrbanChaos](https://github.com/dizzy2003/MuckyFoot-UrbanChaos)) | Original Urban Chaos source code, MIT release (2017) |
| **Kai Stüdemann** ([kstuedem/MuckyFoot-UrbanChaos](https://github.com/kstuedem/MuckyFoot-UrbanChaos)) | VS2017 support, SDL2/OpenAL audio, removed legacy D3D/DirectSound/DirectPlay, rendering fixes, inline assembly removal |
| **Jordan Davidson** ([jordandavidson/MuckyFoot-UrbanChaos](https://github.com/jordandavidson/MuckyFoot-UrbanChaos)) | vcpkg integration, VS2019 support |
| **PieroZ** ([PieroZ/MuckyFoot-UrbanChaos](https://github.com/PieroZ/MuckyFoot-UrbanChaos)) | Rendering fixes, editor work, mods, utilities |
