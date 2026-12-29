#pragma once
// The sheet is embedded in the module. Nexus owns the GPU texture.
extern "C" IMAGE_DOS_HEADER __ImageBase;
void toggle(const char *, int &);
namespace pointerArt {
#include "Native.h"
bool requested = false;
struct Frame {
    Frame() {
        requested = false;
    }
    ~Frame() {
        if (!requested)
            native::release();
    }
};
constexpr const char *names[] = {"Automatic",
                                 "Guardian - Dawnward",
                                 "Warrior - Clawmark",
                                 "Engineer - Clockwork",
                                 "Ranger - Briar",
                                 "Thief - Nightshade",
                                 "Elementalist - Living Flame",
                                 "Mesmer - Eclipse",
                                 "Necromancer - Gravebloom",
                                 "Revenant - Riftblade"};
constexpr int sheet[] = {0, 0, 1, 5, 3, 4, 6, 7, 8, 2};
// Indexed by GW2 profession, matching the active cursor even with manual selection.
constexpr unsigned accent[] = {0, 0x58cbff, 0xffbf34, 0xffa953, 0xa4e555, 0xfa7797,
                               0xff6850, 0xd789ff, 0x48f1b1, 0xff525a};
constexpr unsigned ringMs = 420;
float completionPhase(ULONGLONG now, ULONGLONG completed) {
    if (!cfg.cursor.confirm || !completed || now < completed || now - completed >= ringMs)
        return -1.f;
    return float(now - completed) / ringMs;
}
void ring(ImDrawList *d, ImVec2 tip, float size, unsigned id, float phase) {
    if (phase < 0 || phase >= 1)
        return;
    ImVec2 center(tip.x + .44f * size, tip.y + .5f * size);
    float fade = 1.f - phase * phase;
    float radius = size * (.53f + .2f * (1.f - (1.f - phase) * (1.f - phase)));
    radius *= cfg.cursorPulsePercent / 100.f;
    float width = clamp(size * .035f, 1.6f, 4.f);
    unsigned rgb = accent[id];
    auto color = [&](int alpha) {
        return IM_COL32(rgb >> 16, (rgb >> 8) & 255, rgb & 255, int(alpha * fade));
    };
    d->AddCircle(center, radius, IM_COL32(9, 10, 16, int(145 * fade)), 64, width + 2.f);
    d->AddCircle(center, radius, color(46), 64, width * 3.f);
    d->AddCircle(center, radius, color(255), 64, width);
}

constexpr unsigned cancelMs = 320;
float cancelPhase(ULONGLONG now, ULONGLONG broken, ULONGLONG completed) {
    if (!cfg.cursorCancel || !broken || broken <= completed || now < broken || now - broken >= cancelMs)
        return -1.f;
    return float(now - broken) / cancelMs;
}
void brokenRing(ImDrawList *d, ImVec2 tip, float size, float phase) {
    if (phase < 0 || phase >= 1)
        return;
    ImVec2 center(tip.x + .44f * size, tip.y + .5f * size);
    float fade = 1.f - phase * phase;
    float radius = size * (.78f - .31f * phase * (2.f - phase));
    float width = clamp(size * .044f, 1.8f, 5.f);
    // Four arcs pull inward and split, distinct even from the red Revenant finish.
    for (int i = 0; i < 4; ++i) {
        float angle = i * 1.57079633f;
        float span = .68f * (1.f - phase);
        auto arc = [&](ImU32 color, float weight) {
            d->PathArcTo(center, radius, angle - span, angle + span, 12);
            d->PathStroke(color, false, weight);
        };
        arc(IM_COL32(24, 5, 10, int(200 * fade)), width + 2.f);
        arc(IM_COL32(255, 68, 64, int(255 * fade)), width);
    }
}
Texture_t *texture = nullptr;
ULONGLONG retry = 0;
int demo = 0;
void reset() {
    texture = nullptr;
    retry = 0;
    demo = 0;
}
unsigned identity(const wchar_t (&value)[256]) {
    wchar_t local[257] = {};
    memcpy(local, value, sizeof(value));
    auto p = wcsstr(local, L"\"profession\"");
    if (!p)
        return 0;
    p += 12;
    auto space = [&] {
        while (*p && iswspace(*p))
            ++p;
    };
    space();
    if (*p != L':')
        return 0;
    ++p;
    space();
    if (*p < L'1' || *p > L'9')
        return 0;
    unsigned n = *p++ - L'0';
    space();
    return (*p == L',' || *p == L'}') ? n : 0;
}
unsigned profession() {
    if (cfg.cursor.profession)
        return cfg.cursor.profession;
    if (env.mumble && env.mumble->tick)
        if (auto n = identity(env.mumble->identity))
            return n;
    return env.profession >= 1 && env.profession <= 9 ? env.profession : 0;
}
bool ready(ULONGLONG now) {
    if (texture && texture->Resource)
        return true;
    if (now < retry || !api || !api->Textures_GetOrCreateFromMemory)
        return false;
    retry = now + 750;
    auto module = reinterpret_cast<HMODULE>(&__ImageBase);
    auto res = FindResourceW(module, MAKEINTRESOURCEW(501), MAKEINTRESOURCEW(10));
    if (!res)
        return false;
    auto data = LockResource(LoadResource(module, res));
    if (!data)
        return false;
    texture = api->Textures_GetOrCreateFromMemory("CADENCE_060_CURSORS", data, SizeofResource(module, res));
    return texture && texture->Resource;
}
int rowFor(int step, int count, bool fighting) {
    if (cfg.cursor.attacks && step >= 0 && step < count && count > 0)
        return count == 4 ? (step == 3 ? 6 : 2 + step) : 2 + (count <= 3 ? step : step * 2 / (count - 1));
    return cfg.cursor.combat && !fighting ? 0 : 1;
}
int tileFor(unsigned id, int row, ULONGLONG now) {
    int frame = int((now * ULONGLONG(cfg.cursor.motion) / 6500) % 16);
    return (row == 6 ? 54 + sheet[id] : sheet[id] * 6 + row) * 16 + frame;
}
bool targetReady(int step) {
    return mode == Live && step < 0 && !placement && !env.hidden && env.combatKnown && !env.inCombat &&
           linkState.sample.eligible();
}
bool allowed() {
    return cfg.enabled && cfg.cursor.display != 0;
}
void sprite(ImDrawList *, ImVec2, float, ULONGLONG, int);
bool cameraTip(bool visible, ImVec2 display, ImVec2 &tip) {
    POINT anchor{};
    if (!cfg.cameraCursor || visible || env.hidden || placement || !native::cameraPosition(anchor))
        return false;
    RECT client{};
    if (!GetClientRect(native::window, &client) || !PtInRect(&client, anchor) ||
        display.x <= 0 || display.y <= 0)
        return false;
    tip = {anchor.x * display.x / client.right, anchor.y * display.y / client.bottom};
    return true;
}
// Prime the native pointer at load without touching ImGui or waiting for the first render.
void prime() {
    native::exclusive = cfg.exclusiveCursor != 0;
    if (!allowed() || !native::registered || GetForegroundWindow() != native::window)
        return;
    CURSORINFO info{sizeof(CURSORINFO)};
    if (!GetCursorInfo(&info))
        return;
    auto now = GetTickCount64();
    unsigned id = max(1u, profession());
    native::update(tileFor(id, rowFor(-1, 0, false), now), cfg.cursor.size, now,
                   (info.flags & CURSOR_SHOWING) ? info.hCursor : nullptr, accent[id]);
}
void draw(ULONGLONG now, int step, int count) {
    if (!allowed() || !native::registered || GetForegroundWindow() != native::window)
        return;
    CURSORINFO info{sizeof(CURSORINFO)};
    if (!GetCursorInfo(&info))
        return;
    bool visible = (info.flags & CURSOR_SHOWING) && info.hCursor;
    auto &p = cfg.cursor;
    native::exclusive = cfg.exclusiveCursor != 0;
    native::intercept::install();
    int row = targetReady(step) ? 5 : rowFor(step, count, mode == Live ? env.inCombat : mode != Idle);
    unsigned id = max(1u, profession());
    native::update(tileFor(id, row, now), p.size, now, visible ? info.hCursor : nullptr, accent[id]);
    requested = true;
    if (!env.hidden && !placement) {
        auto tip = GetMousePos();
        if (!visible) {
            if (!cameraTip(visible, GetIO().DisplaySize, tip) || !ready(now))
                return;
            sprite(GetForegroundDrawList(), tip, float(p.size), now, row);
        }
        // finalAt is set only by a complete, ordered chain. The crystal still uses flash (hit).
        auto completed = mode == Live ? session.finalAt : (mode == Loop && step == count-1 ? start : 0);
        auto broken = mode == Live ? session.fracture : (mode == Broken ? start : 0);
        if (IsMousePosValid(&tip)) {
            if (broken > completed)
                brokenRing(GetForegroundDrawList(), tip, float(p.size), cancelPhase(now, broken, completed));
            else
                ring(GetForegroundDrawList(), tip, float(p.size), id, completionPhase(now, completed));
        }
    }
}
void sprite(ImDrawList *d, ImVec2 pos, float size, ULONGLONG now, int row) {
    int tile = tileFor(max(1u, profession()), row, now);
    int x = tile % 32, y = tile / 32;
    float unit = size / 70.f;
    ImVec2 a(pos.x - 8 * unit, pos.y - 8 * unit);
    d->AddImage(texture->Resource, a, {a.x + 88 * unit, a.y + 88 * unit}, {x / 32.f, y / 32.f},
                {(x + 1) / 32.f, (y + 1) / 32.f});
}
void optionsPanel() {
    auto &p = cfg.cursor;
    PushID("PointerArt");
    Combo("Profession", &p.profession, names, 10);
    unsigned id = profession();
    Text("Design: %s", id ? names[id] : "Guardian (waiting for profession)");
    toggle("Exclusive Cursor Mode", cfg.exclusiveCursor);
    TextWrapped("Prevent GW2 from resetting the profession cursor. Turn this off if hover icons stop changing.");
    if (p.display && cfg.exclusiveCursor) {
        if (native::intercept::live)
            Text("Direct replacement active  /  %u requests", native::intercept::replacements.load());
        else if (native::intercept::attempted)
            TextWrapped("Direct replacement unavailable. Using window messages.");
    }
    toggle("Keep cursor visible during camera drag", cfg.cameraCursor);
    TextWrapped("When GW2 hides the pointer, show your animated cursor where you began the left or right drag.");
    TextWrapped("The cursor lights up when a living target is in range outside combat. "
                "A ring in the cursor's color marks a complete attack chain.");
    if (p.display)
        Text("Automatic context: %s", context::labels[int(native::detected.load())]);
    if (!native::registered || native::failed)
        TextWrapped("Native cursor unavailable.");
    else if (!p.display)
        TextWrapped("Choose a cursor mode under Display to enable it.");
    auto now = GetTickCount64();
    Combo("Preview only", &demo, "Cycle\0Out of combat\0Combat ready\0AA 1\0AA 2\0AA 3\0Target in range\0Cancel\0AA 4\0");
    static bool sizing = false;
    int previewState = demo ? demo - 1 : int(now / 800 % 8);
    bool cancelDemo = previewState == 6;
    int row = cancelDemo ? 1 : previewState == 7 ? 6 : previewState;
    if (ready(now)) {
        auto at = GetCursorScreenPos();
        float box = min(192.f, GetContentRegionAvail().x * .74f);
        float extent = box / 3.2f;
        Dummy({box, box});
        ImVec2 tip(at.x + box * .5f - extent * .44f, at.y + box * .5f - extent * .5f);
        sprite(GetWindowDrawList(), tip, extent, now, row);
        if (sizing && p.confirm)
            ring(GetWindowDrawList(), tip, extent, max(1u,id), .45f);
        else if (cancelDemo)
            brokenRing(GetWindowDrawList(), tip, extent, cancelPhase(now, now - now % 800, 0));
        else if (row == 4 || row == 6)
            ring(GetWindowDrawList(), tip, extent, max(1u,id), completionPhase(now, now - now % 800));
        SameLine();
        TextUnformatted(cancelDemo ? "Cancel"
                        : row == 0 ? "Peace"
                        : row == 1 ? "Ready"
                        : row == 2 ? "AA 1"
                        : row == 3 ? "AA 2"
                        : row == 4 ? "AA 3"
                        : row == 6 ? "AA 4"
                                   : "In range");
    } else
        TextUnformatted("Waiting for cursor texture...");
    auto slide = [](const char *label, int &value, int lo, int hi) {
        SliderInt(label, &value, lo, hi, "%d", ImGuiSliderFlags_AlwaysClamp);
    };
    slide("Size (px)", p.size, 32, 144);
    slide("Animation speed (%)", p.motion, 0, 200);
    toggle("Combat changes", p.combat);
    toggle("Auto-attack stages", p.attacks);
    toggle("Chain completion ring", p.confirm);
    SliderInt("Finish pulse size", &cfg.cursorPulsePercent, 50, 200, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    sizing = IsItemActive() || IsItemHovered();
    toggle("Cancel animation", cfg.cursorCancel);
    TextWrapped("A broken red ring marks an incomplete chain. Restarts, skipped stages, weapon swaps or a timeout can trigger it. This is an estimate.");
    PopID();
}
} // namespace pointerArt
