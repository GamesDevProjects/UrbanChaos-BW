#if OC_ENABLE_TEST_SUITE

#include "testing/test_runner.h"

#include "ai/mav.h"
#include "ai/pcom.h"
#include "assets/sound_id.h"
#include "buildings/building_types.h"
#include "camera/fc.h"
#include "camera/fc_globals.h"
#include "combat/combat.h"
#include "engine/audio/mfx.h"
#include "engine/audio/sound.h"
#include "engine/core/macros.h"
#include "engine/core/math.h"
#include "engine/graphics/graphics_engine/game_graphics_engine.h"
#include "engine/graphics/render_interp.h"
#include "engine/input/gamepad_globals.h"
#include "engine/input/input_frame.h"
#include "engine/input/keyboard_globals.h"
#include "engine/platform/sdl3_bridge.h"
#include "game/action_map/input_codes.h"
#include "game/game_globals.h"
#include "game/game_types.h"
#include "keybinds/keybinds.h"
#include "map/level_pools.h"
#include "map/pap.h"
#include "map/pap_globals.h"
#include "map/supermap.h"
#include "map/supermap_globals.h"
#include "missions/eway.h"
#include "missions/eway_globals.h"
#include "things/characters/anim_ids.h"
#include "things/characters/person.h"
#include "things/characters/person_globals.h"
#include "things/characters/person_types.h"
#include "things/core/statedef.h"
#include "things/core/thing.h"
#include "things/core/thing_globals.h"
#include "things/vehicles/vehicle.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// Forward declarations for engine helpers not exposed in public headers.
extern EWAY_Way* eway_find(SLONG id);
extern void set_person_drop_down(Thing* p_person, SLONG flag);
extern void set_person_fight_idle(Thing* p_person);
extern void set_person_running(Thing* p_person);
extern void PCOM_set_person_ai_normal(Thing* p_person);
extern void PCOM_set_person_ai_navtokill(Thing* p_person, Thing* p_target);
extern SLONG calc_angle(SLONG dx, SLONG dz);
extern void move_thing_on_map(Thing* p_thing, GameCoord* new_pos);
extern SLONG plant_feet(Thing* p_person);
extern void POLY_reset_screen_clip(void);
extern void calc_sub_objects_position(Thing* p_mthing, SLONG tween, UWORD object, SLONG* x, SLONG* y, SLONG* z);
extern SLONG find_cable_y_along(struct DFacet* p_facet, SLONG along);

namespace {

namespace fs = std::filesystem;
using json = nlohmann::json;

// ---------------------------------------------------------------------------
// Data models for results JSON
// ---------------------------------------------------------------------------

struct AssertionRecord {
    std::string name;
    std::string expected;
    std::string actual;
    bool passed = false;
};

struct FrameRecord {
    std::string rel_path;
    int tick = 0;
    std::string anim;
    int frame = -1;
    std::string state;
    std::string substate;
    std::string label;
    bool keyframe = false;
    int hp = -1;
    int y = 0;
    int speed = 0;
};

struct ScenarioResult {
    std::string id;
    std::string group;
    std::string title;
    std::string description_en;
    std::string description_ru;
    std::string mission;
    std::string notes;
    bool passed = true;
    int ticks = 0;
    int duration_ms = 0;
    std::vector<AssertionRecord> assertions;
    std::vector<FrameRecord> frames;
};

// ---------------------------------------------------------------------------
// WAV writer for 44100 Hz stereo 16-bit PCM loopback capture
// ---------------------------------------------------------------------------

class WavWriter {
public:
    bool open(const fs::path& path, uint32_t sample_rate = 44100)
    {
        close();
        fs::create_directories(path.parent_path());
        fp_ = fopen(path.string().c_str(), "wb");
        if (!fp_)
            return false;
        sample_rate_ = sample_rate;
        data_bytes_ = 0;
        write_header(0);
        return true;
    }

    void write_frames(const short* interleaved_stereo, int num_frames)
    {
        if (!fp_ || !interleaved_stereo || num_frames <= 0)
            return;
        const size_t bytes = (size_t)num_frames * 2 * sizeof(int16_t);
        fwrite(interleaved_stereo, 1, bytes, fp_);
        data_bytes_ += (uint32_t)bytes;
    }

    void close()
    {
        if (!fp_)
            return;
        fseek(fp_, 0, SEEK_SET);
        write_header(data_bytes_);
        fclose(fp_);
        fp_ = nullptr;
        data_bytes_ = 0;
    }

    bool is_open() const { return fp_ != nullptr; }

    ~WavWriter() { close(); }

private:
    void write_header(uint32_t data_size)
    {
        uint8_t hdr[44];
        memset(hdr, 0, sizeof(hdr));
        memcpy(hdr + 0, "RIFF", 4);
        const uint32_t riff_size = 36 + data_size;
        memcpy(hdr + 4, &riff_size, 4);
        memcpy(hdr + 8, "WAVEfmt ", 8);
        const uint32_t fmt_size = 16;
        const uint16_t audio_fmt = 1; // PCM
        const uint16_t channels = 2;
        const uint16_t bits = 16;
        const uint16_t block_align = channels * (bits / 8);
        const uint32_t byte_rate = sample_rate_ * block_align;
        memcpy(hdr + 16, &fmt_size, 4);
        memcpy(hdr + 20, &audio_fmt, 2);
        memcpy(hdr + 22, &channels, 2);
        memcpy(hdr + 24, &sample_rate_, 4);
        memcpy(hdr + 28, &byte_rate, 4);
        memcpy(hdr + 32, &block_align, 2);
        memcpy(hdr + 34, &bits, 2);
        memcpy(hdr + 36, "data", 4);
        memcpy(hdr + 40, &data_size, 4);
        fwrite(hdr, 1, sizeof(hdr), fp_);
    }

    FILE* fp_ = nullptr;
    uint32_t sample_rate_ = 44100;
    uint32_t data_bytes_ = 0;
};

// ---------------------------------------------------------------------------
// Direct 24-bit uncompressed top-down TGA writer (reads bound OpenGL scene FBO)
// ---------------------------------------------------------------------------

bool write_framebuffer_tga(const fs::path& out_path)
{
    const SLONG w = ge_get_screen_width();
    const SLONG h = ge_get_screen_height();
    if (w <= 0 || h <= 0)
        return false;

    static std::vector<uint8_t> rgba;
    static std::vector<uint8_t> bgr;
    rgba.resize((size_t)w * (size_t)h * 4);
    bgr.resize((size_t)w * (size_t)h * 3);

    ge_read_framebuffer_rgba(rgba.data(), w, h);

    const size_t n = (size_t)w * (size_t)h;
    for (size_t i = 0; i < n; ++i) {
        bgr[i * 3 + 0] = rgba[i * 4 + 2]; // B
        bgr[i * 3 + 1] = rgba[i * 4 + 1]; // G
        bgr[i * 3 + 2] = rgba[i * 4 + 0]; // R
    }

    fs::create_directories(out_path.parent_path());
    FILE* fp = fopen(out_path.string().c_str(), "wb");
    if (!fp)
        return false;

    uint8_t hdr[18];
    memset(hdr, 0, sizeof(hdr));
    hdr[2] = 2; // uncompressed true-color
    hdr[12] = (uint8_t)(w & 0xff);
    hdr[13] = (uint8_t)((w >> 8) & 0xff);
    hdr[14] = (uint8_t)(h & 0xff);
    hdr[15] = (uint8_t)((h >> 8) & 0xff);
    hdr[16] = 24;
    hdr[17] = 0x20; // top-left origin
    fwrite(hdr, 1, sizeof(hdr), fp);
    fwrite(bgr.data(), 1, bgr.size(), fp);
    fclose(fp);
    return true;
}

// ---------------------------------------------------------------------------
// Synthetic keyboard & mouse controller
// ---------------------------------------------------------------------------

class SynthInput {
public:
    void clear_all()
    {
        for (int k = 0; k < 256; ++k) {
            if (keys_held_[k]) {
                input_frame_on_key_up((UBYTE)k);
                keys_held_[k] = false;
            }
        }
        for (int b = 0; b < 5; ++b) {
            if (mbtns_held_[b]) {
                input_frame_on_mouse_button_up(b);
                mbtns_held_[b] = false;
            }
        }
        input_drain_all_press_pending();
        input_frame_update();
    }

    void begin_tick()
    {
        memset(want_key_, 0, sizeof(want_key_));
        memset(want_mbtn_, 0, sizeof(want_mbtn_));
    }

    void hold_key(int kkey)
    {
        if (kkey >= 0 && kkey < 256)
            want_key_[kkey] = true;
    }

    void hold_mbtn(int mbtn)
    {
        if (mbtn >= 0 && mbtn < 5)
            want_mbtn_[mbtn] = true;
    }

    void commit()
    {
        active_input_device = INPUT_DEVICE_KEYBOARD_MOUSE;
        for (int k = 0; k < 256; ++k) {
            if (want_key_[k] && !keys_held_[k]) {
                input_frame_on_key_down((UBYTE)k);
                keys_held_[k] = true;
            } else if (!want_key_[k] && keys_held_[k]) {
                input_frame_on_key_up((UBYTE)k);
                keys_held_[k] = false;
            }
        }
        for (int b = 0; b < 5; ++b) {
            if (want_mbtn_[b] && !mbtns_held_[b]) {
                input_frame_on_mouse_button_down(b);
                mbtns_held_[b] = true;
            } else if (!want_mbtn_[b] && mbtns_held_[b]) {
                input_frame_on_mouse_button_up(b);
                mbtns_held_[b] = false;
            }
        }
        input_frame_update();
    }

private:
    bool keys_held_[256] = {};
    bool mbtns_held_[5] = {};
    bool want_key_[256] = {};
    bool want_mbtn_[5] = {};
};

// ---------------------------------------------------------------------------
// Name helpers for readable telemetry / captions
// ---------------------------------------------------------------------------

std::string anim_name(SLONG anim)
{
    switch (anim) {
    case ANIM_STAND_READY: return "STAND_READY";
    case ANIM_WALK: return "WALK";
    case ANIM_RUN: return "RUN";
    case ANIM_PLUNGE_START: return "PLUNGE_START";
    case ANIM_PLUNGE_FORWARDS: return "PLUNGE_FORWARDS";
    case ANIM_PLUNGE_FRONT_SLAM: return "PLUNGE_FRONT_SLAM";
    case ANIM_FALLING_QUEUED: return "FALLING_QUEUED";
    case ANIM_BIGLAND_DIE: return "BIGLAND_DIE";
    case ANIM_BIG_LAND: return "BIG_LAND";
    case ANIM_LAND_VERT: return "LAND_VERT";
    case ANIM_DEATH_SLIDE: return "DEATH_SLIDE";
    case ANIM_PUNCH_COMBO1: return "PUNCH_COMBO1";
    case ANIM_PUNCH_COMBO2: return "PUNCH_COMBO2";
    case ANIM_PUNCH_COMBO3: return "PUNCH_COMBO3";
    case ANIM_PUNCH_RETURN1: return "PUNCH_RETURN1";
    case ANIM_PUNCH_RETURN2: return "PUNCH_RETURN2";
    case ANIM_FIGHT_STEP_N: return "FIGHT_STEP_N";
    case ANIM_FIGHT_STEP_S: return "FIGHT_STEP_S";
    case ANIM_FIGHT_STEP_E: return "FIGHT_STEP_E";
    case ANIM_FIGHT_STEP_W: return "FIGHT_STEP_W";
    default: return "ANIM_" + std::to_string(anim);
    }
}

std::string state_name(SLONG st)
{
    switch (st) {
    case STATE_IDLE: return "IDLE";
    case STATE_MOVEING: return "MOVING";
    case STATE_JUMPING: return "JUMPING";
    case STATE_DANGLING: return "DANGLING";
    case STATE_FIGHTING: return "FIGHTING";
    case STATE_DYING: return "DYING";
    case STATE_DEAD: return "DEAD";
    case STATE_HIT_RECOIL: return "HIT_RECOIL";
    case STATE_CLIMB_LADDER: return "CLIMB_LADDER";
    case STATE_GUN: return "GUN";
    default: return "STATE_" + std::to_string(st);
    }
}

std::string substate_name(SLONG sub)
{
    switch (sub) {
    case 0: return "NONE";
    case SUB_STATE_RUNNING: return "RUNNING";
    case SUB_STATE_RUNNING_JUMP_FLY: return "RUN_JUMP_FLY";
    case SUB_STATE_DROP_DOWN: return "DROP_DOWN";
    case SUB_STATE_DROP_DOWN_LAND: return "DROP_LAND";
    case SUB_STATE_FLYING_KICK: return "FLYING_KICK";
    case SUB_STATE_FLYING_KICK_FALL: return "FLYING_KICK_FALL";
    case SUB_STATE_DEATH_SLIDE: return "DEATH_SLIDE";
    case SUB_STATE_GRAB_TO_DANGLE: return "GRAB_DANGLE";
    case SUB_STATE_PUNCH: return "PUNCH";
    case SUB_STATE_KICK: return "KICK";
    case SUB_STATE_STEP_FORWARD: return "STEP_FORWARD";
    case SUB_STATE_DYING_INITIAL_ANI: return "DYING_INIT";
    case SUB_STATE_DYING_FINAL_ANI: return "DYING_FINAL";
    case SUB_STATE_DYING_ACTUALLY_DIE: return "DYING_DEAD";
    default: return "SUB_" + std::to_string(sub);
    }
}

std::string ai_state_name(SLONG st)
{
    switch (st) {
    case PCOM_AI_STATE_NORMAL: return "NORMAL";
    case PCOM_AI_STATE_INVESTIGATING: return "INVESTIGATING";
    case PCOM_AI_STATE_SEARCHING: return "SEARCHING";
    case PCOM_AI_STATE_KILLING: return "KILLING";
    case PCOM_AI_STATE_NAVTOKILL: return "NAVTOKILL";
    case PCOM_AI_STATE_ARREST: return "ARREST";
    case PCOM_AI_STATE_SNIPE: return "SNIPE";
    default: return "AI_" + std::to_string(st);
    }
}

// ---------------------------------------------------------------------------
// World / entity helper functions
// ---------------------------------------------------------------------------

bool is_darci_scream_playing(Thing* darci)
{
    if (!darci)
        return false;
    const UWORD ch = THING_NUMBER(darci);
    for (SLONG snd = S_DARCI_SCREAM_FALL_START; snd <= S_DARCI_SCREAM_FALL_END; ++snd) {
        if (MFX_voice_still_playing(ch, (ULONG)snd))
            return true;
    }
    return false;
}

void teleport_darci(Thing* darci, SLONG wx, SLONG wy, SLONG wz, SLONG yaw, bool do_plant = true)
{
    GameCoord pos = { wx << 8, wy << 8, wz << 8 };
    set_person_idle(darci);
    darci->Draw.Tweened->Angle = (yaw + 2048) & 2047;
    darci->Velocity = 0;
    darci->DY = 0;
    darci->OnFace = 0;
    darci->Flags &= ~FLAGS_IN_BUILDING;
    darci->Genus.Person->Ware = 0;
    darci->Genus.Person->InsideIndex = 0;
    darci->Genus.Person->Flags &= ~(FLAG_PERSON_KO | FLAG_PERSON_HELPLESS | FLAG_PERSON_ON_CABLE | FLAG_PERSON_DRIVING | FLAG_PERSON_WAREHOUSE);
    darci->Genus.Person->Mode = PERSON_MODE_RUN;
    move_thing_on_map(darci, &pos);
    if (do_plant) {
        plant_feet(darci);
    }
    render_interp_mark_teleport(darci);
    FC_force_camera_behind(0);
    render_interp_reset();
}

void snap_camera_overview(SLONG cam_x, SLONG cam_y, SLONG cam_z, SLONG look_x, SLONG look_y, SLONG look_z)
{
    FC_cam[0].x = cam_x << 8;
    FC_cam[0].y = cam_y << 8;
    FC_cam[0].z = cam_z << 8;
    FC_cam[0].want_x = FC_cam[0].x;
    FC_cam[0].want_y = FC_cam[0].y;
    FC_cam[0].want_z = FC_cam[0].z;
    FC_cam[0].focus_x = look_x << 8;
    FC_cam[0].focus_y = look_y << 8;
    FC_cam[0].focus_z = look_z << 8;
    SLONG dx = look_x - cam_x;
    SLONG dz = look_z - cam_z;
    SLONG dy = look_y - cam_y;
    SLONG horiz = QDIST2(abs(dx), abs(dz));
    FC_cam[0].yaw = calc_angle(-dx, -dz) << 8;
    FC_cam[0].want_yaw = FC_cam[0].yaw;
    FC_cam[0].pitch = (SLONG)(atan2((double)dy, (double)std::max<SLONG>(1, horiz)) * (1024.0 / 3.1415926535)) << 8;
    FC_cam[0].want_pitch = FC_cam[0].pitch;
}

Thing* find_nearest_thing_of_class(UBYTE cls, SLONG wx, SLONG wz, SLONG max_dist, bool skip_player = true)
{
    Thing* best = nullptr;
    SLONG best_d = max_dist;
    for (UWORD idx = thing_class_head[cls]; idx; idx = TO_THING(idx)->NextLink) {
        Thing* t = TO_THING(idx);
        if (skip_player && cls == CLASS_PERSON && t->Genus.Person->PlayerID)
            continue;
        SLONG d = QDIST2(abs((t->WorldPos.X >> 8) - wx), abs((t->WorldPos.Z >> 8) - wz));
        if (d < best_d) {
            best_d = d;
            best = t;
        }
    }
    return best;
}

Thing* find_person_by_eway_id(SLONG ep_id)
{
    EWAY_Way* ew = eway_find(ep_id);
    if (!ew || !ew->ed.arg1)
        return nullptr;
    Thing* t = TO_THING(ew->ed.arg1);
    return (t && t->Class == CLASS_PERSON) ? t : nullptr;
}

Thing* find_person_by_type(UBYTE ptype, SLONG near_x = -1, SLONG near_z = -1)
{
    Thing* best = nullptr;
    SLONG best_d = 0x7fffffff;
    for (UWORD idx = thing_class_head[CLASS_PERSON]; idx; idx = TO_THING(idx)->NextLink) {
        Thing* t = TO_THING(idx);
        if (t->State == STATE_DEAD || t->State == STATE_DYING)
            continue;
        if (t->Genus.Person->PlayerID)
            continue;
        if (t->Genus.Person->PersonType != ptype)
            continue;
        SLONG d = (near_x >= 0) ? QDIST2(abs((t->WorldPos.X >> 8) - near_x), abs((t->WorldPos.Z >> 8) - near_z)) : 0;
        if (d < best_d) {
            best_d = d;
            best = t;
        }
    }
    return best;
}

// Compute unit forward vector for OpenChaos yaw (0=North -Z, 512=West -X, 1024=South +Z, 1536=East +X)
void yaw_dir_xz(SLONG yaw, SLONG& dx, SLONG& dz)
{
    switch (((yaw + 256) & 2047) / 512) {
    case 0: dx = 0; dz = -1; break; // North
    case 1: dx = -1; dz = 0; break; // West
    case 2: dx = 0; dz = 1; break;  // South
    default: dx = 1; dz = 0; break; // East
    }
}

// Find an open-air launch spot near an elevated waypoint so Darci runs off the edge cleanly
bool find_high_roof_launch(SLONG base_x, SLONG base_y, SLONG base_z,
    SLONG& out_x, SLONG& out_y, SLONG& out_z, SLONG& out_yaw, SLONG& out_drop)
{
    const SLONG yaws[4] = { 0, 512, 1024, 1536 };
    SLONG best_score = -1;
    for (int d = 0; d < 4; ++d) {
        SLONG vx, vz;
        yaw_dir_xz(yaws[d], vx, vz);
        // Walk from base toward edge to locate the exact drop-off step
        SLONG edge_dist = -1;
        SLONG edge_roof_y = base_y;
        SLONG landing_y = base_y;
        for (SLONG step = 64; step <= 2048; step += 64) {
            SLONG px = base_x + vx * step;
            SLONG pz = base_z + vz * step;
            if (px < 512 || px > (PAP_SIZE_HI << 8) - 512 || pz < 512 || pz > (PAP_SIZE_HI << 8) - 512)
                break;
            SLONG h = PAP_calc_map_height_at(px, pz);
            if (edge_dist < 0) {
                if (h < base_y - 1024) {
                    edge_dist = step;
                    landing_y = h;
                    break;
                }
                if (h > base_y + 128) {
                    // Blocked by higher structure
                    break;
                }
                edge_roof_y = h;
            }
        }
        if (edge_dist < 0)
            continue;
        // Verify clear landing corridor 2..6 tiles past the edge
        bool clear_air = true;
        SLONG max_h_ahead = 0;
        for (SLONG past = 128; past <= 1024; past += 128) {
            SLONG px = base_x + vx * (edge_dist + past);
            SLONG pz = base_z + vz * (edge_dist + past);
            if (px < 512 || px > (PAP_SIZE_HI << 8) - 512 || pz < 512 || pz > (PAP_SIZE_HI << 8) - 512) {
                clear_air = false;
                break;
            }
            SLONG h = PAP_calc_map_height_at(px, pz);
            if (h > max_h_ahead)
                max_h_ahead = h;
        }
        if (!clear_air)
            continue;
        SLONG drop = edge_roof_y - max_h_ahead;
        if (drop < 1800)
            continue;
        // Place Darci 240 wu (~0.94 tile) back from the edge so she gets a short run-up & jumps right off
        SLONG lx = base_x + vx * (edge_dist - 240);
        SLONG lz = base_z + vz * (edge_dist - 240);
        SLONG ly = PAP_calc_map_height_at(lx, lz);
        if (abs(ly - edge_roof_y) > 96)
            continue;
        SLONG score = drop * 10 - edge_dist;
        if (score > best_score) {
            best_score = score;
            out_x = lx;
            out_y = ly;
            out_z = lz;
            out_yaw = yaws[d];
            out_drop = drop;
        }
    }
    return best_score >= 0;
}

// ---------------------------------------------------------------------------
// Base class for deterministic state-machine scenarios
// ---------------------------------------------------------------------------

class ScenarioBase {
public:
    virtual ~ScenarioBase() = default;

    ScenarioResult res;
    bool record_av = false;
    bool allow_cutscene = false;
    bool done = false;
    int tick = 0;

    // Frame capture request for the current tick
    bool capture_this_tick = false;
    bool keyframe_this_tick = false;
    std::string frame_label;

    void add_assert(const std::string& name, const std::string& expected, const std::string& actual, bool pass)
    {
        AssertionRecord a { name, expected, actual, pass };
        res.assertions.push_back(a);
        if (!pass)
            res.passed = false;
        fprintf(stderr, "  [%s] %s: expected=%s actual=%s\n",
            pass ? "PASS" : "FAIL", name.c_str(), expected.c_str(), actual.c_str());
    }

    void request_frame(const std::string& label = "", bool keyframe = false)
    {
        capture_this_tick = true;
        keyframe_this_tick = keyframe;
        frame_label = label;
    }

    virtual void on_start() = 0;
    virtual void before_tick(SynthInput& inp) = 0;
    virtual void after_tick() = 0;
};

// ---------------------------------------------------------------------------
// SUITE 1: police1 (RTA)
// ---------------------------------------------------------------------------

// 1. High running jump + release Forward -> stays in ANIM_PLUNGE_FORWARDS, lands in ANIM_PLUNGE_FRONT_SLAM, scream stops.
class ScenFallHighReleaseForward : public ScenarioBase {
public:
    ScenFallHighReleaseForward()
    {
        res.id = "fall_high_release_forward";
        res.group = "A";
        res.title = "High Running Jump + Release Forward (Plunge Persistence & Scream)";
        res.description_en = "Run-jump off EP#148 (13-storey roof in police1), enter ANIM_PLUNGE_START -> ANIM_PLUNGE_FORWARDS with fall scream, release Forward mid-air, verify no revert to ANIM_FALLING_QUEUED, land in ANIM_PLUNGE_FRONT_SLAM with scream cut off.";
        res.description_ru = "Прыжок с разбега с 13-этажной крыши EP#148 (police1), вход в ANIM_PLUNGE_START -> ANIM_PLUNGE_FORWARDS с криком, отпускание Forward в воздухе: проверка отсутствия отката к ANIM_FALLING_QUEUED, приземление в ANIM_PLUNGE_FRONT_SLAM и остановка крика.";
        res.mission = "police1";
        record_av = true;
    }

    SLONG launch_x = 0, launch_y = 0, launch_z = 0, launch_yaw = 0, drop_h = 0;
    bool jumped = false;
    bool saw_plunge_start = false;
    bool saw_plunge_fwd = false;
    bool saw_scream = false;
    bool released_fwd = false;
    bool reverted_to_falling_queued = false;
    bool saw_front_slam = false;
    bool scream_stopped_on_land = false;
    int land_tick = -1;
    int release_tick = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        EWAY_Way* ep148 = eway_find(148);
        SLONG bx = ep148 ? ep148->x : (darci->WorldPos.X >> 8);
        SLONG by = ep148 ? ep148->y : (darci->WorldPos.Y >> 8);
        SLONG bz = ep148 ? ep148->z : (darci->WorldPos.Z >> 8);
        if (!find_high_roof_launch(bx, by, bz, launch_x, launch_y, launch_z, launch_yaw, drop_h)) {
            launch_x = bx; launch_y = by; launch_z = bz; launch_yaw = 1024; drop_h = by;
        }
        fprintf(stderr, "[fall_high_release_forward] EP#148 launch=(%d,%d,%d) yaw=%d drop=%d\n",
            launch_x, launch_y, launch_z, launch_yaw, drop_h);
        darci->Genus.Person->Health = 200;
        teleport_darci(darci, launch_x, launch_y, launch_z, launch_yaw);
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        if (tick < 4) {
            // Brief settle frames before running
            return;
        }
        if (!released_fwd && land_tick < 0) {
            inp.hold_key(KKEY_W);
            // Press Jump as Darci nears edge (after 7 ticks of running)
            if (tick >= 10 && tick <= 13) {
                inp.hold_key(KKEY_SPACE);
                jumped = true;
            }
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        bool screaming = is_darci_scream_playing(darci);

        if (tick == 2)
            request_frame("Start on 13-storey roof", true);

        if (anim == ANIM_PLUNGE_START) {
            if (!saw_plunge_start) {
                saw_plunge_start = true;
                request_frame("Entered ANIM_PLUNGE_START", true);
            }
        }
        if (anim == ANIM_PLUNGE_FORWARDS) {
            if (!saw_plunge_fwd) {
                saw_plunge_fwd = true;
                request_frame("ANIM_PLUNGE_FORWARDS", true);
            }
        }
        if (screaming)
            saw_scream = true;

        // Release Forward once plunging & screaming (or after 4 ticks of plunge)
        if (!released_fwd && (saw_plunge_fwd || (saw_plunge_start && saw_scream))) {
            released_fwd = true;
            release_tick = tick;
            request_frame("Released Forward mid-plunge", true);
        }

        if (released_fwd && land_tick < 0 && anim == ANIM_FALLING_QUEUED) {
            reverted_to_falling_queued = true;
        }

        if (land_tick < 0 && (darci->State == STATE_DYING || darci->State == STATE_DEAD || anim == ANIM_PLUNGE_FRONT_SLAM)) {
            land_tick = tick;
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            scream_stopped_on_land = !is_darci_scream_playing(darci);
            request_frame("Impact ANIM_PLUNGE_FRONT_SLAM", true);
        }

        if (land_tick >= 0) {
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            if (tick == land_tick + 10)
                request_frame("Post-impact bounce", false);
            if (tick == land_tick + 30)
                request_frame("Settled on ground", false);
            if (tick == land_tick + 55) {
                request_frame("Final settled body", true);
                finalize();
                return;
            }
        }

        if (!capture_this_tick && (tick % 4 == 0)) {
            request_frame("", false);
        }

        if (tick >= 200) {
            finalize();
        }
    }

    void finalize()
    {
        add_assert("entered_plunge_start", "true", saw_plunge_start ? "true" : "false", saw_plunge_start);
        add_assert("entered_plunge_forwards", "true", saw_plunge_fwd ? "true" : "false", saw_plunge_fwd);
        add_assert("fall_scream_played", "true", saw_scream ? "true" : "false", saw_scream);
        add_assert("no_revert_to_falling_queued_on_release", "false",
            reverted_to_falling_queued ? "true" : "false", !reverted_to_falling_queued);
        add_assert("landed_in_plunge_front_slam", "true", saw_front_slam ? "true" : "false", saw_front_slam);
        add_assert("scream_stopped_on_landing", "true", scream_stopped_on_land ? "true" : "false", scream_stopped_on_land);
        done = true;
    }
};

// 2. Plunge blocks flying kick
class ScenFallPlungeBlocksFlykick : public ScenarioBase {
public:
    ScenFallPlungeBlocksFlykick()
    {
        res.id = "fall_plunge_blocks_flykick";
        res.group = "A";
        res.title = "Plunge Blocks Flying Kick Cancel";
        res.description_en = "Run-jump off EP#148 into ANIM_PLUNGE_* and mash Kick (RMB) every tick; verify Darci never enters SUB_STATE_FLYING_KICK and stays plunging until ANIM_PLUNGE_FRONT_SLAM.";
        res.description_ru = "Прыжок с разбега с EP#148 в ANIM_PLUNGE_* и нажатие Kick (ПКМ) на каждом тике: проверка, что Дарси не переходит в SUB_STATE_FLYING_KICK и остаётся в падении.";
        res.mission = "police1";
    }

    SLONG launch_x = 0, launch_y = 0, launch_z = 0, launch_yaw = 0, drop_h = 0;
    bool saw_plunge = false;
    bool pressed_kick_in_plunge = false;
    bool entered_flykick = false;
    bool stayed_plunge = true;
    bool saw_front_slam = false;
    int land_tick = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        EWAY_Way* ep148 = eway_find(148);
        SLONG bx = ep148 ? ep148->x : (darci->WorldPos.X >> 8);
        SLONG by = ep148 ? ep148->y : (darci->WorldPos.Y >> 8);
        SLONG bz = ep148 ? ep148->z : (darci->WorldPos.Z >> 8);
        if (!find_high_roof_launch(bx, by, bz, launch_x, launch_y, launch_z, launch_yaw, drop_h)) {
            launch_x = bx; launch_y = by; launch_z = bz; launch_yaw = 1024;
        }
        darci->Genus.Person->Health = 200;
        teleport_darci(darci, launch_x, launch_y, launch_z, launch_yaw);
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        if (tick >= 2 && land_tick < 0) {
            inp.hold_key(KKEY_W);
            if (tick >= 8 && tick <= 11)
                inp.hold_key(KKEY_SPACE);
            if (saw_plunge && (tick % 2 == 0)) {
                inp.hold_mbtn(MBTN_RIGHT);
                pressed_kick_in_plunge = true;
            }
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;

        if (tick == 2)
            request_frame("Start on roof", true);

        if (anim == ANIM_PLUNGE_START || anim == ANIM_PLUNGE_FORWARDS) {
            if (!saw_plunge) {
                saw_plunge = true;
                request_frame("Plunge started - mashing Kick", true);
            }
        }

        if (saw_plunge && land_tick < 0) {
            if (darci->SubState == SUB_STATE_FLYING_KICK || darci->SubState == SUB_STATE_FLYING_KICK_FALL) {
                entered_flykick = true;
            }
            if (darci->State != STATE_DYING && darci->State != STATE_DEAD
                && anim != ANIM_PLUNGE_START && anim != ANIM_PLUNGE_FORWARDS && anim != ANIM_PLUNGE_FRONT_SLAM) {
                stayed_plunge = false;
            }
        }

        if (land_tick < 0 && (darci->State == STATE_DYING || darci->State == STATE_DEAD || anim == ANIM_PLUNGE_FRONT_SLAM)) {
            land_tick = tick;
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            request_frame("Landed in ANIM_PLUNGE_FRONT_SLAM", true);
        }

        if (land_tick >= 0 && tick >= land_tick + 15) {
            request_frame("End", true);
            finalize();
            return;
        }
        if (!capture_this_tick && (tick % 4 == 0))
            request_frame("", false);
        if (tick >= 160)
            finalize();
    }

    void finalize()
    {
        add_assert("entered_plunge", "true", saw_plunge ? "true" : "false", saw_plunge);
        add_assert("kick_pressed_during_plunge", "true", pressed_kick_in_plunge ? "true" : "false", pressed_kick_in_plunge);
        add_assert("never_entered_flying_kick", "false", entered_flykick ? "true" : "false", !entered_flykick);
        add_assert("stayed_in_plunge_until_land", "true", stayed_plunge ? "true" : "false", stayed_plunge);
        add_assert("landed_in_plunge_front_slam", "true", saw_front_slam ? "true" : "false", saw_front_slam);
        done = true;
    }
};

// 3. Zipline grab cuts scream immediately
class ScenFallZiplineCutsScream : public ScenarioBase {
public:
    ScenFallZiplineCutsScream()
    {
        res.id = "fall_zipline_cuts_scream";
        res.group = "A";
        res.title = "Zipline Grab Immediately Cuts Off Fall Scream";
        res.description_en = "Fall screaming onto cable#62 zipline in police1; verify grabbing cable enters ANIM_DEATH_SLIDE and stops fall scream audio immediately on the grab tick.";
        res.description_ru = "Падение с криком на зиплайн cable#62 в police1: проверка перехода в ANIM_DEATH_SLIDE и мгновенного обрыва звука крика в тик захвата троса.";
        res.mission = "police1";
        record_av = true;
    }

    bool saw_plunge = false;
    bool saw_scream_before_grab = false;
    bool grabbed_zipline = false;
    bool scream_stopped_immediately = false;
    int grab_tick = -1;
    SLONG cable_idx = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        // Locate cable#62 (or nearest STOREY_TYPE_CABLE to EP#148)
        EWAY_Way* ep148 = eway_find(148);
        SLONG ref_x = ep148 ? ep148->x : 0;
        SLONG ref_z = ep148 ? ep148->z : 0;

        if (62 < next_dfacet && dfacets[62].FacetType == STOREY_TYPE_CABLE) {
            cable_idx = 62;
        } else {
            SLONG best_d = 0x7fffffff;
            for (SLONG i = 1; i < next_dfacet; ++i) {
                if (dfacets[i].FacetType == STOREY_TYPE_CABLE) {
                    SLONG cx = ((SLONG)dfacets[i].x[0] + (SLONG)dfacets[i].x[1]) << 7;
                    SLONG cz = ((SLONG)dfacets[i].z[0] + (SLONG)dfacets[i].z[1]) << 7;
                    SLONG d = QDIST2(abs(cx - ref_x), abs(cz - ref_z));
                    if (d < best_d) {
                        best_d = d;
                        cable_idx = i;
                    }
                }
            }
        }

        if (cable_idx > 0) {
            DFacet* f = &dfacets[cable_idx];
            SLONG x0 = (SLONG)f->x[0] << 8;
            SLONG z0 = (SLONG)f->z[0] << 8;
            SLONG x1 = (SLONG)f->x[1] << 8;
            SLONG z1 = (SLONG)f->z[1] << 8;

            // Scan along cable#62 for an open-street span (PAP height <= 64) where cable_y >= 1600
            SLONG best_along = 128;
            SLONG best_tx = (x0 + x1) / 2;
            SLONG best_tz = (z0 + z1) / 2;
            SLONG best_cy = find_cable_y_along(f, 128 << (CABLE_ALONG_SHIFT - 8));
            SLONG best_ground = PAP_calc_map_height_at(best_tx, best_tz);
            for (SLONG along = 24; along <= 232; along += 8) {
                SLONG px = x0 + ((x1 - x0) * along) / 256;
                SLONG pz = z0 + ((z1 - z0) * along) / 256;
                SLONG gh = PAP_calc_map_height_at(px, pz);
                SLONG cy = find_cable_y_along(f, along << (CABLE_ALONG_SHIFT - 8));
                if (gh <= 64 && cy >= 1500 && cy <= 3200) {
                    best_along = along;
                    best_tx = px;
                    best_tz = pz;
                    best_cy = cy;
                    best_ground = gh;
                    break;
                }
            }

            // Face down the cable slope
            SLONG yaw = (f->Y[0] >= f->Y[1]) ? calc_angle(x0 - x1, z0 - z1) : calc_angle(x1 - x0, z1 - z0);
            // Drop from 1450 wu above the exact sagged cable Y over open street so Darci enters
            // ANIM_PLUNGE_START -> ANIM_PLUNGE_FORWARDS + screams for ~0.7s before catching cable#62!
            SLONG start_y = best_cy + 1450;
            fprintf(stderr, "[fall_zipline_cuts_scream] cable#%d along=%d cable_y=%d ground=%d drop from (%d,%d,%d) yaw=%d\n",
                cable_idx, best_along, best_cy, best_ground, best_tx, start_y, best_tz, yaw);
            darci->Genus.Person->Health = 200;
            teleport_darci(darci, best_tx, start_y, best_tz, yaw, /*do_plant=*/false);
            set_generic_person_state_function(darci, STATE_JUMPING);
            darci->SubState = SUB_STATE_RUNNING_JUMP_FLY;
            darci->Flags |= FLAGS_PROJECTILE_MOVEMENT;
            darci->Genus.Person->Flags |= FLAG_PERSON_NON_INT_M;
            set_anim(darci, ANIM_FALLING_QUEUED);
            darci->Velocity = 0;
            darci->DeltaVelocity = 0;
            darci->DY = -5000;
            fprintf(stderr, "[fall_zipline_cuts_scream] post-setup pos=(%d,%d,%d) DY=%d state=%d sub=%d anim=%d\n",
                darci->WorldPos.X >> 8, darci->WorldPos.Y >> 8, darci->WorldPos.Z >> 8,
                darci->DY, darci->State, darci->SubState,
                darci->Draw.Tweened ? (int)darci->Draw.Tweened->CurrentAnim : -1);
            FC_force_camera_behind(0);
            render_interp_reset();
        }
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput&) override
    {
        // Pure fall onto cable -> auto grab_ledge -> zipline slide
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        bool screaming = is_darci_scream_playing(darci);

        if (tick == 1)
            request_frame("Falling above cable#62", true);

        if (anim == ANIM_PLUNGE_START || anim == ANIM_PLUNGE_FORWARDS) {
            if (!saw_plunge) {
                saw_plunge = true;
                request_frame("Plunge started mid-air", true);
            }
        }
        if (screaming && !grabbed_zipline) {
            if (!saw_scream_before_grab) {
                saw_scream_before_grab = true;
                request_frame("Screaming above zipline", true);
            }
        }

        if (!grabbed_zipline && (anim == ANIM_DEATH_SLIDE || (darci->Genus.Person->Flags & FLAG_PERSON_ON_CABLE))) {
            grabbed_zipline = true;
            grab_tick = tick;
            scream_stopped_immediately = !is_darci_scream_playing(darci);
            request_frame("Grabbed zipline - scream cut off!", true);
        }

        if (grabbed_zipline) {
            if (tick == grab_tick + 15)
                request_frame("Sliding down zipline", false);
            if (tick >= grab_tick + 40) {
                request_frame("Zipline slide end", true);
                finalize();
                return;
            }
        }

        if (!capture_this_tick && (tick % 3 == 0))
            request_frame("", false);

        if (tick >= 160 || (!grabbed_zipline && (darci->State == STATE_DEAD || darci->State == STATE_DYING))) {
            finalize();
        }
    }

    void finalize()
    {
        add_assert("found_cable_62", "true", cable_idx > 0 ? "true" : "false", cable_idx > 0);
        add_assert("entered_plunge_before_grab", "true", saw_plunge ? "true" : "false", saw_plunge);
        add_assert("scream_active_before_grab", "true", saw_scream_before_grab ? "true" : "false", saw_scream_before_grab);
        add_assert("grabbed_zipline_death_slide", "true", grabbed_zipline ? "true" : "false", grabbed_zipline);
        add_assert("scream_stopped_immediately_on_grab_tick", "true",
            scream_stopped_immediately ? "true" : "false", scream_stopped_immediately);
        done = true;
    }
};

// ---------------------------------------------------------------------------
// SUITE 2: botanicc (Grim Gardens)
// ---------------------------------------------------------------------------

// 4. Grim Gardens rooftop guards no aggro, no suicide, no MAV fall-off
class ScenGrimGardensRooftop : public ScenarioBase {
public:
    ScenGrimGardensRooftop()
    {
        res.id = "grim_gardens_rooftop_no_aggro_no_suicide";
        res.group = "F";
        res.title = "Grim Gardens Rooftop Guards: No Street Aggro, No Suicide, Safe MAV";
        res.description_en = "Verify EP#21 & EP#24 on the 8.5-storey roof (Y>=2000) in botanicc: zero MAV_CAPS_FALL_OFF/JUMP off lethal rim, can_a_see_b==false from courtyard & directly below (dist<0xc0), gunshot & fight sounds below do not trigger INVESTIGATING/KILLING, both stay alive on roof.";
        res.description_ru = "Проверка охранников EP#21 и EP#24 на крыше 8.5 этажей (botanicc): нет MAV_CAPS_FALL_OFF/JUMP с края, can_a_see_b==false из двора и прямо под ними, выстрелы и драка внизу не переводят их в INVESTIGATING/KILLING, оба живы на крыше.";
        res.mission = "botanicc";
    }

    Thing* ep21 = nullptr;
    Thing* ep24 = nullptr;
    bool both_on_roof_start = false;
    int bad_mav_rim_edges = 0;
    int checked_mav_rim_edges = 0;
    bool see_from_ep30_21 = false;
    bool see_from_ep30_24 = false;
    bool see_directly_below_21 = false;
    bool any_aggro_21 = false;
    bool any_aggro_24 = false;
    std::string max_state_21 = "NORMAL";
    std::string max_state_24 = "NORMAL";

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        ep21 = find_person_by_eway_id(21);
        ep24 = find_person_by_eway_id(24);

        if (ep21 && ep24) {
            SLONG y21 = ep21->WorldPos.Y >> 8;
            SLONG y24 = ep24->WorldPos.Y >> 8;
            both_on_roof_start = (y21 >= 2000 && y24 >= 2000);
            fprintf(stderr, "[grim_gardens_rooftop] EP#21=(%d,%d,%d) EP#24=(%d,%d,%d)\n",
                ep21->WorldPos.X >> 8, y21, ep21->WorldPos.Z >> 8,
                ep24->WorldPos.X >> 8, y24, ep24->WorldPos.Z >> 8);

            // Check MAV roof rim cells around EP#21 and EP#24
            const SLONG dxs[4] = { -1, 1, 0, 0 };
            const SLONG dzs[4] = { 0, 0, -1, 1 };
            Thing* roofs[2] = { ep21, ep24 };
            for (int r = 0; r < 2; ++r) {
                SLONG cx = roofs[r]->WorldPos.X >> 16;
                SLONG cz = roofs[r]->WorldPos.Z >> 16;
                SLONG roof_h = MAVHEIGHT(cx, cz);
                for (SLONG x = std::max<SLONG>(1, cx - 5); x <= std::min<SLONG>(PAP_SIZE_HI - 2, cx + 5); ++x) {
                    for (SLONG z = std::max<SLONG>(1, cz - 5); z <= std::min<SLONG>(PAP_SIZE_HI - 2, cz + 5); ++z) {
                        SLONG h = MAVHEIGHT(x, z);
                        if (abs(h - roof_h) > 4)
                            continue;
                        for (UBYTE dir = 0; dir < 4; ++dir) {
                            SLONG nx = x + dxs[dir];
                            SLONG nz = z + dzs[dir];
                            SLONG nh = MAVHEIGHT(nx, nz);
                            if (h - nh >= 20) {
                                checked_mav_rim_edges++;
                                UBYTE caps = MAV_get_caps((UBYTE)x, (UBYTE)z, dir);
                                if (caps & (MAV_CAPS_FALL_OFF | MAV_CAPS_JUMP)) {
                                    bad_mav_rim_edges++;
                                }
                            }
                        }
                    }
                }
            }

            // Test 1: courtyard EP#30
            EWAY_Way* ep30 = eway_find(30);
            if (ep30) {
                teleport_darci(darci, ep30->x, ep30->y, ep30->z, 0);
                see_from_ep30_21 = (can_a_see_b(ep21, darci) != 0);
                see_from_ep30_24 = (can_a_see_b(ep24, darci) != 0);
            }

            // Test 2: directly beneath EP#21 (dist < 0xc0 horizontally, street Y)
            SLONG ux = (ep21->WorldPos.X >> 8) + 32;
            SLONG uz = (ep21->WorldPos.Z >> 8) + 32;
            SLONG uy = PAP_calc_height_at(ux, uz);
            // If (ux,uz) is inside the building footprint, also keep Y at street (0)
            if (uy > 512) uy = 0;
            teleport_darci(darci, ux, uy, uz, 0, /*do_plant=*/false);
            see_directly_below_21 = (can_a_see_b(ep21, darci) != 0);

            // Move back to EP#30 courtyard and emit loud gunshot & fight sounds
            if (ep30) {
                teleport_darci(darci, ep30->x, ep30->y, ep30->z, 0);
            }
            // Frame the rooftop guards cleanly from an elevated camera angle for visual proof!
            SLONG mid_x = ((ep21->WorldPos.X >> 8) + (ep24->WorldPos.X >> 8)) / 2;
            SLONG mid_y = ((ep21->WorldPos.Y >> 8) + (ep24->WorldPos.Y >> 8)) / 2;
            SLONG mid_z = ((ep21->WorldPos.Z >> 8) + (ep24->WorldPos.Z >> 8)) / 2;
            snap_camera_overview(mid_x + 900, mid_y + 500, mid_z + 900, mid_x, mid_y, mid_z);
        }
    }

    void before_tick(SynthInput&) override
    {
        Thing* darci = NET_PERSON(0);
        if (tick == 5 || tick == 25) {
            PCOM_oscillate_tympanum(PCOM_SOUND_GUNSHOT, darci,
                darci->WorldPos.X >> 8, darci->WorldPos.Y >> 8, darci->WorldPos.Z >> 8, 0);
        }
        if (tick == 12 || tick == 35) {
            PCOM_oscillate_tympanum(PCOM_SOUND_FIGHT, darci,
                darci->WorldPos.X >> 8, darci->WorldPos.Y >> 8, darci->WorldPos.Z >> 8, 0);
        }
    }

    void after_tick() override
    {
        if (ep21 && ep24) {
            // Keep overview camera locked on the rooftop thugs so the filmstrip shows them calmly staying on the roof
            SLONG mid_x = ((ep21->WorldPos.X >> 8) + (ep24->WorldPos.X >> 8)) / 2;
            SLONG mid_y = ((ep21->WorldPos.Y >> 8) + (ep24->WorldPos.Y >> 8)) / 2;
            SLONG mid_z = ((ep21->WorldPos.Z >> 8) + (ep24->WorldPos.Z >> 8)) / 2;
            snap_camera_overview(mid_x + 900, mid_y + 500, mid_z + 900, mid_x, mid_y, mid_z);

            UBYTE s21 = ep21->Genus.Person->pcom_ai_state;
            UBYTE s24 = ep24->Genus.Person->pcom_ai_state;
            if (s21 == PCOM_AI_STATE_INVESTIGATING || s21 == PCOM_AI_STATE_KILLING || s21 == PCOM_AI_STATE_NAVTOKILL) {
                any_aggro_21 = true;
                max_state_21 = ai_state_name(s21);
            }
            if (s24 == PCOM_AI_STATE_INVESTIGATING || s24 == PCOM_AI_STATE_KILLING || s24 == PCOM_AI_STATE_NAVTOKILL) {
                any_aggro_24 = true;
                max_state_24 = ai_state_name(s24);
            }
        }

        if (tick == 1) request_frame("Initial roof state", true);
        else if (tick == 10) request_frame("After street gunshot", true);
        else if (tick == 40) request_frame("Mid-wait (40 ticks)", true);
        else if (tick == 79) request_frame("After 80 ticks - still calm on roof", true);
        else if (tick % 8 == 0) request_frame("", false);

        if (tick >= 80) {
            finalize();
        }
    }

    void finalize()
    {
        bool alive_21 = ep21 && ep21->State != STATE_DEAD && ep21->State != STATE_DYING && (ep21->WorldPos.Y >> 8) >= 2000;
        bool alive_24 = ep24 && ep24->State != STATE_DEAD && ep24->State != STATE_DYING && (ep24->WorldPos.Y >> 8) >= 2000;
        add_assert("ep21_ep24_on_roof_start", "Y >= 2000",
            both_on_roof_start ? "both on roof" : "missing/low", both_on_roof_start);
        add_assert("mav_lethal_rim_no_fall_or_jump", "0 bad edges (checked > 0)",
            std::to_string(bad_mav_rim_edges) + " bad / " + std::to_string(checked_mav_rim_edges) + " checked",
            checked_mav_rim_edges > 0 && bad_mav_rim_edges == 0);
        add_assert("can_a_see_b_courtyard_ep21_false", "false", see_from_ep30_21 ? "true" : "false", !see_from_ep30_21);
        add_assert("can_a_see_b_courtyard_ep24_false", "false", see_from_ep30_24 ? "true" : "false", !see_from_ep30_24);
        add_assert("can_a_see_b_directly_under_ep21_false", "false", see_directly_below_21 ? "true" : "false", !see_directly_below_21);
        add_assert("ep21_no_aggro_from_street_sounds", "false", any_aggro_21 ? max_state_21 : "false", !any_aggro_21);
        add_assert("ep24_no_aggro_from_street_sounds", "false", any_aggro_24 ? max_state_24 : "false", !any_aggro_24);
        add_assert("ep21_ep24_alive_on_roof_after_80_ticks", "both alive Y>=2000",
            (alive_21 && alive_24) ? "both alive on roof" : "fell or died", alive_21 && alive_24);
        done = true;
    }
};

// 5. Cop regen clears felon and pursuer
class ScenCopRegenClearsFelon : public ScenarioBase {
public:
    ScenCopRegenClearsFelon()
    {
        res.id = "cop_regen_clears_felon_and_pursuer";
        res.group = "E";
        res.title = "PCOM_do_regen Clears FLAG_PERSON_FELON & Pursuer Cop Target";
        res.description_en = "Cop EP#98 in botanicc arresting a FAKE_WANDER thug (FLAG_PERSON_FELON set, pcom_ai_arg==thug). Force PCOM_do_regen(thug) into PERSON_CIV; verify felon cleared, cop Target==0 and left ARREST/KILLING/NAVTOKILL, and civ survives 60 ticks right next to cop.";
        res.description_ru = "Коп EP#98 (botanicc) арестовывает бандита FAKE_WANDER (FLAG_PERSON_FELON, pcom_ai_arg==thug). Вызов PCOM_do_regen(thug) -> PERSON_CIV: флаг преступника сброшен, цель копа очищена, мирный житель остаётся жив рядом с копом 60 тиков.";
        res.mission = "botanicc";
    }

    Thing* cop = nullptr;
    Thing* thug = nullptr;
    bool setup_ok = false;
    bool regen_ok = false;
    bool felon_cleared = false;
    bool cop_target_cleared = false;
    bool cop_left_hostile_state = false;
    SLONG civ_start_hp = 0;

    void on_start() override
    {
        cop = find_person_by_eway_id(98);
        if (!cop)
            cop = find_person_by_type(PERSON_COP);
        // Find any living civilian / wanderer (not the cop and not Darci)
        for (UWORD idx = thing_class_head[CLASS_PERSON]; idx; idx = TO_THING(idx)->NextLink) {
            Thing* t = TO_THING(idx);
            if (t == cop || t->Genus.Person->PlayerID)
                continue;
            if (t->State == STATE_DEAD || t->State == STATE_DYING)
                continue;
            if (t->Genus.Person->pcom_move == PCOM_MOVE_WANDER || t->Genus.Person->PersonType == PERSON_CIV) {
                thug = t;
                break;
            }
        }

        if (cop && thug) {
            // Move thug near cop and simulate FAKE_WANDER thug being arrested by EP#98
            GameCoord pos = cop->WorldPos;
            pos.X += (256 << 8);
            pos.Y = PAP_calc_height_at(pos.X >> 8, pos.Z >> 8) << 8;
            move_thing_on_map(thug, &pos);
            thug->Genus.Person->PersonType = PERSON_THUG_RASTA;
            thug->Genus.Person->pcom_ai = PCOM_AI_GANG;
            thug->Genus.Person->pcom_move = PCOM_MOVE_WANDER;
            thug->Genus.Person->Flags |= FLAG_PERSON_FELON;
            thug->Genus.Person->Health = 200;

            PCOM_set_person_ai_arrest(cop, thug);
            cop->Genus.Person->Target = THING_NUMBER(thug);
            setup_ok = (cop->Genus.Person->pcom_ai_state == PCOM_AI_STATE_ARREST
                && cop->Genus.Person->pcom_ai_arg == THING_NUMBER(thug)
                && (thug->Genus.Person->Flags & FLAG_PERSON_FELON) != 0);

            // Keep Darci on her normal street spawn so WAND_find_good_start_point finds a valid street sidewalk!
            snap_camera_overview((cop->WorldPos.X >> 8) + 450, (cop->WorldPos.Y >> 8) + 280, (cop->WorldPos.Z >> 8) + 450,
                cop->WorldPos.X >> 8, (cop->WorldPos.Y >> 8) + 80, cop->WorldPos.Z >> 8);
        }
    }

    void before_tick(SynthInput&) override
    {
        if (tick == 6 && cop && thug) {
            // Force off-screen regen into PERSON_CIV (timer_bored = 0 guarantees civ branch).
            // WAND_find_good_start_point probes a random angle around Darci; rotate Darci's yaw
            // across retries so we always hit a valid wander sidewalk cell deterministically.
            timer_bored = 0;
            Thing* darci = NET_PERSON(0);
            for (int attempt = 0; attempt < 24 && !regen_ok; ++attempt) {
                darci->Draw.Tweened->Angle = (attempt * 128) & 2047;
                regen_ok = (PCOM_do_regen(thug) != 0);
            }
            felon_cleared = !(thug->Genus.Person->Flags & FLAG_PERSON_FELON);
            cop_target_cleared = (cop->Genus.Person->Target == 0 && cop->Genus.Person->pcom_ai_arg != THING_NUMBER(thug));
            UBYTE st = cop->Genus.Person->pcom_ai_state;
            cop_left_hostile_state = (st != PCOM_AI_STATE_ARREST && st != PCOM_AI_STATE_KILLING && st != PCOM_AI_STATE_NAVTOKILL);

            // Place recycled civilian right back next to cop EP#98 to prove cop does not attack!
            GameCoord near_cop = cop->WorldPos;
            near_cop.X += (220 << 8);
            near_cop.Y = PAP_calc_height_at(near_cop.X >> 8, near_cop.Z >> 8) << 8;
            move_thing_on_map(thug, &near_cop);
            render_interp_mark_teleport(thug);
            civ_start_hp = thug->Genus.Person->Health;
        }
    }

    void after_tick() override
    {
        if (cop) {
            snap_camera_overview((cop->WorldPos.X >> 8) + 450, (cop->WorldPos.Y >> 8) + 280, (cop->WorldPos.Z >> 8) + 450,
                cop->WorldPos.X >> 8, (cop->WorldPos.Y >> 8) + 80, cop->WorldPos.Z >> 8);
        }
        if (tick == 2) request_frame("Before regen: cop arresting felon thug", true);
        else if (tick == 7) request_frame("After PCOM_do_regen -> PERSON_CIV", true);
        else if (tick == 35) request_frame("Mid-wait: civ safe near cop", true);
        else if (tick == 66) request_frame("After 60 ticks: civ alive & unharmed", true);
        else if (tick % 8 == 0) request_frame("", false);

        if (tick >= 67) {
            finalize();
        }
    }

    void finalize()
    {
        bool civ_alive = thug && thug->State != STATE_DEAD && thug->State != STATE_DYING && thug->Genus.Person->Health >= civ_start_hp;
        add_assert("setup_cop_arresting_felon_thug", "true", setup_ok ? "true" : "false", setup_ok);
        add_assert("pcom_do_regen_succeeded", "true", regen_ok ? "true" : "false", regen_ok);
        add_assert("felon_flag_cleared_on_regen", "true", felon_cleared ? "true" : "false", felon_cleared);
        add_assert("cop_target_and_ai_arg_cleared", "true", cop_target_cleared ? "true" : "false", cop_target_cleared);
        add_assert("cop_left_arrest_kill_navtokill", "true", cop_left_hostile_state ? "true" : "false", cop_left_hostile_state);
        add_assert("recycled_civ_survives_60_ticks_unharmed", "alive & full HP",
            civ_alive ? ("alive HP=" + std::to_string(thug->Genus.Person->Health)) : "hurt/dead", civ_alive);
        done = true;
    }
};

// 6. Cutscene car freeze and ceasefire
class ScenCutsceneCarFreeze : public ScenarioBase {
public:
    ScenCutsceneCarFreeze()
    {
        res.id = "cutscene_car_freeze_and_ceasefire";
        res.group = "C";
        res.title = "Cutscene Car Active Braking, Input Freeze & Ceasefire";
        res.description_en = "Drive a car near an armed enemy in botanicc, activate EWAY_cam_active=1 & EWAY_cam_freeze=1, hold W+A and tap Siren (E); verify car brakes to Velocity==0, siren does not leak on end, THING_find_sphere skips car, dont_hurt_target_during_cutscene==true, 0 damage to car & Darci.";
        res.description_ru = "Во время езды на машине рядом с вооружённым врагом (botanicc) включается катсцена (EWAY_cam_active/freeze), удерживаются W+A и Сирена (E): машина тормозит до 0, сирена не утекает после катсцены, THING_find_sphere пропускает машину, 0 урона.";
        res.mission = "botanicc";
    }

    Thing* car = nullptr;
    Thing* enemy = nullptr;
    int phase = 0; // 0=board+accel, 1=cutscene frozen, 2=post-cutscene check
    int phase_tick = 0;
    SLONG speed_before_cutscene = 0;
    SLONG speed_end_cutscene = 9999;
    SLONG car_hp_before = 0;
    SLONG darci_hp_before = 0;
    UBYTE siren_before = 0;
    bool siren_changed_during = false;
    bool siren_leaked_after = false;
    bool sphere_skipped_car = false;
    bool ceasefire_pred_true = false;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        // Find an existing road/spawn position near Darci's start on botanicc
        SLONG sx = darci->WorldPos.X >> 8;
        SLONG sz = darci->WorldPos.Z >> 8;
        // Prefer an existing unlocked vehicle, else spawn a police car right on the street
        car = find_nearest_thing_of_class(CLASS_VEHICLE, sx, sz, 12000, false);
        if (!car) {
            SLONG sy = PAP_calc_height_at(sx, sz);
            THING_INDEX vi = VEH_create(sx << 8, (sy + 64) << 8, sz << 8, 0, 0, 0, VEH_TYPE_POLICE, 0, 0);
            car = vi ? TO_THING(vi) : nullptr;
        }
        // Find any living enemy (or use a hostile thug moved near the car)
        for (UWORD idx = thing_class_head[CLASS_PERSON]; idx; idx = TO_THING(idx)->NextLink) {
            Thing* t = TO_THING(idx);
            if (t->Genus.Person->PlayerID || t->State == STATE_DEAD || t->State == STATE_DYING)
                continue;
            if (t->Genus.Person->pcom_ai == PCOM_AI_GANG || t->Genus.Person->pcom_ai == PCOM_AI_GUARD) {
                enemy = t;
                break;
            }
        }
        if (car) {
            SLONG cx = car->WorldPos.X >> 8;
            SLONG cz = car->WorldPos.Z >> 8;
            SLONG cy = PAP_calc_height_at(cx, cz);
            // Put Darci directly into the car driving
            set_person_enter_vehicle(darci, car, 0);
            darci->Genus.Person->Health = 200;
            car->Genus.Vehicle->Health = 300;
            if (enemy) {
                GameCoord epos = { (cx + 320) << 8, PAP_calc_height_at(cx + 320, cz + 256) << 8, (cz + 256) << 8 };
                move_thing_on_map(enemy, &epos);
                enemy->Flags |= FLAGS_HAS_GUN;
                PCOM_set_person_ai_navtokill(enemy, darci);
            }
            FC_force_camera_behind(0);
            render_interp_reset();
        }
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        if (!car)
            return;

        if (phase == 0) {
            if (darci->Genus.Person->Flags & FLAG_PERSON_DRIVING) {
                inp.hold_key(KKEY_W);
            }
        } else if (phase == 1) {
            // Cutscene active & frozen: hold Modern throttle + steer + tap siren!
            inp.hold_key(KKEY_W);
            inp.hold_key(KKEY_A);
            if (phase_tick == 5 || phase_tick == 15)
                inp.hold_key(KKEY_E); // Siren
        } else if (phase == 2) {
            // Cutscene ended: release all keys to verify siren does not leak
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        if (!car) {
            finalize();
            return;
        }
        phase_tick++;

        if (phase == 0) {
            if (tick == 2) request_frame("Boarding & accelerating car", true);
            if ((darci->Genus.Person->Flags & FLAG_PERSON_DRIVING)
                && (abs(car->Velocity) >= 280 || phase_tick >= 40)) {
                // Ensure meaningful speed even if road was tight
                if (abs(car->Velocity) < 280)
                    car->Velocity = 380;
                speed_before_cutscene = abs(car->Velocity);
                car_hp_before = car->Genus.Vehicle->Health;
                darci_hp_before = darci->Genus.Person->Health;
                siren_before = car->Genus.Vehicle->Siren;

                // Activate frozen cutscene!
                allow_cutscene = true;
                EWAY_cam_active = 1;
                EWAY_cam_freeze = 1;

                // Check THING_find_sphere skips player-driven car when hit_player == 0
                THING_INDEX found[64];
                UBYTE saved_hit_player = hit_player;
                hit_player = 0;
                SLONG cnt = THING_find_sphere(
                    car->WorldPos.X >> 8, car->WorldPos.Y >> 8, car->WorldPos.Z >> 8,
                    512, found, 64, (1u << CLASS_VEHICLE));
                hit_player = saved_hit_player;
                bool car_found = false;
                for (SLONG i = 0; i < cnt; ++i) {
                    if (found[i] == THING_NUMBER(car))
                        car_found = true;
                }
                sphere_skipped_car = !car_found;

                ceasefire_pred_true = (dont_hurt_target_during_cutscene(enemy ? enemy : darci, car) != 0);

                request_frame("Cutscene frozen (holding W+A+Siren)", true);
                phase = 1;
                phase_tick = 0;
            }
        } else if (phase == 1) {
            if (car->Genus.Vehicle->Siren != siren_before)
                siren_changed_during = true;
            if (phase_tick == 20) request_frame("Mid-cutscene braking", true);
            if (phase_tick >= 45) {
                speed_end_cutscene = abs(car->Velocity);
                request_frame("Cutscene end: car braked to 0", true);
                allow_cutscene = false;
                EWAY_cam_active = 0;
                EWAY_cam_freeze = 0;
                phase = 2;
                phase_tick = 0;
            }
        } else if (phase == 2) {
            if (car->Genus.Vehicle->Siren != siren_before)
                siren_leaked_after = true;
            if (phase_tick >= 6) {
                request_frame("Post-cutscene: no siren leak", true);
                finalize();
                return;
            }
        }

        if (!capture_this_tick && (tick % 5 == 0))
            request_frame("", false);
    }

    void finalize()
    {
        EWAY_cam_active = 0;
        EWAY_cam_freeze = 0;
        Thing* darci = NET_PERSON(0);
        bool zero_car_dmg = car && (car->Genus.Vehicle->Health >= car_hp_before);
        bool zero_darci_dmg = darci && (darci->Genus.Person->Health >= darci_hp_before);
        add_assert("car_had_speed_before_cutscene", ">= 280", std::to_string(speed_before_cutscene), speed_before_cutscene >= 280);
        add_assert("car_braked_to_zero_during_cutscene", "== 0", std::to_string(speed_end_cutscene), speed_end_cutscene == 0);
        add_assert("siren_blocked_during_cutscene", "false", siren_changed_during ? "true" : "false", !siren_changed_during);
        add_assert("siren_no_leak_after_cutscene", "false", siren_leaked_after ? "true" : "false", !siren_leaked_after);
        add_assert("thing_find_sphere_skips_player_car", "true", sphere_skipped_car ? "true" : "false", sphere_skipped_car);
        add_assert("dont_hurt_target_during_cutscene_car", "true", ceasefire_pred_true ? "true" : "false", ceasefire_pred_true);
        add_assert("zero_damage_to_car_and_darci", "0 damage",
            (zero_car_dmg && zero_darci_dmg) ? "0 damage" : "damaged", zero_car_dmg && zero_darci_dmg);
        done = true;
    }
};

// ---------------------------------------------------------------------------
// SUITE 3: test_gym (using exact coordinates from test_gym_landmarks.json)
// ---------------------------------------------------------------------------

// 7. Fall onto 2-storey roof preserves roof landing height (~512), NOT snapped to street 0
class ScenFallRoofLandingHeight : public ScenarioBase {
public:
    ScenFallRoofLandingHeight()
    {
        res.id = "fall_roof_landing_height";
        res.group = "A";
        res.title = "Plunge Onto Lower 2-Storey Roof Preserves Roof Landing Height";
        res.description_en = "Run-jump West off tower_8st (Y=2048) onto adjacent_2st_roof (Y=512) in test_gym; verify Darci plunges into ANIM_PLUNGE_FRONT_SLAM and rests on the 2-storey roof (~512), NOT snapped down to street 0.";
        res.description_ru = "Прыжок на запад с башни tower_8st (Y=2048) на крышу adjacent_2st_roof (Y=512) в test_gym: Дарси падает в ANIM_PLUNGE_FRONT_SLAM и остаётся на крыше (~512), а не проваливается на улицу (Y=0).";
        res.mission = "test_gym";
        record_av = true;
    }

    bool saw_plunge = false;
    bool saw_front_slam = false;
    int land_tick = -1;
    SLONG resting_y = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        darci->Genus.Person->Health = 200;
        // Exact tower_8st.drop_west_to_2st_roof.launch from test_gym_landmarks.json (slightly further back for jump run-up)
        teleport_darci(darci, 11480, 2048, 11648, 512);
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        if (tick >= 3 && tick <= 14 && land_tick < 0) {
            inp.hold_key(KKEY_W);
            if (tick >= 8 && tick <= 11)
                inp.hold_key(KKEY_SPACE);
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;

        if (tick >= 20 && tick <= 50 && (tick % 4 == 0 || darci->State == STATE_DYING)) {
            SLONG fx = 0, fy = 0, fz = 0;
            calc_sub_objects_position(darci, darci->Draw.Tweened->AnimTween, 3, &fx, &fy, &fz);
            SLONG gh = PAP_calc_height_at_thing(darci, darci->WorldPos.X >> 8, darci->WorldPos.Z >> 8);
            fprintf(stderr, "  [fall_roof_diag] tick=%d turn=%d tid=%d y=%d foot_y=%d gh=%d DY=%d anim=%d hp=%d\n",
                tick, (int)GAME_TURN, (int)THING_NUMBER(darci),
                (int)(darci->WorldPos.Y >> 8), (int)fy, (int)gh, (int)darci->DY, (int)anim, (int)darci->Genus.Person->Health);
        }

        if (tick == 2) request_frame("Start on 8-storey tower", true);
        if (anim == ANIM_PLUNGE_START || anim == ANIM_PLUNGE_FORWARDS) {
            if (!saw_plunge) {
                saw_plunge = true;
                request_frame("Plunging toward 2-storey roof", true);
            }
        }
        if (land_tick < 0 && (darci->State == STATE_DYING || darci->State == STATE_DEAD || anim == ANIM_PLUNGE_FRONT_SLAM)) {
            land_tick = tick;
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            request_frame("Impact on 2-storey roof", true);
        }
        if (land_tick >= 0) {
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            if (tick == land_tick + 12) request_frame("Bounce on roof", false);
            if (tick == land_tick + 55) {
                resting_y = darci->WorldPos.Y >> 8;
                request_frame("Settled on 2-storey roof", true);
                finalize();
                return;
            }
        }
        if (!capture_this_tick && (tick % 4 == 0))
            request_frame("", false);
        if (tick >= 160) {
            resting_y = darci->WorldPos.Y >> 8;
            finalize();
        }
    }

    void finalize()
    {
        bool on_2st_roof = (resting_y >= 380 && resting_y <= 560);
        add_assert("entered_plunge", "true", saw_plunge ? "true" : "false", saw_plunge);
        add_assert("landed_in_plunge_front_slam", "true", saw_front_slam ? "true" : "false", saw_front_slam);
        add_assert("final_resting_y_on_2st_roof", "[380..560] (~512, not 0)", std::to_string(resting_y), on_2st_roof);
        done = true;
    }
};

// 8. Predictive lethal fall plunge at low HP (4-storey drop < 0x600)
class ScenFallPredictiveLowHp : public ScenarioBase {
public:
    ScenFallPredictiveLowHp()
    {
        res.id = "fall_predictive_low_hp";
        res.group = "A";
        res.title = "Predictive Mid-Air Plunge on 4-Storey Lethal Fall at Low HP";
        res.description_en = "Darci at Health=50 jumps off roof_4st_low_hp (Y=1024 < 0x600) in test_gym; verify predictive lethal check triggers ANIM_PLUNGE_START in mid-air and lands in ANIM_PLUNGE_FRONT_SLAM.";
        res.description_ru = "Дарси с Health=50 прыгает с 4-этажной крыши roof_4st_low_hp (Y=1024 < 0x600): прогностическая проверка запускает ANIM_PLUNGE_START в воздухе и приземление в ANIM_PLUNGE_FRONT_SLAM.";
        res.mission = "test_gym";
        record_av = true;
    }

    bool saw_plunge_midair = false;
    bool saw_front_slam = false;
    int land_tick = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        // Exact roof_4st_low_hp.launch from test_gym_landmarks.json
        teleport_darci(darci, 11648, 1024, 9430, 0);
        darci->Genus.Person->Health = 50;
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        if (tick >= 3 && tick <= 14 && land_tick < 0) {
            inp.hold_key(KKEY_W);
            if (tick >= 7 && tick <= 10)
                inp.hold_key(KKEY_SPACE);
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;

        if (tick >= 18 && tick <= 46 && (tick % 4 == 0 || darci->State == STATE_DYING)) {
            SLONG fx = 0, fy = 0, fz = 0;
            calc_sub_objects_position(darci, darci->Draw.Tweened->AnimTween, 3, &fx, &fy, &fz);
            SLONG gh = PAP_calc_height_at_thing(darci, darci->WorldPos.X >> 8, darci->WorldPos.Z >> 8);
            fprintf(stderr, "  [fall_pred_diag] tick=%d turn=%d tid=%d y=%d foot_y=%d gh=%d DY=%d anim=%d hp=%d\n",
                tick, (int)GAME_TURN, (int)THING_NUMBER(darci),
                (int)(darci->WorldPos.Y >> 8), (int)fy, (int)gh, (int)darci->DY, (int)anim, (int)darci->Genus.Person->Health);
        }

        if (tick == 2) request_frame("Start on 4-storey roof (HP=50)", true);
        if (land_tick < 0 && (anim == ANIM_PLUNGE_START || anim == ANIM_PLUNGE_FORWARDS)
            && darci->State != STATE_DYING && darci->State != STATE_DEAD) {
            if (!saw_plunge_midair) {
                saw_plunge_midair = true;
                request_frame("Predictive ANIM_PLUNGE_START mid-air", true);
            }
        }
        if (land_tick < 0 && (darci->State == STATE_DYING || darci->State == STATE_DEAD || anim == ANIM_PLUNGE_FRONT_SLAM)) {
            land_tick = tick;
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            request_frame("Impact ANIM_PLUNGE_FRONT_SLAM", true);
        }
        if (land_tick >= 0) {
            if (anim == ANIM_PLUNGE_FRONT_SLAM)
                saw_front_slam = true;
            if (tick == land_tick + 12) request_frame("Bounce", false);
            if (tick == land_tick + 55) {
                request_frame("Settled on street", true);
                finalize();
                return;
            }
        }
        if (!capture_this_tick && (tick % 3 == 0))
            request_frame("", false);
        if (tick >= 140)
            finalize();
    }

    void finalize()
    {
        add_assert("predictive_plunge_triggered_midair", "true", saw_plunge_midair ? "true" : "false", saw_plunge_midair);
        add_assert("landed_in_plunge_front_slam", "true", saw_front_slam ? "true" : "false", saw_front_slam);
        done = true;
    }
};

// 9. Short fatal drop uses ANIM_BIGLAND_DIE starting at f01 (NOT upright f00)
class ScenFallShortBiglandDieF01 : public ScenarioBase {
public:
    ScenFallShortBiglandDieF01()
    {
        res.id = "fall_short_bigland_die_f01";
        res.group = "A";
        res.title = "Short Non-Plunge Fatal Drop Starts ANIM_BIGLAND_DIE at Compressed f01 (No Upright f00)";
        res.description_en = "Drop off roof_3st_short_fatal (Y=768) in test_gym without mid-air plunge (simulating mid-fall damage dropping HP to 2 right before impact); verify ANIM_BIGLAND_DIE starts at FrameIndex==1 (f01, never upright f00) with grounded feet.";
        res.description_ru = "Короткое смертельное падение с roof_3st_short_fatal (Y=768) без перехода в plunge (HP падает до 2 перед землёй): ANIM_BIGLAND_DIE начинается со сжатого кадра FrameIndex==1 (f01, без стоячего f00), ноги на земле.";
        res.mission = "test_gym";
        record_av = true;
    }

    bool saw_bigland_die = false;
    int first_bigland_frame = -1;
    SLONG land_y = 0;
    int land_tick = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        // Start with full HP during drop so predictive plunge does not trigger on this 3-storey drop;
        // just before touchdown (y < 140), drop HP to 2 (simulating mid-fall hit) so landing hits the
        // ANIM_BIGLAND_DIE fallback and verifies compressed FrameIndex == 1 (f01) with grounded feet!
        teleport_darci(darci, 13440, 768, 9320, 0);
        darci->Genus.Person->Health = 200;
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        if (tick >= 4 && tick <= 13 && land_tick < 0) {
            inp.hold_key(KKEY_W);
        }
        // Drop HP to 2 right before touchdown (after the last 1-in-4 plunge check tick)
        // to simulate mid-fall damage causing a non-plunge ANIM_BIGLAND_DIE landing.
        if (land_tick < 0 && darci && (darci->WorldPos.Y >> 8) < 150 && darci->DY < -18000) {
            darci->Genus.Person->Health = 2;
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        int fi = darci->Draw.Tweened ? (int)darci->Draw.Tweened->FrameIndex : -1;

        if (tick == 2) request_frame("Start on 3-storey roof (HP=10)", true);

        if (anim == ANIM_BIGLAND_DIE && !saw_bigland_die) {
            saw_bigland_die = true;
            first_bigland_frame = fi;
            land_tick = tick;
            land_y = darci->WorldPos.Y >> 8;
            request_frame("First ANIM_BIGLAND_DIE tick (f01)", true);
        } else if (land_tick < 0 && (darci->State == STATE_DYING || darci->State == STATE_DEAD)) {
            land_tick = tick;
            land_y = darci->WorldPos.Y >> 8;
            request_frame("Fatal landing tick", true);
        }

        if (land_tick >= 0) {
            if (tick == land_tick + 12) request_frame("Collapsing on street", false);
            if (tick == land_tick + 55) {
                request_frame("Settled on street", true);
                finalize();
                return;
            }
        }
        if (!capture_this_tick && (tick % 3 == 0))
            request_frame("", false);
        if (tick >= 130)
            finalize();
    }

    void finalize()
    {
        bool grounded = (land_y >= -48 && land_y <= 48);
        add_assert("entered_anim_bigland_die", "true", saw_bigland_die ? "true" : "false", saw_bigland_die);
        add_assert("bigland_die_starts_at_f01_not_f00", ">= 1 (f01)", std::to_string(first_bigland_frame), first_bigland_frame >= 1);
        add_assert("feet_grounded_on_street", "[-48..48]", std::to_string(land_y), grounded);
        done = true;
    }
};

// 10. Non-lethal 2-storey drop: never plunges, never screams
class ScenFallNonlethalNoPlunge : public ScenarioBase {
public:
    ScenFallNonlethalNoPlunge()
    {
        res.id = "fall_nonlethal_no_plunge";
        res.group = "A";
        res.title = "Non-Lethal 2-Storey Drop Never Triggers Plunge or Scream";
        res.description_en = "Full HP (200) Darci drops off roof_2st_nonlethal (Y=512) in test_gym; verify she NEVER enters ANIM_PLUNGE_*, never screams, and lands alive.";
        res.description_ru = "Дарси с полным HP (200) спрыгивает с 2-этажной крыши roof_2st_nonlethal (Y=512): не входит в ANIM_PLUNGE_*, не кричит, приземляется живой.";
        res.mission = "test_gym";
    }

    bool ever_plunged = false;
    bool ever_screamed = false;
    bool left_roof = false;
    bool landed_on_street = false;
    int land_tick = -1;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        teleport_darci(darci, 15232, 512, 9320, 0);
        darci->Genus.Person->Health = 200;
        MFX_stop(MFX_CHANNEL_ALL, MFX_WAVE_ALL);
    }

    void before_tick(SynthInput& inp) override
    {
        if (tick >= 2 && tick <= 12 && !landed_on_street) {
            inp.hold_key(KKEY_W);
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        SLONG y = darci->WorldPos.Y >> 8;

        if (tick == 2) request_frame("Start on 2-storey roof (HP=200)", true);
        if (y < 460) left_roof = true;
        if (anim == ANIM_PLUNGE_START || anim == ANIM_PLUNGE_FORWARDS || anim == ANIM_PLUNGE_FRONT_SLAM)
            ever_plunged = true;
        if (is_darci_scream_playing(darci))
            ever_screamed = true;
        if (left_roof && !landed_on_street && y <= 32 && darci->State != STATE_JUMPING) {
            landed_on_street = true;
            land_tick = tick;
            request_frame("Landed safely on street", true);
        }
        if (land_tick >= 0 && tick >= land_tick + 10) {
            request_frame("Standing alive", true);
            finalize();
            return;
        }
        if (!capture_this_tick && (tick % 4 == 0))
            request_frame("", false);
        if (tick >= 80)
            finalize();
    }

    void finalize()
    {
        Thing* darci = NET_PERSON(0);
        bool alive = darci && darci->State != STATE_DEAD && darci->State != STATE_DYING && darci->Genus.Person->Health > 0;
        add_assert("dropped_to_street", "true", landed_on_street ? "true" : "false", landed_on_street);
        add_assert("never_entered_plunge", "false", ever_plunged ? "true" : "false", !ever_plunged);
        add_assert("never_screamed", "false", ever_screamed ? "true" : "false", !ever_screamed);
        add_assert("survived_landing", "alive", alive ? ("alive HP=" + std::to_string(darci->Genus.Person->Health)) : "dead", alive);
        done = true;
    }
};

// 11. Car skid exit in Modern scheme -> unmanned car keeps sliding
class ScenCarSkidExitModern : public ScenarioBase {
public:
    ScenCarSkidExitModern()
    {
        res.id = "car_skid_exit_modern";
        res.group = "B";
        res.title = "Modern Skid Exit: Bail Out During Skid & Unmanned Car Keeps Sliding";
        res.description_en = "Drive car_test_1 East on test_gym road, brake+turn into Skid>=3, press F (KB_MOD_FOOT_USE) once Velocity<250; verify Darci exits and unmanned car keeps sliding with QDIST2(|VelX|,|VelZ|)>=2048.";
        res.description_ru = "Разгон на car_test_1 на восток (test_gym), торможение+поворот в занос Skid>=3, нажатие F: Дарси выпрыгивает, пустая машина продолжает скользить (QDIST2(|VelX|,|VelZ|)>=2048).";
        res.mission = "test_gym";
    }

    Thing* car = nullptr;
    int phase = 0; // 0=enter, 1=accel, 2=skid+press F, 3=observe driverless slide
    int phase_tick = 0;
    bool reached_skid = false;
    bool exited_during_skid = false;
    SLONG max_unmanned_slide = 0;
    SLONG exit_skid_val = 0;
    SLONG exit_vel_val = 0;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        car = find_nearest_thing_of_class(CLASS_VEHICLE, 11776, 16512, 2000, false);
        if (car) {
            set_person_enter_vehicle(darci, car, 0);
            FC_force_camera_behind(0);
            render_interp_reset();
        }
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        if (!car) return;

        if (phase == 1) {
            inp.hold_key(KKEY_W);
        } else if (phase == 2) {
            inp.hold_key(KKEY_SPACE); // Brake
            inp.hold_key(KKEY_A);     // Turn left into sideways skid
            if (car->Genus.Vehicle->Skid >= 3 && abs(car->Velocity) < 250) {
                inp.hold_key(KKEY_F); // Modern foot/car use -> exit!
            }
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        if (!car) { finalize(); return; }
        phase_tick++;

        if (phase == 0) {
            if (darci->Genus.Person->Flags & FLAG_PERSON_DRIVING) {
                phase = 1;
                phase_tick = 0;
                request_frame("Driving East - accelerating", true);
            }
        } else if (phase == 1) {
            // Vehicle::pedals requires velocity > 1600 to trigger brake Skid=1->2->3
            if (abs(car->Velocity) >= 1800 || phase_tick >= 65) {
                fprintf(stderr, "  [car_skid] phase1->2 at tick=%d Vel=%d\n", tick, (int)car->Velocity);
                phase = 2;
                phase_tick = 0;
                request_frame("High speed -> initiating brake+turn skid", true);
            }
        } else if (phase == 2) {
            if (car->Genus.Vehicle->Skid >= 3)
                reached_skid = true;
            if (!(darci->Genus.Person->Flags & FLAG_PERSON_DRIVING)) {
                exited_during_skid = true;
                exit_skid_val = car->Genus.Vehicle->Skid;
                exit_vel_val = car->Velocity;
                phase = 3;
                phase_tick = 0;
                request_frame("Darci bailed out mid-skid!", true);
            } else if (phase_tick >= 35) {
                fprintf(stderr, "  [car_skid] phase2 timeout Vel=%d Skid=%d VelX=%d VelZ=%d\n",
                    (int)car->Velocity, (int)car->Genus.Vehicle->Skid,
                    (int)car->Genus.Vehicle->VelX, (int)car->Genus.Vehicle->VelZ);
                finalize();
                return;
            }
        } else if (phase == 3) {
            SLONG slide = QDIST2(abs(car->Genus.Vehicle->VelX), abs(car->Genus.Vehicle->VelZ));
            if (slide > max_unmanned_slide)
                max_unmanned_slide = slide;
            if (phase_tick == 8) request_frame("Unmanned car sliding sideways", true);
            if (phase_tick >= 20) {
                request_frame("Post-skid rest", true);
                finalize();
                return;
            }
        }
        if (!capture_this_tick && (tick % 4 == 0))
            request_frame("", false);
    }

    void finalize()
    {
        add_assert("entered_skid_ge_3", "true", reached_skid ? "true" : "false", reached_skid);
        add_assert("exited_car_during_skid", "true",
            exited_during_skid ? ("true (Skid=" + std::to_string(exit_skid_val) + ", Vel=" + std::to_string(exit_vel_val) + ")") : "false",
            exited_during_skid);
        add_assert("unmanned_car_kept_sliding", ">= 2048", std::to_string(max_unmanned_slide), max_unmanned_slide >= 2048);
        done = true;
    }
};

// 12a. High straight speed blocks exit
class ScenCarStraightHighSpeedNoExit : public ScenarioBase {
public:
    ScenCarStraightHighSpeedNoExit()
    {
        res.id = "car_straight_high_speed_no_exit";
        res.group = "B";
        res.title = "Straight High-Speed Driving Still Blocks F Exit";
        res.description_en = "Drive car_test_1 straight East at Velocity>=300 on test_gym road and press F; verify Darci cannot exit (FLAG_PERSON_DRIVING stays set).";
        res.description_ru = "Движение прямо на высокой скорости (Velocity>=300) и нажатие F: выход из машины по-прежнему заблокирован.";
        res.mission = "test_gym";
    }

    Thing* car = nullptr;
    int phase = 0;
    int phase_tick = 0;
    SLONG test_vel = 0;
    bool stayed_driving = true;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        car = find_nearest_thing_of_class(CLASS_VEHICLE, 11776, 16512, 2000, false);
        if (car) {
            set_person_enter_vehicle(darci, car, 0);
            FC_force_camera_behind(0);
            render_interp_reset();
        }
    }

    void before_tick(SynthInput& inp) override
    {
        if (!car) return;
        if (phase == 1) {
            inp.hold_key(KKEY_W);
        } else if (phase == 2) {
            inp.hold_key(KKEY_W);
            if (phase_tick == 2 || phase_tick == 5)
                inp.hold_key(KKEY_F);
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        if (!car) { finalize(); return; }
        phase_tick++;

        if (phase == 0) {
            if (darci->Genus.Person->Flags & FLAG_PERSON_DRIVING) {
                phase = 1;
                phase_tick = 0;
            }
        } else if (phase == 1) {
            if (abs(car->Velocity) >= 350 || phase_tick >= 40) {
                test_vel = abs(car->Velocity);
                phase = 2;
                phase_tick = 0;
                request_frame("High straight speed - pressing F", true);
            }
        } else if (phase == 2) {
            if (!(darci->Genus.Person->Flags & FLAG_PERSON_DRIVING))
                stayed_driving = false;
            if (phase_tick >= 10) {
                request_frame("Still driving (exit blocked)", true);
                finalize();
                return;
            }
        }
    }

    void finalize()
    {
        add_assert("speed_at_exit_attempt", ">= 250", std::to_string(test_vel), test_vel >= 250);
        add_assert("exit_blocked_at_high_straight_speed", "true (stayed driving)",
            stayed_driving ? "true" : "false (exited!)", stayed_driving);
        done = true;
    }
};

// 12b. Airborne car blocks exit
class ScenCarAirborneNoExit : public ScenarioBase {
public:
    ScenCarAirborneNoExit()
    {
        res.id = "car_airborne_no_exit";
        res.group = "B";
        res.title = "Airborne Car (FLAG_VEH_IN_AIR) Still Blocks F Exit";
        res.description_en = "While driving slowly with FLAG_VEH_IN_AIR set (lifted off ground), press F; verify Darci cannot exit mid-air.";
        res.description_ru = "Машина в воздухе (FLAG_VEH_IN_AIR) на малой скорости + нажатие F: выход из машины в воздухе заблокирован.";
        res.mission = "test_gym";
    }

    Thing* car = nullptr;
    int phase = 0;
    int phase_tick = 0;
    bool was_in_air = false;
    bool stayed_driving = true;

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        car = find_nearest_thing_of_class(CLASS_VEHICLE, 11776, 16512, 2000, false);
        if (car) {
            set_person_enter_vehicle(darci, car, 0);
            FC_force_camera_behind(0);
            render_interp_reset();
        }
    }

    void before_tick(SynthInput& inp) override
    {
        if (!car) return;
        if (phase == 1) {
            // Keep car airborne at low scalar speed
            car->Velocity = 50;
            car->Genus.Vehicle->Flags |= FLAG_VEH_IN_AIR;
            GameCoord pos = car->WorldPos;
            pos.Y = (300 << 8);
            move_thing_on_map(car, &pos);
            if (phase_tick == 2 || phase_tick == 4)
                inp.hold_key(KKEY_F);
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        if (!car) { finalize(); return; }
        phase_tick++;

        if (phase == 0) {
            if (darci->Genus.Person->Flags & FLAG_PERSON_DRIVING) {
                phase = 1;
                phase_tick = 0;
                request_frame("Car airborne - pressing F", true);
            }
        } else if (phase == 1) {
            if (car->Genus.Vehicle->Flags & FLAG_VEH_IN_AIR)
                was_in_air = true;
            if (!(darci->Genus.Person->Flags & FLAG_PERSON_DRIVING))
                stayed_driving = false;
            if (phase_tick >= 8) {
                request_frame("Still inside airborne car", true);
                finalize();
                return;
            }
        }
    }

    void finalize()
    {
        add_assert("flag_veh_in_air_active", "true", was_in_air ? "true" : "false", was_in_air);
        add_assert("exit_blocked_while_airborne", "true (stayed driving)",
            stayed_driving ? "true" : "false (exited!)", stayed_driving);
        done = true;
    }
};

// Helper to set up Zone 3 melee arena lock-on
Thing* setup_melee_arena(Thing* darci, SWORD thug_hp = 300)
{
    Thing* thug = find_nearest_thing_of_class(CLASS_PERSON, 12160, 20608, 1500, true);
    if (!thug) return nullptr;
    GameCoord tpos = { 12160 << 8, 0, 20608 << 8 };
    move_thing_on_map(thug, &tpos);
    set_person_idle(thug);
    thug->Draw.Tweened->Angle = 0; // Facing North toward Darci
    thug->Genus.Person->Health = thug_hp;
    thug->Genus.Person->pcom_ai = PCOM_AI_NONE; // Hold steady for deterministic strike timing
    render_interp_mark_teleport(thug);

    darci->Genus.Person->Health = 200;
    teleport_darci(darci, 12160, 0, 20429, 1024); // Facing South (+Z) at thug
    darci->Genus.Person->Mode = PERSON_MODE_FIGHT;
    darci->Genus.Person->Target = THING_NUMBER(thug);
    set_person_fight_idle(darci);
    FC_force_camera_behind(0);
    render_interp_reset();
    return thug;
}

// 13. Melee: no active step cancel during ANIM_PUNCH_COMBO1
class ScenMeleeNoActiveStepCancel : public ScenarioBase {
public:
    ScenMeleeNoActiveStepCancel()
    {
        res.id = "melee_no_active_step_cancel";
        res.group = "D";
        res.title = "Melee: Active Punch Frames Cannot Be Step-Cancelled";
        res.description_en = "Lock onto melee_thug_1 in test_gym, punch (ANIM_PUNCH_COMBO1), hold Left/Right on active strike frames; verify Darci stays in SUB_STATE_PUNCH and never step-cancels mid-strike.";
        res.description_ru = "Захват цели melee_thug_1 (test_gym), удар (ANIM_PUNCH_COMBO1) и нажатие Left/Right в активных кадрах: Дарси остаётся в SUB_STATE_PUNCH, отмена шагом невозможна.";
        res.mission = "test_gym";
    }

    Thing* thug = nullptr;
    bool started_punch = false;
    bool pressed_side_during_active = false;
    bool cancelled_to_step = false;

    void on_start() override
    {
        thug = setup_melee_arena(NET_PERSON(0), 300);
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        if (tick == 3) {
            inp.hold_mbtn(MBTN_LEFT); // Punch!
        } else if (started_punch && anim == ANIM_PUNCH_COMBO1) {
            inp.hold_key((tick & 1) ? KKEY_A : KKEY_D);
            pressed_side_during_active = true;
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;

        if (tick == 2) request_frame("Fight stance locked on thug", true);
        if (anim == ANIM_PUNCH_COMBO1 && darci->SubState == SUB_STATE_PUNCH) {
            if (!started_punch) {
                started_punch = true;
                request_frame("ANIM_PUNCH_COMBO1 active - mashing A/D", true);
            }
        }
        if (pressed_side_during_active && darci->SubState == SUB_STATE_STEP_FORWARD && anim != ANIM_PUNCH_RETURN1) {
            cancelled_to_step = true;
        }
        if (started_punch && anim == ANIM_PUNCH_RETURN1) {
            request_frame("Reached ANIM_PUNCH_RETURN1 without active cancel", true);
            finalize();
            return;
        }
        if (!capture_this_tick && (tick % 2 == 0))
            request_frame("", false);
        if (tick >= 30)
            finalize();
    }

    void finalize()
    {
        add_assert("started_punch_combo1", "true", started_punch ? "true" : "false", started_punch);
        add_assert("side_direction_pressed_during_active", "true", pressed_side_during_active ? "true" : "false", pressed_side_during_active);
        add_assert("no_active_step_cancel", "false", cancelled_to_step ? "true (CANCELLED!)" : "false", !cancelled_to_step);
        done = true;
    }
};

// 14. Melee: return-phase step allowed, punch blocked at FrameIndex < 2, allowed at FrameIndex >= 2
class ScenMeleeReturnStepAndFrame2Punch : public ScenarioBase {
public:
    ScenMeleeReturnStepAndFrame2Punch()
    {
        res.id = "melee_return_step_and_frame2_punch";
        res.group = "D";
        res.title = "Melee: Return-Phase Step Cancel & Step FrameIndex >= 2 Punch Gate";
        res.description_en = "Punch -> wait for ANIM_PUNCH_RETURN1 (COMBAT_NONE) -> press Right to enter SUB_STATE_STEP_FORWARD -> press Punch at FrameIndex<2 (assert blocked) -> press Punch at FrameIndex>=2 (assert fires SUB_STATE_PUNCH).";
        res.description_ru = "Удар -> ожидание ANIM_PUNCH_RETURN1 (COMBAT_NONE) -> шаг вправо в SUB_STATE_STEP_FORWARD -> удар на FrameIndex<2 заблокирован -> удар на FrameIndex>=2 срабатывает.";
        res.mission = "test_gym";
    }

    Thing* thug = nullptr;
    int phase = 0; // 0=punch, 1=wait return1 & press D, 2=in step (<2 press punch), 3=wait >=2 press punch
    bool entered_return1 = false;
    bool entered_step = false;
    bool early_punch_tested = false;
    bool early_punch_blocked = true;
    bool late_punch_tested = false;
    bool late_punch_fired = false;

    void on_start() override
    {
        thug = setup_melee_arena(NET_PERSON(0), 300);
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        UBYTE fi = darci->Draw.Tweened ? darci->Draw.Tweened->FrameIndex : 0;

        if (phase == 0 && tick == 3) {
            inp.hold_mbtn(MBTN_LEFT);
        } else if (phase == 1 && anim == ANIM_PUNCH_RETURN1) {
            entered_return1 = true;
            inp.hold_key(KKEY_D); // Step right during COMBAT_NONE return!
        } else if (phase == 2 && darci->SubState == SUB_STATE_STEP_FORWARD) {
            if (!early_punch_tested && fi < 2) {
                inp.hold_mbtn(MBTN_LEFT);
                early_punch_tested = true;
            } else if (early_punch_tested && !late_punch_tested && fi >= 2) {
                inp.hold_mbtn(MBTN_LEFT);
                late_punch_tested = true;
            }
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        UBYTE fi = darci->Draw.Tweened ? darci->Draw.Tweened->FrameIndex : 0;

        if (tick == 2) request_frame("Fight stance", true);

        if (phase == 0 && anim == ANIM_PUNCH_COMBO1) {
            phase = 1;
            request_frame("ANIM_PUNCH_COMBO1", false);
        } else if (phase == 1 && darci->SubState == SUB_STATE_STEP_FORWARD) {
            entered_step = true;
            phase = 2;
            request_frame("Step cancel from RETURN1 (fi=" + std::to_string(fi) + ")", true);
        } else if (phase == 2) {
            if (early_punch_tested && !late_punch_tested && darci->SubState == SUB_STATE_PUNCH) {
                early_punch_blocked = false;
            }
            if (early_punch_tested && !late_punch_tested && fi == 1) {
                request_frame("Early punch at fi<2 blocked", true);
            }
            if (late_punch_tested) {
                if (darci->SubState == SUB_STATE_PUNCH) {
                    late_punch_fired = true;
                    request_frame("Late punch at fi>=2 fired!", true);
                    finalize();
                    return;
                }
            }
        }

        if (!capture_this_tick && (tick % 2 == 0))
            request_frame("", false);
        if (tick >= 50)
            finalize();
    }

    void finalize()
    {
        add_assert("entered_punch_return1", "true", entered_return1 ? "true" : "false", entered_return1);
        add_assert("return_phase_step_allowed", "true", entered_step ? "true" : "false", entered_step);
        add_assert("step_punch_blocked_before_frame2", "true",
            (early_punch_tested && early_punch_blocked) ? "true (blocked)" : "false",
            early_punch_tested && early_punch_blocked);
        add_assert("step_punch_allowed_at_frame2_plus", "true",
            (late_punch_tested && late_punch_fired) ? "true (fired)" : "false",
            late_punch_tested && late_punch_fired);
        done = true;
    }
};

// 15. Negative CombatNode safety + 3-hit combo + step directional kick (Timer1 < 5)
class ScenMeleeNegativeNodeAnd3HitCombo : public ScenarioBase {
public:
    ScenMeleeNegativeNodeAnd3HitCombo()
    {
        res.id = "melee_negative_combatnode_and_3hit_combo";
        res.group = "D";
        res.title = "Melee: Negative CombatNode Safety, 3-Hit Combo & Step Directional Kick";
        res.description_en = "Verify (1) early-press negative CombatNode causes no OOB/crash and no active step-cancel, (2) 3-hit combo PUNCH_COMBO1->2->3 works cleanly, and (3) SUB_STATE_STEP_FORWARD directional kick (Timer1<5) still fires immediately.";
        res.description_ru = "Проверка: (1) ранний мисс (отрицательный CombatNode) безопасен и не даёт отменить удар шагом, (2) 3-ударное комбо PUNCH_COMBO1->2->3 работает, (3) направленный кик из шага (Timer1<5) работает.";
        res.mission = "test_gym";
    }

    Thing* thug = nullptr;
    int stage = 0; // 0=negative node test, 1=wait idle, 2=3-hit combo, 3=wait idle, 4=step directional kick
    int stage_tick = 0;
    bool saw_neg_node = false;
    bool neg_node_no_cancel = true;
    bool saw_c1 = false, saw_c2 = false, saw_c3 = false;
    bool step_kick_fired = false;
    bool combo2_pressed = false, combo3_pressed = false;
    int last_press_tick = -10;

    void on_start() override
    {
        thug = setup_melee_arena(NET_PERSON(0), 600);
    }

    void before_tick(SynthInput& inp) override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        UBYTE fi = darci->Draw.Tweened ? darci->Draw.Tweened->FrameIndex : 0;

        if (stage == 0) {
            // Punch on tick 2, then on active strike tick 4 exercise negated CombatNode (-1,
            // matching person_new_combat_node early-press miss) while pressing A to verify
            // is_combat_recovery_node(-1) neither crashes/OOBs nor allows active step-cancel!
            if (stage_tick == 2) {
                inp.hold_mbtn(MBTN_LEFT);
            } else if (stage_tick == 4 && darci->SubState == SUB_STATE_PUNCH && darci->Genus.Person->CombatNode > 0) {
                darci->Genus.Person->CombatNode = -darci->Genus.Person->CombatNode;
                inp.hold_key(KKEY_A);
            } else if (stage_tick >= 5 && stage_tick <= 7 && darci->SubState == SUB_STATE_PUNCH) {
                inp.hold_key(KKEY_A);
            }
        } else if (stage == 2) {
            // 3-hit combo: press punch from idle, then press punch near end of COMBO1 (frame >= 2) and COMBO2 (frame >= 2)
            if (stage_tick == 1) {
                inp.hold_mbtn(MBTN_LEFT);
                last_press_tick = tick;
            } else if (anim == ANIM_PUNCH_COMBO1 && fi >= 2 && !combo2_pressed && tick - last_press_tick >= 2) {
                inp.hold_mbtn(MBTN_LEFT);
                combo2_pressed = true;
                last_press_tick = tick;
            } else if (anim == ANIM_PUNCH_COMBO2 && fi >= 2 && !combo3_pressed && tick - last_press_tick >= 2) {
                inp.hold_mbtn(MBTN_LEFT);
                combo3_pressed = true;
                last_press_tick = tick;
            }
        } else if (stage == 4) {
            // Enter SUB_STATE_STEP_FORWARD cleanly from ANIM_PUNCH_RETURN1, then immediately press Kick while Timer1 < 5
            if (stage_tick == 1) {
                inp.hold_mbtn(MBTN_LEFT);
            } else if (anim == ANIM_PUNCH_RETURN1) {
                inp.hold_key(KKEY_D);
            } else if (darci->SubState == SUB_STATE_STEP_FORWARD && darci->Genus.Person->Timer1 < 5) {
                inp.hold_mbtn(MBTN_RIGHT); // Directional kick!
            }
        }
    }

    void after_tick() override
    {
        Thing* darci = NET_PERSON(0);
        SLONG anim = darci->Draw.Tweened ? darci->Draw.Tweened->CurrentAnim : -1;
        SBYTE cn = darci->Genus.Person->CombatNode;
        stage_tick++;

        if (thug) thug->Genus.Person->Health = 600; // Keep target alive

        if (stage == 0) {
            if (cn < 0) {
                saw_neg_node = true;
                request_frame("Negative CombatNode=" + std::to_string(cn), true);
            }
            if (saw_neg_node && darci->SubState == SUB_STATE_STEP_FORWARD) {
                neg_node_no_cancel = false;
            }
            if (stage_tick >= 12) {
                stage = 1;
                stage_tick = 0;
            }
        } else if (stage == 1) {
            if (darci->State == STATE_IDLE || stage_tick >= 20) {
                // Re-align distance for clean 3-hit combo
                setup_melee_arena(darci, 600);
                stage = 2;
                stage_tick = 0;
            }
        } else if (stage == 2) {
            if (anim == ANIM_PUNCH_COMBO1) saw_c1 = true;
            if (anim == ANIM_PUNCH_COMBO2) {
                if (!saw_c2) request_frame("Combo hit 2 (PUNCH_COMBO2)", true);
                saw_c2 = true;
            }
            if (anim == ANIM_PUNCH_COMBO3) {
                if (!saw_c3) request_frame("Combo hit 3 (PUNCH_COMBO3)", true);
                saw_c3 = true;
            }
            if (saw_c3 || stage_tick >= 40) {
                stage = 3;
                stage_tick = 0;
            }
        } else if (stage == 3) {
            if (darci->State == STATE_IDLE || stage_tick >= 25) {
                setup_melee_arena(darci, 600);
                stage = 4;
                stage_tick = 0;
            }
        } else if (stage == 4) {
            if (darci->SubState == SUB_STATE_KICK) {
                step_kick_fired = true;
                request_frame("Directional kick from step fired!", true);
                finalize();
                return;
            }
            if (stage_tick >= 25) {
                finalize();
                return;
            }
        }

        if (!capture_this_tick && (tick % 4 == 0))
            request_frame("", false);
    }

    void finalize()
    {
        add_assert("negative_combatnode_reached_safely", "CombatNode < 0", saw_neg_node ? "reached (< 0)" : "not reached", saw_neg_node);
        add_assert("negative_combatnode_no_active_step_cancel", "true", neg_node_no_cancel ? "true" : "false", neg_node_no_cancel);
        add_assert("three_hit_combo_1_2_3", "C1 & C2 & C3",
            std::string(saw_c1 ? "C1 " : "") + (saw_c2 ? "C2 " : "") + (saw_c3 ? "C3" : ""),
            saw_c1 && saw_c2 && saw_c3);
        add_assert("step_directional_kick_timer1_lt_5", "true", step_kick_fired ? "true" : "false", step_kick_fired);
        done = true;
    }
};

// 16. 2-storey balcony guard STILL engages (regression check against over-restrictive Item 1 fix)
class ScenBalcony2StoreyGuardEngages : public ScenarioBase {
public:
    ScenBalcony2StoreyGuardEngages()
    {
        res.id = "balcony_2storey_guard_still_engages";
        res.group = "F";
        res.title = "2-Storey Balcony Guard Still Sees, Hears & Can Drop Safely";
        res.description_en = "balcony_guard_1 on 2-storey balcony (Y=512) overlooking darci_courtyard_below (Y=0) in test_gym: verify can_a_see_b==true, hears nearby gunshot, engages Darci, and MAV still allows safe 2-storey FALL_OFF.";
        res.description_ru = "Охранник balcony_guard_1 на балконе 2-го этажа (Y=512) над двором (Y=0) в test_gym: can_a_see_b==true, слышит выстрел, реагирует на Дарси, MAV разрешает безопасный спрыг с 2 этажей.";
        res.mission = "test_gym";
    }

    Thing* guard = nullptr;
    bool can_see = false;
    bool mav_allows_2st_drop = false;
    bool guard_engaged = false;
    std::string guard_final_state = "NORMAL";

    void on_start() override
    {
        Thing* darci = NET_PERSON(0);
        guard = find_nearest_thing_of_class(CLASS_PERSON, 20608, 11597, 1500, true);
        teleport_darci(darci, 20608, 0, 12416, 0);
        darci->Genus.Person->Health = 200;

        if (guard) {
            // In can_a_see_b(): angle = (Arctan(dx, -dz) + 1024) & 2047.
            // For Darci South (+Z, dz > 0) of guard, Arctan(0, -dz) == 0 -> angle == 1024!
            guard->Draw.Tweened->Angle = 1024;
            // Place guard right at the South balcony edge (z=11680) looking down at Darci at z=12250
            GameCoord gpos = { 20608 << 8, 512 << 8, 11680 << 8 };
            move_thing_on_map(guard, &gpos);
            teleport_darci(darci, 20608, 0, 12250, 0);
            can_see = (can_a_see_b(guard, darci) != 0);
            fprintf(stderr, "  [balcony_diag] guard=(%d,%d,%d) ang=%d darci=(%d,%d,%d) can_see=%d can_see_nolos=%d can_see_r2048=%d\n",
                guard->WorldPos.X >> 8, guard->WorldPos.Y >> 8, guard->WorldPos.Z >> 8,
                (int)guard->Draw.Tweened->Angle,
                darci->WorldPos.X >> 8, darci->WorldPos.Y >> 8, darci->WorldPos.Z >> 8,
                (int)can_see,
                (int)can_a_see_b(guard, darci, 0, 1),
                (int)can_a_see_b(guard, darci, -2048, 0));

            // Check MAV South rim of balcony (x=78..82, z=45, dir=3 (+Z))
            for (UBYTE x = 78; x <= 82; ++x) {
                UBYTE caps = MAV_get_caps(x, 45, 3); // dir 3 = +Z (South)
                if (caps & (MAV_CAPS_FALL_OFF | MAV_CAPS_JUMP)) {
                    mav_allows_2st_drop = true;
                    break;
                }
            }
            snap_camera_overview(21400, 720, 12800, 20608, 300, 11900);
        }
    }

    void before_tick(SynthInput&) override
    {
        Thing* darci = NET_PERSON(0);
        if (tick == 4) {
            PCOM_oscillate_tympanum(PCOM_SOUND_GUNSHOT, darci,
                darci->WorldPos.X >> 8, darci->WorldPos.Y >> 8, darci->WorldPos.Z >> 8, 0);
        }
    }

    void after_tick() override
    {
        snap_camera_overview(21400, 720, 12800, 20608, 300, 11900);
        if (guard) {
            UBYTE st = guard->Genus.Person->pcom_ai_state;
            if (st != PCOM_AI_STATE_NORMAL) {
                guard_engaged = true;
                guard_final_state = ai_state_name(st);
            }
        }
        if (tick == 2) request_frame("2-storey balcony guard & Darci below", true);
        else if (tick == 8) request_frame("After gunshot - guard reacting", true);
        else if (tick == 35) request_frame("Guard actively engaging", true);
        else if (tick % 6 == 0) request_frame("", false);

        if (tick >= 40)
            finalize();
    }

    void finalize()
    {
        add_assert("guard_found_on_2st_balcony", "true", guard ? "true" : "false", guard != nullptr);
        add_assert("can_a_see_b_2st_balcony_true", "true", can_see ? "true" : "false", can_see);
        add_assert("mav_allows_safe_2st_drop", "true", mav_allows_2st_drop ? "true" : "false", mav_allows_2st_drop);
        add_assert("guard_engaged_on_sight_and_shot", "true (non-NORMAL)",
            guard_engaged ? ("true (" + guard_final_state + ")") : "false (stayed NORMAL)", guard_engaged);
        done = true;
    }
};

// ---------------------------------------------------------------------------
// Runner global state
// ---------------------------------------------------------------------------

struct RunnerState {
    bool active = false;
    bool hidden = false;
    bool muted = false;
    bool record_av = false;
    std::string suite;
    std::string out_dir = "test_out";
    std::string map_override;
    std::string landmarks_path;
    std::string scenario_filter;

    std::vector<ScenarioBase*> scenarios;
    std::vector<ScenarioResult> completed;
    size_t current_idx = 0;
    bool level_loaded_for_current = false;
    bool scenario_started = false;
    int warmup_ticks = 0;
    bool need_reload = false;
    bool all_finished = false;
    bool results_written = false;

    SynthInput input;
    WavWriter wav;
    int av_frame_counter = 0;
    std::chrono::steady_clock::time_point scen_start_tp;
} g_tr;

void build_scenarios_for_suite()
{
    for (auto* s : g_tr.scenarios)
        delete s;
    g_tr.scenarios.clear();

    std::vector<ScenarioBase*> all;
    if (g_tr.suite == "police1") {
        all.push_back(new ScenFallHighReleaseForward());
        all.push_back(new ScenFallPlungeBlocksFlykick());
        all.push_back(new ScenFallZiplineCutsScream());
    } else if (g_tr.suite == "botanicc") {
        all.push_back(new ScenGrimGardensRooftop());
        all.push_back(new ScenCopRegenClearsFelon());
        all.push_back(new ScenCutsceneCarFreeze());
    } else if (g_tr.suite == "test_gym") {
        all.push_back(new ScenFallRoofLandingHeight());
        all.push_back(new ScenFallPredictiveLowHp());
        all.push_back(new ScenFallShortBiglandDieF01());
        all.push_back(new ScenFallNonlethalNoPlunge());
        all.push_back(new ScenCarSkidExitModern());
        all.push_back(new ScenCarStraightHighSpeedNoExit());
        all.push_back(new ScenCarAirborneNoExit());
        all.push_back(new ScenMeleeNoActiveStepCancel());
        all.push_back(new ScenMeleeReturnStepAndFrame2Punch());
        all.push_back(new ScenMeleeNegativeNodeAnd3HitCombo());
        all.push_back(new ScenBalcony2StoreyGuardEngages());
    }

    for (auto* s : all) {
        if (g_tr.scenario_filter.empty() || s->res.id == g_tr.scenario_filter) {
            g_tr.scenarios.push_back(s);
        } else {
            delete s;
        }
    }
    if (g_tr.scenarios.empty()) {
        fprintf(stderr, "[test_runner] WARNING: no scenarios matched suite='%s' filter='%s'\n",
            g_tr.suite.c_str(), g_tr.scenario_filter.c_str());
        g_tr.all_finished = true;
    }
}

ScenarioBase* current_scen()
{
    if (g_tr.current_idx >= g_tr.scenarios.size())
        return nullptr;
    return g_tr.scenarios[g_tr.current_idx];
}

void finish_current_scenario()
{
    ScenarioBase* s = current_scen();
    if (!s) return;

    g_tr.input.clear_all();
    if (g_tr.wav.is_open()) {
        g_tr.wav.close();
    }

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - g_tr.scen_start_tp);
    s->res.ticks = s->tick;
    s->res.duration_ms = (int)elapsed.count();

    fprintf(stderr, "[test_runner] ==> %s : %s (%d ticks, %d ms, %zu assertions, %zu frames)\n",
        s->res.id.c_str(), s->res.passed ? "PASS" : "FAIL",
        s->res.ticks, s->res.duration_ms, s->res.assertions.size(), s->res.frames.size());

    g_tr.completed.push_back(s->res);
    g_tr.current_idx++;
    g_tr.level_loaded_for_current = false;

    if (g_tr.current_idx >= g_tr.scenarios.size()) {
        g_tr.all_finished = true;
        g_tr.need_reload = false;
    } else {
        // Reload level cleanly for the next scenario so world state is 100% pristine!
        g_tr.need_reload = true;
    }
}

} // anonymous namespace

// ---------------------------------------------------------------------------
// Public C API
// ---------------------------------------------------------------------------

void TEST_RUNNER_parse_cli(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--test-suite") == 0 && i + 1 < argc) {
            g_tr.suite = argv[++i];
            g_tr.active = true;
        } else if (strcmp(argv[i], "--test-out") == 0 && i + 1 < argc) {
            g_tr.out_dir = argv[++i];
        } else if (strcmp(argv[i], "--test-hidden") == 0) {
            g_tr.hidden = true;
        } else if (strcmp(argv[i], "--test-mute") == 0) {
            g_tr.muted = true;
        } else if (strcmp(argv[i], "--test-record-av") == 0) {
            g_tr.record_av = true;
        } else if (strcmp(argv[i], "--test-map") == 0 && i + 1 < argc) {
            g_tr.map_override = argv[++i];
        } else if (strcmp(argv[i], "--test-landmarks") == 0 && i + 1 < argc) {
            g_tr.landmarks_path = argv[++i];
        } else if (strcmp(argv[i], "--test-scenario") == 0 && i + 1 < argc) {
            g_tr.scenario_filter = argv[++i];
        }
    }
    if (g_tr.active) {
        build_scenarios_for_suite();
        fprintf(stderr, "[test_runner] Active suite='%s' out='%s' hidden=%d mute=%d record_av=%d scenarios=%zu\n",
            g_tr.suite.c_str(), g_tr.out_dir.c_str(),
            (int)g_tr.hidden, (int)g_tr.muted, (int)g_tr.record_av, g_tr.scenarios.size());
    }
}

bool TEST_RUNNER_active(void) { return g_tr.active; }
bool TEST_RUNNER_is_hidden(void) { return g_tr.hidden; }
bool TEST_RUNNER_is_muted(void) { return g_tr.muted; }
bool TEST_RUNNER_record_av_enabled(void) { return g_tr.record_av; }
bool TEST_RUNNER_use_audio_loopback(void) { return g_tr.active && (g_tr.record_av || g_tr.muted); }
bool TEST_RUNNER_finished(void) { return g_tr.all_finished; }
bool TEST_RUNNER_needs_level_reload(void) { return g_tr.need_reload; }

int TEST_RUNNER_exit_code(void)
{
    for (const auto& r : g_tr.completed) {
        if (!r.passed)
            return 1;
    }
    return g_tr.completed.empty() ? 1 : 0;
}

const char* TEST_RUNNER_mission_path(void)
{
    if (!g_tr.map_override.empty())
        return g_tr.map_override.c_str();
    if (g_tr.suite == "police1")
        return "levels/police1.ucm";
    if (g_tr.suite == "botanicc")
        return "levels/botanicc.ucm";
    if (g_tr.suite == "test_gym")
        return "levels/test_gym.ucm";
    return "levels/police1.ucm";
}

void suppress_intro_cutscene()
{
    EWAY_cam_active = 0;
    EWAY_cam_freeze = 0;
    GAME_cut_scene = 0;
    POLY_reset_screen_clip();
}

void TEST_RUNNER_on_level_loaded(void)
{
    g_tr.need_reload = false;
    g_tr.input.clear_all();
    ScenarioBase* s = current_scen();
    if (!s) {
        g_tr.all_finished = true;
        return;
    }
    g_tr.level_loaded_for_current = true;
    g_tr.scenario_started = false;
    g_tr.warmup_ticks = 5; // Let EWAY_process() spawn mission NPCs before scenario setup!
    g_tr.scen_start_tp = std::chrono::steady_clock::now();
    g_tr.av_frame_counter = 0;
    suppress_intro_cutscene();

    fprintf(stderr, "\n[test_runner] === Loading scenario [%zu/%zu]: %s (5 warmup ticks) ===\n",
        g_tr.current_idx + 1, g_tr.scenarios.size(), s->res.id.c_str());
}

void TEST_RUNNER_before_tick(void)
{
    ScenarioBase* s = current_scen();
    if (!s || s->done)
        return;

    if (!s->allow_cutscene)
        suppress_intro_cutscene();

    if (!g_tr.scenario_started) {
        if (g_tr.warmup_ticks > 0) {
            g_tr.warmup_ticks--;
            g_tr.input.begin_tick();
            g_tr.input.commit();
            return;
        }
        g_tr.scenario_started = true;
        g_tr.scen_start_tp = std::chrono::steady_clock::now();
        g_tr.av_frame_counter = 0;
        if (g_tr.record_av && s->record_av) {
            fs::path wav_path = fs::path(g_tr.out_dir) / "av" / (s->res.id + ".wav");
            g_tr.wav.open(wav_path, 44100);
            fprintf(stderr, "[test_runner] Recording 60fps AV -> %s\n", wav_path.string().c_str());
        }
        s->on_start();
    }

    s->capture_this_tick = false;
    s->keyframe_this_tick = false;
    s->frame_label.clear();

    g_tr.input.begin_tick();
    s->before_tick(g_tr.input);
    g_tr.input.commit();
}

void TEST_RUNNER_after_tick(void)
{
    ScenarioBase* s = current_scen();
    if (!s || s->done)
        return;
    if (!s->allow_cutscene)
        suppress_intro_cutscene();
    if (!g_tr.scenario_started)
        return;
    s->after_tick();
    s->tick++;
}

bool TEST_RUNNER_wants_render(void)
{
    ScenarioBase* s = current_scen();
    if (!s) return false;
    return s->capture_this_tick || TEST_RUNNER_wants_av_record();
}

bool TEST_RUNNER_wants_capture(void)
{
    ScenarioBase* s = current_scen();
    if (!s) return false;
    return s->capture_this_tick;
}

bool TEST_RUNNER_wants_av_record(void)
{
    ScenarioBase* s = current_scen();
    if (!s) return false;
    return g_tr.record_av && s->record_av && g_tr.wav.is_open();
}

void TEST_RUNNER_capture_frame(void)
{
    ScenarioBase* s = current_scen();
    if (!s) return;

    char fname[64];
    snprintf(fname, sizeof(fname), "tick_%04d.tga", s->tick);
    fs::path rel = fs::path("frames") / s->res.id / fname;
    fs::path full = fs::path(g_tr.out_dir) / rel;

    if (write_framebuffer_tga(full)) {
        Thing* darci = NET_PERSON(0);
        FrameRecord fr;
        fr.rel_path = rel.generic_string();
        fr.tick = s->tick;
        if (darci && darci->Draw.Tweened) {
            fr.anim = anim_name(darci->Draw.Tweened->CurrentAnim);
            fr.frame = (int)darci->Draw.Tweened->FrameIndex;
        }
        if (darci) {
            fr.state = state_name(darci->State);
            fr.substate = substate_name(darci->SubState);
            fr.hp = (int)darci->Genus.Person->Health;
            fr.y = (int)(darci->WorldPos.Y >> 8);
            fr.speed = (int)darci->Velocity;
        }
        fr.label = s->frame_label;
        fr.keyframe = s->keyframe_this_tick;
        s->res.frames.push_back(fr);
    }

    if (s->done) {
        finish_current_scenario();
    }
}

void TEST_RUNNER_capture_av_frame(int sub_frame)
{
    ScenarioBase* s = current_scen();
    if (!s) return;

    char fname[96];
    snprintf(fname, sizeof(fname), "%s_%06d.tga", s->res.id.c_str(), g_tr.av_frame_counter++);
    fs::path full = fs::path(g_tr.out_dir) / "av" / s->res.id / fname;
    write_framebuffer_tga(full);

    // Render 735 stereo 16-bit samples (= 16.667 ms @ 44100 Hz, 3 * 735 = 2205 = 50 ms exact!)
    short pcm[735 * 2];
    memset(pcm, 0, sizeof(pcm));
    if (MFX_is_loopback_active()) {
        MFX_render_loopback_samples(pcm, 735);
    }
    g_tr.wav.write_frames(pcm, 735);

    if (sub_frame == 2 && s->done && !s->capture_this_tick) {
        finish_current_scenario();
    }
}

void TEST_RUNNER_advance_idle_audio(void)
{
    if (MFX_is_loopback_active()) {
        static short scratch[2205 * 2];
        MFX_render_loopback_samples(scratch, 2205);
    }
    ScenarioBase* s = current_scen();
    if (s && s->done && !s->capture_this_tick) {
        finish_current_scenario();
    }
}

void TEST_RUNNER_write_results(void)
{
    if (g_tr.results_written)
        return;
    g_tr.results_written = true;

    fs::create_directories(g_tr.out_dir);
    fs::path out_path = fs::path(g_tr.out_dir) / ("results_" + g_tr.suite + ".json");

    json root;
    root["suite"] = g_tr.suite;
    root["mission"] = g_tr.suite;
#ifdef OC_TEST_GIT_COMMIT
    root["git_sha"] = OC_TEST_GIT_COMMIT;
#else
    root["git_sha"] = "unknown";
#endif
    json scens = json::array();
    int total_pass = 0;
    for (const auto& r : g_tr.completed) {
        if (r.passed) total_pass++;
        json js;
        js["id"] = r.id;
        js["group"] = r.group;
        js["title"] = r.title;
        js["description_en"] = r.description_en;
        js["description_ru"] = r.description_ru;
        js["mission"] = r.mission;
        js["passed"] = r.passed;
        js["ticks"] = r.ticks;
        js["duration_ms"] = r.duration_ms;
        if (!r.notes.empty()) js["notes"] = r.notes;

        json jasserts = json::array();
        for (const auto& a : r.assertions) {
            jasserts.push_back({
                { "name", a.name },
                { "expected", a.expected },
                { "actual", a.actual },
                { "passed", a.passed }
            });
        }
        js["assertions"] = jasserts;

        json jframes = json::array();
        for (const auto& f : r.frames) {
            json jf = {
                { "path", f.rel_path },
                { "tick", f.tick },
                { "anim", f.anim },
                { "frame", f.frame },
                { "state", f.state },
                { "substate", f.substate },
                { "keyframe", f.keyframe },
                { "hp", f.hp },
                { "y", f.y },
                { "speed", f.speed }
            };
            if (!f.label.empty()) jf["label"] = f.label;
            jframes.push_back(jf);
        }
        js["frames"] = jframes;
        scens.push_back(js);
    }
    root["scenarios"] = scens;

    std::ofstream ofs(out_path);
    ofs << root.dump(2) << "\n";
    ofs.close();

    fprintf(stderr, "\n[test_runner] Wrote %s (%d/%zu PASS)\n",
        out_path.string().c_str(), total_pass, g_tr.completed.size());
}

#endif // OC_ENABLE_TEST_SUITE
