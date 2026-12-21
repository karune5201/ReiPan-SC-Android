#pragma once

// Bridge between the ported virtual-pad module and ReiPan's own input/UI.
//
// The pad was lifted verbatim from MikuPan, where it read game state through a
// set of MikuPan_* helpers and pushed input into a controller sink.  These are
// the minimal stand-ins for that game side, plus the sink that folds the pad's
// logical buttons/sticks into ReiPan's keyboard-fallback scancode sample.

#ifdef __ANDROID__

#include <imgui.h>

// Logical controller button ids used by the pad (identical numbering to
// MikuPan's controller so the copied layout code needs no changes).
#define MIKUPAN_CONTROLLER_TRIANGLE 0
#define MIKUPAN_CONTROLLER_CROSS 1
#define MIKUPAN_CONTROLLER_SQUARE 2
#define MIKUPAN_CONTROLLER_CIRCLE 3
#define MIKUPAN_CONTROLLER_DPAD_UP 4
#define MIKUPAN_CONTROLLER_DPAD_DOWN 5
#define MIKUPAN_CONTROLLER_DPAD_LEFT 6
#define MIKUPAN_CONTROLLER_DPAD_RIGHT 7
#define MIKUPAN_CONTROLLER_R3 8
#define MIKUPAN_CONTROLLER_SELECT 9
#define MIKUPAN_CONTROLLER_START 10
#define MIKUPAN_CONTROLLER_L3 11
#define MIKUPAN_CONTROLLER_R1 12
#define MIKUPAN_CONTROLLER_L2 13
#define MIKUPAN_CONTROLLER_R2 14
#define MIKUPAN_CONTROLLER_L1 15

#define MIKUPAN_STICK_LX 0
#define MIKUPAN_STICK_LY 1
#define MIKUPAN_STICK_RX 2
#define MIKUPAN_STICK_RY 3

struct MikuPan_Controller;  // never dereferenced; the pad only tests for NULL

// ---- game-state stubs used by the pad -----------------------------------
MikuPan_Controller *MikuPan_GetController(void);
int MikuPan_UiIsMenuOpen(void);
void MikuPan_UiCloseMenu(void);
void MikuPan_UiToggleMenu(void);
int MikuPan_RmlOptionsIsOpen(void);
void MikuPan_RmlOptionsHandleCancel(void);
int MikuPan_RmlSaveLoadIsOpen(void);
int MikuPan_RmlSavePointIsOpen(void);
int MikuPan_RmlSavePointInputEnabled(void);
int MikuPan_IsMoviePlaying(void);
int MikuPan_KeyProfileUsesFinderShoulderToggle(void);
int MikuPan_KeyProfileSwapsFinderSticks(void);
const char *MikuPan_Translate(const char *text);
ImFont *MikuPan_GetTitleBlockFont(void);
void MikuPan_ClearGameplayInput(void);

// ---- real game-state queries (finder up / outside the game) -------------
int ReiPan_PadBridgeIsFinder(void);
int ReiPan_PadBridgeInGame(void);
int ReiPan_PadBridgeIsAlbum(void);
int ReiPan_PadBridgeIsPause(void);

// ---- game actions the pad triggers directly ----------------------------
int ReiPan_PadBridgeQuickTurn(void);     // 180° turn (calls PlyrTurnStart)
int ReiPan_PadBridgeOpenSettings(void);  // open the in-game settings menu
int ReiPan_PadBridgeRequestPause(void);  // open the in-game pause screen (phase 0x2c)
int ReiPan_PadBridgeToggleDebugBar(void); // show/hide the ImGui debug menu bar

// ---- input sink used by the pad ----------------------------------------
void ReiPan_PadSinkButton(int logical_button, int down);
void ReiPan_PadSinkReset(void);
void ReiPan_PadSinkSetStick(int axis, float value);

// Fold the pad's currently-held buttons/sticks into the keyboard scancode
// sample (the same array ReiPan's keyboard fallback reads).
void ReiPan_PadSinkMergeKeys(bool *key_sample);

#endif  // __ANDROID__
