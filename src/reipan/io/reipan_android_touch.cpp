#include "reipan_android_touch.h"

#ifdef __ANDROID__

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_stdinc.h>

#include <imgui.h>

// Defined in reipan_input.cpp.  TouchPadActive is the loose "may the pad drive
// the game at all" test (works on the title screen and in menus too); the
// stricter TouchGameplayActive is kept for the engine's own callers.
extern "C" int ReiPan_InputTouchPadActive(void);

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
    REGION_LSTICK, REGION_RSTICK, REGION_FACE, REGION_DPAD,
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

// Layout, normalized screen space (origin top-left, landscape).  Everything
// scales with the window, so any resolution works.
struct Rect { float x0, y0, x1, y1; };
constexpr float kLeftCx = 0.13f, kLeftCy = 0.74f, kStickR = 0.15f;
constexpr float kRightCx = 0.80f, kRightCy = 0.34f, kRightR = 0.12f;
constexpr float kFaceCx  = 0.87f, kFaceCy  = 0.74f, kFaceR  = 0.15f;
constexpr float kDpadCx  = 0.13f, kDpadCy  = 0.30f, kDpadR  = 0.12f;
const Rect kL1    { 0.02f, 0.03f, 0.12f, 0.11f };
const Rect kL2    { 0.13f, 0.03f, 0.23f, 0.11f };
const Rect kR1    { 0.77f, 0.03f, 0.87f, 0.11f };
const Rect kR2    { 0.88f, 0.03f, 0.98f, 0.11f };
const Rect kStart { 0.55f, 0.03f, 0.65f, 0.11f };
const Rect kSelect{ 0.35f, 0.03f, 0.45f, 0.11f };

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
    if (InCircle(kDpadCx, kDpadCy, kDpadR, x, y)) return REGION_DPAD;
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
    // PS2 diamond: up = triangle, down = cross, left = square, right = circle
    if (SDL_fabsf(dx) > SDL_fabsf(dy))
        return dx < 0 ? BTN_SQUARE : BTN_CIRCLE;
    return dy < 0 ? BTN_TRIANGLE : BTN_CROSS;
}

void ClearAll() {
    for (FingerSlot &f : s_fingers) {
        f.active = false;
        f.region = REGION_NONE;
    }
    for (bool &b : s_btn) b = false;
    s_ls_up = s_ls_down = s_ls_left = s_ls_right = false;
    s_rs_up = s_rs_down = s_rs_left = s_rs_right = false;
    // D-pad folds into the same digital directions as the left stick.
    // (kept separate in RebuildState so it can share the movement scancodes)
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
        case REGION_DPAD: {
            const float dx = f.x - kDpadCx, dy = f.y - kDpadCy;
            if (SDL_fabsf(dx) > SDL_fabsf(dy)) {
                if (dx < 0) s_ls_left = true; else s_ls_right = true;
            } else {
                if (dy < 0) s_ls_up = true; else s_ls_down = true;
            }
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
const FingerSlot *FingerInRegion(int region) {
    for (const FingerSlot &f : s_fingers)
        if (f.active && f.region == region) return &f;
    return nullptr;
}

}  // namespace

void ReiPan_AndroidTouchEvent(const SDL_Event *e) {
    if (e == nullptr) return;
    // While the pad is not live, drop any held state so a finger that went down
    // in-game cannot leave a scancode stuck once a menu or overlay takes over.
    if (!ReiPan_InputTouchPadActive()) {
        ClearAll();
        return;
    }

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
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_HIDDEN:
        ClearAll();
        break;
    default:
        return;
    }
    RebuildState();
}

void ReiPan_AndroidTouchMergeKeys(bool *key_sample) {
    if (key_sample == nullptr) return;
    if (!ReiPan_InputTouchPadActive()) {
        // Nothing of the pad reaches the game while it is inactive.
        ClearAll();
        return;
    }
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
    // Draw the pad whenever it can drive the game (title, menus and play), so
    // it never silently disappears the moment the story phase changes.
    if (!ReiPan_InputTouchPadActive()) return;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    if (dl == nullptr) return;
    const ImGuiIO &io = ImGui::GetIO();
    const float w = io.DisplaySize.x, h = io.DisplaySize.y;
    if (w <= 0.0f || h <= 0.0f) return;

    const ImU32 ring  = IM_COL32(255, 255, 255, 110);
    const ImU32 fill  = IM_COL32(30, 30, 34, 90);
    const ImU32 hot   = IM_COL32(90, 190, 255, 170);
    const ImU32 label = IM_COL32(255, 255, 255, 220);

    auto text = [&](float cx, float cy, const char *s) {
        const ImVec2 sz = ImGui::CalcTextSize(s);
        dl->AddText(ImVec2(cx * w - sz.x * 0.5f, cy * h - sz.y * 0.5f), label, s);
    };

    // A round button with a moving knob (sticks / d-pad) or a face quadrant.
    auto stick = [&](float cx, float cy, float r, const FingerSlot *f,
                     const char *tag) {
        const ImVec2 c(cx * w, cy * h);
        dl->AddCircleFilled(c, r * h, fill, 40);
        dl->AddCircle(c, r * h, ring, 40, 2.0f);
        ImVec2 knob = c;
        if (f != nullptr) {
            knob = ImVec2(f->x * w, f->y * h);
            const float maxr = r * h * 0.7f;
            const float dx = knob.x - c.x, dy = knob.y - c.y;
            const float d = SDL_sqrtf(dx * dx + dy * dy);
            if (d > maxr && d > 0.001f) {
                knob.x = c.x + dx / d * maxr;
                knob.y = c.y + dy / d * maxr;
            }
        }
        dl->AddCircleFilled(knob, r * h * 0.32f, f ? hot : IM_COL32(220,220,225,120), 24);
        if (tag != nullptr) text(cx, cy - r - 0.03f, tag);
    };

    // Face diamond (triangle / circle / cross / square).
    {
        const float rr = kFaceR * h * 0.42f;
        const float off = kFaceR * h * 0.5f;
        const ImVec2 c(kFaceCx * w, kFaceCy * h);
        const bool on[4] = { s_btn[BTN_TRIANGLE], s_btn[BTN_CIRCLE],
                             s_btn[BTN_CROSS], s_btn[BTN_SQUARE] };
        const float ox[4] = { 0.0f, off, 0.0f, -off };
        const float oy[4] = { -off, 0.0f, off, 0.0f };
        const char *lb[4] = { "T", "O", "X", "S" };
        for (int i = 0; i < 4; ++i) {
            const ImVec2 p(c.x + ox[i], c.y + oy[i]);
            dl->AddCircleFilled(p, rr, on[i] ? hot : fill, 24);
            dl->AddCircle(p, rr, ring, 24, 2.0f);
            const ImVec2 sz = ImGui::CalcTextSize(lb[i]);
            dl->AddText(ImVec2(p.x - sz.x * 0.5f, p.y - sz.y * 0.5f), label, lb[i]);
        }
    }

    auto box = [&](const Rect &rc, bool on, const char *tag) {
        const ImVec2 a(rc.x0 * w, rc.y0 * h), b(rc.x1 * w, rc.y1 * h);
        dl->AddRectFilled(a, b, on ? hot : fill, 8.0f);
        dl->AddRect(a, b, ring, 8.0f, 0, 2.0f);
        const ImVec2 sz = ImGui::CalcTextSize(tag);
        dl->AddText(ImVec2((a.x + b.x - sz.x) * 0.5f, (a.y + b.y - sz.y) * 0.5f),
                    label, tag);
    };

    stick(kLeftCx, kLeftCy, kStickR, FingerInRegion(REGION_LSTICK), "MOVE");
    stick(kRightCx, kRightCy, kRightR, FingerInRegion(REGION_RSTICK), "LOOK");
    stick(kDpadCx, kDpadCy, kDpadR, FingerInRegion(REGION_DPAD), "DPAD");

    box(kL1, s_btn[BTN_L1], "L1"); box(kL2, s_btn[BTN_L2], "L2");
    box(kR1, s_btn[BTN_R1], "R1"); box(kR2, s_btn[BTN_R2], "R2");
    box(kStart, s_btn[BTN_START], "START");
    box(kSelect, s_btn[BTN_SELECT], "SELECT");
}

#endif  // __ANDROID__
