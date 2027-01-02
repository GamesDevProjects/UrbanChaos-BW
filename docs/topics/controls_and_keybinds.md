# Controls, Key Rebinding & Classic 1999 Mode

Documented: 2026-12-22
Updated: 2027-01-02

Unified Keyboard & Mouse (KBM) rebinding, **Modern Gamepad rebinding (18 actions) & 5 customizable weapon groups**, live gamepad toggles (`Vibration`, `Adaptive Triggers`, `Swap Sticks`, `Gamepad Icons`), a 100% authentic **Classic 1999 PC** control scheme, a 3-column **Settings → Controls → Key Bindings** screen with live-synced Xbox/PlayStation gamepad icons, removal of the legacy Pause Menu **Help** screen, and the **Settings → Game → About** screen.

Per the fork's cohesive remaster policy, these features ship directly on `gamesdev/build` without a new `ext_*` compile-time feature flag (Settings UI integration stays behind the existing `ext_settings_menu` flag, enabled in Basov Works builds; see [settings_menu.md](settings_menu.md)).

## Overview

- **Modern KBM Rebinding (24 actions):** 18 On-Foot actions + 6 decoupled In-Vehicle actions. Keyboard keys and mouse buttons are interchangeable, including **Mouse 4 / Mouse 5** (`MBTN_X1` / `MBTN_X2`, `INPUT_MBTN_COUNT = 5`) and the **ISO `<>|`** key (`KKEY_NONUSBACKSLASH = 0x56`).
- **Modern Gamepad Rebinding (18 actions) & 5 Custom Weapon Groups:** Full button rebinding in `Settings → Controls → Gamepad Bindings...` across 14 On-Foot actions (8 core + `Next Weapon (All)` + 5 weapon groups) and 4 independent In-Vehicle actions, using all 14 cross-controller buttons plus unbound (`--`), context-scoped conflict swapping, smart analog trigger / DualSense hand routing, and an **Edit Weapon Groups...** sub-view over all 9 drawable items.
- **Core Gamepad Settings:** Four live toggles in `Settings → Controls` — **Gamepad Vibration**, **Adaptive Triggers** (DualSense), **Swap Sticks**, and **Gamepad Icons** (`Auto` / `Xbox` / `PlayStation`).
- **Classic 1999 Controls (16 rebindable keys):** Runtime `Control Scheme: Modern / Classic` toggle in `Settings → Controls`. Restores the retail 1999 PC keyboard-only tank controls, auto-follow camera, unified `Action` button, first-person arrow look, body-cone melee targeting, `Enter` inventory cycle, digital vehicle steering, and combined brake-to-reverse pedal, plus 3 rebindable camera presets (`F5`/`F6`/`F7`).
- **Seamless Gamepad Hot-Switch:** Gamepads (Xbox / DualSense) always run OpenChaos's modern analog controls with the player's customized gamepad bindings and weapon groups regardless of the selected KBM `Control Scheme`. Touching any gamepad input hot-switches immediately without changing Settings.
- **Pause Menu `Help` Removed:** Replaced cleanly by `Settings → Controls → Key Bindings` (with per-action footer hints and a live-synced Xbox/PlayStation `Gamepad` glyph column) and `Gamepad Bindings`. The Pause Menu drops from a maximum of 8 items to 7. Two non-tutorial mechanics previously mentioned only in Help — **Bench Sit** (`"Let the World Wait"`) and **Flying Kick** (`"Airborne Assault"`) — are now spotlighted as gameplay achievements (raising the catalog from 39 to 41).
- **Settings → Game → About:** Shared Main Menu / Pause Menu screen showing `OpenChaos v<version>`, a short project intro, clickable project links (**GitHub**, **Boosty**, **YouTube**), and upstream/original source attribution links opened in the system browser via `SDL_OpenURL()`.

## Modern KBM controls (24 rebindable actions)

Modern gameplay actions accept any non-reserved keyboard key (`KKEY_*`) or mouse button (`MBTN_LEFT`, `MBTN_MIDDLE`, `MBTN_RIGHT`, `MBTN_X1` / `Mouse 4`, `MBTN_X2` / `Mouse 5`). Vehicle controls live in their own conflict context (`KEYBIND_CTX_MODERN_CAR`), completely independent from On-Foot (`KEYBIND_CTX_MODERN_FOOT`) — including **decoupled vehicle steering** (`Steer Left` / `Steer Right`) so players can keep `W`/`S`/`A`/`D` shared across both or bind separate driving keys without conflict.

The **Gamepad (Default)** column below shows default gamepad assignments; in-game, the read-only **Gamepad** glyph column in `Settings → Controls → Key Bindings` updates **dynamically** from your live gamepad bindings, weapon groups (showing the first bound group containing each weapon, or `--`), `Swap Sticks`, and `Gamepad Icons` setting rather than fixed icons.

### On-Foot (`KEYBIND_CTX_MODERN_FOOT`, 18 actions)

| Action | Default KBM | Config key (`keybinds_modern`) | Gamepad (Default Xbox / PS) | Role |
|---|---|---|---|---|
| Move Forward | `W` | `foot_move_forward` | `LS` (vertical) | Run forward (camera-relative) |
| Move Backward | `S` | `foot_move_backward` | `LS` (vertical) | Walk backwards facing forward (ledge drop, bench sit; + Jump for backflip) |
| Move Left | `A` | `foot_move_left` | `LS` (horizontal) | Run left (camera-relative) |
| Move Right | `D` | `foot_move_right` | `LS` (horizontal) | Run right (camera-relative) |
| Jump | `Space` | `foot_jump` | `A` / `Cross` | Jump, grab ledges, or backflip while backing away |
| Sprint | `L-Shift` | `foot_sprint` | `LS` / `L3` | Hold (KBM) or press Sprint (gamepad) while running to sprint |
| Stealth / Crouch | `C` | `foot_stealth` | `Y` / `Triangle` | Hold from standstill to crouch and crawl |
| Use / Interact | `F` | `foot_use` | `X` / `Square` | Enter/exit car, pick up, arrest, search (hold), wall hug, switch fight target |
| Slow Walk / Roll | `L-Ctrl` | `foot_tactical` | `LT` / `L2` | Hold to walk quietly; tap while moving to roll (exits fighting stance) |
| Zoom / Aim | `E` | `foot_aim` | `LB` / `L1` | Hold to zoom in and look or aim with mouse / right stick |
| Punch / Shoot | `LMB` | `foot_punch` | `RT` / `R2` | Punch, grapple, fire weapon, or pull pin & throw grenade |
| Kick | `RMB` | `foot_kick` | `RB` / `R1` | Kick, sliding kick while running, flying kick in mid-air, or stomp |
| Next Weapon | `MMB` | `foot_weapon_next` | `RS` / `R3` | Switch to next carried weapon (Mouse Wheel also scrolls weapons) |
| Pistol | `1` | `foot_weapon_pistol` | `D-Pad Up` *(Group 2)* | Draw Pistol directly |
| M16 | `2` | `foot_weapon_m16` | `D-Pad Left` *(Group 3)* | Draw M16 rifle directly |
| Shotgun | `3` | `foot_weapon_shotgun` | `D-Pad Right` *(Group 4)* | Draw Shotgun directly |
| Grenade | `4` | `foot_weapon_grenade` | `D-Pad Down` *(Group 5)* | Equip Grenade directly |
| Melee / Holster | `Tilde` (`` ` ``) | `foot_weapon_melee` | `B` / `Circle` *(Group 1)* | Holster gun or cycle fists, bat, and knife |

### In-Vehicle (`KEYBIND_CTX_MODERN_CAR`, 6 actions)

| Action | Default KBM | Config key (`keybinds_modern`) | Gamepad (Default Xbox / PS) | Role |
|---|---|---|---|---|
| Accelerate | `W` | `car_accel` | `RT` / `R2` | Drive forward |
| Reverse | `S` | `car_reverse` | `LT` / `L2` | Slow down and reverse |
| Steer Left | `A` | `car_steer_left` | `LS` (horizontal) | Steer vehicle left |
| Steer Right | `D` | `car_steer_right` | `LS` (horizontal) | Steer vehicle right |
| Brake / Handbrake | `Space` | `car_brake` | `LB` / `L1` | Hard brake / handbrake slide turn |
| Siren | `E` | `car_siren` | `Y` / `Triangle` | Toggle emergency siren and beacon on police cars / ambulances |

### Conflict swapping, reserved keys & fixed system bindings

- **Context-scoped swap:** Binding an input already assigned to another action in the **same** conflict context swaps their bindings automatically. Cross-context reuse (e.g. `W` in both On-Foot and In-Vehicle) is allowed with no conflict.
- **Reserved keys:** `KKEY_ESCAPE` (`Esc`) and `KKEY_F1` (`F1`) are permanently reserved and rejected by both the UI capture flow and JSON loader (`KEYBINDS_is_reserved_key()`).
- **Fixed non-gameplay keys:** Menu navigation (`ACT_MENU_*`), cutscenes (`ACT_CINE_*`), developer console (`F9`, `ACT_CONS_*`), and debug/dev shortcuts (`ACT_BANG_*`, `ACT_DEV_PERF_*`, `ACT_MOD_*`) are not rebindable.
- **FONT2D-safe display names:** Because `FONT2D` lacks backtick (`` ` ``), tilde (`~`), and pipe (`|`) glyphs, `KKEY_GRAVE` displays as `Tilde` and `KKEY_NONUSBACKSLASH` displays as `<>`.
- **Reset to Defaults:** Resets only the currently active control scheme (`KEYBINDS_reset_active_scheme()`) and writes immediately to `OpenChaos.config.json`.

## Classic 1999 controls (16 rebindable keys)

Selecting **Control Scheme: Classic** in `Settings → Controls` activates an independent keyboard-only profile (`keybinds_classic`, single conflict context `KEYBIND_CTX_CLASSIC`). Capture mode accepts keyboard keys only and rejects mouse buttons as well as `Esc` / `F1`.

### Classic action catalog

| Action | Default Key | Config key (`keybinds_classic`) | Role |
|---|---|---|---|
| **Classic Controls (1999)** | | | |
| Move Forward | `Up` | `move_forward` | Run forward; accelerate in vehicle; look up in 1st-person |
| Move Backward | `Down` | `move_backward` | Walk backward; brake & reverse in vehicle; duck in fight; look down |
| Turn Left | `Left` | `turn_left` | Turn Darci left; steer left in vehicle; turn left in 1st-person |
| Turn Right | `Right` | `turn_right` | Turn Darci right; steer right in vehicle; turn right in 1st-person |
| Punch / Shoot / Gas | `Z` | `punch` | Punch, grapple, shoot, throw; also accelerates in a vehicle |
| Kick / Brake & Reverse | `X` | `kick` | Kick, slide, flying kick, stomp; also brakes and reverses in a vehicle |
| Action (Use / Sprint / Crouch) | `C` | `action` | Interact / enter-exit car / arrest; hold running to sprint; hold still to crouch |
| Jump / Roll / Siren | `Space` | `jump` | Jump, side roll (`Left`/`Right` + `Jump`), backflip (`Down` + `Jump`); siren in vehicle |
| Inventory / Next Weapon | `Enter` | `inventory` | Draw best weapon when unarmed; cycle carried weapons and fists |
| First-Person Look | `A` | `first_person` | Hold to look around in 1st-person with direction keys (`Punch` fires) |
| **Camera** | | | |
| Camera Behind | `End` | `cam_behind` | Snap camera behind Darci |
| Camera Left | `Del` | `cam_left` | Rotate camera left |
| Camera Right | `PgDn` | `cam_right` | Rotate camera right |
| Camera View 1 | `F5` | `cam_view_1` | Close / low camera preset |
| Camera View 2 | `F6` | `cam_view_2` | Medium camera preset |
| Camera View 3 | `F7` | `cam_view_3` | High / wide camera preset |

### Authentic 1999 mechanics (`KEYBINDS_is_classic_kbm_active()`)

When `CONTROL_SCHEME_CLASSIC` is selected and `active_input_device == INPUT_DEVICE_KEYBOARD_MOUSE`:

- **On-foot tank movement (`input_actions.cpp`):** `analogue = 0` and upper packed-input bits 18–31 are cleared; `Left`/`Right` drive cumulative tank turning (`player_turn_left_right`), `Up` sets `FORWARDS | MOVE`, `Down` sets `BACKWARDS`, `Left/Right + Jump` performs side rolls, and `Down + Jump` performs a backflip. All `input_virtual_axis()` reads are gated on `analogue != 0`.
- **Unified `Action` button:** Restores the original 1999 single `ACTION` button behavior across `do_an_action()`, `apply_button_input()`, and `continue_pressing_sprint()` (interact/arrest/enter-exit car, hold while running to sprint, hold from standstill to crouch).
- **First-person look & melee targeting:** Holding `First-Person Look` (`A`) uses direction keys to pan yaw/pitch (`±32` / `±13`), `Punch` fires, and releasing snaps the camera behind Darci (`FC_force_camera_behind`). Camera-based melee target overrides (`player_pick_attack_target_by_camera()`) are skipped so combat uses the original body-facing cone.
- **Auto camera & mouse suppression:** `camera_mode.cpp` returns `CAMERA_MODE_AUTO`, while `End`/`Del`/`PgDn`/`F5`/`F6`/`F7` drive `INPUT_MASK_CAM_*` and `INPUT_MASKM_CAM1..3`. `mouse_capture.cpp` suppresses cursor capture whenever `CONTROL_SCHEME_CLASSIC` is selected (including stray clicks while a gamepad is active) and syncs immediately via `mouse_capture_sync_scheme()` when toggled live from the Pause Menu.
- **Classic inventory (`game_tick.cpp`):** Pressing `Inventory / Next Weapon` (`Enter`) equips the best carried weapon when unarmed and otherwise cycles through all carried weapons and fists; Modern `1..4`, `` ` ``, `MMB`, and mouse wheel weapon controls are disabled.
- **Authentic 1999 vehicles (`input_actions.cpp`, `vehicle.cpp`):** Sets `veh->IsAnalog = 0` with digital steering (`-1` / `0` / `+1`), `Forward | Punch → VEH_ACCEL`, `Backward | Kick → VEH_DECEL`, `VEH_FASTER`, sticky `Jump → VEH_SIREN` (draining pending Jump presses on foot), and `Action` to exit. `vehicle.cpp::pedals()` restores the retail 1999 combined brake-to-reverse pedal (hard brake moving forward, immediate transition to `Dir = -2` at `velocity <= 200` with no 0.5 s `RevLatch`/`GasLatch` pause), and `draw_car` lights reverse lamps when reversing via `VEH_DECEL`.
- **Seamless gamepad hot-switch:** Gamepads never enter Classic mode. Any gamepad stick/button/trigger input switches `active_input_device` to `XBOX` or `DUALSENSE`, making `KEYBINDS_is_classic_kbm_active()` return `false` immediately so gamepad play runs full modern analog movement, camera, combat, inventory, and vehicle controls.

## Modern Gamepad Rebinding (18 actions) & 5 Custom Weapon Groups

Gamepads always run OpenChaos's modern twin-stick control scheme (there is no Classic 1999 gamepad mode). All 18 gameplay actions are rebindable across the **14 cross-controller buttons** (`GBTN_SOUTH`..`GBTN_R2_DIGITAL`, indices `0..16`, excluding permanently reserved `GBTN_SELECT` (4), `GBTN_GUIDE` (5), and `GBTN_START` (6)), or left unbound (`GP_BIND_NONE` / `"NONE"` / `--`). DualSense-only buttons (`Touchpad`, `Mute`) are not gameplay-bindable so saved profiles remain portable across Xbox/generic and DualSense controllers.

### Gamepad action catalog (18 actions)

| Action | Section | Context | Config key (`keybinds_gamepad`) | Default token | Default Xbox / PS | Role |
|---|---|---|---|---|---|---|
| Jump | `ON FOOT` | `GP_FOOT` | `foot_jump` | `GBTN_SOUTH` | `A` / `Cross` | Jump, grab ledges, or backflip while backing away |
| Sprint | `ON FOOT` | `GP_FOOT` | `foot_sprint` | `GBTN_L3` | `LS` / `L3` | Press while running to toggle sprint |
| Stealth / Crouch | `ON FOOT` | `GP_FOOT` | `foot_stealth` | `GBTN_NORTH` | `Y` / `Triangle` | Hold from standstill to crouch and crawl |
| Use / Interact | `ON FOOT` | `GP_FOOT` | `foot_use` | `GBTN_WEST` | `X` / `Square` | Enter/exit car, pick up, arrest, search (hold), wall hug, switch fight target |
| Slow Walk / Roll | `ON FOOT` | `GP_FOOT` | `foot_tactical` | `GBTN_L2` | `LT` / `L2` | Hold to walk quietly; tap while moving to roll (exits fighting stance) |
| Zoom / Aim | `ON FOOT` | `GP_FOOT` | `foot_aim` | `GBTN_L1` | `LB` / `L1` | Hold to zoom in and look or aim with the look stick |
| Punch / Shoot | `ON FOOT` | `GP_FOOT` | `foot_punch` | `GBTN_R2` | `RT` / `R2` | Punch, grapple, fire weapon, or pull pin & throw grenade |
| Kick | `ON FOOT` | `GP_FOOT` | `foot_kick` | `GBTN_R1` | `RB` / `R1` | Kick, sliding kick while running, flying kick in mid-air, or stomp |
| Next Weapon (All) | `WEAPONS` | `GP_FOOT` | `foot_weapon_next` | `GBTN_R3` | `RS` / `R3` | Tap to switch to next carried weapon; hold + `D-Pad Up/Down` to scroll inventory |
| Weapon Group 1 | `WEAPONS` | `GP_FOOT` | `foot_weapon_group_1` | `GBTN_EAST` | `B` / `Circle` | Cycle owned items in Group 1 (default: `Fists / Holster, Baseball Bat, Knife`) |
| Weapon Group 2 | `WEAPONS` | `GP_FOOT` | `foot_weapon_group_2` | `GBTN_DPAD_UP` | `D-Pad Up` | Cycle owned items in Group 2 (default: `Pistol`) |
| Weapon Group 3 | `WEAPONS` | `GP_FOOT` | `foot_weapon_group_3` | `GBTN_DPAD_LEFT` | `D-Pad Left` | Cycle owned items in Group 3 (default: `M16`) |
| Weapon Group 4 | `WEAPONS` | `GP_FOOT` | `foot_weapon_group_4` | `GBTN_DPAD_RIGHT` | `D-Pad Right` | Cycle owned items in Group 4 (default: `Shotgun`) |
| Weapon Group 5 | `WEAPONS` | `GP_FOOT` | `foot_weapon_group_5` | `GBTN_DPAD_DOWN` | `D-Pad Down` | Cycle owned items in Group 5 (default: `Grenade, Explosives, Wire Cutter`) |
| Accelerate | `IN VEHICLE` | `GP_CAR` | `car_accel` | `GBTN_R2` | `RT` / `R2` | Drive forward (analog throttle when bound to `L2`/`R2`) |
| Reverse | `IN VEHICLE` | `GP_CAR` | `car_reverse` | `GBTN_L2` | `LT` / `L2` | Slow down and reverse |
| Brake / Handbrake | `IN VEHICLE` | `GP_CAR` | `car_brake` | `GBTN_L1` | `LB` / `L1` | Hard brake / handbrake slide turn |
| Siren | `IN VEHICLE` | `GP_CAR` | `car_siren` | `GBTN_NORTH` | `Y` / `Triangle` | Toggle emergency siren and beacon on police cars / ambulances |

- **Context-scoped swap & press-pending drain:** Assigning a button already bound to another action in the same context (`KEYBIND_CTX_GP_FOOT` vs `KEYBIND_CTX_GP_CAR`) swaps them automatically; cross-context reuse is allowed without conflict. Setting `--` (`GP_BIND_NONE`) never swaps. `KEYBINDS_gp_set()` drains `press_pending` on old, new, and swapped buttons immediately.
- **Fixed non-gameplay bindings:** Menu navigation and legacy `widget.cpp` dialogs (`ACT_MENU_*`, decoupled from gameplay `INPUT_MASK_*` bits), cutscenes (`ACT_CINE_*`), Settings tab bumpers (`L1`/`R1`), Dreamcast/PS1 cheat chords (`Select + L1 + L2 + D-Pad`), and the DualSense Touchpad FPS overlay are not rebindable.

### 5 Custom Weapon Groups (`GP_WEAPON_GROUP_COUNT = 5`)

Hardcoded D-Pad weapon slots and the old `D-Pad Up + Right` grenade chord are replaced by **5 customizable weapon groups** (`group_1`..`group_5`). Each group is a bitmask over all **9 drawable items** evaluated in fixed canonical cycle order:

| Bit | Token | Item | Default group |
|---|---|---|---|
| 0 | `"fists"` | `Fists / Holster` | Group 1 (`B` / `Circle`) |
| 1 | `"pistol"` | `Pistol` | Group 2 (`D-Pad Up`) |
| 2 | `"m16"` | `M16` | Group 3 (`D-Pad Left`) |
| 3 | `"shotgun"` | `Shotgun` | Group 4 (`D-Pad Right`) |
| 4 | `"grenade"` | `Grenade` | Group 5 (`D-Pad Down`) |
| 5 | `"bat"` | `Baseball Bat` | Group 1 (`B` / `Circle`) |
| 6 | `"knife"` | `Knife` | Group 1 (`B` / `Circle`) |
| 7 | `"explosives"` | `Explosives` | Group 5 (`D-Pad Down`) |
| 8 | `"wire_cutter"` | `Wire Cutter` | Group 5 (`D-Pad Down`) |

- **Ergonomic defaults:** Group 1 (`B` / `Circle`) puts `Fists / Holster` at bit 0 alongside `Baseball Bat` and `Knife` — pressing `B` / `Circle` while holding any firearm or grenade immediately holsters to fists, and pressing again cycles `Fists → Bat → Knife`. Group 5 (`D-Pad Down`) holds `Grenade`, `Explosives`, and `Wire Cutter`.
- **Cycling & 0-ammo skip rules (`game_tick.cpp::controls_select_weapon_group()`):** Filters the group mask to items Darci currently owns (in canonical order `0..8`; an empty or unowned group is a no-op). When more than one owned item exists in the group, firearms with 0 ammo (`Pistol`, `M16`, `Shotgun`) are skipped — keeping the currently equipped weapon in the candidate list for stable cyclic indexing, and falling back to all owned items if filtering would drop every non-current candidate. Single-item groups always equip even at 0 ammo (or show the inventory popup if already equipped).
- **`Next Weapon (All)` (`GP_FOOT_WEAPON_NEXT`, default `RS` / `R3`):** Tapping (fires on release when no scroll occurred during the hold) runs `weapon_select_algorithm` across all carried weapons; holding + `D-Pad Up / Down` scrolls the inventory popup without freezing or borrowing the movement stick.

### Smart analog trigger, DualSense hand & stick routing

`KEYBINDS_gp_trigger_code(act)` returns `GTRIG_L2` when `act` is bound to `GBTN_L2_DIGITAL`, `GTRIG_R2` when bound to `GBTN_R2_DIGITAL`, or `-1` for any digital button.

- **Punch / Shoot (`GP_FOOT_PUNCH`) & DualSense hand routing:** When bound to `L2` or `R2`, `input_actions.cpp` evaluates trigger pull via `weapon_feel_evaluate_fire()`, and `gamepad.cpp::gamepad_triggers_update()` applies DualSense adaptive trigger effects (Weapon click, Machine pulse, reload click, or post-shot vibration burst) to the bound hand (`1` = `R2`, `0` = `L2`, opposite hand forced off; rebinding `R2 ↔ L2` immediately clears the previous hand). When bound to a digital button, `GP_FOOT_PUNCH` reads `KEYBINDS_gp_held()` directly (clearing `ak47_reload_gate` on release) and turns both DualSense adaptive triggers off. Disabling `gamepad.adaptive_triggers` also turns both triggers off immediately and switches `weapon_feel` to plain analog thresholds.
- **Slow Walk / Roll (`GP_FOOT_TACTICAL`):** When bound to `L2` or `R2`, keeps analog trigger hysteresis (`> 225` engage / `<= 200` release) on that trigger; when bound to a digital button, reads `KEYBINDS_gp_held(GP_FOOT_TACTICAL)`.
- **Accelerate (`GP_CAR_ACCEL`):** In `vehicle.cpp::pedals()`, scales player gamepad throttle proportionally (`input_trigger_raw(trig) / 255` below full-press threshold `240`) only when bound to `L2` or `R2`; digital bindings apply full throttle without trigger scaling.
- **Stick roles (`gamepad.swap_sticks`):** `KEYBINDS_gp_move_stick()` and `KEYBINDS_gp_look_stick()` route on-foot movement, ledge dangling, vehicle steering, camera orbit (`fc.cpp`), and Zoom/Aim look (`input_actions.cpp`). Look-stick reads use `input_stick_*_axis_raw()` so legacy D-Pad axis emulation never rotates the camera when sticks are swapped.

## Settings Key Bindings, Gamepad Bindings & About UI

All four sub-views live in `new_game/src/settings/settings_ui.cpp` and are shared between the Main Menu (`Options`) and the Pause Menu (`Settings`):

- **`Settings → Controls → Key Bindings...`:**
  - Header shows the active scheme (`Modern` or `Classic (1999)`).
  - Scrollable 3-column layout: **Action** | **Key / Mouse** (clickable/editable pill) | **Gamepad** (read-only Xbox or PlayStation icon).
  - Gamepad glyphs render at full opacity (`INPUT_GLYPH_ALPHA_OPAQUE = 0xFF`) from the embedded Kenney atlases (`glyphs_generic.png` / `glyphs_ps.png`) via `input_glyph_draw_cell()`. The `Gamepad` column resolves **live** via `KEYBINDS_modern_gp_glyph_token()` / `KEYBINDS_classic_gp_glyph_token()`, reflecting current gamepad button bindings, weapon groups (first bound group containing each weapon — for Melee / Holster checking `Bat`, `Knife`, then `Fists` — or `--`), `Swap Sticks`, and the `Gamepad Icons` setting (`Auto` / `Xbox` / `PlayStation`).
  - Footer strip shows per-action hints (plus a reminder in Classic mode that gamepads still use Modern analog controls).
  - **Capture safety:** `SETTINGS_is_capturing_input()` suppresses `gamemenu.cpp`'s Pause-cancel interception and `settings_ui.cpp`'s confirm pre-consume while capturing either a KBM or gamepad input, and drains held inputs on bind or cancel so nothing leaks into the menu or gameplay.
- **`Settings → Controls → Gamepad Bindings...`:**
  - Header displays `GAMEPAD BINDINGS` on the left and the active icon-style badge (`Xbox` or `PlayStation`) on the right.
  - Scrollable 2-column layout: **ACTION** | **BUTTON** (pill showing the Xbox/PS glyph, `--` when unbound, or `PRESS BUTTON...` during capture), organized into **ON FOOT** (8 actions), **WEAPONS** (`Next Weapon (All)`, `Weapon Group 1..5` with dynamic item summaries on the row and full item list in the footer hint, plus `Edit Weapon Groups...`), **IN VEHICLE** (4 actions), and **Reset to Defaults** (resets both gamepad bindings and all 5 weapon groups).
  - **Capture controls:** `Esc` or `Start` cancels without modifying; `Del`, `Backspace`, or `Select` clears the binding to `--`; `Guide` is rejected as reserved; pressing any valid `0..16` button commits with context-scoped swap (showing `Swapped with: <action>` when swapped) and drains held inputs.
- **`Settings → Controls → Gamepad Bindings... → Edit Weapon Groups...`:**
  - Header shows `WEAPON GROUPS`, `< GROUP N / 5 >` in the center, and the group's currently bound gamepad glyph (or `--`) on the right.
  - Press `Left / Right` or `L1 / R1` to switch between Groups `1..5`; scroll 11 rows: the 9 canonical weapon items (`On` / `Off`, toggled and persisted immediately on Confirm), `Clear Group`, and `Reset Groups to Defaults`. Pressing Cancel returns to `Gamepad Bindings` with scroll and selection preserved.
- **`Settings → Game → About...`:**
  - Displays `ABOUT`, `OpenChaos v<OPENCHAOS_VERSION>`, and a short project intro routed through `LOC_own()`.
  - Lists 3 selectable project links (**GitHub** `github.com/GamesDevProjects`, **Boosty** `boosty.to/gamesdev`, **YouTube** `youtube.com/@basovav`) followed by a `"Based on:"` attribution section with 2 selectable source repository links (**OpenChaos (UltimaBeaR)** `github.com/UltimaBeaR/OpenChaos` and **Original Source (Mike Diskett)** `github.com/dizzy2003/MuckyFoot-UrbanChaos`).
  - Pressing Confirm on any row opens the URL in the system browser via `sdl3_open_url()` (`SDL_OpenURL()`).

## JSON persistence (`OpenChaos.config.json`)

Control scheme, gamepad options, KBM bindings, gamepad bindings, and weapon groups persist in `OpenChaos.config.json` (initialized in `oc_config.cpp` and loaded/saved immediately by `keybinds_core.cpp`, `keybinds_gamepad.cpp`, and `settings_core.cpp`):

```json
{
  "controls": {
    "scheme": "modern"
  },
  "gamepad": {
    "gameplay_stick_deadzone": 0.25,
    "menu_stick_deadzone": 0.25,
    "camera_orbit_sensitivity": 0.4,
    "camera_orbit_invert_y": false,
    "vibration": true,
    "adaptive_triggers": true,
    "swap_sticks": false,
    "icon_style": "auto"
  },
  "keybinds_modern": {
    "foot_move_forward": "KKEY_W",
    "foot_punch": "MBTN_LEFT",
    "car_steer_left": "KKEY_A"
  },
  "keybinds_classic": {
    "move_forward": "KKEY_UP",
    "punch": "KKEY_Z",
    "cam_view_1": "KKEY_F5"
  },
  "keybinds_gamepad": {
    "foot_jump": "GBTN_SOUTH",
    "foot_punch": "GBTN_R2",
    "foot_weapon_group_1": "GBTN_EAST",
    "foot_weapon_group_5": "GBTN_DPAD_DOWN",
    "car_accel": "GBTN_R2"
  },
  "gamepad_weapon_groups": {
    "group_1": ["fists", "bat", "knife"],
    "group_2": ["pistol"],
    "group_3": ["m16"],
    "group_4": ["shotgun"],
    "group_5": ["grenade", "explosives", "wire_cutter"]
  }
}
```

Unrecognized tokens, mouse buttons in `keybinds_classic`, reserved KBM keys (`KKEY_ESCAPE`, `KKEY_F1`), or reserved gamepad buttons (`GBTN_SELECT`, `GBTN_GUIDE`, `GBTN_START`) log a warning to `stderr` and fall back cleanly to their default binding. In `gamepad_weapon_groups`, intentionally saved empty arrays `[]` are preserved as empty groups while unknown item tokens log a warning and are ignored.

## Architecture & localization

- **Core module:** `new_game/src/keybinds/keybinds.h`, `keybinds_core.cpp`, and `keybinds_gamepad.cpp` own the KBM and gamepad action catalogs, default tables, 5 custom weapon groups, JSON serialization, context-scoped swap logic, compact `FONT2D` key labels, live gamepad glyph lookups, stick-role helpers, and `input_frame` query wrappers (`KEYBINDS_modern_*`, `KEYBINDS_classic_*`, `KEYBINDS_gp_*`, `KEYBINDS_release_all_gameplay()`). Legacy gameplay `ACT_FOOT_*` and `ACT_CAR_*` constants remain only as default reference constants.
- **Engine touch-points:** `sdl3_bridge.cpp` / `input_frame.{h,cpp}` / `input_codes.h` (Mouse 4/5, ISO `<>|`, `sdl3_open_url`), `oc_config.{h,cpp}` (config sections & string-list helpers), `gamepad.cpp` / `weapon_feel.cpp` (vibration gating, hand-aware DualSense adaptive triggers), `fc.cpp` / `input_actions.cpp` / `vehicle.cpp` / `game_tick.cpp` / `camera_mode.cpp` / `mouse_capture.cpp` / `elev.cpp` (live gameplay routing & raw look-stick axes), `widget.cpp` (direct `ACT_MENU_*` bindings), `settings_core.cpp` / `settings_ui.cpp` / `gamemenu.cpp` / `input_glyphs.{h,cpp}` (UI, settings & glyph rendering).
- **Localization:** Every user-facing string in `keybinds_core.cpp`, `keybinds_gamepad.cpp`, and `settings_ui.cpp` is a static literal routed through `LOC_own()` and automatically extracted by `tools/localization_testmod/make_testmod.py`.
