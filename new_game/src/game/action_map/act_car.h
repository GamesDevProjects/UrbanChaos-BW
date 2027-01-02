#ifndef GAME_ACTION_MAP_ACT_CAR_H
#define GAME_ACTION_MAP_ACT_CAR_H

// =============================================================================
// ACT_CAR_* — action constants for gameplay in a vehicle: accelerate, brake,
// steering, siren, plus the F9 dev-console hotkey (alongside the foot one in
// act_foot.h — same scancode, two contexts).
//
// ESC → open pause menu lives in act_menu.h (ACT_MENU_TOGGLE_PAUSE_*) — same
// key in both foot and car, owned by menu context.
//
// Gamepad steering reads the virtual movement-intent X axis via
// input_virtual_axis(input, ACT_CAR_STEER_VAXIS) in apply_button_input_car
// (packed from KEYBINDS_gp_move_stick() in get_hardware_input). Live Modern
// gamepad vehicle bindings (GP_CAR_ACCEL, GP_CAR_REVERSE, GP_CAR_BRAKE,
// GP_CAR_SIREN) are owned by src/keybinds/keybinds_gamepad.cpp (KEYBINDS_gp_*),
// while KBM vehicle bindings (including decoupled steering) are owned by
// src/keybinds/keybinds_core.cpp.
//
// Naming rules, prefix table, suffix table → see
//   archive/new_game_devlog/input_system/action_map/rules.md
// Step plan (this header is populated in step 3c.6) → see
//   archive/new_game_devlog/input_system/action_map/plan.md
//
// NOTE (rebindable KBM & Gamepad controls):
//   - Live KBM vehicle bindings — Modern (KB_MOD_CAR_*, including decoupled KBM
//     car steering independent from on-foot movement) and Classic 1999
//     (KB_CLS_*) — are owned by new_game/src/keybinds/keybinds_core.cpp.
//   - Live Modern gamepad vehicle bindings (GP_CAR_ACCEL, GP_CAR_REVERSE,
//     GP_CAR_BRAKE, GP_CAR_SIREN) are owned by
//     new_game/src/keybinds/keybinds_gamepad.cpp.
// The rebindable ACT_CAR_*_KKEY, *_GBTN, and *_GTRIG constants below are kept
// as Modern default reference constants only — changing them does not change
// live gameplay bindings. ACT_CAR_OPEN_DEV_CONSOLE_KKEY (fixed F9) and
// ACT_CAR_STEER_VAXIS remain live.
//
// Device codes used as values (KKEY_*, GBTN_*, ...) live in
//   new_game/src/game/action_map/input_codes.h
// =============================================================================

#include "game/action_map/input_codes.h"

// ---- Accelerate / brake / reverse ------------------------------------------
// Three independent in-car controls (OpenChaos scheme — the original coupled
// brake and reverse onto one button):
//   Gas     — keyboard W     / gamepad R2 (RT)
//   Brake   — keyboard Space / gamepad L1 (LB)   — hard-brake, never reverses
//   Reverse — keyboard S     / gamepad L2 (LT)   — drive backwards
//
// Default Modern gamepad vehicle pedals (live bindings owned by
// src/keybinds/keybinds_gamepad.cpp via GP_CAR_ACCEL / GP_CAR_BRAKE /
// GP_CAR_REVERSE; analog throttle scaling in vehicle.cpp::pedals uses
// KEYBINDS_gp_trigger_code(GP_CAR_ACCEL)).
constexpr int ACT_CAR_ACCEL_GBTN = GBTN_R2_DIGITAL; // DS: R2, Xbox: RT (default reference)
constexpr int ACT_CAR_BRAKE_GBTN = GBTN_L1; // DS: L1, Xbox: LB (default reference)
constexpr int ACT_CAR_REVERSE_GBTN = GBTN_L2_DIGITAL; // DS: L2, Xbox: LT (default reference)
constexpr int ACT_CAR_ACCEL_GTRIG = GTRIG_R2; // default reference

// Default Modern vehicle pedal keys (live KBM bindings — both Modern and
// Classic 1999 — are owned by src/keybinds/keybinds_core.cpp and queried via
// KEYBINDS_* in apply_button_input_car).
constexpr int ACT_CAR_ACCEL_KKEY = KKEY_W; // gas
constexpr int ACT_CAR_BRAKE_KKEY = KKEY_SPACE; // brake
constexpr int ACT_CAR_REVERSE_KKEY = KKEY_S; // reverse

// ---- Siren toggle ----------------------------------------------------------
// Toggles siren / lights in apply_button_input_car. Edge-triggered via
// input_frame's sticky press_pending (level signals would re-fire every
// physics tick while held). Live KBM binding is owned by
// src/keybinds/keybinds_core.cpp (KB_MOD_CAR_SIREN / KB_CLS_JUMP); live
// gamepad binding (default Triangle / Y) is owned by
// src/keybinds/keybinds_gamepad.cpp and read via
// KEYBINDS_gp_press_pending(GP_CAR_SIREN). The drain logic in
// process_hardware_level_input_for_player drains its press_pending while not
// driving so an on-foot press doesn't leak into the first car-entry tick.

// Default Modern siren bindings (live bindings owned by
// src/keybinds/keybinds_core.cpp for KBM and keybinds_gamepad.cpp for gamepad).
constexpr int ACT_CAR_SIREN_KKEY = KKEY_E;
constexpr int ACT_CAR_SIREN_GBTN = GBTN_NORTH; // DS: Triangle, Xbox: Y (default reference)

// ---- Steering (virtual movement-intent X axis) -----------------------------
// Gamepad car steering reads the horizontal component of the unified
// movement-intent vector via input_virtual_axis(input, ACT_CAR_STEER_VAXIS) in
// steering_wheel / apply_button_input_car. KBM car steering is decoupled from
// on-foot movement and read via KEYBINDS_modern_held(KB_MOD_CAR_STEER_LEFT /
// RIGHT) in Modern mode, or KEYBINDS_classic_held(KB_CLS_TURN_LEFT / RIGHT) in
// Classic mode. See VAXIS_* in input_codes.h.

constexpr int ACT_CAR_STEER_VAXIS = VAXIS_X;

// ---- Open dev console (gameplay-level hotkey) ------------------------------
// F9 opens the dev console from gameplay. Same scancode as
// ACT_FOOT_OPEN_DEV_CONSOLE_KKEY — separate constant per rules.md (different
// contexts). The actual call site in game_tick.cpp reads both constants.

constexpr int ACT_CAR_OPEN_DEV_CONSOLE_KKEY = KKEY_F9;

#endif // GAME_ACTION_MAP_ACT_CAR_H
