#ifndef GAME_ACTION_MAP_ACT_FOOT_H
#define GAME_ACTION_MAP_ACT_FOOT_H

// =============================================================================
// ACT_FOOT_* — action constants for gameplay on foot: movement, attacks, jump,
// camera, inventory, weapon switching, first-person aim, global gameplay
// hotkeys (F9 → open dev console).
//
// ESC → open pause menu lives in act_menu.h (ACT_MENU_TOGGLE_PAUSE_*) — it's
// a menu-context action triggered from gameplay, the menu owns the binding.
//
// Analog stick roles are queried live via KEYBINDS_gp_move_stick() and
// KEYBINDS_gp_look_stick() (honoring Settings -> Controls -> Swap Sticks),
// passed to input_stick_x_axis_raw / input_stick_y_axis_raw. The ACT_*_GAXIS
// constants below are kept as default reference constants only.
//
// Mouse motion is read by the single paramless call input_mouse_consume_rel
// (dx+dy at once) — no per-axis argument to bind, so it has no ACT_*_MAXIS
// constant; it's documented in prose at the camera-look section below.
//
// Naming rules, prefix table, suffix table → see
//   archive/new_game_devlog/input_system/action_map/rules.md
// Step plan (this header is populated in step 3c.5) → see
//   archive/new_game_devlog/input_system/action_map/plan.md
//
// NOTE (rebindable KBM & Gamepad controls):
//   - Live gameplay keyboard & mouse bindings (Modern & Classic 1999) are
//     owned by new_game/src/keybinds/keybinds_core.cpp (KEYBINDS_modern_* /
//     KEYBINDS_classic_*).
//   - Live Modern gamepad gameplay bindings (14 On-Foot actions, including
//     5 custom weapon groups) and Swap Sticks roles are owned by
//     new_game/src/keybinds/keybinds_gamepad.cpp (KEYBINDS_gp_*).
// The rebindable ACT_FOOT_*_KKEY, *_MBTN, *_GBTN, *_GTRIG, and *_GAXIS
// constants below are kept as default reference constants only — changing them
// does not change live gameplay bindings. Fixed non-rebindable constants
// (ACT_FOOT_START_GBTN, ACT_FOOT_CHEAT_*, ACT_FOOT_INVENTORY_KKEY,
// ACT_FOOT_OPEN_DEV_CONSOLE_KKEY, and *_VAXIS) remain live.
//
// Device codes used as values (KKEY_*, GBTN_*, GTRIG_*, MAXIS_*, ...) live in
//   new_game/src/game/action_map/input_codes.h
// =============================================================================

#include "game/action_map/input_codes.h"

// ---- Movement (keyboard analog-emulation via WASD; gamepad analog left stick)
// WASD on keyboard emulates the gamepad left stick: each key held = full
// deflection in one cardinal direction, two keys together (e.g. W+D) clamp
// to unit-circle magnitude (45° diagonals). Actual analog-emulation path is
// implemented in get_hardware_input — see TODO step 7 in
// archive/new_game_devlog/input_system/keyboard_mouse_layout.md.
//
// Default Modern movement keys (live bindings owned by src/keybinds/keybinds_core.cpp).
// Classic 1999 keyboard-only tank controls are also owned by src/keybinds/keybinds_core.cpp.
constexpr int ACT_FOOT_MOVE_FORWARD_KKEY = KKEY_W;
constexpr int ACT_FOOT_MOVE_BACKWARD_KKEY = KKEY_S;
constexpr int ACT_FOOT_MOVE_LEFT_KKEY = KKEY_A;
constexpr int ACT_FOOT_MOVE_RIGHT_KKEY = KKEY_D;

// Default reference constant for on-foot movement stick. Live reads use
// KEYBINDS_gp_move_stick() (honoring Swap Sticks) passed to
// input_stick_x_axis_raw / input_stick_y_axis_raw in input_actions.cpp.
constexpr int ACT_FOOT_MOVE_GAXIS = GAXIS_LEFT;

// On-foot movement-intent vector, read back from the packed input word via
// input_virtual_axis(input, ...) — device-agnostic (gamepad stick OR WASD,
// see VAXIS_* in input_codes.h). X = horizontal (turn / lateral / strafe /
// char-relative), Y = forward / back. Consumed across input_actions.cpp
// (movement angle, turning, char-rel-forward, side-step classifier) and the
// combat grapple-forward check in combat.cpp.
constexpr int ACT_FOOT_MOVE_X_VAXIS = VAXIS_X;
constexpr int ACT_FOOT_MOVE_Y_VAXIS = VAXIS_Y;

// Classic 1999 tank-arrow defaults — live Classic bindings now reside in
// src/keybinds/keybinds_core.cpp (KB_CLS_MOVE_FORWARD..KB_CLS_TURN_RIGHT).
// constexpr int ACT_FOOT_MOVE_TANK_FORWARD_KKEY  = KKEY_UP;
// constexpr int ACT_FOOT_MOVE_TANK_BACKWARD_KKEY = KKEY_DOWN;
// constexpr int ACT_FOOT_MOVE_TANK_TURN_LEFT_KKEY  = KKEY_LEFT;
// constexpr int ACT_FOOT_MOVE_TANK_TURN_RIGHT_KKEY = KKEY_RIGHT;

// ---- Combat: punch / kick / action / jump ----------------------------------
// PUNCH: LMB (mouse) + analog R2 trigger via weapon_feel. KKEY binding
// removed (was Z) — punch is mouse-only on keyboard layout.
// KICK: RMB (mouse) + gamepad R1. KKEY binding removed (was X).
// The old single ACTION button was split into three (OpenChaos):
//   SPRINT  — hold while running to sprint (KBM Left Shift) or press/hold while
//             running on gamepad (default L3/LS, rebindable via GP_FOOT_SPRINT).
//   STEALTH — hold to crouch (stealth pose). Keyboard C / gamepad Triangle (Y).
//   USE     — the interaction multitool (get in/out of vehicle, pick up, search,
//             arrest, levers, grapple, ...). Keyboard F / gamepad Square (X).
// In-game legacy forms (widget.cpp) read ACT_MENU_CANCEL_GBTN directly rather
// than gameplay INPUT_MASK_* bits.
// JUMP: keyboard SPACE + Cross/A.

// Default Modern combat/movement keys (live bindings owned by src/keybinds/keybinds_core.cpp).
constexpr int ACT_FOOT_SPRINT_KKEY = KKEY_LEFT_SHIFT;
constexpr int ACT_FOOT_STEALTH_KKEY = KKEY_C;
constexpr int ACT_FOOT_USE_KKEY = KKEY_F;
constexpr int ACT_FOOT_JUMP_KKEY = KKEY_SPACE;

// Default Modern gamepad combat/movement buttons (live bindings owned by
// src/keybinds/keybinds_gamepad.cpp via KEYBINDS_gp_*). ACT_FOOT_CANCEL_GBTN is
// obsolete and no longer read in gameplay (widget.cpp reads ACT_MENU_CANCEL_GBTN).
constexpr int ACT_FOOT_JUMP_GBTN = GBTN_SOUTH; // DS: Cross, Xbox: A
constexpr int ACT_FOOT_SPRINT_GBTN = GBTN_L3; // DS: L3, Xbox: LS (press while running)
constexpr int ACT_FOOT_CANCEL_GBTN = GBTN_EAST; // obsolete legacy constant (unused)
constexpr int ACT_FOOT_STEALTH_GBTN = GBTN_NORTH; // DS: Triangle, Xbox: Y
constexpr int ACT_FOOT_USE_GBTN = GBTN_WEST; // DS: Square, Xbox: X
constexpr int ACT_FOOT_KICK_GBTN = GBTN_R1; // DS: R1, Xbox: RB

// Default Modern punch/shoot trigger (live binding owned by keybinds_gamepad.cpp
// via GP_FOOT_PUNCH / KEYBINDS_gp_trigger_code).
constexpr int ACT_FOOT_PUNCH_GTRIG = GTRIG_R2;

// Default Modern mouse-button bindings for combat. Live bindings are owned by
// src/keybinds/keybinds_core.cpp (KB_MOD_FOOT_PUNCH / KB_MOD_FOOT_KICK) and
// read via KEYBINDS_modern_held in get_hardware_input. Mouse events only reach
// input_frame after mouse capture is engaged (gating in host.cpp::on_mouse_button)
// — so clicks in menus or while alt-tabbed do not register as gameplay actions.
constexpr int ACT_FOOT_PUNCH_MBTN = MBTN_LEFT;
constexpr int ACT_FOOT_KICK_MBTN = MBTN_RIGHT;

// ---- L2 tactical mode (slow-walk + rolls) ----------------------------------
// L2 analog trigger engages tactical mode (slow walk + ✕ does rolls / backflips
// inside a 600 ms tap window). Read as input_trigger_raw(GTRIG_L2) with
// ~10% engage / ~5% release hysteresis.
//
// Keyboard equivalent: Left Ctrl held = full engagement (treated as L2 at
// 255). The tactical-mode state machine itself currently lives inside the
// gamepad-connected branch of get_hardware_input — pulling it out so keyboard
// players get full tactical-mode (slow walk + rolls/backflips with WASD as
// direction source) is deferred (see keyboard_mouse_layout.md "что делаем
// в конце").

// Default Modern tactical-mode trigger (live binding owned by keybinds_gamepad.cpp
// via GP_FOOT_TACTICAL / KEYBINDS_gp_trigger_code).
constexpr int ACT_FOOT_TACTICAL_MODE_GTRIG = GTRIG_L2;
// Default Modern key (live binding owned by src/keybinds/keybinds_core.cpp).
constexpr int ACT_FOOT_TACTICAL_MODE_KKEY = KKEY_LEFT_CONTROL;

// ---- Weapon: select-next + inventory scroll (Next Weapon / MMB / wheel) -----
// Live gamepad Next Weapon binding is GP_FOOT_WEAPON_NEXT (default R3) in
// src/keybinds/keybinds_gamepad.cpp; holding it + D-Pad Up/Down scrolls the
// inventory popup without hijacking the movement stick. ACT_FOOT_INVENTORY_KKEY
// remains a fixed legacy KBM SELECT mask key.

constexpr int ACT_FOOT_INVENTORY_KKEY = KKEY_TAB; // fixed legacy SELECT mask (map/skip)
constexpr int ACT_FOOT_INVENTORY_GBTN = GBTN_R3; // default reference only (live: GP_FOOT_WEAPON_NEXT)
// Default Modern next-weapon bind (live binding owned by src/keybinds/keybinds_core.cpp).
constexpr int ACT_FOOT_WEAPON_SELECT_MBTN = MBTN_MIDDLE;

// ---- Weapon select: keyboard digit hotkeys + backtick melee ----------------
// Default Modern direct weapon switch keys (1..4) + ` (backtick, the key left
// of "1") = melee toggle (put a gun away / cycle fist ↔ bat ↔ knife, like D-pad
// down). Live bindings are owned by src/keybinds/keybinds_core.cpp
// (KB_MOD_FOOT_WEAPON_*) and queried in game_tick.cpp::process_controls.
// Rarely-used items (explosives etc.) have no hotkey — reach them via the
// wheel/R3 scroll (or Classic Inventory cycle in Classic mode).

constexpr int ACT_FOOT_WEAPON_PISTOL_KKEY = KKEY_1;
constexpr int ACT_FOOT_WEAPON_AK47_KKEY = KKEY_2;
constexpr int ACT_FOOT_WEAPON_SHOTGUN_KKEY = KKEY_3;
constexpr int ACT_FOOT_WEAPON_GRENADE_KKEY = KKEY_4;
constexpr int ACT_FOOT_WEAPON_MELEE_KKEY = KKEY_GRAVE;

// ---- Weapon select: legacy D-pad reference constants ------------------------
// Live gamepad weapon switching uses the 5 customizable weapon groups
// (GP_FOOT_WEAPON_GROUP_1..5) owned by src/keybinds/keybinds_gamepad.cpp and
// dispatched in game_tick.cpp::process_controls via controls_select_weapon_group().
// Constants below are kept as legacy reference only.

constexpr int ACT_FOOT_WEAPON_PISTOL_GBTN = GBTN_DPAD_UP;
constexpr int ACT_FOOT_WEAPON_AK47_GBTN = GBTN_DPAD_LEFT;
constexpr int ACT_FOOT_WEAPON_SHOTGUN_GBTN = GBTN_DPAD_RIGHT;
constexpr int ACT_FOOT_WEAPON_MELEE_CYCLE_GBTN = GBTN_DPAD_DOWN;

// ---- Camera toggle (legacy reference) --------------------------------------
// Live Zoom / Aim (which also snaps camera behind on entry) is owned by
// src/keybinds/keybinds_gamepad.cpp (GP_FOOT_AIM). In Modern KBM mode the mouse
// handles free camera look; in Classic 1999 KBM mode the rebindable camera keys
// (End/Del/PgDn/F5/F6/F7) are owned by src/keybinds/keybinds_core.cpp.

constexpr int ACT_FOOT_CAM_TOGGLE_GBTN = GBTN_L1; // DS: L1, Xbox: LB

// ---- Camera look: look stick + mouse (analog) ------------------------------
// Default reference constant for free camera yaw / pitch. Live gamepad reads
// use KEYBINDS_gp_look_stick() (honoring Swap Sticks) passed to
// input_stick_x_axis_raw / input_stick_y_axis_raw in fc.cpp (while on-foot
// movement and vehicle steering use KEYBINDS_gp_move_stick() in
// input_actions.cpp).
//
// Mouse look is read in fc.cpp via the single paramless call
// input_mouse_consume_rel(&dx, &dy) — dx (MAXIS_X) drives yaw, dy (MAXIS_Y)
// drives pitch. That call consumes both axes at once and has no per-axis
// argument to pass a constant into, and mouse motion is not rebindable, so no
// ACT_*_MAXIS constant is defined (one would never reach an API — a dead
// constant). The MAXIS_X / MAXIS_Y source codes stay in input_codes.h.

constexpr int ACT_FOOT_CAMERA_LOOK_GAXIS = GAXIS_RIGHT;

// ---- Zoom / Aim (default L1 / E held) --------------------------------------
// Dedicated rooted zoom/look pose (mouse / look stick aims; move stick / WASD
// ignored while held). Live bindings are owned by keybinds_gamepad.cpp
// (GP_FOOT_AIM) and keybinds_core.cpp (KB_MOD_FOOT_AIM). Walking backwards is
// handled directly by Move Backward (S / rear stick cone) in
// process_zoom_and_backwalk().

constexpr int ACT_FOOT_AIM_GBTN = GBTN_L1; // default reference only (live: GP_FOOT_AIM)
// Default Modern key (live binding owned by src/keybinds/keybinds_core.cpp).
constexpr int ACT_FOOT_AIM_KKEY = KKEY_E;

// Default reference constant for zoom/look stick. Live reads use
// KEYBINDS_gp_look_stick() (honoring Swap Sticks) with input_stick_*_axis_raw
// in input_actions.cpp's aim block, while the move stick (KEYBINDS_gp_move_stick())
// is ignored during Zoom.
constexpr int ACT_FOOT_AIM_LOOK_GAXIS = GAXIS_RIGHT;

// ---- Start button (INPUT_MASK_START in gameplay) ---------------------------
// Used as a generic "menu / pause" gameplay-side flag in get_hardware_input.
// The actual pause-menu open lives in act_menu.h (ACT_MENU_TOGGLE_PAUSE_GBTN);
// this one just sets the INPUT_MASK_START bit so legacy gameplay logic that
// reads the mask sees the press.

constexpr int ACT_FOOT_START_GBTN = GBTN_START;

// ---- Open dev console (gameplay-level hotkey) ------------------------------
// F9 opens the dev console from gameplay. The console-internal text-input
// keys live in act_dev_console.h. Same KKEY appears in act_car.h —
// a separate constant per rules.md (different contexts).

constexpr int ACT_FOOT_OPEN_DEV_CONSOLE_KKEY = KKEY_F9;

// ---- Cheat combo (Select + L1 + L2 + D-pad direction) ----------------------
// Three-button hold gate (Select + L1 + L2_BTN) that, when active, lets the
// D-pad direction trigger a cheat. Modifier buttons + each D-pad direction
// have their own ACT names so the four cheats are explicit. D-pad here uses
// the same physical buttons as weapon select above — the cheat handler runs
// when the modifier gate is held, the weapon handler when it isn't (cheat
// combo is checked first).

constexpr int ACT_FOOT_CHEAT_MOD_SELECT_GBTN = GBTN_SELECT;
constexpr int ACT_FOOT_CHEAT_MOD_L1_GBTN = GBTN_L1;
constexpr int ACT_FOOT_CHEAT_MOD_L2_BTN_GBTN = GBTN_L2_DIGITAL;

// Cheats (held with modifier gate above):
constexpr int ACT_FOOT_CHEAT_IMMORTAL_GBTN = GBTN_DPAD_UP;
constexpr int ACT_FOOT_CHEAT_FULL_HEALTH_GBTN = GBTN_DPAD_DOWN;
constexpr int ACT_FOOT_CHEAT_SPAWN_WEAPONS_GBTN = GBTN_DPAD_LEFT;
constexpr int ACT_FOOT_CHEAT_MAX_AMMO_GBTN = GBTN_DPAD_RIGHT;

#endif // GAME_ACTION_MAP_ACT_FOOT_H
