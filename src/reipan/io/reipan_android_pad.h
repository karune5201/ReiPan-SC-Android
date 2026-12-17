#ifndef REIPAN_ANDROID_PAD_H
#define REIPAN_ANDROID_PAD_H

#include <SDL3/SDL_events.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Android on-screen gamepad. The layout (positions, sizes, labels, per-screen
 * visibility) is copied from "零 红蝶 0.1.1": 25 controls on a 2560x1440
 * canvas, with pages 通用 / 探索 / 第一人称 / 射影机 / 影片 / 暂停. */
void ReiPan_AndroidPadProcessEvent(const SDL_Event *event);
/* Swallows the synthetic mouse events SDL generates from a finger that is
 * pressing an on-screen control, so ImGui / RML UI do not see the tap. */
int ReiPan_AndroidPadConsumeUiEvent(const SDL_Event *event);
void ReiPan_AndroidPadTick(void);
void ReiPan_AndroidPadRender(void);
void ReiPan_AndroidPadReset(void);
void ReiPan_AndroidPadNotifyGamepadUsed(void);
/* Layout editor: move, pinch/enlarge and restore the on-screen controls. */
void ReiPan_AndroidPadSetEditMode(int enabled);
int ReiPan_AndroidPadIsEditing(void);
void ReiPan_AndroidPadResetLayout(void);
/* When enabled, touches that land on the left half of the screen are
 * ignored for the on-screen controls and never reach the game. */
int ReiPan_AndroidPadGetDisableLeftHalf(void);
void ReiPan_AndroidPadSetDisableLeftHalf(int enabled);
/* Camera look (right-half swipe / aim stick) sensitivity multiplier. */
float ReiPan_AndroidPadGetAimSensitivity(void);
void ReiPan_AndroidPadSetAimSensitivity(float sensitivity);
void ReiPan_AndroidPadSaveSettings(void);

#ifdef __cplusplus
}
#endif

#endif // REIPAN_ANDROID_PAD_H
