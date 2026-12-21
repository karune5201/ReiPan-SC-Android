#include "reipan_pad_bridge.h"

#ifdef __ANDROID__

#include "../reipan_ui/reipan_ui.h"

#include "album/prg/album.h"           // AlbumIngameFlagGet (legacy, kept for parity)
#include "ingame/ingame_wrk.h"         // ingame_wrk (plyr_wrk may be null outside play)
#include "ingame/photo/finder_view.h"  // HudIsViewOn (the viewfinder is up)
#include "ingame/plyr/plyr_sub.h"      // PlyrTurnStart (180° turn)
#include "ingame/plyr/player.h"        // PLYR_WRK (rot[])
#include "main/gphase.h"               // GetGPhaseCtrl / GPHASE_NODE (phase stack)
#include "ingame/ingame.h"              // GPhaseCtrlRequest (prioritised phase requests)
#include "ingame/pause/prg/pause.h"     // IsPauseEnable
#include "graphics/movie/movie.h"      // MovieCountGet (-1 when no movie plays)

#include "../reipan_ui/reipan_rml_options.h"  // ReiPan_RmlOptionsIsOpen
#include "../reipan_ui/reipan_rml_pause.h"    // ReiPan_RmlPauseIsOpen

#include <SDL3/SDL.h>

#include <cstring>

// ---------------------------------------------------------------------------
// Game-state stubs: ReiPan has no MikuPan-style menus/movies/profiles, so the
// pad's visibility checks collapse to "hidden only while ReiPan's own overlay
// menu is open".
// ---------------------------------------------------------------------------

MikuPan_Controller *MikuPan_GetController(void) { return nullptr; }

int MikuPan_UiIsMenuOpen(void)
{
    return ReiPanUi::MainMenuBarVisible() ? 1 : 0;
}
void MikuPan_UiCloseMenu(void) { ReiPanUi::SetMainMenuBarVisible(false); }
void MikuPan_UiToggleMenu(void)
{
    /* The overlay menu is an in-game tool.  On the title screen there is
     * nothing to configure and the bar would sit over the launcher, so the
     * pad's 设置 button is inert until a game is running. */
    if (ReiPan_PadBridgeInGame())
    {
        ReiPanUi::ToggleMainMenuBar();
    }
}
int MikuPan_RmlOptionsIsOpen(void) { return ReiPan_RmlOptionsIsOpen(); }
void MikuPan_RmlOptionsHandleCancel(void) {}
int MikuPan_RmlSaveLoadIsOpen(void) { return 0; }
int MikuPan_RmlSavePointIsOpen(void) { return 0; }
int MikuPan_RmlSavePointInputEnabled(void) { return 0; }
int MikuPan_IsMoviePlaying(void) { return MovieCountGet() >= 0 ? 1 : 0; }
int MikuPan_KeyProfileUsesFinderShoulderToggle(void) { return 0; }
int MikuPan_KeyProfileSwapsFinderSticks(void) { return 0; }
void MikuPan_ClearGameplayInput(void) {}

int ReiPan_PadBridgeIsFinder(void)
{
    // HudIsViewOn() -> PHOTO_MODE_WRK::GetViewAlpha() dereferences
    // ingame_wrk.plyr_wrk->flags, and plyr_wrk is null on the title screen and
    // until the player work is created -- calling it there crashed (SIGSEGV).
    // Outside play there is no viewfinder anyway, so short-circuit first.
    if (!ReiPan_PadBridgeInGame())
        return 0;
    if (ingame_wrk.plyr_wrk == nullptr)
        return 0;
    return HudIsViewOn() ? 1 : 0;
}
namespace
{
// Story_Main on the phase stack means a game is running (title / launcher
// phases do not carry it).  This is the same test ReiPan's own debug warp uses
// to decide "in play".
constexpr short kPhaseStoryMain = 9;
// Album_Main: the title photo album and the in-game album both pull the pad out
// of the way, exactly like MikuPan hid it over its album screens.
constexpr short kPhaseAlbumMain = 0x08;

bool StackHasPhase(short id)
{
    GPHASE_CTRL *ctrl = GetGPhaseCtrl();
    if (ctrl == nullptr)
        return false;
    for (GPHASE_NODE *n = ctrl->root; n != nullptr; n = n->child)
    {
        if (n->id == id)
            return true;
    }
    return false;
}
}  // namespace

int ReiPan_PadBridgeInGame(void) { return StackHasPhase(kPhaseStoryMain) ? 1 : 0; }
int ReiPan_PadBridgeIsAlbum(void) { return StackHasPhase(kPhaseAlbumMain) ? 1 : 0; }
int ReiPan_PadBridgeIsPause(void)
{
    return (ReiPan_RmlPauseIsOpen() != 0 || ReiPan_RmlOptionsIsOpen() != 0) ? 1 : 0;
}

int ReiPan_PadBridgeQuickTurn(void)
{
    // 180° turn: exactly what the d-pad "turn around" command does in
    // src/ingame/plyr/plyr_sub.c -- spin the player's yaw by pi.  Only valid
    // while actually in play (there must be a player work to turn).
    if (!ReiPan_PadBridgeInGame())
        return 0;
    PLYR_WRK *plyr = ingame_wrk.plyr_wrk;
    if (plyr == nullptr)
        return 0;
    PlyrTurnStart(plyr->rot[1] + 3.14159274f, plyr);
    return 1;
}

int ReiPan_PadBridgeOpenSettings(void)
{
    // 设置 opens the real in-game settings menu (the RmlUi options screen the
    // game shows from its pause menu), not the ImGui debug bar.
    if (!ReiPan_PadBridgeInGame())
        return 0;
    return ReiPan_RmlOptionsOpen(REIPAN_RML_OPTIONS_FROM_PAUSE);
}

int ReiPan_PadBridgeRequestPause(void)
{
    // The Android back gesture in play: open the game's own pause screen --
    // phase 0x2c, the same request the pad's SELECT (PAUSE_GAME) button makes
    // in ingame.c.  Refused while the phase may not pause (a lock table or a
    // layout animation running) or when the pause is already on the stack.
    if (!ReiPan_PadBridgeInGame())
        return 0;
    if (StackHasPhase(0x2c))
        return 0;
    if (IsPauseEnable() == 0)
        return 0;
    GPhaseCtrlRequest(0x2c, 0);
    return 1;
}

int ReiPan_PadBridgeToggleDebugBar(void)
{
    // 调试 toggles the Dear ImGui developer menu bar (the same bar F1 shows).
    ReiPanUi::ToggleMainMenuBar();
    return 1;
}

const char *MikuPan_Translate(const char *text)
{
    if (text == nullptr)
        return "";
    struct Entry
    {
        const char *en;
        const char *zh;
    };
    static const Entry table[] = {
        {"Move stick", "移动摇杆"},
        {"Direction pad", "方向键"},
        {"Camera area", "镜头区"},
        {"Control", "控件"},
        {"Deleted", "已删除"},
        {"Title / Common", "标题/通用"},
        {"Explore", "探索"},
        {"First Person", "第一人称"},
        {"Camera", "射影机"},
        {"Movie", "影片"},
        {"Pause", "暂停"},
        {"Touch Layout Editor", "虚拟按键布局编辑器"},
        {"Drag a control to move it. Pinch with two fingers or use the "
         "buttons to resize it.",
         "拖动控件可移动位置，两指捏合或用按钮调整大小。"},
        {"Page", "页面"},
        {"Previous Page", "上一页"},
        {"Next Page", "下一页"},
        {"Selected", "已选"},
        {"None", "无"},
        {"Enlarge +", "放大 +"},
        {"Shrink -", "缩小 -"},
        {"Restore Selected", "还原所选"},
        {"Reset All", "全部重置"},
        {"Restore Selected Control", "恢复所选控件"},
        {"Delete Selected Control", "删除所选控件"},
        {"Restore All Deleted", "恢复全部已删除"},
        {"Disable Left Half Touch", "禁用左半屏触摸"},
        {"Save and Exit", "保存并退出"},
    };
    for (const Entry &e : table)
    {
        if (std::strcmp(e.en, text) == 0)
            return e.zh;
    }
    return text;
}

ImFont *MikuPan_GetTitleBlockFont(void) { return ImGui::GetFont(); }

// ---------------------------------------------------------------------------
// Input sink: the pad pushes logical buttons and stick axes here each frame;
// MergeKeys folds them into the keyboard-fallback scancode sample.
// ---------------------------------------------------------------------------

namespace
{
bool g_btn[16];
float g_stick[4];
}  // namespace

void ReiPan_PadSinkButton(int logical_button, int down)
{
    if (logical_button >= 0 && logical_button < 16)
        g_btn[logical_button] = down != 0;
}
void ReiPan_PadSinkReset(void)
{
    for (bool &b : g_btn)
        b = false;
    for (float &s : g_stick)
        s = 0.0f;
}
void ReiPan_PadSinkSetStick(int axis, float value)
{
    if (axis >= 0 && axis < 4)
        g_stick[axis] = value;
}

void ReiPan_PadSinkMergeKeys(bool *key_sample)
{
    if (key_sample == nullptr)
        return;

    // MikuPan logical pad id -> keyboard-fallback scancode (see
    // reipan_input.cpp s_default_buttons).  The pad keeps MikuPan's numbering:
    //   0 TRIANGLE 1 CROSS 2 SQUARE 3 CIRCLE 4 DPAD_UP 5 DPAD_DOWN
    //   6 DPAD_LEFT 7 DPAD_RIGHT 8 R3 9 SELECT 10 START 11 L3
    //   12 R1 13 L2 14 R2 15 L1
    // SQUARE/L3 differ with the SLPS_255.44 CHS data.
    const int map[16] = {
        SDL_SCANCODE_E,          // 0  TRIANGLE
        SDL_SCANCODE_SPACE,      // 1  CROSS
#ifdef REIPAN_SLPS_25544_CHS
        SDL_SCANCODE_LSHIFT,     // 2  SQUARE
#else
        SDL_SCANCODE_Q,          // 2  SQUARE
#endif
        SDL_SCANCODE_C,          // 3  CIRCLE
        SDL_SCANCODE_UP,         // 4  DPAD_UP
        SDL_SCANCODE_DOWN,       // 5  DPAD_DOWN
        SDL_SCANCODE_LEFT,       // 6  DPAD_LEFT
        SDL_SCANCODE_RIGHT,      // 7  DPAD_RIGHT
        SDL_SCANCODE_V,          // 8  R3
        SDL_SCANCODE_TAB,        // 9  SELECT
        SDL_SCANCODE_ESCAPE,     // 10 START
#ifdef REIPAN_SLPS_25544_CHS
        SDL_SCANCODE_UNKNOWN,    // 11 L3 (unbound on CHS)
#else
        SDL_SCANCODE_LSHIFT,     // 11 L3
#endif
        SDL_SCANCODE_F,          // 12 R1
        SDL_SCANCODE_Z,          // 13 L2
        SDL_SCANCODE_X,          // 14 R2
        SDL_SCANCODE_R,          // 15 L1
    };

    for (int i = 0; i < 16; ++i)
    {
        if (g_btn[i] && map[i] != SDL_SCANCODE_UNKNOWN)
            key_sample[map[i]] = true;
    }

    // Analog sticks -> digital direction keys (threshold like a firm push).
    const float t = 0.30f;
    if (g_stick[MIKUPAN_STICK_LX] < -t)
        key_sample[SDL_SCANCODE_A] = true;
    if (g_stick[MIKUPAN_STICK_LX] > t)
        key_sample[SDL_SCANCODE_D] = true;
    if (g_stick[MIKUPAN_STICK_LY] < -t)
        key_sample[SDL_SCANCODE_W] = true;
    if (g_stick[MIKUPAN_STICK_LY] > t)
        key_sample[SDL_SCANCODE_S] = true;
    if (g_stick[MIKUPAN_STICK_RX] < -t)
        key_sample[SDL_SCANCODE_J] = true;
    if (g_stick[MIKUPAN_STICK_RX] > t)
        key_sample[SDL_SCANCODE_L] = true;
    if (g_stick[MIKUPAN_STICK_RY] < -t)
        key_sample[SDL_SCANCODE_I] = true;
    if (g_stick[MIKUPAN_STICK_RY] > t)
        key_sample[SDL_SCANCODE_K] = true;
}

#endif  // __ANDROID__
