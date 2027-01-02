#include "ui/menus/widget.h"
#include "ui/menus/widget_globals.h"
#include "engine/audio/mfx.h"
#include "assets/sound_id.h"
#include "engine/input/keyboard_globals.h"
#include "engine/input/keyboard.h"
#include "engine/input/input_frame.h"
#include "engine/graphics/pipeline/polypage.h" // PolyPage::UIModeScope
#include "game/action_map/act_menu.h" // ACT_MENU_*

// Sound-to-wave ID mapping for widget events. Uses S_MENU_START/S_MENU_END from sound_id.h.
// uc_orig: _WS_MOVE (fallen/Source/widget.cpp)
#define _WS_MOVE S_MENU_START
// uc_orig: _WS_FADEIN (fallen/Source/widget.cpp)
#define _WS_FADEIN S_MENU_START + 2
// uc_orig: _WS_FADEOUT (fallen/Source/widget.cpp)
#define _WS_FADEOUT S_MENU_START + 1
// uc_orig: _WS_OK (fallen/Source/widget.cpp)
#define _WS_OK S_MENU_END
// uc_orig: _WS_FAIL (fallen/Source/widget.cpp)
#define _WS_FAIL S_MENU_END - 1
// uc_orig: _WS_BLIP (fallen/Source/widget.cpp)
#define _WS_BLIP S_MENU_START + 3

// InkeyToAscii tables defined in Controls.cpp (not yet migrated).
// uc_orig: InkeyToAscii (fallen/Source/Controls.cpp)
extern UBYTE InkeyToAscii[];
// uc_orig: InkeyToAsciiShift (fallen/Source/Controls.cpp)
extern UBYTE InkeyToAsciiShift[];

// Plays a widget sound event by mapping WS_* codes to wave IDs.
// uc_orig: WIDGET_snd (fallen/Source/widget.cpp)
void WIDGET_snd(SLONG snd)
{
    switch (snd) {
    case WS_MOVE:
        snd = _WS_MOVE;
        break;
    case WS_FADEOUT:
        snd = _WS_FADEOUT;
        break;
    case WS_FADEIN:
        snd = _WS_FADEIN;
        break;
    case WS_OK:
        snd = _WS_OK;
        break;
    case WS_FAIL:
        snd = _WS_FAIL;
        break;
    case WS_BLIP:
        snd = _WS_BLIP;
        break;
    }
    MFX_play_ambient(0, snd, MFX_REPLACE);
}

// uc_orig: FORM_KeyProc (fallen/Source/widget.cpp)
//
// Form-level keyboard / gamepad press consumer. Returns 1 (and consumes) on
// either a sticky keyboard press_pending of kb_code OR — when gp_btn_idx is
// non-negative — a sticky gamepad press_pending of that button. Symmetric
// keyboard / gamepad channel — no synthesis / bridging needed.
static BOOL FORM_KeyProc(SLONG kb_code, SLONG gp_btn_idx = -1)
{
    const bool kb = input_key_press_pending(kb_code);
    const bool gp = (gp_btn_idx >= 0) && input_btn_press_pending(gp_btn_idx);
    if (kb || gp) {
        if (kb)
            input_key_consume(kb_code);
        if (gp)
            input_btn_consume(gp_btn_idx);
        EatenKey = 1;
        return 1;
    }
    return 0;
}

// uc_orig: FORM_Process (fallen/Source/widget.cpp)
SLONG FORM_Process(Form* form)
{
    CBYTE key;
    Widget* lastfocus;
    static int nav_input = 0, last_nav_input = 0;
    static int ticker = 0;

    if (!form->age)
        if (form->children)
            WIDGET_snd(WS_FADEIN);
        else
            WIDGET_snd(WS_FAIL);

    WidgetTick++;
    form->age++;

    const UBYTE last_key = input_last_key();
    if (last_key) {
        // ShiftFlag is the level-state Shift modifier mirrored from
        // input_frame's event-tracked state (KKEY_LEFT_SHIFT || KKEY_RIGHT_SHIFT).
        key = ShiftFlag ? InkeyToAsciiShift[last_key] : InkeyToAscii[last_key];
        if (key == 8)
            key = 127;
        if (!key)
            switch (last_key) {
            case ACT_MENU_NAV_UP_KKEY:
                key = 11;
                break;
            case ACT_MENU_NAV_RIGHT_KKEY:
                key = 9;
                break;
            case ACT_MENU_NAV_LEFT_KKEY:
                key = 8;
                break;
            case ACT_MENU_NAV_DOWN_KKEY:
                key = 10;
                break;
            case ACT_MENU_CANCEL_KKEY:
                key = 27;
                break;
            case ACT_MENU_CONFIRM_1_KKEY:
                key = 13;
                break;
            case ACT_MENU_FORM_PAGE_UP_KKEY:
                key = 1;
                break;
            case ACT_MENU_FORM_PAGE_DOWN_KKEY:
                key = 2;
                break;
            case ACT_MENU_PAGE_FIRST_KKEY:
                key = 3;
                break;
            case ACT_MENU_PAGE_LAST_KKEY:
                key = 4;
                break;
            case ACT_MENU_FORM_DELETE_KKEY:
                key = 5;
                break;
            }
    } else
        key = 0;

    // Gamepad navigation and confirm/cancel/start read fixed ACT_MENU_* menu
    // bindings directly (decoupled from gameplay get_hardware_input /
    // INPUT_MASK_* so rebinding gameplay actions never breaks legacy widget
    // dialogs or drains gameplay press_pending flags).
    constexpr int FORM_NAV_UP = 1 << 0;
    constexpr int FORM_NAV_DOWN = 1 << 1;
    constexpr int FORM_NAV_LEFT = 1 << 2;
    constexpr int FORM_NAV_RIGHT = 1 << 3;
    constexpr CBYTE FORM_KEY_LEFT = 8;
    constexpr CBYTE FORM_KEY_RIGHT = 9;
    constexpr CBYTE FORM_KEY_DOWN = 10;
    constexpr CBYTE FORM_KEY_UP = 11;
    constexpr CBYTE FORM_KEY_CONFIRM = 13;
    constexpr CBYTE FORM_KEY_CANCEL = 27;
    constexpr SLONG FORM_RETURNCODE_ABORT = -69;
    constexpr int FORM_NAV_REPEAT_TICKS = 10;

    last_nav_input = nav_input;
    nav_input = 0;
    if (input_btn_held(ACT_MENU_NAV_UP_GBTN) || input_stick_held(ACT_MENU_NAV_GAXIS, ACT_MENU_NAV_UP_GDIR))
        nav_input |= FORM_NAV_UP;
    if (input_btn_held(ACT_MENU_NAV_DOWN_GBTN) || input_stick_held(ACT_MENU_NAV_GAXIS, ACT_MENU_NAV_DOWN_GDIR))
        nav_input |= FORM_NAV_DOWN;
    if (input_btn_held(ACT_MENU_NAV_LEFT_GBTN) || input_stick_held(ACT_MENU_NAV_GAXIS, ACT_MENU_NAV_LEFT_GDIR))
        nav_input |= FORM_NAV_LEFT;
    if (input_btn_held(ACT_MENU_NAV_RIGHT_GBTN) || input_stick_held(ACT_MENU_NAV_GAXIS, ACT_MENU_NAV_RIGHT_GDIR))
        nav_input |= FORM_NAV_RIGHT;

    // Edge-triggered confirm / cancel / start evaluated with strict priority so
    // simultaneous presses cannot conflict and holding cannot repeat.
    if (input_btn_just_pressed(ACT_MENU_TOGGLE_PAUSE_GBTN)) {
        form->returncode = FORM_RETURNCODE_ABORT;
    } else if (input_btn_just_pressed(ACT_MENU_CANCEL_GBTN)) {
        key = FORM_KEY_CANCEL;
    } else if (input_btn_just_pressed(ACT_MENU_CONFIRM_GBTN)) {
        key = FORM_KEY_CONFIRM;
    } else if (nav_input && (nav_input != last_nav_input) && (ticker < 1)) {
        if (nav_input & FORM_NAV_UP)
            key = FORM_KEY_UP;
        else if (nav_input & FORM_NAV_DOWN)
            key = FORM_KEY_DOWN;
        else if (nav_input & FORM_NAV_LEFT)
            key = FORM_KEY_LEFT;
        else if (nav_input & FORM_NAV_RIGHT)
            key = FORM_KEY_RIGHT;
        ticker = FORM_NAV_REPEAT_TICKS;
    }
    if (ticker > 0)
        ticker--;

    if (key) {
        if (form->focus && form->focus->methods->Char && form->focus->methods->Char(form->focus, key))
            ;
        else {
            EatenKey = 0;
            lastfocus = form->focus;
            if (FORM_KeyProc(ACT_MENU_NAV_UP_KKEY, ACT_MENU_NAV_UP_GBTN)
                || FORM_KeyProc(ACT_MENU_NAV_UP_ALT_KKEY)) {
                FORM_Focus(form, 0, -1);
                WIDGET_snd(WS_MOVE);
            }
            if (FORM_KeyProc(ACT_MENU_NAV_DOWN_KKEY, ACT_MENU_NAV_DOWN_GBTN)
                || FORM_KeyProc(ACT_MENU_NAV_DOWN_ALT_KKEY)) {
                FORM_Focus(form, 0, 1);
                WIDGET_snd(WS_MOVE);
            }
            if (FORM_KeyProc(ACT_MENU_PAGE_FIRST_KKEY)) {
                FORM_Focus(form, form->children, 0);
                WIDGET_snd(WS_MOVE);
            }
            if (FORM_KeyProc(ACT_MENU_PAGE_LAST_KKEY)) {
                FORM_Focus(form, form->children, -1);
                WIDGET_snd(WS_MOVE);
            }
            if (FORM_KeyProc(ACT_MENU_CONFIRM_1_KKEY, ACT_MENU_CONFIRM_GBTN))
                if (form->focus && form->focus->methods->Push)
                    form->focus->methods->Push(form->focus);
            if (FORM_KeyProc(ACT_MENU_FORM_CYCLE_FOCUS_KKEY) && form->focus) {
                if (form->focus->methods->Char)
                    form->focus->methods->Char(form->focus, 27);
                FORM_Focus(form, 0, ShiftFlag ? -1 : 1);
                WIDGET_snd(WS_MOVE);
            }
            if (lastfocus != form->focus)
                form->proc(form, 0, WFN_FOCUS);
            if (input_last_key() && form->proc && !EatenKey)
                form->proc(form, 0, WFN_CHAR);
        }
    }

    input_last_key_consume();

    return form->returncode;
}

// uc_orig: FORM_GetWidgetFromPoint (fallen/Source/widget.cpp)
Widget* FORM_GetWidgetFromPoint(Form* form, WidgetPoint pt)
{
    Widget* scan = form->children;
    while (scan) {
        if ((!(scan->state & WIDGET_STATE_DISABLED)) && scan->methods->HitTest && (scan->methods->HitTest(scan, pt.x, pt.y)))
            return scan;
        scan = scan->next;
    }
    return 0;
}

// uc_orig: FORM_Draw (fallen/Source/widget.cpp)
void FORM_Draw(Form* form)
{
    PolyPage::UIModeScope _ui_scope(ui_coords::UIAnchor::CENTER_CENTER);
    Widget* walk;

    walk = form->children;
    while (walk) {
        walk->methods->Draw(walk);
        walk = walk->next;
    }
    form->proc(form, 0, WFN_PAINT);
}

// uc_orig: FORM_Free (fallen/Source/widget.cpp)
void FORM_Free(Form* form)
{
    Widget* last;

    while (form->children) {
        last = form->children;
        form->children = form->children->next;
        last->form = 0;
        last->methods->Free(last);
    }
    MemFree(form);
}

// uc_orig: FORM_Focus (fallen/Source/widget.cpp)
Widget* FORM_Focus(Form* form, Widget* widget, SBYTE direction)
{
    if (form->focus)
        WIDGET_SetState(form->focus, 0, WIDGET_STATE_FOCUS);
    if (!widget)
        widget = form->focus;
    form->focus = widget;
    if ((!widget) || ((widget->state & (WIDGET_STATE_BLOCKFOCUS | WIDGET_STATE_DISABLED)) && !direction))
        return (form->focus = 0);
    if (direction) {
        if (direction == -1) {
            if (form->focus->prev)
                form->focus = form->focus->prev;
            else
                while (form->focus->next)
                    form->focus = form->focus->next;
        } else {
            if (form->focus->next)
                form->focus = form->focus->next;
            else
                while (form->focus->prev)
                    form->focus = form->focus->prev;
        }
        if (form->focus->state & (WIDGET_STATE_BLOCKFOCUS | WIDGET_STATE_DISABLED))
            return FORM_Focus(form, 0, direction);
    }
    if (form->focus)
        WIDGET_SetState(form->focus, WIDGET_STATE_FOCUS);
    return widget;
}
