// Gamepad Keybinding & Custom Weapon Groups Module.
// See keybinds.h for public API and docs/gamepad_controls_spec.md for design.

#include "keybinds/keybinds.h"

#include "engine/input/input_frame.h" // input_btn_*
#include "engine/io/oc_config.h" // OC_CONFIG_get/set_string, OC_CONFIG_get/set_string_list
#include "game/action_map/input_codes.h" // GBTN_*, GTRIG_*, GAXIS_*, GBTN_COMMON_COUNT
#include "localization/localization.h" // LOC_own
#include "settings/settings.h" // SETTINGS_get_swap_sticks
#include "things/items/special.h" // SPECIAL_*
#include "ui/input_glyphs/input_glyphs.h" // input_glyph_active_gamepad_device

#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// Expected catalog sizes verified at compile time.
constexpr int GP_EXPECTED_ACTION_COUNT = 18;
constexpr int GP_EXPECTED_WITEM_COUNT = 9;

// Sentinel returned when an action is not bound to an analog trigger or no
// bound weapon group contains a queried item.
constexpr int GP_NO_TRIGGER = -1;
constexpr int GP_NO_GROUP = -1;

// Bitmask covering all valid GamepadWeaponItem bits (0..GP_WITEM_COUNT-1).
constexpr uint16_t GP_WEAPON_GROUP_VALID_MASK = static_cast<uint16_t>((1u << GP_WITEM_COUNT) - 1u);

// Config section names and token literals in OpenChaos.config.json.
constexpr const char* CFG_SEC_GP_BINDS = "keybinds_gamepad";
constexpr const char* CFG_SEC_GP_GROUPS = "gamepad_weapon_groups";
constexpr const char* GP_BIND_TOKEN_NONE = "NONE";

constexpr const char* k_gp_group_keys[GP_WEAPON_GROUP_COUNT] = {
    "group_1",
    "group_2",
    "group_3",
    "group_4",
    "group_5",
};

// ---------------------------------------------------------------------------
// Button token & glyph tables (indices 0..GBTN_COMMON_COUNT-1)
// ---------------------------------------------------------------------------

struct GamepadBtnEntry {
    int code;
    const char* token; // Canonical JSON config token
    const char* alias; // Optional alternate JSON token
    const char* glyph_xbox; // input_prompt_map.cpp id for Xbox/generic atlas
    const char* glyph_ps; // input_prompt_map.cpp id for PlayStation atlas
};

constexpr GamepadBtnEntry k_gp_btn_table[GBTN_COMMON_COUNT] = {
    { GBTN_SOUTH, "GBTN_SOUTH", nullptr, "xb_a", "ps_cross" },
    { GBTN_EAST, "GBTN_EAST", nullptr, "xb_b", "ps_circle" },
    { GBTN_WEST, "GBTN_WEST", nullptr, "xb_x", "ps_square" },
    { GBTN_NORTH, "GBTN_NORTH", nullptr, "xb_y", "ps_triangle" },
    { GBTN_SELECT, "GBTN_SELECT", nullptr, "xb_select", "ps_select" },
    { GBTN_GUIDE, "GBTN_GUIDE", nullptr, "", "" },
    { GBTN_START, "GBTN_START", nullptr, "xb_start", "ps_start" },
    { GBTN_L3, "GBTN_L3", nullptr, "xb_ls_press", "ps_l3" },
    { GBTN_R3, "GBTN_R3", nullptr, "xb_rs_press", "ps_r3" },
    { GBTN_L1, "GBTN_L1", nullptr, "xb_lb", "ps_l1" },
    { GBTN_R1, "GBTN_R1", nullptr, "xb_rb", "ps_r1" },
    { GBTN_DPAD_UP, "GBTN_DPAD_UP", nullptr, "xb_dpad_up", "ps_dpad_up" },
    { GBTN_DPAD_DOWN, "GBTN_DPAD_DOWN", nullptr, "xb_dpad_down", "ps_dpad_down" },
    { GBTN_DPAD_LEFT, "GBTN_DPAD_LEFT", nullptr, "xb_dpad_left", "ps_dpad_left" },
    { GBTN_DPAD_RIGHT, "GBTN_DPAD_RIGHT", nullptr, "xb_dpad_right", "ps_dpad_right" },
    { GBTN_L2_DIGITAL, "GBTN_L2", "GBTN_L2_DIGITAL", "xb_lt", "ps_l2" },
    { GBTN_R2_DIGITAL, "GBTN_R2", "GBTN_R2_DIGITAL", "xb_rt", "ps_r2" },
};

// ---------------------------------------------------------------------------
// Gamepad action catalog (18 actions: 14 On-Foot + 4 In-Vehicle)
// ---------------------------------------------------------------------------

constexpr GamepadActionInfo k_gp_action_info[GP_ACT_COUNT] = {
    // On-Foot: core (8)
    { GP_FOOT_JUMP, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_jump",
        "Jump",
        "Jump, grab ledges, or backflip while backing away.",
        { GP_BIND_BTN, GBTN_SOUTH } },
    { GP_FOOT_SPRINT, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_sprint",
        "Sprint",
        "Press while running to toggle sprint.",
        { GP_BIND_BTN, GBTN_L3 } },
    { GP_FOOT_STEALTH, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_stealth",
        "Stealth / Crouch",
        "Hold from standstill to crouch and crawl.",
        { GP_BIND_BTN, GBTN_NORTH } },
    { GP_FOOT_USE, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_use",
        "Use / Interact",
        "Enter/exit car, pick up, arrest, search (hold), wall hug, switch fight target.",
        { GP_BIND_BTN, GBTN_WEST } },
    { GP_FOOT_TACTICAL, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_tactical",
        "Slow Walk / Roll",
        "Hold to walk quietly; tap while moving to roll (exits fighting stance).",
        { GP_BIND_BTN, GBTN_L2_DIGITAL } },
    { GP_FOOT_AIM, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_aim",
        "Zoom / Aim",
        "Hold to zoom in and look or aim with the look stick.",
        { GP_BIND_BTN, GBTN_L1 } },
    { GP_FOOT_PUNCH, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_punch",
        "Punch / Shoot",
        "Punch, grapple, fire weapon, or pull pin & throw grenade.",
        { GP_BIND_BTN, GBTN_R2_DIGITAL } },
    { GP_FOOT_KICK, KEYBIND_CTX_GP_FOOT, "ON FOOT", "foot_kick",
        "Kick",
        "Kick, sliding kick while running, flying kick in mid-air, or stomp.",
        { GP_BIND_BTN, GBTN_R1 } },

    // On-Foot: weapons (6)
    { GP_FOOT_WEAPON_NEXT, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_next",
        "Next Weapon (All)",
        "Tap to switch to next carried weapon; hold + D-Pad Up/Down to scroll inventory.",
        { GP_BIND_BTN, GBTN_R3 } },
    { GP_FOOT_WEAPON_GROUP_1, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_group_1",
        "Weapon Group 1",
        "Cycle owned items assigned to Weapon Group 1.",
        { GP_BIND_BTN, GBTN_EAST } },
    { GP_FOOT_WEAPON_GROUP_2, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_group_2",
        "Weapon Group 2",
        "Cycle owned items assigned to Weapon Group 2.",
        { GP_BIND_BTN, GBTN_DPAD_UP } },
    { GP_FOOT_WEAPON_GROUP_3, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_group_3",
        "Weapon Group 3",
        "Cycle owned items assigned to Weapon Group 3.",
        { GP_BIND_BTN, GBTN_DPAD_LEFT } },
    { GP_FOOT_WEAPON_GROUP_4, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_group_4",
        "Weapon Group 4",
        "Cycle owned items assigned to Weapon Group 4.",
        { GP_BIND_BTN, GBTN_DPAD_RIGHT } },
    { GP_FOOT_WEAPON_GROUP_5, KEYBIND_CTX_GP_FOOT, "WEAPONS", "foot_weapon_group_5",
        "Weapon Group 5",
        "Cycle owned items assigned to Weapon Group 5.",
        { GP_BIND_BTN, GBTN_DPAD_DOWN } },

    // In-Vehicle (4)
    { GP_CAR_ACCEL, KEYBIND_CTX_GP_CAR, "IN VEHICLE", "car_accel",
        "Accelerate",
        "Drive forward (analog throttle when bound to a trigger).",
        { GP_BIND_BTN, GBTN_R2_DIGITAL } },
    { GP_CAR_REVERSE, KEYBIND_CTX_GP_CAR, "IN VEHICLE", "car_reverse",
        "Reverse",
        "Slow down and reverse.",
        { GP_BIND_BTN, GBTN_L2_DIGITAL } },
    { GP_CAR_BRAKE, KEYBIND_CTX_GP_CAR, "IN VEHICLE", "car_brake",
        "Brake / Handbrake",
        "Hard brake / handbrake slide turn.",
        { GP_BIND_BTN, GBTN_L1 } },
    { GP_CAR_SIREN, KEYBIND_CTX_GP_CAR, "IN VEHICLE", "car_siren",
        "Siren",
        "Toggle emergency siren and beacon on police cars / ambulances.",
        { GP_BIND_BTN, GBTN_NORTH } },
};

// ---------------------------------------------------------------------------
// Weapon items & default 5 weapon groups (canonical cycle order 0..8)
// ---------------------------------------------------------------------------

constexpr uint16_t gp_weapon_item_bit(GamepadWeaponItem item)
{
    return static_cast<uint16_t>(1u << static_cast<unsigned>(item));
}

constexpr GamepadWeaponItemInfo k_gp_weapon_items[GP_WITEM_COUNT] = {
    { GP_WITEM_FISTS, SPECIAL_NONE, "fists", "Fists / Holster" },
    { GP_WITEM_PISTOL, SPECIAL_GUN, "pistol", "Pistol" },
    { GP_WITEM_M16, SPECIAL_AK47, "m16", "M16" },
    { GP_WITEM_SHOTGUN, SPECIAL_SHOTGUN, "shotgun", "Shotgun" },
    { GP_WITEM_GRENADE, SPECIAL_GRENADE, "grenade", "Grenade" },
    { GP_WITEM_BAT, SPECIAL_BASEBALLBAT, "bat", "Baseball Bat" },
    { GP_WITEM_KNIFE, SPECIAL_KNIFE, "knife", "Knife" },
    { GP_WITEM_EXPLOSIVES, SPECIAL_EXPLOSIVES, "explosives", "Explosives" },
    { GP_WITEM_WIRE_CUTTER, SPECIAL_WIRE_CUTTER, "wire_cutter", "Wire Cutter" },
};

constexpr uint16_t k_gp_group_default_masks[GP_WEAPON_GROUP_COUNT] = {
    // Group 1 (B / Circle): Melee / Holster
    static_cast<uint16_t>(gp_weapon_item_bit(GP_WITEM_FISTS)
        | gp_weapon_item_bit(GP_WITEM_BAT)
        | gp_weapon_item_bit(GP_WITEM_KNIFE)),
    // Group 2 (D-Pad Up): Pistol
    gp_weapon_item_bit(GP_WITEM_PISTOL),
    // Group 3 (D-Pad Left): M16
    gp_weapon_item_bit(GP_WITEM_M16),
    // Group 4 (D-Pad Right): Shotgun
    gp_weapon_item_bit(GP_WITEM_SHOTGUN),
    // Group 5 (D-Pad Down): Explosives & Utility
    static_cast<uint16_t>(gp_weapon_item_bit(GP_WITEM_GRENADE)
        | gp_weapon_item_bit(GP_WITEM_EXPLOSIVES)
        | gp_weapon_item_bit(GP_WITEM_WIRE_CUTTER)),
};

static_assert(GP_ACT_COUNT == GP_EXPECTED_ACTION_COUNT,
    "Gamepad action catalog must have 18 actions (14 On-Foot + 4 In-Vehicle)");
static_assert(GP_WITEM_COUNT == GP_EXPECTED_WITEM_COUNT,
    "Gamepad weapon item catalog must have 9 items in canonical order");
static_assert(GP_FOOT_WEAPON_GROUP_1 + GP_WEAPON_GROUP_COUNT - 1 == GP_FOOT_WEAPON_GROUP_5,
    "GP_FOOT_WEAPON_GROUP_1..5 must be contiguous in GamepadAction");

// ---------------------------------------------------------------------------
// Runtime state & helpers
// ---------------------------------------------------------------------------

bool s_gp_loaded = false;
GamepadBind s_gp_binds[GP_ACT_COUNT];
uint16_t s_gp_group_masks[GP_WEAPON_GROUP_COUNT];

bool ascii_iequals(const char* a, const char* b)
{
    if (!a || !b)
        return false;
    while (*a && *b) {
        if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b)))
            return false;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

bool gp_action_valid(GamepadAction act)
{
    return act >= 0 && act < GP_ACT_COUNT;
}

bool gp_group_valid(int group_idx)
{
    return group_idx >= 0 && group_idx < GP_WEAPON_GROUP_COUNT;
}

bool gp_weapon_item_valid(GamepadWeaponItem item)
{
    return item >= 0 && item < GP_WITEM_COUNT;
}

const GamepadBtnEntry* find_gp_btn_by_code(int gbtn)
{
    if (gbtn < 0 || gbtn >= GBTN_COMMON_COUNT)
        return nullptr;
    return &k_gp_btn_table[gbtn];
}

const GamepadBtnEntry* find_gp_btn_by_token(const char* token)
{
    if (!token || !token[0])
        return nullptr;
    for (const auto& entry : k_gp_btn_table) {
        if (ascii_iequals(token, entry.token)
            || (entry.alias && ascii_iequals(token, entry.alias))) {
            return &entry;
        }
    }
    return nullptr;
}

const GamepadWeaponItemInfo* find_weapon_item_by_token(const char* token)
{
    if (!token || !token[0])
        return nullptr;
    for (const auto& entry : k_gp_weapon_items) {
        if (ascii_iequals(token, entry.token))
            return &entry;
    }
    return nullptr;
}

bool is_gp_bind_valid(GamepadBind bind)
{
    switch (bind.kind) {
    case GP_BIND_NONE:
        return true;
    case GP_BIND_BTN:
        return KEYBINDS_gp_is_valid_btn(bind.code);
    default:
        return false;
    }
}

void drain_gp_bind(GamepadBind bind)
{
    if (bind.kind == GP_BIND_BTN && bind.code >= 0 && bind.code < GBTN_COMMON_COUNT)
        input_btn_consume(bind.code);
}

void ensure_gp_loaded()
{
    if (!s_gp_loaded)
        KEYBINDS_gp_init();
}

void save_gp_group(int group_idx)
{
    if (!gp_group_valid(group_idx))
        return;
    const uint16_t mask = s_gp_group_masks[group_idx];
    std::vector<std::string> tokens;
    tokens.reserve(GP_WITEM_COUNT);
    for (int i = 0; i < GP_WITEM_COUNT; ++i) {
        const GamepadWeaponItem item = static_cast<GamepadWeaponItem>(i);
        if ((mask & gp_weapon_item_bit(item)) != 0)
            tokens.emplace_back(k_gp_weapon_items[i].token);
    }
    OC_CONFIG_set_string_list(CFG_SEC_GP_GROUPS, k_gp_group_keys[group_idx], tokens);
}

} // namespace

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

void KEYBINDS_gp_init(void)
{
    s_gp_loaded = true;

    for (int i = 0; i < GP_ACT_COUNT; ++i) {
        const GamepadBind def_bind = k_gp_action_info[i].default_bind;
        const char* def_tok = KEYBINDS_gp_bind_to_token(def_bind);
        const std::string tok = OC_CONFIG_get_string(CFG_SEC_GP_BINDS, k_gp_action_info[i].config_key, def_tok);
        GamepadBind parsed = KEYBINDS_gp_make_none();
        if (KEYBINDS_gp_token_to_bind(tok.c_str(), &parsed) && is_gp_bind_valid(parsed)) {
            s_gp_binds[i] = (parsed.kind == GP_BIND_NONE) ? KEYBINDS_gp_make_none() : parsed;
        } else {
            fprintf(stderr, "keybinds_gamepad: invalid/reserved bind %s=\"%s\", falling back to %s\n",
                k_gp_action_info[i].config_key, tok.c_str(), def_tok);
            s_gp_binds[i] = def_bind;
        }
    }

    for (int g = 0; g < GP_WEAPON_GROUP_COUNT; ++g) {
        std::vector<std::string> tokens;
        if (!OC_CONFIG_get_string_list(CFG_SEC_GP_GROUPS, k_gp_group_keys[g], tokens)) {
            s_gp_group_masks[g] = k_gp_group_default_masks[g];
            continue;
        }

        // Preserve intentionally saved empty arrays (mask == 0); ignore unknown
        // item tokens with a warning.
        uint16_t mask = 0;
        for (const std::string& tok : tokens) {
            const GamepadWeaponItemInfo* info = find_weapon_item_by_token(tok.c_str());
            if (info) {
                mask = static_cast<uint16_t>(mask | gp_weapon_item_bit(info->item));
            } else {
                fprintf(stderr, "keybinds_gamepad: unknown weapon item \"%s\" in %s.%s, ignoring\n",
                    tok.c_str(), CFG_SEC_GP_GROUPS, k_gp_group_keys[g]);
            }
        }
        s_gp_group_masks[g] = mask;
    }
}

// ---------------------------------------------------------------------------
// Metadata & validation
// ---------------------------------------------------------------------------

const GamepadActionInfo& KEYBINDS_gp_info(GamepadAction act)
{
    if (!gp_action_valid(act))
        return k_gp_action_info[0];
    return k_gp_action_info[act];
}

GamepadBind KEYBINDS_gp_get_default(GamepadAction act)
{
    if (!gp_action_valid(act))
        return KEYBINDS_gp_make_none();
    return k_gp_action_info[act].default_bind;
}

bool KEYBINDS_gp_is_reserved_btn(int gbtn)
{
    return gbtn == GBTN_SELECT || gbtn == GBTN_GUIDE || gbtn == GBTN_START;
}

bool KEYBINDS_gp_is_valid_btn(int gbtn)
{
    if (gbtn < 0 || gbtn >= GBTN_COMMON_COUNT)
        return false;
    return !KEYBINDS_gp_is_reserved_btn(gbtn);
}

// ---------------------------------------------------------------------------
// Localized UI strings (static literals routed through LOC_own())
// ---------------------------------------------------------------------------

const char* KEYBINDS_gp_label(GamepadAction act)
{
    switch (act) {
    case GP_FOOT_JUMP:
        return LOC_own("Jump");
    case GP_FOOT_SPRINT:
        return LOC_own("Sprint");
    case GP_FOOT_STEALTH:
        return LOC_own("Stealth / Crouch");
    case GP_FOOT_USE:
        return LOC_own("Use / Interact");
    case GP_FOOT_TACTICAL:
        return LOC_own("Slow Walk / Roll");
    case GP_FOOT_AIM:
        return LOC_own("Zoom / Aim");
    case GP_FOOT_PUNCH:
        return LOC_own("Punch / Shoot");
    case GP_FOOT_KICK:
        return LOC_own("Kick");
    case GP_FOOT_WEAPON_NEXT:
        return LOC_own("Next Weapon (All)");
    case GP_FOOT_WEAPON_GROUP_1:
        return LOC_own("Weapon Group 1");
    case GP_FOOT_WEAPON_GROUP_2:
        return LOC_own("Weapon Group 2");
    case GP_FOOT_WEAPON_GROUP_3:
        return LOC_own("Weapon Group 3");
    case GP_FOOT_WEAPON_GROUP_4:
        return LOC_own("Weapon Group 4");
    case GP_FOOT_WEAPON_GROUP_5:
        return LOC_own("Weapon Group 5");
    case GP_CAR_ACCEL:
        return LOC_own("Accelerate");
    case GP_CAR_REVERSE:
        return LOC_own("Reverse");
    case GP_CAR_BRAKE:
        return LOC_own("Brake / Handbrake");
    case GP_CAR_SIREN:
        return LOC_own("Siren");
    default:
        return "";
    }
}

const char* KEYBINDS_gp_hint(GamepadAction act)
{
    switch (act) {
    case GP_FOOT_JUMP:
        return LOC_own("Jump, grab ledges, or backflip while backing away.");
    case GP_FOOT_SPRINT:
        return LOC_own("Press while running to toggle sprint.");
    case GP_FOOT_STEALTH:
        return LOC_own("Hold from standstill to crouch and crawl.");
    case GP_FOOT_USE:
        return LOC_own("Enter/exit car, pick up, arrest, search (hold), wall hug, switch fight target.");
    case GP_FOOT_TACTICAL:
        return LOC_own("Hold to walk quietly; tap while moving to roll (exits fighting stance).");
    case GP_FOOT_AIM:
        return LOC_own("Hold to zoom in and look or aim with the look stick.");
    case GP_FOOT_PUNCH:
        return LOC_own("Punch, grapple, fire weapon, or pull pin & throw grenade.");
    case GP_FOOT_KICK:
        return LOC_own("Kick, sliding kick while running, flying kick in mid-air, or stomp.");
    case GP_FOOT_WEAPON_NEXT:
        return LOC_own("Tap to switch to next carried weapon; hold + D-Pad Up/Down to scroll inventory.");
    case GP_FOOT_WEAPON_GROUP_1:
        return LOC_own("Cycle owned items assigned to Weapon Group 1.");
    case GP_FOOT_WEAPON_GROUP_2:
        return LOC_own("Cycle owned items assigned to Weapon Group 2.");
    case GP_FOOT_WEAPON_GROUP_3:
        return LOC_own("Cycle owned items assigned to Weapon Group 3.");
    case GP_FOOT_WEAPON_GROUP_4:
        return LOC_own("Cycle owned items assigned to Weapon Group 4.");
    case GP_FOOT_WEAPON_GROUP_5:
        return LOC_own("Cycle owned items assigned to Weapon Group 5.");
    case GP_CAR_ACCEL:
        return LOC_own("Drive forward (analog throttle when bound to a trigger).");
    case GP_CAR_REVERSE:
        return LOC_own("Slow down and reverse.");
    case GP_CAR_BRAKE:
        return LOC_own("Hard brake / handbrake slide turn.");
    case GP_CAR_SIREN:
        return LOC_own("Toggle emergency siren and beacon on police cars / ambulances.");
    default:
        return "";
    }
}

const char* KEYBINDS_gp_section_label(GamepadAction act)
{
    if (!gp_action_valid(act))
        return "";
    if (act >= GP_CAR_ACCEL)
        return LOC_own("IN VEHICLE");
    if (act >= GP_FOOT_WEAPON_NEXT)
        return LOC_own("WEAPONS");
    return LOC_own("ON FOOT");
}

const char* KEYBINDS_gp_weapon_item_label(GamepadWeaponItem item)
{
    switch (item) {
    case GP_WITEM_FISTS:
        return LOC_own("Fists / Holster");
    case GP_WITEM_PISTOL:
        return LOC_own("Pistol");
    case GP_WITEM_M16:
        return LOC_own("M16");
    case GP_WITEM_SHOTGUN:
        return LOC_own("Shotgun");
    case GP_WITEM_GRENADE:
        return LOC_own("Grenade");
    case GP_WITEM_BAT:
        return LOC_own("Baseball Bat");
    case GP_WITEM_KNIFE:
        return LOC_own("Knife");
    case GP_WITEM_EXPLOSIVES:
        return LOC_own("Explosives");
    case GP_WITEM_WIRE_CUTTER:
        return LOC_own("Wire Cutter");
    default:
        return "";
    }
}

// ---------------------------------------------------------------------------
// Binding access, context-scoped swap & reset
// ---------------------------------------------------------------------------

GamepadBind KEYBINDS_gp_get(GamepadAction act)
{
    ensure_gp_loaded();
    if (!gp_action_valid(act))
        return KEYBINDS_gp_make_none();
    return s_gp_binds[act];
}

bool KEYBINDS_gp_set(GamepadAction act, GamepadBind bind, GamepadAction* out_swapped)
{
    ensure_gp_loaded();
    if (out_swapped)
        *out_swapped = GP_ACT_COUNT;
    if (!gp_action_valid(act))
        return false;
    if (!is_gp_bind_valid(bind))
        return false;

    if (bind.kind == GP_BIND_NONE)
        bind = KEYBINDS_gp_make_none();

    const GamepadBind old_bind = s_gp_binds[act];
    if (old_bind == bind) {
        drain_gp_bind(bind);
        return true;
    }

    // Drain press_pending on old and new buttons so stale edges never leak.
    drain_gp_bind(old_bind);
    drain_gp_bind(bind);

    if (bind.kind != GP_BIND_NONE) {
        const KeybindContext ctx = k_gp_action_info[act].context;
        bool swapped_first = false;
        for (int i = 0; i < GP_ACT_COUNT; ++i) {
            if (i == act)
                continue;
            if (k_gp_action_info[i].context != ctx)
                continue;
            if (s_gp_binds[i] == bind) {
                drain_gp_bind(s_gp_binds[i]);
                s_gp_binds[i] = swapped_first ? KEYBINDS_gp_make_none() : old_bind;
                if (!swapped_first) {
                    swapped_first = true;
                    if (out_swapped)
                        *out_swapped = static_cast<GamepadAction>(i);
                }
                OC_CONFIG_set_string(CFG_SEC_GP_BINDS, k_gp_action_info[i].config_key,
                    KEYBINDS_gp_bind_to_token(s_gp_binds[i]));
            }
        }
    }

    s_gp_binds[act] = bind;
    OC_CONFIG_set_string(CFG_SEC_GP_BINDS, k_gp_action_info[act].config_key,
        KEYBINDS_gp_bind_to_token(bind));
    return true;
}

void KEYBINDS_gp_reset_bindings_only(void)
{
    ensure_gp_loaded();
    for (int i = 0; i < GP_ACT_COUNT; ++i) {
        drain_gp_bind(s_gp_binds[i]);
        s_gp_binds[i] = k_gp_action_info[i].default_bind;
        drain_gp_bind(s_gp_binds[i]);
        OC_CONFIG_set_string(CFG_SEC_GP_BINDS, k_gp_action_info[i].config_key,
            KEYBINDS_gp_bind_to_token(s_gp_binds[i]));
    }
}

void KEYBINDS_gp_reset_defaults(void)
{
    KEYBINDS_gp_reset_bindings_only();
    KEYBINDS_gp_groups_reset_defaults();
}

// ---------------------------------------------------------------------------
// Weapon groups
// ---------------------------------------------------------------------------

const GamepadWeaponItemInfo& KEYBINDS_gp_weapon_item_info(GamepadWeaponItem item)
{
    if (!gp_weapon_item_valid(item))
        return k_gp_weapon_items[0];
    return k_gp_weapon_items[item];
}

const char* KEYBINDS_gp_group_config_key(int group_idx)
{
    if (!gp_group_valid(group_idx))
        return nullptr;
    return k_gp_group_keys[group_idx];
}

uint16_t KEYBINDS_gp_group_get_default_mask(int group_idx)
{
    if (!gp_group_valid(group_idx))
        return 0;
    return k_gp_group_default_masks[group_idx];
}

uint16_t KEYBINDS_gp_group_get_mask(int group_idx)
{
    ensure_gp_loaded();
    if (!gp_group_valid(group_idx))
        return 0;
    return s_gp_group_masks[group_idx];
}

void KEYBINDS_gp_group_set_mask(int group_idx, uint16_t mask)
{
    ensure_gp_loaded();
    if (!gp_group_valid(group_idx))
        return;
    s_gp_group_masks[group_idx] = static_cast<uint16_t>(mask & GP_WEAPON_GROUP_VALID_MASK);
    save_gp_group(group_idx);
}

void KEYBINDS_gp_group_toggle_item(int group_idx, GamepadWeaponItem item)
{
    ensure_gp_loaded();
    if (!gp_group_valid(group_idx) || !gp_weapon_item_valid(item))
        return;
    const uint16_t next = static_cast<uint16_t>(s_gp_group_masks[group_idx] ^ gp_weapon_item_bit(item));
    KEYBINDS_gp_group_set_mask(group_idx, next);
}

void KEYBINDS_gp_group_clear(int group_idx)
{
    KEYBINDS_gp_group_set_mask(group_idx, 0);
}

void KEYBINDS_gp_groups_reset_defaults(void)
{
    ensure_gp_loaded();
    for (int g = 0; g < GP_WEAPON_GROUP_COUNT; ++g) {
        s_gp_group_masks[g] = k_gp_group_default_masks[g];
        save_gp_group(g);
    }
}

int KEYBINDS_gp_find_group_for_item(GamepadWeaponItem item)
{
    ensure_gp_loaded();
    if (!gp_weapon_item_valid(item))
        return GP_NO_GROUP;
    const uint16_t bit = gp_weapon_item_bit(item);
    for (int g = 0; g < GP_WEAPON_GROUP_COUNT; ++g) {
        const GamepadAction act = static_cast<GamepadAction>(GP_FOOT_WEAPON_GROUP_1 + g);
        if ((s_gp_group_masks[g] & bit) != 0 && s_gp_binds[act].kind == GP_BIND_BTN)
            return g;
    }
    return GP_NO_GROUP;
}

// ---------------------------------------------------------------------------
// Token serialization, glyph lookup & summary formatting
// ---------------------------------------------------------------------------

const char* KEYBINDS_gp_bind_to_token(GamepadBind bind)
{
    if (bind.kind != GP_BIND_BTN)
        return GP_BIND_TOKEN_NONE;
    const GamepadBtnEntry* entry = find_gp_btn_by_code(bind.code);
    return entry ? entry->token : GP_BIND_TOKEN_NONE;
}

bool KEYBINDS_gp_token_to_bind(const char* token, GamepadBind* out)
{
    if (!token || !token[0] || !out)
        return false;

    if (ascii_iequals(token, GP_BIND_TOKEN_NONE)) {
        *out = KEYBINDS_gp_make_none();
        return true;
    }
    if (const GamepadBtnEntry* entry = find_gp_btn_by_token(token)) {
        *out = KEYBINDS_gp_make_btn(entry->code);
        return true;
    }
    return false;
}

const char* KEYBINDS_gp_bind_to_glyph_token(GamepadBind bind)
{
    if (bind.kind != GP_BIND_BTN)
        return "";
    const GamepadBtnEntry* entry = find_gp_btn_by_code(bind.code);
    if (!entry)
        return "";
    return (input_glyph_active_gamepad_device() == GLYPH_DEV_PS)
        ? entry->glyph_ps
        : entry->glyph_xbox;
}

std::string KEYBINDS_gp_group_summary(int group_idx, bool localize)
{
    ensure_gp_loaded();
    if (!gp_group_valid(group_idx))
        return {};

    const uint16_t mask = s_gp_group_masks[group_idx];
    std::string result;
    for (int i = 0; i < GP_WITEM_COUNT; ++i) {
        const GamepadWeaponItem item = static_cast<GamepadWeaponItem>(i);
        if ((mask & gp_weapon_item_bit(item)) == 0)
            continue;
        if (!result.empty())
            result += ", ";
        result += localize ? KEYBINDS_gp_weapon_item_label(item) : k_gp_weapon_items[i].label;
    }
    return result;
}

// ---------------------------------------------------------------------------
// Unified runtime gamepad input queries
// ---------------------------------------------------------------------------

bool KEYBINDS_gp_held(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind != GP_BIND_BTN || b.code < 0 || b.code >= GBTN_COMMON_COUNT)
        return false;
    return input_btn_held(b.code);
}

bool KEYBINDS_gp_just_pressed(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind != GP_BIND_BTN || b.code < 0 || b.code >= GBTN_COMMON_COUNT)
        return false;
    return input_btn_just_pressed(b.code);
}

bool KEYBINDS_gp_just_released(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind != GP_BIND_BTN || b.code < 0 || b.code >= GBTN_COMMON_COUNT)
        return false;
    return input_btn_just_released(b.code);
}

bool KEYBINDS_gp_press_pending(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind != GP_BIND_BTN || b.code < 0 || b.code >= GBTN_COMMON_COUNT)
        return false;
    return input_btn_press_pending(b.code);
}

void KEYBINDS_gp_consume(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind == GP_BIND_BTN && b.code >= 0 && b.code < GBTN_COMMON_COUNT)
        input_btn_consume(b.code);
}

int KEYBINDS_gp_trigger_code(GamepadAction act)
{
    const GamepadBind b = KEYBINDS_gp_get(act);
    if (b.kind != GP_BIND_BTN)
        return GP_NO_TRIGGER;
    if (b.code == GBTN_L2_DIGITAL)
        return GTRIG_L2;
    if (b.code == GBTN_R2_DIGITAL)
        return GTRIG_R2;
    return GP_NO_TRIGGER;
}

// ---------------------------------------------------------------------------
// Gamepad stick role helpers (Swap Sticks setting)
// ---------------------------------------------------------------------------

int KEYBINDS_gp_move_stick(void)
{
    return SETTINGS_get_swap_sticks() ? GAXIS_RIGHT : GAXIS_LEFT;
}

int KEYBINDS_gp_look_stick(void)
{
    return SETTINGS_get_swap_sticks() ? GAXIS_LEFT : GAXIS_RIGHT;
}
