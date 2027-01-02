#pragma once

// Unified Keyboard & Mouse (KBM) and Gamepad Keybinding Module.
//
// Owns:
//   - KBM Modern (24 rebindable actions: 18 On-Foot + 6 decoupled In-Vehicle)
//     and Classic 1999 PC (16 keyboard-only actions: 10 Core + 6 Camera)
//     control schemes (keybinds_core.cpp),
//   - Modern Gamepad bindings (18 rebindable actions: 14 On-Foot including
//     5 customizable weapon groups + 4 In-Vehicle) and 5 weapon groups
//     (keybinds_gamepad.cpp),
//   - JSON persistence in OpenChaos.config.json (controls.scheme,
//     keybinds_modern, keybinds_classic, keybinds_gamepad,
//     gamepad_weapon_groups), context-scoped conflict swapping, compact
//     FONT2D-safe display names, glyph token lookups, and unified input_frame
//     runtime queries.

#include <cstdint>
#include <string>

// ---------------------------------------------------------------------------
// Core types
// ---------------------------------------------------------------------------

enum ControlScheme {
    CONTROL_SCHEME_MODERN = 0,
    CONTROL_SCHEME_CLASSIC = 1,
};

enum KbmBindKind {
    KBM_BIND_NONE = 0,
    KBM_BIND_KEY = 1, // code = KKEY_* (1..255)
    KBM_BIND_MBTN = 2, // code = MBTN_* (0..INPUT_MBTN_COUNT-1)
};

struct KbmBind {
    KbmBindKind kind;
    int code;
};

inline bool operator==(const KbmBind& a, const KbmBind& b)
{
    if (a.kind != b.kind)
        return false;
    if (a.kind == KBM_BIND_NONE)
        return true;
    return a.code == b.code;
}

inline bool operator!=(const KbmBind& a, const KbmBind& b)
{
    return !(a == b);
}

inline KbmBind KBM_none() { return { KBM_BIND_NONE, 0 }; }
inline KbmBind KBM_key(int kkey) { return { KBM_BIND_KEY, kkey }; }
inline KbmBind KBM_mbtn(int mbtn) { return { KBM_BIND_MBTN, mbtn }; }

// ---------------------------------------------------------------------------
// Action catalogs & UI metadata
// ---------------------------------------------------------------------------

enum ModernAction {
    // On-Foot (18) — conflict context KEYBIND_CTX_MODERN_FOOT
    KB_MOD_FOOT_MOVE_FORWARD = 0,
    KB_MOD_FOOT_MOVE_BACKWARD,
    KB_MOD_FOOT_MOVE_LEFT,
    KB_MOD_FOOT_MOVE_RIGHT,
    KB_MOD_FOOT_JUMP,
    KB_MOD_FOOT_SPRINT,
    KB_MOD_FOOT_STEALTH,
    KB_MOD_FOOT_USE,
    KB_MOD_FOOT_TACTICAL,
    KB_MOD_FOOT_AIM,
    KB_MOD_FOOT_PUNCH,
    KB_MOD_FOOT_KICK,
    KB_MOD_FOOT_WEAPON_NEXT,
    KB_MOD_FOOT_WEAPON_PISTOL,
    KB_MOD_FOOT_WEAPON_M16,
    KB_MOD_FOOT_WEAPON_SHOTGUN,
    KB_MOD_FOOT_WEAPON_GRENADE,
    KB_MOD_FOOT_WEAPON_MELEE,

    // In-Vehicle (6) — conflict context KEYBIND_CTX_MODERN_CAR (independent from On-Foot)
    KB_MOD_CAR_ACCEL,
    KB_MOD_CAR_REVERSE,
    KB_MOD_CAR_STEER_LEFT,
    KB_MOD_CAR_STEER_RIGHT,
    KB_MOD_CAR_BRAKE,
    KB_MOD_CAR_SIREN,

    KB_MOD_COUNT
};

enum ClassicAction {
    // Classic Controls 1999 (10) — conflict context KEYBIND_CTX_CLASSIC
    KB_CLS_MOVE_FORWARD = 0,
    KB_CLS_MOVE_BACKWARD,
    KB_CLS_TURN_LEFT,
    KB_CLS_TURN_RIGHT,
    KB_CLS_PUNCH,
    KB_CLS_KICK,
    KB_CLS_ACTION,
    KB_CLS_JUMP,
    KB_CLS_INVENTORY,
    KB_CLS_FIRST_PERSON,

    // Camera (6) — shares conflict context KEYBIND_CTX_CLASSIC
    KB_CLS_CAM_BEHIND,
    KB_CLS_CAM_LEFT,
    KB_CLS_CAM_RIGHT,
    KB_CLS_CAM_VIEW_1,
    KB_CLS_CAM_VIEW_2,
    KB_CLS_CAM_VIEW_3,

    KB_CLS_COUNT
};

enum KeybindContext {
    KEYBIND_CTX_MODERN_FOOT = 0,
    KEYBIND_CTX_MODERN_CAR = 1,
    KEYBIND_CTX_CLASSIC = 2,
    KEYBIND_CTX_GP_FOOT = 3,
    KEYBIND_CTX_GP_CAR = 4,
};

enum KeybindSection {
    KEYBIND_SEC_MODERN_FOOT = 0,
    KEYBIND_SEC_MODERN_CAR = 1,
    KEYBIND_SEC_CLASSIC_CORE = 2,
    KEYBIND_SEC_CLASSIC_CAMERA = 3,
    KEYBIND_SEC_COUNT
};

struct KeybindActionInfo {
    const char* config_key;
    KeybindContext context;
    KeybindSection section;
};

// ---------------------------------------------------------------------------
// Lifecycle & scheme control
// ---------------------------------------------------------------------------

// Load active control scheme and both Modern/Classic binding tables from
// OpenChaos.config.json (falling back safely to defaults on invalid tokens).
// Safe to call after OC_CONFIG_load(); getters also lazy-init if needed.
void KEYBINDS_init(void);

ControlScheme KEYBINDS_get_scheme(void);
void KEYBINDS_set_scheme(ControlScheme scheme);

// True when Classic control scheme is selected AND Keyboard+Mouse is the
// currently active input device (touching a gamepad hot-switches back to
// Modern analog gamepad controls).
bool KEYBINDS_is_classic_kbm_active(void);

// ---------------------------------------------------------------------------
// Binding access, context-scoped swap & reset
// ---------------------------------------------------------------------------

KbmBind KEYBINDS_get_modern(ModernAction action);
KbmBind KEYBINDS_get_modern_default(ModernAction action);
// Assigns `bind` to `action`, swapping with any conflicting action in the same
// conflict context (On-Foot vs On-Foot; In-Vehicle vs In-Vehicle). Persists
// immediately to OpenChaos.config.json. Returns false if `bind` is reserved or
// invalid. When non-null, *out_swapped receives the swapped action (or
// KB_MOD_COUNT if no conflict occurred).
bool KEYBINDS_set_modern(ModernAction action, KbmBind bind, ModernAction* out_swapped = nullptr);

KbmBind KEYBINDS_get_classic(ClassicAction action);
KbmBind KEYBINDS_get_classic_default(ClassicAction action);
// Assigns keyboard-only `bind` to `action`, swapping within KEYBIND_CTX_CLASSIC.
// Rejects mouse buttons, reserved keys, and invalid codes. Persists immediately.
// When non-null, *out_swapped receives the swapped action (or KB_CLS_COUNT).
bool KEYBINDS_set_classic(ClassicAction action, KbmBind bind, ClassicAction* out_swapped = nullptr);

// Reset bindings to defaults and persist immediately.
void KEYBINDS_reset_modern(void);
void KEYBINDS_reset_classic(void);
void KEYBINDS_reset_active_scheme(void);

// ---------------------------------------------------------------------------
// Unified runtime input queries (wrap input_frame keyboard & mouse APIs)
// ---------------------------------------------------------------------------

bool KEYBINDS_bind_held(KbmBind bind);
bool KEYBINDS_bind_just_pressed(KbmBind bind);
bool KEYBINDS_bind_press_pending(KbmBind bind);
void KEYBINDS_bind_consume(KbmBind bind);
void KEYBINDS_bind_force_release(KbmBind bind);

bool KEYBINDS_modern_held(ModernAction action);
bool KEYBINDS_modern_just_pressed(ModernAction action);
bool KEYBINDS_modern_press_pending(ModernAction action);
void KEYBINDS_modern_consume(ModernAction action);

bool KEYBINDS_classic_held(ClassicAction action);
bool KEYBINDS_classic_just_pressed(ClassicAction action);
bool KEYBINDS_classic_press_pending(ClassicAction action);
void KEYBINDS_classic_consume(ClassicAction action);

// Force-release all currently bound gameplay keys/mouse buttons across both
// schemes (called on level load and scheme switch).
void KEYBINDS_release_all_gameplay(void);

// ---------------------------------------------------------------------------
// Validation, token serialization & FONT2D-safe display names
// ---------------------------------------------------------------------------

// True for permanently reserved or out-of-range scancodes (KKEY_ESCAPE,
// KKEY_F1, <= 0, >= 256).
bool KEYBINDS_is_reserved_key(int kkey);

// Compact FONT2D-safe display label (e.g. "W", "L-Shift", "Space", "LMB",
// "RMB", "MMB", "Mouse 4", "Mouse 5", "Del", "PgDn", "<>", "Tilde", "---").
const char* KEYBINDS_format_bind(KbmBind bind);

// Readable config token (e.g. "KKEY_W", "KKEY_LSHIFT", "MBTN_LEFT", "MBTN_X1",
// "NONE"). Used for JSON persistence in OpenChaos.config.json.
const char* KEYBINDS_bind_to_token(KbmBind bind);
bool KEYBINDS_bind_from_token(const char* token, KbmBind* out_bind);

// ---------------------------------------------------------------------------
// Metadata & localized UI strings (static literals routed through LOC_own())
// ---------------------------------------------------------------------------

const KeybindActionInfo& KEYBINDS_modern_info(ModernAction action);
const KeybindActionInfo& KEYBINDS_classic_info(ClassicAction action);

const char* KEYBINDS_modern_label(ModernAction action);
const char* KEYBINDS_modern_hint(ModernAction action);
const char* KEYBINDS_classic_label(ClassicAction action);
const char* KEYBINDS_classic_hint(ClassicAction action);
const char* KEYBINDS_section_label(KeybindSection section);

// Live gamepad glyph token for the read-only Gamepad column in KBM Key
// Bindings (honors current gamepad bindings, weapon groups, Swap Sticks, and
// active Xbox/PlayStation icon style). Returns "" when no bound gamepad
// control maps to the action.
const char* KEYBINDS_modern_gp_glyph_token(ModernAction action);
const char* KEYBINDS_classic_gp_glyph_token(ClassicAction action);

// ---------------------------------------------------------------------------
// Gamepad keybinds, 5 custom weapon groups & stick role helpers
// (implemented in keybinds_gamepad.cpp)
// ---------------------------------------------------------------------------

enum GamepadAction {
    // On-Foot (14: 8 core + 6 weapon) — conflict context KEYBIND_CTX_GP_FOOT
    GP_FOOT_JUMP = 0,
    GP_FOOT_SPRINT,
    GP_FOOT_STEALTH,
    GP_FOOT_USE,
    GP_FOOT_TACTICAL,
    GP_FOOT_AIM,
    GP_FOOT_PUNCH,
    GP_FOOT_KICK,
    GP_FOOT_WEAPON_NEXT,
    GP_FOOT_WEAPON_GROUP_1,
    GP_FOOT_WEAPON_GROUP_2,
    GP_FOOT_WEAPON_GROUP_3,
    GP_FOOT_WEAPON_GROUP_4,
    GP_FOOT_WEAPON_GROUP_5,

    // In-Vehicle (4) — conflict context KEYBIND_CTX_GP_CAR (independent from On-Foot)
    GP_CAR_ACCEL,
    GP_CAR_REVERSE,
    GP_CAR_BRAKE,
    GP_CAR_SIREN,

    GP_ACT_COUNT
};

enum GamepadBindKind {
    GP_BIND_NONE = 0,
    GP_BIND_BTN = 1, // code = GBTN_* (0..16); -1 when GP_BIND_NONE
};

struct GamepadBind {
    using Kind = GamepadBindKind;
    using enum GamepadBindKind;

    Kind kind;
    int code;
};

inline bool operator==(const GamepadBind& a, const GamepadBind& b)
{
    if (a.kind != b.kind)
        return false;
    if (a.kind == GP_BIND_NONE)
        return true;
    return a.code == b.code;
}

inline bool operator!=(const GamepadBind& a, const GamepadBind& b)
{
    return !(a == b);
}

inline GamepadBind KEYBINDS_gp_make_none() { return { GP_BIND_NONE, -1 }; }
inline GamepadBind KEYBINDS_gp_make_btn(int gbtn) { return { GP_BIND_BTN, gbtn }; }

struct GamepadActionInfo {
    GamepadAction action;
    KeybindContext context;
    const char* section_label;
    const char* config_key;
    const char* label;
    const char* hint;
    GamepadBind default_bind;
};

// Number of customizable gamepad weapon groups (GP_FOOT_WEAPON_GROUP_1..5).
constexpr int GP_WEAPON_GROUP_COUNT = 5;

// Drawable items assignable to gamepad weapon groups, in canonical cycle order.
enum GamepadWeaponItem {
    GP_WITEM_FISTS = 0,
    GP_WITEM_PISTOL = 1,
    GP_WITEM_M16 = 2,
    GP_WITEM_SHOTGUN = 3,
    GP_WITEM_GRENADE = 4,
    GP_WITEM_BAT = 5,
    GP_WITEM_KNIFE = 6,
    GP_WITEM_EXPLOSIVES = 7,
    GP_WITEM_WIRE_CUTTER = 8,
    GP_WITEM_COUNT = 9
};

struct GamepadWeaponItemInfo {
    GamepadWeaponItem item;
    int32_t special_type; // SPECIAL_* from things/items/special.h
    const char* token; // JSON config token (e.g. "fists", "pistol")
    const char* label; // English display label (pass through LOC_own or use KEYBINDS_gp_weapon_item_label)
};

// Load gamepad bindings and weapon groups from OpenChaos.config.json (called
// from KEYBINDS_init() and lazily by runtime getters).
void KEYBINDS_gp_init(void);

// Metadata & validation.
const GamepadActionInfo& KEYBINDS_gp_info(GamepadAction act);
GamepadBind KEYBINDS_gp_get_default(GamepadAction act);
// True for permanently reserved system buttons (GBTN_SELECT, GBTN_GUIDE, GBTN_START).
bool KEYBINDS_gp_is_reserved_btn(int gbtn);
// True for bindable common gamepad buttons (0..16 excluding reserved buttons).
bool KEYBINDS_gp_is_valid_btn(int gbtn);

// Localized UI strings (static literals routed through LOC_own()).
const char* KEYBINDS_gp_label(GamepadAction act);
const char* KEYBINDS_gp_hint(GamepadAction act);
const char* KEYBINDS_gp_section_label(GamepadAction act);
const char* KEYBINDS_gp_weapon_item_label(GamepadWeaponItem item);

// Binding access, context-scoped conflict swap & reset.
GamepadBind KEYBINDS_gp_get(GamepadAction act);
// Assigns `bind` to `act`, swapping with any conflicting action in the same
// KeybindContext (GP_FOOT vs GP_CAR). Setting GP_BIND_NONE never swaps. Drains
// press_pending on old/new/swapped buttons and persists immediately to
// OpenChaos.config.json. Returns false if `act` or `bind` is invalid/reserved.
// When non-null, *out_swapped receives the swapped action (or GP_ACT_COUNT).
bool KEYBINDS_gp_set(GamepadAction act, GamepadBind bind, GamepadAction* out_swapped = nullptr);
// Resets both gamepad button bindings AND all 5 weapon groups to defaults.
void KEYBINDS_gp_reset_defaults(void);
// Resets only gamepad button bindings to defaults (keeps weapon groups).
void KEYBINDS_gp_reset_bindings_only(void);

// Weapon groups (group_idx in 0..GP_WEAPON_GROUP_COUNT-1).
const GamepadWeaponItemInfo& KEYBINDS_gp_weapon_item_info(GamepadWeaponItem item);
const char* KEYBINDS_gp_group_config_key(int group_idx);
uint16_t KEYBINDS_gp_group_get_default_mask(int group_idx);
uint16_t KEYBINDS_gp_group_get_mask(int group_idx);
void KEYBINDS_gp_group_set_mask(int group_idx, uint16_t mask);
void KEYBINDS_gp_group_toggle_item(int group_idx, GamepadWeaponItem item);
void KEYBINDS_gp_group_clear(int group_idx);
void KEYBINDS_gp_groups_reset_defaults(void);
// Returns the first group index (0..4) whose mask contains `item` AND whose
// GP_FOOT_WEAPON_GROUP_* action is currently bound, or -1 if none.
int KEYBINDS_gp_find_group_for_item(GamepadWeaponItem item);

// Token serialization, glyph lookup & summary formatting.
const char* KEYBINDS_gp_bind_to_token(GamepadBind bind);
bool KEYBINDS_gp_token_to_bind(const char* token, GamepadBind* out);
// Maps `bind` to the active controller style's input_prompt_map.cpp glyph id
// (e.g. "xb_a" / "ps_cross"), or "" when unbound or no glyph exists.
const char* KEYBINDS_gp_bind_to_glyph_token(GamepadBind bind);
// Concise comma-separated list of enabled items in canonical order, or "" if empty.
std::string KEYBINDS_gp_group_summary(int group_idx, bool localize = true);

// Unified runtime gamepad input queries (wrap input_frame gamepad APIs).
bool KEYBINDS_gp_held(GamepadAction act);
bool KEYBINDS_gp_just_pressed(GamepadAction act);
bool KEYBINDS_gp_just_released(GamepadAction act);
bool KEYBINDS_gp_press_pending(GamepadAction act);
void KEYBINDS_gp_consume(GamepadAction act);
// Returns GTRIG_L2 if bound to GBTN_L2_DIGITAL, GTRIG_R2 if bound to
// GBTN_R2_DIGITAL, or -1 otherwise.
int KEYBINDS_gp_trigger_code(GamepadAction act);

// Returns GAXIS_LEFT normally, or GAXIS_RIGHT when Swap Sticks is enabled.
int KEYBINDS_gp_move_stick(void);

// Returns GAXIS_RIGHT normally, or GAXIS_LEFT when Swap Sticks is enabled.
int KEYBINDS_gp_look_stick(void);
