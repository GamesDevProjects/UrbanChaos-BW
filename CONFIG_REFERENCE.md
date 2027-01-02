# Config Reference — OpenChaos

OpenChaos stores its settings in its own JSON config file, `OpenChaos.config.json` (replacing the original game's `config.ini`, except for the language option, which still stays in `config.ini`). This document describes where it lives and what every key does.

Everything adjustable in the **in-game options menu** is written to this file. The file also exposes a number of **extra settings that are not available in the in-game UI** — to change those, edit the JSON directly.

---

## Where it's stored

The config lives in your OS per-user data folder:

- **Windows:** `%APPDATA%\OpenChaos\OpenChaos.config.json` (e.g. `C:\Users\<you>\AppData\Roaming\OpenChaos\OpenChaos.config.json`)
- **macOS:** `~/Library/Application Support/OpenChaos/OpenChaos.config.json`
- **Linux:** `~/.local/share/OpenChaos/OpenChaos.config.json`

The same folder also holds your saves. The game folder itself is treated as read-only.

---

## How it works

- The file is plain JSON, grouped into sections (`audio`, `video`, `game`, …), pretty-printed.
- On first run (or if the file is missing/corrupt) it is written from built-in defaults.
- If a key is missing, the game falls back to its default for that run (it won't necessarily re-add it).
- Values are clamped to a valid range — out-of-range hand-edits are trimmed, not rejected. A value of the wrong type is reset to its default.
- Section names are case-insensitive; keys are case-sensitive.
- Edit the file while the game is **closed** — the game may overwrite it on exit.

**What's in the in-game menu vs config-only:**

- In the menu: the three **audio** volumes (Sound menu), **`scanner_follows`** (Options menu) and, in a build with localization mods, **`localization.mod`** (Options menu).
- Written automatically by the game (not menu toggles, but remembered): `windowed_width`, `windowed_height`, `windowed_maximized`.
- Everything else is **config-file-only** — hand-edit the JSON to change it.

---

## audio

Volumes are a fraction from `0.0` (silent) to `1.0` (full).

| Key | Type | Default | What it does | In menu? |
|-----|------|---------|--------------|----------|
| `ambient_volume` | float (0–1) | `1.0` | Ambient / world sound level. | Yes |
| `music_volume` | float (0–1) | `1.0` | Music level. | Yes |
| `fx_volume` | float (0–1) | `1.0` | Sound-effects level (also controls cutscene/movie volume). | Yes |

## video

Display and rendering settings. All config-file-only unless noted.

### Display

| Key | Type | Default | What it does |
|-----|------|---------|--------------|
| `fullscreen` | bool | `true` | Fullscreen vs windowed mode. |
| `windowed_width` | int | `640` | Window width in pixels (windowed mode). Updated automatically when you resize the window. |
| `windowed_height` | int | `480` | Window height in pixels (windowed mode). Updated automatically when you resize the window. |
| `windowed_maximized` | bool | `false` | Start maximized in windowed mode. Updated automatically when you maximize/restore. |
| `vsync` | bool | `true` | Vertical sync (caps tearing to the display refresh). |
| `fps_cap` | int | `300` | Maximum render FPS. `0` (or less) = **unlimited**; values below `30` are raised to `30`. |
| `render_scale` | float (0.25–1.0) | `1.0` | Internal render resolution scale. `1.0` = native; lower values render smaller and upscale (faster on weak GPUs). |
| `antialiasing` | bool | `true` | Post-process anti-aliasing. |
| `crt_effect` | bool | `false` | CRT-style scanline post-process filter. |

### Detail toggles

Each turns a piece of visual detail on/off. All are `bool`, default `true`.

| Key | What it does |
|-----|--------------|
| `detail_shadows` | Character / object shadows. |
| `detail_puddles` | Wet-ground puddle reflections. |
| `detail_dirt` | Ground dirt / grime layer. |
| `detail_mist` | Atmospheric mist / fog. |
| `detail_rain` | Rain particles. |
| `detail_skyline` | Distant skyline rendering. |
| `detail_crinkles` | Terrain surface "crinkle" detail. |
| `detail_stars` | Night-sky stars. |
| `detail_moon_reflection` | Moon reflection on water. |
| `detail_people_reflection` | Pedestrian / character reflections. |
| `detail_filter` | Bilinear texture filtering. |
| `detail_perspective` | Perspective-correct texture mapping. |

## game

| Key | Type | Default | What it does | In menu? |
|-----|------|---------|--------------|----------|
| `scanner_follows` | bool | `false` | Radar orientation: `true` = radar rotates with the character's facing; `false` = rotates with the camera. | Yes |

## movie

| Key | Type | Default | What it does |
|-----|------|---------|--------------|
| `play_movie` | bool | `true` | Whether intro / cutscene videos play. |

## mouse

Mouse camera-look settings.

| Key | Type | Default | What it does |
|-----|------|---------|--------------|
| `camera_orbit_sensitivity` | float (0–1) | `0.4` | Mouse camera-rotation speed (low = slow, high = fast). |
| `camera_orbit_invert_y` | bool | `false` | Invert vertical mouse-look. |

## gamepad

Gamepad stick, haptic, and prompt icon settings. All keys are adjustable live in **Settings → Controls**.

| Key | Type | Default | What it does | In menu? |
|-----|------|---------|--------------|----------|
| `gameplay_stick_deadzone` | float (0–1) | `0.25` | Movement / aim stick deadzone, as a fraction of full deflection. | Yes (Settings → Controls) |
| `menu_stick_deadzone` | float (0–1) | `0.25` | Menu-navigation stick threshold (stops controller drift from auto-scrolling menus). | Yes (Settings → Controls) |
| `camera_orbit_sensitivity` | float (0–1) | `0.4` | Gamepad camera-rotation speed. | Yes (Settings → Controls) |
| `camera_orbit_invert_y` | bool | `false` | Invert vertical gamepad-look. | Yes (Settings → Controls) |
| `vibration` | bool | `true` | Enable or disable controller vibration for impacts, explosions, and weapon haptics (Xbox and DualSense). | Yes (Settings → Controls) |
| `adaptive_triggers` | bool | `true` | Enable or disable DualSense adaptive trigger resistance, click, and recoil effects for weapons (vehicle triggers stay free). Falls back to plain analog thresholds when `false`. | Yes (Settings → Controls) |
| `swap_sticks` | bool | `false` | Swap Left and Right analog sticks for movement, driving, camera orbit, and aiming. | Yes (Settings → Controls) |
| `icon_style` | string | `"auto"` | Controller glyph style shown in UI prompts: `"auto"` (detect DualSense vs Xbox), `"xbox"`, or `"ps"`. | Yes (Settings → Controls) |

## keybinds_gamepad

Modern gamepad button bindings for 18 gameplay actions (14 On-Foot `foot_*` + 4 In-Vehicle `car_*`), editable live in **Settings → Controls → Gamepad Bindings...**. Each value is a canonical `GBTN_*` button token (`GBTN_SOUTH`, `GBTN_EAST`, `GBTN_WEST`, `GBTN_NORTH`, `GBTN_L1`, `GBTN_R1`, `GBTN_L2`, `GBTN_R2`, `GBTN_L3`, `GBTN_R3`, `GBTN_DPAD_UP`, `GBTN_DPAD_DOWN`, `GBTN_DPAD_LEFT`, `GBTN_DPAD_RIGHT`; aliases `GBTN_L2_DIGITAL` / `GBTN_R2_DIGITAL` are also accepted) or `"NONE"` (unbound). Reserved buttons (`GBTN_SELECT`, `GBTN_GUIDE`, `GBTN_START`) and unknown tokens fall back to their defaults with a warning in `stderr`. See [docs/topics/controls_and_keybinds.md](docs/topics/controls_and_keybinds.md) for the full 18-action table.

## gamepad_weapon_groups

Five customizable gamepad weapon groups (`group_1` through `group_5`), editable live in **Settings → Controls → Gamepad Bindings... → Edit Weapon Groups...**. Each key is a JSON array of canonical item tokens from `"fists"`, `"pistol"`, `"m16"`, `"shotgun"`, `"grenade"`, `"bat"`, `"knife"`, `"explosives"`, and `"wire_cutter"` (cycled in that canonical order):

| Key | Default | Default gamepad button |
|-----|---------|------------------------|
| `group_1` | `["fists", "bat", "knife"]` | `B` / `Circle` (`GBTN_EAST`) |
| `group_2` | `["pistol"]` | `D-Pad Up` (`GBTN_DPAD_UP`) |
| `group_3` | `["m16"]` | `D-Pad Left` (`GBTN_DPAD_LEFT`) |
| `group_4` | `["shotgun"]` | `D-Pad Right` (`GBTN_DPAD_RIGHT`) |
| `group_5` | `["grenade", "explosives", "wire_cutter"]` | `D-Pad Down` (`GBTN_DPAD_DOWN`) |

An intentionally empty array (`[]`) disables that group; unknown tokens log a warning to `stderr` and are ignored. See [docs/topics/controls_and_keybinds.md](docs/topics/controls_and_keybinds.md) for cycling and 0-ammo skip behavior.

## textures

Controls texture source priority. Levels normally ship a bundled `.txc` texture *clump*; these flags decide whether a loose `.tga` file of the same page sitting on disk is allowed to **override** what's in the clump. They only matter while a clump is open — if a level has no clump, loose files are used regardless.

| Key | Type | Default | What it does |
|-----|------|---------|--------------|
| `tga_overrides_clump_for_levels` | bool | `true` | Let loose `.tga` files override the clump for **level content** (world / character / prop textures). |
| `tga_overrides_clump_for_engine_assets` | bool | `false` | Let loose `.tga` files override the clump for **engine assets** (fonts, effects, fog, etc.). |

## localization

The localization mod(s) the game runs with. These keys are only read in a build with the compile-time feature flag `ext_localization_mods` on (see [FEATURE_FLAGS.md](FEATURE_FLAGS.md)); otherwise they have no effect. How mods work: [docs/topics/localization_mods.md](docs/topics/localization_mods.md).

| Key | Type | Default | What it does | In menu? |
|-----|------|---------|--------------|----------|
| `mod` | string | `""` | Unified folder name of the localization mod (used for both text and voice unless overridden by `text_mod` / `voice_mod`), under `localizations/` in the user data folder or the install folder. Empty or absent means English. A name that doesn't exist also means English, with one line in `stderr`. Applies after a restart. | Yes (Settings → Game → Language) |
| `text_mod` | string | *(inherits `mod`)* | Optional override for text tables (`strings.tsv`) and fonts (`font2d` / `menufont`). When absent, falls back to `localization.mod`. An explicit `""` selects English text even if `mod` is non-empty. Applies after a restart. | Config / Launcher (`Custom` in menu) |
| `voice_mod` | string | *(inherits `mod`)* | Optional override for the `voice/` audio and video overlay. When absent, falls back to `localization.mod`. An explicit `""` selects English voice even if `mod` is non-empty. Applies after a restart. | Config / Launcher (`Custom` in menu) |

When `text_mod` and `voice_mod` resolve to different sources (for example English text + a voiced mod, or two different mods), `Settings → Game → Language` displays `Custom` as the active unchanged row; leaving it on `Custom` preserves the split untouched, while choosing `English` or any mod and confirming **Apply & Restart** writes `localization.mod` and removes `localization.text_mod` and `localization.voice_mod`.

---

## Language

The retail language (which `lang_*.txt` file the game loads) is **not** part of this file — it is still read from the original game's `config.ini`, as in the retail game. A localization mod is a separate thing: see the `localization` section above.
