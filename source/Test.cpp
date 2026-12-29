#include <Nexus.h>
#include <rtapi/RTAPI.h>
#include <imgui.h>
#include <map>
#include <string>
#include <cassert>
#include <cstdio>
#include "Bridge.h"
#include <fstream>
#include <filesystem>
#include "Link.h"
GUI_RENDER hud, opts, post;
std::map<std::string, EVENT_CONSUME> ev;
NexusLinkData_t nexus{};
int main() {
    auto h = LoadLibraryW(L".\\Cadence.dll");
    assert(h);
    auto get = (AddonDefinition_t * (*)()) GetProcAddress(h, "GetAddonDef");
    assert(get);
    auto d = get();
    assert(d && d->Signature == 0x43414437 && d->Provider == UP_GitHub);
    assert(d->UpdateLink && std::string(d->UpdateLink) == "https://github.com/gabrielb357/Cadence");
    assert(d->Version.Major == 0 && d->Version.Minor == 6 && d->Version.Build == 3 && !d->Version.Revision);
    puts("PASS: v0.6.3 DLL signature, version and Nexus GitHub updater metadata");
    AddonAPI_t a{};
    a.ImguiContext = ImGui::CreateContext();
    a.ImguiMalloc = (void *)+[](size_t n, void *) { return malloc(n); };
    a.ImguiFree = (void *)+[](void *p, void *) { free(p); };
    a.GUI_Register = [](ERenderType type, GUI_RENDER cb) {
        (type == RT_Render ? hud : type == RT_PostRender ? post : opts) = cb;
    };
    a.GUI_Deregister = [](GUI_RENDER f) {
        if (hud == f)
            hud = nullptr;
        if (opts == f)
            opts = nullptr;
        if (post == f)
            post = nullptr;
    };
    a.Events_Subscribe = [](const char *n, EVENT_CONSUME f) { ev[n] = f; };
    a.Events_Unsubscribe = [](const char *n, EVENT_CONSUME f) {
        assert(ev.at(n) == f);
        ev.erase(n);
    };
    a.Paths_GetAddonDirectory = [](const char *) -> const char * { return "mock"; };
    a.DataLink_Get = [](const char *) -> void * { return &nexus; };
    auto &io = ImGui::GetIO();
    io.DisplaySize = {1920, 1080};
    io.IniFilename = nullptr;
    unsigned char *pixels;
    int w, b;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &b);
    float firstX = 0;
    auto draw = [&]() {
        ImGui::NewFrame();
        hud();
        int n = ImGui::GetBackgroundDrawList()->VtxBuffer.Size;
        if (n)
            firstX = ImGui::GetBackgroundDrawList()->VtxBuffer[0].pos.x;
        ImGui::Begin("Options");
        opts();
        ImGui::End();
        ImGui::Render();
        post();
        return n;
    };
    for (int pass = 0; pass < 2; pass++) {
        d->Load(&a);
        nexus.IsGameplay = true;
        assert(hud && opts && ev.size() == 9 && !draw());
        CombatAgent me{};
        me.Size = sizeof me;
        me.IsSelf = true;
        me.ID = 88;
        ev.at(EV_RTAPI_COMBAT_AGENT_ADDED)(&me);
        CombatEvent e{};
        e.Size = sizeof e;
        e.SourceID = 22;
        e.SkillID = 5726;
        auto cast = ev.at(EV_RTAPI_COMBAT_SKILL_BEGIN);
        cast(&e);
        assert(!draw());
        e.SourceID = 88;
        e.SkillID = 999999;
        cast(&e);
        assert(!draw());
        for (unsigned id : {5726u, 5727u, 5728u}) {
            e.SkillID = id;
            cast(&e);
            assert(draw() > 0);
            Sleep(125);
            assert(draw() > 0);
        }
        nexus.IsGameplay = false;
        assert(!draw());
        nexus.IsGameplay = true;
        Sleep(1300);
        assert(!draw());
        cast(&e);
        assert(draw() > 0);
        ev.at(EV_RTAPI_COMBAT_AGENT_REMOVED)(&me);
        assert(!draw());
        d->Unload();
        assert(!post && !hud && !opts && ev.empty());
    }
    // A late load may never get the RTAPI agent announcement.
    d->Load(&a);
    ArcDPS::CombatEvent strike{};
    strike.SkillID = 5726;
    strike.Value = 45;
    strike.SourceAgent = 99;
    ArcDPS::AgentShort src{};
    bridge::Payload p{&strike, &src};
    auto arc = ev.at(bridge::local);
    arc(&p);
    assert(!draw());
    bridge::Identity player{};
    player.self = 1;
    player.agent = 99;
    ev.at(bridge::join)(&player);
    strike.Buff = 1;
    arc(&p);
    assert(!draw());
    strike.Buff = 0;
    strike.SkillID = 999999;
    arc(&p);
    assert(!draw());
    strike.SkillID = 5726;
    arc(&p);
    assert(draw() > 0);
    ev.at(bridge::leave)(nullptr);
    assert(!draw());
    src.IsSelf = 1;
    arc(&p);
    assert(draw() > 0);
    d->Unload();
    // Use a synthetic legacy settings file, then enable cursor mode in the extended format.
    namespace fs = std::filesystem;
    auto old = fs::path("mock/settings-03.bin"), current = fs::path("mock/settings-031.bin");
    assert(!fs::exists(old) && !fs::exists(current));
    int config[70] = {1, 0, 200, 0, 64, 1250, 7, 0, 0, 0, 23, 330, 55, 320, 3, 650};
    for (int i = 21; i < 66; i += 9) {
        config[i] = 0x3f800000;
        config[i + 3] = 100;
        config[i + 8] = 180;
    }
    std::ofstream(old, std::ios::binary).write((char *)config, 264);
    d->Load(&a);
    arc(&p);
    assert(draw() && firstX > 1100);
    d->Unload();
    config[66] = 1;
    config[67] = 42;
    config[68] = 42;
    config[69] = 1;
    std::ofstream(current, std::ios::binary).write((char *)config, sizeof config);
    d->Load(&a);
    CombatAgent self{};
    self.Size = sizeof self;
    self.ID = 42;
    self.IsSelf = true;
    ev.at(EV_RTAPI_COMBAT_AGENT_ADDED)(&self);
    CombatHealthEvent hte{};
    hte.Base.Size = sizeof hte;
    hte.Base.SourceID = 42;
    hte.Base.SkillID = 5727;
    hte.Health = -20;
    auto damage = ev.at(EV_RTAPI_COMBAT_HEALTH);
    hte.Base.IsConditionDamage = 1;
    damage(&hte);
    assert(!draw());
    hte.Base.IsConditionDamage = 0;
    damage(&hte);
    io.MousePos = {100, 180};
    assert(draw() && firstX < 240);
    // A late copy of the previous strike must not rewind the chain.
    hte.Base.SkillID = 5728;
    damage(&hte);
    assert(draw());
    int finalVertices = draw();
    hte.Base.SkillID = 5727;
    damage(&hte);
    assert(draw() == finalVertices);
    float prev = firstX;
    io.MousePos.x += 300;
    assert(draw() && fabsf(firstX - prev - 300) < 1);
    io.MousePos = {-FLT_MAX, -FLT_MAX};
    assert(draw() && firstX > 1100);
    d->Unload();
    config[69] = 0;
    config[66] = 0;
    std::ofstream(current, std::ios::binary).write((char *)config, sizeof config);
    a.Events_RaiseNotification = [](const char *n) {
        assert(std::string(n) == "EV_REPLAY_ARCDPS_SELF_JOIN");
        bridge::Identity who{};
        who.self = 1;
        who.agent = 99;
        ev.at(bridge::join)(&who);
    };
    a.Log = [](ELogLevel, const char *, const char *msg) { puts(msg); };
    for (unsigned skill : {9122u, 51660u, 51645u}) {
        d->Load(&a);
        src.IsSelf = 0;
        strike = {};
        strike.SourceAgent = 99;
        strike.SkillID = skill;
        strike.Value = 300;
        arc(&p);
        assert(!draw());
        strike.Value = 0;
        strike.Result = 11;
        strike.SourceAgent = 66;
        arc(&p);
        assert(!draw());
        strike.SourceAgent = 99;
        strike.IsActivation = ArcDPS::ACTV_CANCEL_FIRE;
        arc(&p);
        assert(!draw());
        strike.IsActivation = 0;
        auto squad = ev.at("EV_ARCDPS_COMBATEVENT_SQUAD_RAW");
        (skill == 51660 ? squad : arc)(&p);
        assert(draw() > 0);
        arc(&p);
        squad(&p);
        assert(draw() > 0);
        d->Unload();
        d->Load(&a);
        ev.at(EV_RTAPI_COMBAT_AGENT_ADDED)(&self);
        hte.Base.SkillID = skill;
        damage(&hte);
        assert(!draw());
        CombatEvent begin{};
        begin.Size = sizeof begin;
        begin.SourceID = 42;
        begin.SkillID = skill;
        ev.at(EV_RTAPI_COMBAT_SKILL_BEGIN)(&begin);
        assert(draw() > 0);
        d->Unload();
    }
    puts("PASS: Guardian staff cast only, RTAPI, Arc local/squad, replay, damage rejection, foreign and "
         "cancelled casts");
    config[69] = 2;
    std::ofstream(current, std::ios::binary).write((char *)config, sizeof config);
    d->Load(&a);
    assert(post);
    strike.Result = 0;
    strike.Value = 20;
    arc(&p);
    assert(!draw());
    linkpack::Tracker tracker;
    auto frame = [&](bool link, int key, int expected) {
        ImGui::NewFrame();
        hud();
        auto list = ImGui::GetBackgroundDrawList();
        int n = list->VtxBuffer.Size;
        auto mark = [&](int x, int code) {
            auto color = ImGui::ColorConvertFloat4ToU32({37.f / 255, 181.f / 255, code / 255.f, 0.04f});
            list->AddRect({float(x), 6}, {float(x + 4), 10}, color);
        };
        if (link)
            mark(6, 73);
        if (key)
            mark(12, key);
        ImGui::Render();
        assert(tracker.update(linkpack::read(*list)) == expected);
        post();
        return n;
    };
    assert(!frame(false, 111, -1));
    assert(!frame(true, 81, -1));
    assert(!frame(true, 111, 0));
    assert(frame(true, 111, -1) > 0);
    assert(frame(true, 112, 1) > 0);
    assert(frame(true, 113, 2) > 0);
    assert(tracker.pulses == 3);
    for (int key : {114,115,116,117,118,119,160}) {
        auto attack=linkpack::decode(key==160 ? 10 : key-110);
        frame(true,key,attack.stage);
        assert(tracker.length==attack.length && frame(true,key,-1)>0);
    }
    puts("PASS: Liquid Crystal renders four-stage, two-stage and conditional markers");
    nexus.IsGameplay = false;
    assert(!draw());
    nexus.IsGameplay = true;
    d->Unload();
    assert(!post);
    puts("PASS: Reffect link presence, idle, all three pending edges, held state, ignored hits and cleanup");
    fs::remove(current);
    fs::remove(old);
    puts("PASS: Arc self replay, late load, foreign/buff rejection, RTAPI damage, legacy settings, cursor "
         "movement and fallback");
    FreeLibrary(h);
    ImGui::DestroyContext();
    puts("PASS: two lifecycle runs, own vs foreign events, unknown IDs, three stages, hidden UI, timeout and "
         "removal");
}
