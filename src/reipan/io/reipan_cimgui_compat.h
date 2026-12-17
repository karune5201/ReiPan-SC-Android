#pragma once

// Minimal cimgui-compatible shim so the virtual-pad module (ported verbatim
// from MikuPan's cimgui-based touch overlay) can compile against the C++
// ImGui (v1.92) that ReiPan already links.  Only the handful of symbols the
// pad actually uses are provided here.

#include <imgui.h>

#include <cstdarg>
#include <cstdio>

typedef ImVec2 ImVec2_c;

// The pad checks `ig_menu_wrk.mode == IGMENU_MODE_ALBM` to hide itself while a
// game album menu is open.  ReiPan has no such global menu; a never-matching
// sentinel keeps the pad visible except when ReiPan's own overlay is open
// (handled through MikuPan_UiIsMenuOpen in the bridge).
#define IGMENU_MODE_ALBM 0x7fffffff
struct ReiPanIgMenuWrkCompat
{
    int mode = 0;
};
static ReiPanIgMenuWrkCompat ig_menu_wrk;

#ifndef IM_COL32
#define IM_COL32(R, G, B, A)                                                  \
    (((ImU32)(A) << 24) | ((ImU32)(B) << 16) | ((ImU32)(G) << 8) | (ImU32)(R))
#endif

// ---- widgets -------------------------------------------------------------
static inline bool igBegin(const char *name, bool *p_open, int flags)
{
    return ImGui::Begin(name, p_open, (ImGuiWindowFlags)flags);
}
static inline void igEnd(void) { ImGui::End(); }
static inline bool igButton(const char *label, ImVec2 size)
{
    return ImGui::Button(label, size);
}
static inline bool igCheckbox(const char *label, bool *v)
{
    return ImGui::Checkbox(label, v);
}
static inline void igText(const char *fmt, ...)
{
    char buf[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    ImGui::TextUnformatted(buf);
}
static inline void igTextDisabled(const char *fmt, ...)
{
    char buf[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    ImGui::TextDisabled("%s", buf);
}
static inline void igSeparator(void) { ImGui::Separator(); }
static inline void igSameLine(float offset_from_start_x, float spacing)
{
    ImGui::SameLine(offset_from_start_x, spacing);
}
static inline void igPushStyleVar_Vec2(int idx, ImVec2 val)
{
    ImGui::PushStyleVar((ImGuiStyleVar)idx, val);
}
static inline void igPopStyleVar(int count) { ImGui::PopStyleVar(count); }
static inline void igSetNextWindowPos(ImVec2 pos, int cond, ImVec2 pivot)
{
    ImGui::SetNextWindowPos(pos, (ImGuiCond)cond, pivot);
}
static inline void igSetNextWindowSize(ImVec2 size, int cond)
{
    ImGui::SetNextWindowSize(size, (ImGuiCond)cond);
}
static inline ImVec2 igGetWindowPos(void) { return ImGui::GetWindowPos(); }
static inline ImVec2 igGetWindowSize(void) { return ImGui::GetWindowSize(); }
static inline ImGuiStyle *igGetStyle(void) { return &ImGui::GetStyle(); }
static inline ImGuiIO *igGetIO_Nil(void) { return &ImGui::GetIO(); }
static inline ImDrawList *igGetForegroundDrawList_Nil(void)
{
    return ImGui::GetForegroundDrawList();
}
static inline float igGetFontSize(void) { return ImGui::GetFontSize(); }

// ---- ImDrawList C wrappers ----------------------------------------------
static inline void ImDrawList_AddCircle(ImDrawList *self, ImVec2 center,
                                        float radius, ImU32 col, int segments,
                                        float thickness, int /*flags*/)
{
    self->AddCircle(center, radius, col, segments, thickness);
}
static inline void ImDrawList_AddCircleFilled(ImDrawList *self, ImVec2 center,
                                              float radius, ImU32 col,
                                              int segments)
{
    self->AddCircleFilled(center, radius, col, segments);
}
static inline void ImDrawList_AddRect(ImDrawList *self, ImVec2 pmin,
                                      ImVec2 pmax, ImU32 col, float rounding,
                                      int flags, float thickness)
{
    self->AddRect(pmin, pmax, col, rounding, (ImDrawFlags)flags, thickness);
}
static inline void ImDrawList_AddRectFilled(ImDrawList *self, ImVec2 pmin,
                                            ImVec2 pmax, ImU32 col, float rounding,
                                            int flags)
{
    self->AddRectFilled(pmin, pmax, col, rounding, (ImDrawFlags)flags);
}
static inline void ImDrawList_AddTriangleFilled(ImDrawList *self, ImVec2 p1,
                                                ImVec2 p2, ImVec2 p3, ImU32 col)
{
    self->AddTriangleFilled(p1, p2, p3, col);
}
static inline void ImDrawList_AddText_FontPtr(
    ImDrawList *self, ImFont *font, float font_size, ImVec2 pos, ImU32 col,
    const char *text_begin, const char *text_end, float wrap_width,
    const ImVec4 *cpu_fine_clip_rect)
{
    self->AddText(font, font_size, pos, col, text_begin, text_end, wrap_width,
                  cpu_fine_clip_rect);
}
static inline ImVec2 ImFont_CalcTextSizeA(ImFont *font, float size,
                                          float max_width, float wrap_width,
                                          const char *text_begin,
                                          const char *text_end,
                                          const char **remaining)
{
    return font->CalcTextSizeA(size, max_width, wrap_width, text_begin,
                               text_end, remaining);
}
