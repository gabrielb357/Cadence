#include <Nexus.h>
#include <dxgi.h>
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
#include <rtapi/RTAPI.h>
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <atomic>
#include "Bridge.h"
#include "Link.h"
#include "Session.h"
#include <vector>
#include <cstring>
#include <string_view>
#include <cstddef>
namespace {
using namespace ImGui;
using namespace std;
namespace fs = std::filesystem;
AddonAPI_t *api;
NexusLinkData_t *linkData;
fs::path path;
struct Motion {
    float rgb[3];
    int scale = 100, morph = 115, smooth = 85, fade = 95, pulse = 9, duration = 180;
};
struct Config {
    bool enabled = true, number = false, wave = true, custom = false, hits = false;
    int x = 0, y = 115, size = 64, ttl = 1250, breath = 7, hover = 4, trail = 9, tilt = 13, burst = 23,
        waveMs = 330, recoil = 55, recover = 320, count = 3, period = 650, ids[5] = {};
    Motion m[5] = {
        {{.325f, .808f, 1}}, {{.73f, .47f, 1}}, {{1, .70f, .235f}}, {{.35f, .95f, .76f}}, {{1, .35f, .47f}}};
};
static_assert(sizeof(Config) == 264);
struct Preferences : Config {
    int follow = 0, dx = 42, dy = 42, autoHits = 1;
};
static_assert(sizeof(Preferences) == 280);
#include "Settings.h"
bool usingLink() { return !cfg.hits && cfg.autoHits == 2; }
linkpack::Tracker linkState;
bool neutralIdle = false;
struct ColorReport {
    unsigned count = 0, previous = ~0u;
    ULONGLONG next = 0;
    const char *reason = "inactive";
    void update(bool peace, const linkpack::Sample &s, ULONGLONG now) {
        reason = !peace         ? "inactive"
                 : !s.connected ? "link offline"
                 : !s.visible   ? "unknown attack"
                 : s.range      ? "out of range"
                 : !s.ready     ? "range unknown"
                 : !s.target    ? "no living target"
                                : "ready";
        if (!peace || !api->Log || now < next || count >= 40)
            return;
        unsigned state = unsigned(s.connected) | ((s.visible != 0) << 1) | (s.ready << 2) | (s.range << 3) |
                         (s.target << 4);
        if (state == previous)
            return;
        previous = state;
        next = now + 400;
        count++;
        char line[200];
        snprintf(line, sizeof line, "Idle color %s | attack=%u ready=%d out=%d health=%d", reason, s.visible,
                 s.ready, s.range, s.target);
        api->Log(LOGL_INFO, "Cadence", line);
    }
} colorReport;
ULONGLONG lastFinalHit = 0;
unsigned lastFinalID = 0;
struct Feed {
    unsigned self = 0, last = 0, id = 0;
    ULONGLONG when = 0;
    int stage = -1, length = 3;
    ULONGLONG castTime[5] = {}, hitTime[5] = {};
    unsigned lastCast = 0, lastHit = 0;
    const char *source = "none";
};
mutex guardFeed;
Feed feed;
struct Diagnostics {
    unsigned rtBegin = 0, rtOwn = 0, arcUse = 0, matched = 0, hits = 0, rtSkill = 0, arcSkill = 0,
             hitSkill = 0;
} stats;
unsigned reports = 0, reported = 0;
ULONGLONG nextReport = 0;
// Called from the render thread, never log inside a combat callback or under the feed lock.
void report(const Diagnostics &s, const Feed &f, ULONGLONG now) {
    unsigned total = s.rtOwn + s.arcUse + s.hits;
    if (!api->Log || reports >= 16 || now < nextReport || total == reported)
        return;
    reported = total;
    nextReport = now + 2000;
    ++reports;
    char line[320];
    snprintf(line, sizeof line,
             "RT self=%u begins=%u own=%u last=%u | Arc uses=%u last=%u | direct hit signals=%u last=%u | "
             "accepted casts=%u last match=%u (%s)",
             f.self, s.rtBegin, s.rtOwn, s.rtSkill, s.arcUse, s.arcSkill, s.hits, s.hitSkill, s.matched, f.id,
             f.source);
    api->Log(LOGL_INFO, "Cadence", line);
}
int attackGroup(unsigned id) {
    switch (id) {
#include "stages.inc"
    default:
        return 0;
    }
}
linkpack::Attack attackFor(unsigned id) { return linkpack::decode(attackGroup(id)); }
int position(unsigned id) { return attackFor(id).stage + 1; }
bool finisherFor(unsigned id) {
    auto a = attackFor(id);
    return a.length > 1 && a.stage + 1 == a.length;
}
void agent(void *data) {
    auto a = (CombatAgent *)data;
    if (!a || a->Size < sizeof(*a) || !a->IsSelf || !a->ID)
        return;
    lock_guard lk(guardFeed);
    if (feed.self != a->ID)
        feed = {a->ID};
}
void removeAgent(void *data) {
    auto a = (CombatAgent *)data;
    if (!a || a->Size < sizeof(*a))
        return;
    lock_guard lk(guardFeed);
    if (feed.self == a->ID)
        feed = {};
}
uintptr_t arcSelf = 0;
void joined(void *ptr) {
    auto a = static_cast<bridge::Identity *>(ptr);
    if (!a || !a->self || !a->agent)
        return;
    lock_guard lk(guardFeed);
    arcSelf = a->agent;
}
void left(void *) {
    lock_guard lk(guardFeed);
    arcSelf = 0;
    feed = {feed.self};
}
// Called only under guardFeed, after verifying the source.
void observe(unsigned skill, bool hit, const char *source) {
    if (hit) {
        ++stats.hits;
        stats.hitSkill = skill;
        bool manual = cfg.custom && !usingLink();
        if (manual ? unsigned(cfg.ids[cfg.count - 1]) == skill : finisherFor(skill)) {
            lastFinalHit = GetTickCount64();
            lastFinalID = skill;
        }
    }
    (hit ? feed.lastHit : feed.lastCast) = skill;
    if (usingLink() || (!hit && cfg.hits))
        return;
    if (hit && !cfg.hits && !cfg.autoHits)
        return;
    feed.last = skill;
    int n = position(skill);
    if (cfg.custom) {
        n = 0;
        for (int i = 0; i < cfg.count; i++)
            if (cfg.ids[i] > 0 && unsigned(cfg.ids[i]) == skill) {
                n = i + 1;
                break;
            }
    }
    if (!n)
        return;
    auto now = GetTickCount64();
    // One press can be reported by RTAPI and both Arc channels.
    if (!hit && feed.castTime[n - 1] && now - feed.castTime[n - 1] < 180)
        return;
    if (!hit)
        ++stats.matched;
    // Do not let delayed hits rewind an active cast chain.
    if (hit && !cfg.hits && feed.castTime[n - 1] && now - feed.castTime[n - 1] < 900)
        return;
    if (hit && feed.hitTime[n - 1] && now - feed.hitTime[n - 1] < 200)
        return;
    (hit ? feed.hitTime : feed.castTime)[n - 1] = now;
    feed.id = skill;
    feed.when = now;
    feed.length = cfg.custom ? cfg.count : attackFor(skill).length;
    feed.stage = n - 1;
    feed.source = source;
}
void arcEvent(void *ptr, bool squad) {
    auto p = static_cast<bridge::Payload *>(ptr);
    if (!p || !p->ev)
        return;
    const auto &e = *p->ev;
    if (e.IsStatechange || e.IsBuffRemove || !e.SkillID || e.SrcMasterInstanceID)
        return;
    // Result 11 is CBTR_SKILLCAST in the current API, CBTR_ACTIVATION in our vendor header.
    static_assert(ArcDPS::CBTR_ACTIVATION == 11);
    bool use =
        e.IsActivation == ArcDPS::ACTV_START || (!e.IsActivation && e.Result == ArcDPS::CBTR_ACTIVATION);
    if (!use && (squad || e.IsActivation || e.Buff || e.Result > ArcDPS::CBTR_GLANCE || e.Value <= 0))
        return;
    lock_guard lk(guardFeed);
    if (!(p->src && p->src->IsSelf == 1) && !(arcSelf && e.SourceAgent == arcSelf))
        return;
    if (use) {
        ++stats.arcUse;
        stats.arcSkill = e.SkillID;
    }
    observe(e.SkillID, !use, use ? (squad ? "Arc squad use" : "Arc local use") : "ArcDPS hit");
}
void arcLocal(void *p) { arcEvent(p, false); }
void arcSquad(void *p) { arcEvent(p, true); }
void record(void *data, bool hit) {
    auto e = (CombatEvent *)data;
    if (!e || e->Size < sizeof(*e) || !e->SkillID)
        return;
    if (hit) {
        auto h = (CombatHealthEvent *)data;
        if (e->Size < sizeof(*h) || e->IsConditionDamage || !(h->Health < 0 || h->Barrier < 0))
            return;
    }
    lock_guard lk(guardFeed);
    if (!hit)
        ++stats.rtBegin;
    if (!feed.self || feed.self != e->SourceID)
        return;
    if (!hit) {
        ++stats.rtOwn;
        stats.rtSkill = e->SkillID;
    }
    observe(e->SkillID, hit, hit ? "RTAPI hit" : "RTAPI cast");
}
void beginCast(void *p) { record(p, false); }
void damage(void *p) { record(p, true); }
struct Subscription {
    const char *name;
    EVENT_CONSUME cb;
};
Subscription subs[] = {{bridge::join, joined},
                       {bridge::leave, left},
                       {bridge::local, arcLocal},
                       {"EV_ARCDPS_COMBATEVENT_SQUAD_RAW", arcSquad},
                       {EV_RTAPI_COMBAT_AGENT_ADDED, agent},
                       {EV_RTAPI_COMBAT_AGENT_UPDATED, agent},
                       {EV_RTAPI_COMBAT_AGENT_REMOVED, removeAgent},
                       {EV_RTAPI_COMBAT_SKILL_BEGIN, beginCast},
                       {EV_RTAPI_COMBAT_HEALTH, damage}};
enum Mode { Live, Loop, Single, Idle, Broken };
Mode mode = Live;
int stage = 0, prior = 0, edit = 0;
ULONGLONG start = 0;
combat::AnimationClock animation;
void selectStage(int n, ULONGLONG t) {
    prior = stage;
    stage = n;
    start = t;
    animation.reset(t);
}
#include "Runtime.h"
// Reffect may render later than Cadence. Sample after all regular render
// callbacks and show a newly pending stage on the next frame.
void sampleLink() {
    if (mode != Live || env.hidden || (linkData && !linkData->IsGameplay)) {
        env.swapArmed = false;
        linkState.sample = {};
        return;
    }
    auto sample = linkpack::read(*GetBackgroundDrawList());
    int index = linkState.update(sample);
    updateSwapSlot(sample, GetTickCount64());
    if (sample.connected)
        updateWeapon(sample.weapons, GetTickCount64());
    if (!usingLink() || !cfg.enabled)
        return;
    if (index >= 0) {
        lock_guard lk(guardFeed);
        feed.length = linkState.length;
        feed.stage = index;
        feed.when = GetTickCount64();
        feed.id = 0;
        feed.source = "Reffect Pending";
    }
    if (api->Log && sample.connected &&
        (!linkState.announced || (!linkState.seenSkill && sample.visible) ||
         (index >= 0 && linkState.logged < 12))) {
        char line[160];
        snprintf(line, sizeof line,
                 "Cadence Link connected | available mask=%u pending mask=%u | stage=%u pulses=%u",
                 sample.visible, sample.pending, linkState.last, linkState.pulses);
        api->Log(LOGL_INFO, "Cadence", line);
        linkState.announced = true;
        if (sample.visible)
            linkState.seenSkill = true;
        if (index >= 0)
            ++linkState.logged;
    }
}
bool placement = false, dragStarted = false;
void place(ULONGLONG now) {
    if (!placement)
        return;
    auto screen = GetIO().DisplaySize;
    int size = cfg.size + 32;
    SetNextWindowPos({screen.x / 2 + cfg.x, screen.y / 2 + cfg.y}, ImGuiCond_Always, {.5f, .5f});
    SetNextWindowSize({float(size), float(size)});
    SetNextWindowBgAlpha(.22f);
    if (Begin("##Cadence drag", nullptr,
              ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove)) {
        auto before = cfg;
        InvisibleButton("Drag", GetContentRegionAvail());
        if (IsItemActive() && IsMouseDragging(0, 0)) {
            dragStarted = true;
            auto pos = GetMousePos();
            cfg.x = clamp(int(pos.x - screen.x * .5f), -int(screen.x / 2), int(screen.x / 2));
            cfg.y = clamp(int(pos.y - screen.y * .5f), -int(screen.y / 2), int(screen.y / 2));
        }
        remember(before, IsItemActive());
        if (IsMouseReleased(0) && dragStarted) {
            placement = dragStarted = false;
            commit();
        }
    }
    End();
    if (GetIO().KeyMap[ImGuiKey_Escape] >= 0 && IsKeyPressed(GetIO().KeyMap[ImGuiKey_Escape]))
        placement = false;
}
void paint(ImDrawList *, ImVec2, int, int, int, float, ULONGLONG, bool, bool idleLive = false,
           bool ready = false);
#include "Toolbar.h"
#include "Cursor.h"
#include "PackNotice.h"
void render() {
    pointerArt::Frame cursorFrame;
    toolbar::draw();
    packNotice::draw();
    auto now = GetTickCount64();
    refreshLive(now);
    bool peace = cfg.enabled && mode == Live && !placement && !env.hidden && !env.inCombat;
    neutralIdle = peace && !linkState.sample.eligible();
    colorReport.update(peace, linkState.sample, now);
    if (placement)
        place(now);
    if (placement || (mode == Live && env.hidden))
        pointerArt::draw(now, -1, cfg.count);
    if (!cfg.enabled || (mode == Live && env.hidden))
        return;

    int count = mode == Single ? max(cfg.count, stage + 1) : cfg.count;
    float period = float(cfg.period);
    bool resting = false;
    if (mode == Live && !placement) {
        Feed snap;
        Diagnostics s;
        ULONGLONG hit;
        unsigned finisher;
        {
            lock_guard lk(guardFeed);
            snap = feed;
            s = stats;
            hit = lastFinalHit;
            finisher = lastFinalID;
        }
        report(s, snap, now);
        count = cfg.custom && !usingLink() ? cfg.count : snap.length;
        observeFrame(snap, now, count, hit, finisher);
        bool active = snap.stage >= 0 && now >= snap.when && now - snap.when <= cfg.ttl;
        pointerArt::draw(now, active ? snap.stage : -1, count);
        if (cfg.cursor.display == 1)
            return;
        resting = (cfg.fx.recoil && session.fracture && now - session.fracture < cfg.recover) ||
                  (env.swapTime && now - env.swapTime < 350) ||
                  (cfg.fx.confirm && session.flash && now - session.flash < 360);
        if (snap.stage < 0 || now < snap.when || now - snap.when > cfg.ttl) {
            if (!resting) {
                bool showReady =
                    cfg.ready.enabled && env.combatKnown && !env.inCombat && linkState.sample.eligible();
                if (env.keepVisible() || showReady) {
                    // Idle is decorative. Never synthesize a stage, hit, or new pending edge.
                    paint(GetBackgroundDrawList(), {}, 0, 0, count, 1000.f, now, false, true, showReady);
                }
                return;
            }
        } else {
            if (start != snap.when || stage != snap.stage)
                selectStage(snap.stage, snap.when);
        }
    } else if (mode == Loop && now - start >= period)
        selectStage((stage + 1) % count, now);
    else if (mode == Broken && now - start >= cfg.recover) {
        mode = Idle;
        selectStage(0, now);
    }
    if (mode != Live && !placement) {
        pointerArt::draw(now, mode == Idle || mode == Broken ? -1 : stage, count);
        if (cfg.cursor.display == 1)
            return;
    }
    paint(GetBackgroundDrawList(), {}, stage, prior, count, float(now - start), now, false);
}
void paint(ImDrawList *d, ImVec2 center, int stage, int prior, int count, float age, ULONGLONG now,
           bool preview, bool idleLive, bool ready) {
    float t = float(now % 3600000) * .001f;
    bool actual = !preview && mode == Live && !placement;
    bool neutral = actual && (neutralIdle || (idleLive && !ready && !env.inCombat));
    if (neutral) {
        idleLive = true;
        stage = prior = 0;
        age = 1000.f;
    }
    bool idleCrystal = idleLive || (!preview && mode == Idle);
    bool outOfRange = actual && cfg.fx.range && linkState.sample.range;
    float fadeOut = actual && !neutral && cfg.fx.expire && session.step
                        ? clamp((age / cfg.ttl - .70f) / .30f, 0.f, 1.f)
                        : 0.f;
    float recoil =
        actual && !neutral && cfg.fx.recoil && session.fracture && now - session.fracture < cfg.recover
            ? sin(3.14159265f * float(now - session.fracture) / cfg.recover)
            : 0;
    float swap =
        actual && !neutral && env.swapTime ? sin(3.14159265f * min(1.f, float(now - env.swapTime) / 350)) : 0;
    if (actual && !idleLive)
        age = animation.advance(now, linkState.sample.quick);
    float period = float(cfg.period);
    auto &m = cfg.m[stage];
    auto &p = cfg.m[prior];
    auto frac = [&](int ms) {
        return ms > 0 ? min(1.f, age / (mode == Loop ? min(float(ms), period * .85f) : float(ms))) : 1.f;
    };
    float u = frac(m.morph), v = u + (u * u * (3 - 2 * u) - u) * m.smooth * .01f, f = frac(m.fade);
    auto color = [&](float l, float opacity = 1.f) {
        ImVec4 c(0, 0, 0, opacity * (ready ? cfg.ready.opacity * .01f : idleCrystal ? .6f : 1.f));
        for (int j = 0; j < 3; j++) {
            float a = ready ? cfg.ready.rgb[j] : p.rgb[j] + (m.rgb[j] - p.rgb[j]) * f;
            (j == 0 ? c.x : j == 1 ? c.y : c.z) = l > 1 ? a + (1 - a) * (l - 1) : a * l;
        }
        if (neutral) {
            c.x = c.y = c.z = (.3f * c.x + .59f * c.y + .11f * c.z) * .7f;
        } else if (outOfRange) {
            float grey = .3f * c.x + .59f * c.y + .11f * c.z;
            c.x = .12f * c.x + .88f * grey;
            c.y = .12f * c.y + .88f * grey;
            c.z = .12f * c.z + .88f * grey;
        }
        c.w *= 1 - .65f * fadeOut;
        return ColorConvertFloat4ToU32(c);
    };
    auto screen = GetIO().DisplaySize;
    constexpr float pi = 3.14159265f;
    bool final =
        !idleLive && count > 1 && stage == count - 1 && (preview || (mode != Idle && mode != Broken));
    float shock = (!preview && mode == Broken) ? sin(pi * frac(cfg.recover)) : recoil;
    float pulse = idleCrystal ? cfg.breath * .01f * sin(2 * t) : m.pulse * .01f * sin(pi * frac(m.duration));
    float r = (ready ? cfg.ready.size * .5f : cfg.size * .005f * (p.scale + (m.scale - p.scale) * v)) *
              (1 + pulse) * (1 - shock * cfg.recoil * .01f) * (1 - .84f * swap);
    float x = screen.x * .5f + cfg.x + shock * 6 * sin(age * .045f),
          y = screen.y * .5f + cfg.y + cfg.hover * sin(t * 1.96f);
    auto mouse = GetMousePos();
    if (preview) {
        x = center.x;
        y = center.y + cfg.hover * sin(t * 1.96f);
    } else if (cfg.follow && IsMousePosValid(&mouse) && mouse.x >= 0 && mouse.y >= 0 && mouse.x < screen.x &&
               mouse.y < screen.y) {
        auto fit = [](float pos, float extent, float margin) {
            margin = min(extent * .5f, margin);
            return clamp(pos, margin, extent - margin);
        };
        x = fit(mouse.x + cfg.dx + x - (screen.x * .5f + cfg.x), screen.x, r + 3);
        y = fit(mouse.y + cfg.dy + y - (screen.y * .5f + cfg.y), screen.y, r + 3);
    }
    ImVec2 o(x, y);
    for (int j = 1; j <= 10; j++)
        d->AddCircleFilled(o, r * (.7f + j * .105f), color(1, .033f), 36);
    if (actual && !neutral && cfg.fx.confirm && session.flash && now >= session.flash &&
        now - session.flash < 360) {
        float z = float(now - session.flash) / 360;
        d->AddCircle(o, r * (1.1f + .72f * z), IM_COL32(176, 255, 214, int(255 * (1 - z))), 48, 2.3f);
    }
    float w = frac(cfg.waveMs);
    if (final && cfg.wave && w < 1)
        d->AddCircle(o, r * (1.05f + w * .65f), color(1.4f, .9f * (1 - w)), 48, 1.5f);
    if (shock > 0)
        d->AddCircle(o, r + 40 * (1 - frac(cfg.recover)), IM_COL32(255, 120, 120, int(240 * shock)), 36, 2);
    for (int j = 0; j < cfg.trail; j++) {
        float q = fmod(t * .74f + j * .618f, 1.f), sign = j % 2 ? 1.f : -1.f;
        float a = x + sign * r * (.38f + .5f * q + .22f * sin(j * 41.f + q * 3)),
              b = y + r * (.74f - 2.55f * q);
        d->AddLine({a, b}, {a - sign * r * .045f, b + r * .15f}, color(1.38f, sin(q * pi) * .66f),
                   .8f + j % 4 * .3f);
    }
    float yaw = cfg.tilt * .01f * sin(t / .68f), pitch = cfg.tilt * .006f * cos(t / .58f);
    float spread = final ? r * sin(pi * w) * cfg.burst * .01f : 0;
    auto radius = [&](float a, int i) {
        float step = pi / (2 + i);
        return cos(step * .5f) / cos(fmod(a, step) - step * .5f);
    };
    for (int j = 0; j < 24; j++) {
        float scatter = spread + r * (.22f * fadeOut + .63f * recoil) * (1 + .35f * sin(j * 7.f));
        float a = j * pi / 12, b = (j + 1) * pi / 12, mid = (a + b) * .5f;
        auto point = [&](float angle, float scale, float z) {
            float h = radius(angle, prior), k = radius(angle, stage);
            float X = sin(angle) * scale *
                      (h * min(.97f, .61f + prior * .18f) * (1 - v) + k * min(.97f, .61f + stage * .18f) * v);
            float Y = -cos(angle) * scale * (h + (k - h) * v);
            return ImVec2(x + scatter * sin(mid) + r * (X * cos(yaw) + z * sin(yaw)),
                          y - scatter * cos(mid) +
                              r * (Y * cos(pitch) - (z * cos(yaw) - X * sin(yaw)) * sin(pitch)));
        };
        auto light = [&](int i) {
            float step = pi / (2 + i), ang = (floor(mid / step) + .5f) * step;
            return .93f + .45f * cos(ang + .9f + yaw * 5) + .26f * sin(ang * 3 + pitch * 4);
        };
        float l = light(prior) * (1 - v) + light(stage) * v;
        auto A = point(a, 1, 0), B = point(b, 1, 0), C = point(a, .52f, .53f), D = point(b, .52f, .53f);
        d->AddQuadFilled(A, B, D, C, color(l));
        d->AddTriangleFilled(C, D, point(0, 0, .76f), color(1.74f - l * .72f));
        d->AddLine(A, B, color(1.5f, .7f), 1);
    }
    if (cfg.number && !idleCrystal) {
        char num[] = {char('1' + stage), 0};
        float sz = max(13.f, r * .9f);
        auto pos = GetFont()->CalcTextSizeA(sz, 1000, 0, num);
        for (int j = 1; j >= 0; --j)
            d->AddText(GetFont(), sz, {x - pos.x / 2 + j, y - pos.y / 2 + j},
                       j ? IM_COL32_BLACK : IM_COL32_WHITE, num);
    }
    if (!preview && mode != Live) {
        const char *label = idleCrystal                    ? "TEST  IDLE"
                            : (!preview && mode == Broken) ? "TEST  INTERRUPT"
                                                           : "TEST";
        d->AddText({x - CalcTextSize(label).x / 2, y + r + 8}, IM_COL32_WHITE, label);
    }
}
#include "Studio.h"
void options() {
    lock_guard lk(guardFeed);
    TextUnformatted("Cadence  /  0.6.3");
    studio();
    auto before = cfg;
    auto slide = [](const char *s, int &n, int lo, int hi) {
        return SliderInt(s, &n, lo, hi, "%d", ImGuiSliderFlags_AlwaysClamp);
    };
    if (BeginTabBar("CadenceTabs")) {
        if (BeginTabItem("Main")) {
            Checkbox("Enable Cadence", &cfg.enabled);
            Combo("Display", &cfg.cursor.display, "Crystal only\0Cursor only\0Crystal and cursor\0");
            Separator();
            if (Button("Live")) {
                placement = false;
                mode = Live;
                clearLive();
            }
            SameLine();
            if (Button("Test loop")) {
                placement = false;
                mode = Loop;
                selectStage(0, GetTickCount64());
            }
            SameLine();
            if (Button("Idle")) {
                mode = Idle;
                selectStage(0, GetTickCount64());
            }
            SameLine();
            if (Button("Interrupt")) {
                mode = Broken;
                start = GetTickCount64();
            }
            Text("Mode: %s", mode == Live ? "Live - last observed attack" : "TEST - simulated");
            if (usingLink()) {
                if (mode != Live)
                    TextUnformatted("Select Live to monitor Cadence Link.");
                else if (!cfg.enabled)
                    TextUnformatted("Enable Cadence to monitor Cadence Link.");
                else if (linkState.sample.connected) {
                    Text("Cadence Link connected | Last stage: %u | Triggers: %u", linkState.last, linkState.pulses);
                    TextUnformatted(linkState.sample.pending   ? "Queued or casting"
                                    : linkState.sample.visible ? "Chain ready"
                                                               : "Waiting for a supported chain");
                } else
                    TextWrapped(
                        "Waiting for Cadence Link. Enable Reffect and its Cadence Link pack, then enter gameplay.");
            } else {
                Text("RTAPI self: %u | Last skill: %u | Matched: %u", feed.self, feed.last, feed.id);
                Text("Last cast: %u | Last hit: %u | Last match via %s", feed.lastCast, feed.lastHit, feed.source);
                Text("RTAPI starts (own/total): %u/%u | Arc uses: %u | Accepted casts: %u", stats.rtOwn,
                     stats.rtBegin, stats.arcUse, stats.matched);
                if (!cfg.hits && !cfg.autoHits && feed.lastHit && !feed.lastCast)
                    TextWrapped("Hits received, but no player cast signal. Cast only ignores all damage.");
                else if (!feed.self && !feed.lastHit && !feed.lastCast)
                    TextWrapped(
                        "Waiting for player events. Check RealTime API or ArcDPS in Nexus. If needed, change maps.");
                else if (!feed.id && (feed.lastHit || feed.lastCast))
                    TextWrapped("No matching chain yet. Check the skill IDs under Live tracking.");
            }
            if (CollapsingHeader("Live tracking")) {
                TextWrapped("Reffect Pending tracks queued or casting skills in the Cadence Link pack. It can fire "
                            "before a cast starts. Damage is ignored in this mode.");
                int input = usingLink() ? 3 : cfg.hits ? 2 : cfg.autoHits ? 0 : 1;
                if (Combo("Attack detection", &input,
                          "Auto (cast or hit)\0Cast only\0Direct hit only\0Reffect Pending\0")) {
                    cfg.hits = input == 2;
                    cfg.autoHits = input == 3 ? 2 : input == 0;
                    linkState = {};
                    feed = {feed.self};
                }
                slide("Attack timeout (ms)", cfg.ttl, 250, 4000);
                if (usingLink())
                    TextWrapped("The pack uses the built-in chain lengths. Manual IDs apply to other modes.");
                else {
                    if (Checkbox("Use manual skill IDs only", &cfg.custom))
                        feed = {feed.self};
                    if (cfg.custom)
                        for (int i = 0; i < cfg.count; i++) {
                            PushID(i);
                            if (InputInt("Skill ID", &cfg.ids[i]))
                                feed = {feed.self};
                            PopID();
                        }
                }
            }
            if (slide("Test / manual chain length", cfg.count, 1, 5)) {
                edit = stage = prior = 0;
                feed = {feed.self};
            }
            slide("Test interval (ms)", cfg.period, 200, 1400);
            if (CollapsingHeader("Settings")) {
                toggle("Show Nexus Quick Access icon", cfg.showIcon);
                TextWrapped("Click the crystal on the Nexus bar to open or close Cadence settings.");
                toggle("Autosave changes", cfg.fx.autosave);
                if (Button("Repair Cadence Link"))
                    repair(false);
                TextWrapped("Repair saves a backup before replacing the companion pack. Reload Reffect afterwards.");
            }
            EndTabItem();
        }
        if (BeginTabItem("Profession cursor")) {
            pointerArt::optionsPanel();
            EndTabItem();
        }
        if (BeginTabItem("Crystal")) {
            crystalStudio();
            if (CollapsingHeader("Crystal position")) {
                bool follow = cfg.follow != 0;
                if (Checkbox("Crystal follows mouse", &follow))
                    cfg.follow = follow;
                if (cfg.follow) {
                    SliderInt("Crystal X offset", &cfg.dx, -500, 500, "%d px", ImGuiSliderFlags_AlwaysClamp);
                    SliderInt("Crystal Y offset", &cfg.dy, -500, 500, "%d px", ImGuiSliderFlags_AlwaysClamp);
                } else {
                    SliderInt("Horizontal offset", &cfg.x, -int(GetIO().DisplaySize.x / 2),
                              int(GetIO().DisplaySize.x / 2), "%d px", ImGuiSliderFlags_AlwaysClamp);
                    SliderInt("Vertical offset", &cfg.y, -int(GetIO().DisplaySize.y / 2), int(GetIO().DisplaySize.y / 2),
                              "%d px", ImGuiSliderFlags_AlwaysClamp);
                }
            }
            slide("Height (px)", cfg.size, 24, 180);
            Checkbox("Stage number", &cfg.number);
            if (CollapsingHeader("Attack animation")) {
                for (int i = 0; i < max(4, cfg.count); i++) {
                    if (i)
                        SameLine();
                    char buf[] = "AA 1";
                    buf[3] += char(i);
                    if (Button(buf)) {
                        edit = i;
                        mode = Single;
                        selectStage(i, GetTickCount64());
                    }
                }
                if (Button("Copy stage")) {
                    clipboardMotion = cfg.m[edit];
                    copied = true;
                }
                SameLine();
                if (Button("Paste stage") && copied)
                    cfg.m[edit] = clipboardMotion;
                SameLine();
                if (Button("Apply to all")) {
                    auto m = cfg.m[edit];
                    for (auto &target : cfg.m)
                        target = m;
                }
                Text("Editing AA %d", edit + 1);
                auto &m = cfg.m[edit];
                ColorEdit3("Color", m.rgb);
                slide("Size (%)", m.scale, 50, 150);
                slide("Morph (ms)", m.morph, 0, 400);
                slide("Smoothing (%)", m.smooth, 0, 100);
                slide("Color blend (ms)", m.fade, 0, 400);
                slide("Pulse (%)", m.pulse, 0, 40);
                slide("Pulse time (ms)", m.duration, 50, 500);
            }
            if (CollapsingHeader("Movement and effects")) {
                slide("Idle breathing", cfg.breath, 0, 25);
                slide("Float", cfg.hover, 0, 18);
                slide("Trail particles", cfg.trail, 0, 40);
                slide("Tilt", cfg.tilt, 0, 35);
                Checkbox("Final stage shockwave", &cfg.wave);
                slide("Shatter", cfg.burst, 0, 100);
                slide("Wave time (ms)", cfg.waveMs, 100, 700);
                slide("Test recoil", cfg.recoil, 0, 90);
                slide("Test recovery (ms)", cfg.recover, 100, 800);
            }
            EndTabItem();
        }
        EndTabBar();
    }
    Separator();
    if (Button("Save settings")) {
        commit();
        dirty = !save();
    }
    SameLine();
    if (Button("Reset defaults")) {
        clearLive();
        cfg = Setup{};
        cfg.autoHits = 2;
        mode = Live;
        edit = 0;
        feed = {feed.self};
        saved = false;
    }
    if (saved) {
        SameLine();
        TextUnformatted("Saved");
    }
    if (before.custom != cfg.custom || before.count != cfg.count || before.autoHits != cfg.autoHits ||
        before.hits != cfg.hits || memcmp(before.ids, cfg.ids, sizeof cfg.ids))
        clearLive();
    if (!placement || !same(before, cfg))
        remember(before, IsAnyItemActive());
}
void load(AddonAPI_t *a) {
    api = a;
    pointerArt::reset();
    SetCurrentContext((ImGuiContext *)a->ImguiContext);
    SetAllocatorFunctions((void *(*)(size_t, void *))a->ImguiMalloc, (void (*)(void *, void *))a->ImguiFree);
    linkState = {};
    stats = {};
    reported = reports = 0;
    nextReport = 0;
    mode = Live;
    arcSelf = 0;
    feed = {};
    stage = prior = edit = 0;
    cfg = Setup{};
    saved = false;
    linkData = (NexusLinkData_t *)a->DataLink_Get(DL_NEXUS_LINK);
    auto dir = a->Paths_GetAddonDirectory("Cadence");
    animation = {};
    start = 0;
    dragStarted = false;
    colorReport = {};
    env = {};
    session = {};
    lastMap = 0;
    previousWhen = lastFinalHit = 0;
    previousStage = -1;
    placement = dirty = editing = copied = false;
    past.clear();
    future.clear();
    message.clear();
    folder.clear();
    path.clear();
    if (dir && *dir) {
        folder = fs::u8path(dir);
        if (!folder.has_filename())
            folder = folder.parent_path();
        error_code ec;
        fs::create_directories(folder, ec);
        path = folder / "settings-061.bin";
        restoreDefault();
    }
    pointerArt::native::start();
    pointerArt::prime();
    packNotice::check();
    for (auto sub : subs)
        a->Events_Subscribe(sub.name, sub.cb);
    if (a->Events_RaiseNotification)
        a->Events_RaiseNotification("EV_REPLAY_ARCDPS_SELF_JOIN");
    toolbar::start();
    a->GUI_Register(RT_PostRender, sampleLink);
    a->GUI_Register(RT_Render, render);
    a->GUI_Register(RT_OptionsRender, options);
}
void unload() {
    for (auto sub : subs)
        api->Events_Unsubscribe(sub.name, sub.cb);
    api->GUI_Deregister(sampleLink);
    api->GUI_Deregister(render);
    api->GUI_Deregister(options);
    pointerArt::native::stop();
    toolbar::stop();
    pointerArt::reset();
    if (dirty && cfg.fx.autosave)
        save();
    SetCurrentContext(nullptr);
}
} // namespace
extern "C" __declspec(dllexport) AddonDefinition_t *GetAddonDef() {
    static AddonDefinition_t def{
        0x43414437, NEXUS_API_VERSION,
        "Cadence",  {0, 6, 3, 0},
        "Gabe",     "Auto-attack crystal and animated profession cursors.",
        load,       unload,
        AF_None,    UP_GitHub,
        "https://github.com/gabrielb357/Cadence"};
    return &def;
}
