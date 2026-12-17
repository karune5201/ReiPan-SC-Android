#include "reipan_android_touch.h"

#ifdef __ANDROID__

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>

#include <imgui.h>

// Defined in reipan_input.cpp (declared extern "C" in reipan_input.h): true only
// while the virtual pad should drive the game (normal gameplay, window focused,
// no menu/overlay holding input).
extern "C" int ReiPan_InputTouchGameplayActive(void);

namespace {

// --- virtual controls ------------------------------------------------------
enum Btn {
    BTN_CROSS, BTN_TRIANGLE, BTN_SQUARE, BTN_CIRCLE,
    BTN_L1, BTN_L2, BTN_R1, BTN_R2, BTN_START, BTN_SELECT,
    BTN_COUNT
};

bool s_btn[BTN_COUNT];
bool s_ls_up, s_ls_down, s_ls_left, s_ls_right;
bool s_rs_up, s_rs_down, s_rs_left, s_rs_right;

// Where a finger currently sits.  One finger owns at most one region.
enum Region {
    REGION_NONE = 0,
    REGION_LSTICK, REGION_RSTICK, REGION_FACE,
    REGION_L1, REGION_L2, REGION_R1, REGION_R2,
    REGION_START, REGION_SELECT
};

struct FingerSlot {
    bool         active;
    SDL_FingerID id;
    int          region;
    float        x, y;   // normalized 0..1
};

constexpr int kMaxFingers = 10;
FingerSlot s_fingers[kMaxFingers];

// Layout, normalized screen space.  Positions are mirrored for landscape use;
// they scale with the window, so any resolution works.
struct Rect { float x0, y0, x1, y1; };
constexpr float kLeftCx = 0.12f, kLeftCy = 0.72f, kStickR = 0.14f;
constexpr float kRightCx = 0.80f, kRightCy = 0.32f, kRightR = 0.11f;
constexpr float kFaceCx = 0.86f, kFaceCy = 0.72f, kFaceR = 0.14f;
const Rect kL1    { 0.02f, 0.03f, 0.12f, 0.10f };
const Rect kL2    { 0.13f, 0.03f, 0.23f, 0.10f };
const Rect kR1    { 0.77f, 0.03f, 0.87f, 0.10f };
const Rect kR2    { 0.88f, 0.03f, 0.98f, 0.10f };
const Rect kStart { 0.45f, 0.03f, 0.55f, 0.10f };
const Rect kSelect{ 0.34f, 0.03f, 0.44f, 0.10f };

bool InRect(const Rect &r, float x, float y) {
    return x >= r.x0 && x <= r.x1 && y >= r.y0 && y <= r.y1;
}
bool InCircle(float cx, float cy, float r, float x, float y) {
    const float dx = x - cx, dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

int RegionAt(float x, float y) {
    if (InCircle(kLeftCx, kLeftCy, kStickR, x, y)) return REGION_LSTICK;
    if (InCircle(kRightCx, kRightCy, kRightR, x, y)) return REGION_RSTICK;
    if (InCircle(kFaceCx, kFaceCy, kFaceR, x, y)) return REGION_FACE;
    if (InRect(kL1, x, y)) return REGION_L1;
    if (InRect(kL2, x, y)) return REGION_L2;
    if (InRect(kR1, x, y)) return REGION_R1;
    if (InRect(kR2, x, y)) return REGION_R2;
    if (InRect(kStart, x, y)) return REGION_START;
    if (InRect(kSelect, x, y)) return REGION_SELECT;
    return REGION_NONE;
}

int FaceButtonAt(float x, float y) {
    const float dx = x - kFaceCx, dy = y - kFaceCy;
    // up = triangle, down = cross, left = square, right = circle
    if (SDL_fabsf(dx) > SDL_fabsf(dy))
        return dx < 0 ? BTN_SQUARE : BTN_CIRCLE;
    return dy < 0 ? BTN_TRIANGLE : BTN_CROSS;
}

void RebuildState() {
    for (bool &b : s_btn) b = false;
    s_ls_up = s_ls_down = s_ls_left = s_ls_right = false;
    s_rs_up = s_rs_down = s_rs_left = s_rs_right = false;
    constexpr float dz = 0.045f;

    for (const FingerSlot &f : s_fingers) {
        if (!f.active) continue;
        switch (f.region) {
        case REGION_LSTICK: {
            const float dx = f.x - kLeftCx, dy = f.y - kLeftCy;
            if (dx < -dz) s_ls_left = true;
            else if (dx > dz) s_ls_right = true;
            if (dy < -dz) s_ls_up = true;
            else if (dy > dz) s_ls_down = true;
            break;
        }
        case REGION_RSTICK: {
            const float dx = f.x - kRightCx, dy = f.y - kRightCy;
            if (dx < -dz) s_rs_left = true;
            else if (dx > dz) s_rs_right = true;
            if (dy < -dz) s_rs_up = true;
            else if (dy > dz) s_rs_down = true;
            break;
        }
        case REGION_FACE:   s_btn[FaceButtonAt(f.x, f.y)] = true; break;
        case REGION_L1:     s_btn[BTN_L1] = true; break;
        case REGION_L2:     s_btn[BTN_L2] = true; break;
        case REGION_R1:     s_btn[BTN_R1] = true; break;
        case REGION_R2:     s_btn[BTN_R2] = true; break;
        case REGION_START:  s_btn[BTN_START] = true; break;
        case REGION_SELECT: s_btn[BTN_SELECT] = true; break;
        default: break;
        }
    }
}

FingerSlot *FindFinger(SDL_FingerID id) {
    for (FingerSlot &f : s_fingers)
        if (f.active && f.id == id) return &f;
    return nullptr;
}
FingerSlot *FreeSlot() {
    for (FingerSlot &f : s_fingers)
        if (!f.active) return &f;
    return nullptr;
}
bool RegionTaken(int region) {
    for (const FingerSlot &f : s_fingers)
        if (f.active && f.region == region) return true;
    return false;
}

}  // namespace

void ReiPan_AndroidTouchEvent(const SDL_Event *e) {
    if (e == nullptr) return;
    // Only drive the pad during normal gameplay; menu/title taps are left to
    // SDL's own touch->mouse synthesis so the UI keeps working by tap.
    if (!ReiPan_InputTouchGameplayActive()) return;

    switch (e->type) {
    case SDL_EVENT_FINGER_DOWN: {
        const SDL_FingerID id = e->tfinger.fingerID;
        const int region = RegionAt(e->tfinger.x, e->tfinger.y);
        if (region == REGION_NONE || RegionTaken(region)) break;
        FingerSlot *slot = FindFinger(id);
        if (slot == nullptr) slot = FreeSlot();
        if (slot != nullptr) {
            slot->active = true;
            slot->id = id;
            slot->region = region;
            slot->x = e->tfinger.x;
            slot->y = e->tfinger.y;
        }
        break;
    }
    case SDL_EVENT_FINGER_MOTION: {
        FingerSlot *slot = FindFinger(e->tfinger.fingerID);
        if (slot != nullptr) {
            slot->x = e->tfinger.x;
            slot->y = e->tfinger.y;
        }
        break;
    }
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED: {
        FingerSlot *slot = FindFinger(e->tfinger.fingerID);
        if (slot != nullptr) {
            slot->active = false;
            slot->region = REGION_NONE;
        }
        break;
    }
    default:
        return;
    }
    RebuildState();
}

void ReiPan_AndroidTouchMergeKeys(bool *key_sample) {
    if (key_sample == nullptr) return;
    auto press = [key_sample](SDL_Scancode sc) {
        if (sc >= 0 && sc < SDL_SCANCODE_COUNT) key_sample[sc] = true;
    };
    if (s_ls_left)  press(SDL_SCANCODE_A);
    if (s_ls_right) press(SDL_SCANCODE_D);
    if (s_ls_up)    press(SDL_SCANCODE_W);
    if (s_ls_down)  press(SDL_SCANCODE_S);
    if (s_rs_left)  press(SDL_SCANCODE_J);
    if (s_rs_right) press(SDL_SCANCODE_L);
    if (s_rs_up)    press(SDL_SCANCODE_I);
    if (s_rs_down)  press(SDL_SCANCODE_K);
    if (s_btn[BTN_CROSS])    press(SDL_SCANCODE_SPACE);
    if (s_btn[BTN_TRIANGLE]) press(SDL_SCANCODE_E);
    if (s_btn[BTN_SQUARE])   press(SDL_SCANCODE_LSHIFT);
    if (s_btn[BTN_CIRCLE])   press(SDL_SCANCODE_C);
    if (s_btn[BTN_L1])       press(SDL_SCANCODE_R);
    if (s_btn[BTN_L2])       press(SDL_SCANCODE_Z);
    if (s_btn[BTN_R1])       press(SDL_SCANCODE_F);
    if (s_btn[BTN_R2])       press(SDL_SCANCODE_X);
    if (s_btn[BTN_START])    press(SDL_SCANCODE_ESCAPE);
    if (s_btn[BTN_SELECT])   press(SDL_SCANCODE_TAB);
}

void ReiPan_AndroidTouchDraw(void) {
    if (!ReiPan_InputTouchGameplayActive()) return;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    if (dl == nullptr) return;
    const ImGuiIO &io = ImGui::GetIO();
    const float w = io.DisplaySize.x, h = io.DisplaySize.y;
    if (w <= 0.0f || h <= 0.0f) return;

    const ImU32 ring = IM_COL32(255, 255, 255, 90);
    const ImU32 fill = IM_COL32(255, 255, 255, 26);
    const ImU32 hot  = IM_COL32(120, 200, 255, 150);

    auto circle = [&](float cx, float cy, float r, bool on) {
        const ImVec2 c(cx * w, cy * h);
        dl->AddCircleFilled(c, r * h, on ? hot : fill, 32);
        dl->AddCircle(c, r * h, ring, 32, 2.0f);
    };
    auto box = [&](const Rect &rc, bool on) {
        const ImVec2 a(rc.x0 * w, rc.y0 * h), b(rc.x1 * w, rc.y1 * h);
        dl->AddRectFilled(a, b, on ? hot : fill, 6.0f);
        dl->AddRect(a, b, ring, 6.0f, 0, 2.0f);
    };

    circle(kLeftCx, kLeftCy, kStickR, s_ls_up || s_ls_down || s_ls_left || s_ls_right);
    circle(kRightCx, kRightCy, kRightR, s_rs_up || s_rs_down || s_rs_left || s_rs_right);
    circle(kFaceCx, kFaceCy, kFaceR,
           s_btn[BTN_CROSS] || s_btn[BTN_TRIANGLE] || s_btn[BTN_SQUARE] || s_btn[BTN_CIRCLE]);
    box(kL1, s_btn[BTN_L1]); box(kL2, s_btn[BTN_L2]);
    box(kR1, s_btn[BTN_R1]); box(kR2, s_btn[BTN_R2]);
    box(kStart, s_btn[BTN_START]); box(kSelect, s_btn[BTN_SELECT]);
}

#endif  // __ANDROID__
