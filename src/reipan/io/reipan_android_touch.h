#pragma once

#ifdef __ANDROID__

union SDL_Event;

// Touch overlay for handheld Android builds.
//
// The engine already carries a "play without a controller" fallback: a fixed
// keyboard->pad binding table in reipan_input.cpp (WASD move, IJKL aim, Space
// cross, ... R/F shoulders, Z/X triggers).  Rather than add a second input
// path, this module turns raw SDL finger events into exactly those scancodes,
// so a phone gets a working virtual gamepad with the same semantics as the
// keyboard fallback.
//
//   ReiPan_AndroidTouchEvent      observe one SDL event (FINGER_*); called from
//                                 the renderer's PumpEvents loop.
//   ReiPan_AndroidTouchMergeKeys  OR the currently held virtual buttons into
//                                 the keyboard sample array; called from
//                                 ReiPan_InputUpdate().
//   ReiPan_AndroidTouchDraw       paint the on-screen pad with ImGui's
//                                 foreground draw list; called from Draw().
void ReiPan_AndroidTouchEvent(const SDL_Event *event);
void ReiPan_AndroidTouchMergeKeys(bool *key_sample);
void ReiPan_AndroidTouchDraw(void);

#endif  // __ANDROID__
