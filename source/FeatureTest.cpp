#include "Cadence.cpp"
#include <cassert>
#include <cstdio>
int main() {
    if (fs::exists("migration.bin")) {
        Setup migrated{};
        assert(read040("migration.bin", migrated));
        char before[320];
        ifstream("migration.bin", ios::binary).read(before, sizeof before);
        assert(!memcmp(before, &migrated, 292));
        assert(!memcmp(before + 304, &migrated.fx.recoil, 16));
        assert(!migrated.fx.keepCombat && !migrated.fx.keepPeace);
        puts("PASS: actual 0.4.0 settings migration with old flags ignored");
    }
    combat::AnimationClock anim;
    anim.reset(100);
    assert(anim.advance(150, false) == 50);
    assert(anim.advance(250, true) == 200);
    assert(anim.advance(300, false) == 250);
    combat::Sequence log;
    log.pulse(0, 3, 100, 900);
    log.pulse(1, 3, 450, 900);
    log.pulse(2, 3, 900, 900);
    assert(log.waiting && !log.flash);
    log.pulse(0, 3, 1100, 900);
    log.landed(1200);
    log.landed(1230);
    assert(log.flash == 1200);
    log.pulse(0, 3, 1500, 900);
    assert(log.fracture == 1500);
    log.tick(2401, 900);
    assert(log.fracture == 2401 && log.step == 0);
    folder = fs::absolute("feature-mock") / std::to_string(GetTickCount64()) / "Cadence";
    fs::create_directories(folder);
    fs::create_directories(folder.parent_path() / "reffect" / "packs");
    path = folder / "settings-041.bin";
    cfg.autoHits = 2;
    cfg.x = -137;
    assert(save());
    assert(cfg.x == -137);
    auto a = cfg;
    cfg.size = 140;
    remember(a, false);
    undoChange(false);
    assert(cfg.size == 64);
    undoChange(true);
    assert(cfg.size == 140);
    cfg.fx.keepCombat = 1;
    assert(save());
    Setup check;
    assert(readSetup(path, check) && check.fx.keepCombat && !check.fx.keepPeace);
    Setup bad = cfg;
    bad.fx.keepPeace = 9;
    assert(!valid(bad));
    repair(true);
    auto file = folder.parent_path() / "reffect" / "packs" / "Cadence Link.json";
    assert(fs::file_size(file) == sizeof(packData) - 1);
    ofstream(file) << "custom";
    repair(true);
    assert(fs::file_size(file) == 6);
    repair(false);
    assert(fs::file_size(file) == sizeof(packData) - 1);
    updateWeapon(1, 100);
    updateWeapon(1, 200);
    assert(env.weapons == 1);
    session.pulse(0, 3, 250, 900);
    updateWeapon(2, 300);
    updateWeapon(2, 380);
    assert(session.step == 0 && env.swapTime == 380);
    env.profession = 1;
    env.weapons = 1u << 20;
    for (int j = 0; j < 3; j++) {
        Feed f;
        f.stage = j;
        f.when = 500 + 300 * j;
        observeFrame(f, f.when, 3, 0, 0);
        observeFrame(f, f.when + 5, 3, 0, 0);
    }
    assert(session.waiting && !session.flash);
    observeFrame({}, 1200, 3, 1200, 5728);
    assert(!session.flash);
    observeFrame({}, 1250, 3, 1250, 51645);
    assert(session.flash == 1250);
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.DisplaySize = {1920, 1080};
    io.IniFilename = nullptr;
    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    SharedUI ui{};
    RealTimeData rt{};
    env.next = UINT64_MAX;
    env.mumble = &ui;
    env.rt = &rt;
    rt.GameBuild = 1;
    rt.GameState = GS_Gameplay;
    rt.MapID = 1154;
    rt.MapType = MT_Instance;
    rt.Profession = 1;
    rt.EliteSpecialization = 65;
    env.refresh(10);
    assert(!env.hidden && env.map == 1154);
    rt.MountIndex = 2;
    env.refresh(11);
    assert(env.hidden);
    rt.MountIndex = 0;
    ui.length = 48;
    ui.tick = 1;
    ui.ui = 1;
    env.refresh(12);
    assert(env.hidden);
    ui.ui = 0;
    rt.GameState = GS_Cinematic;
    env.refresh(13);
    assert(env.hidden);
    rt.GameState = GS_Gameplay;
    env.refresh(14);
    assert(!env.hidden);
    AddonAPI_t host{};
    api = &host;
    auto idleFrame = [&]() {
        ImGui::NewFrame();
        render();
        int size = GetBackgroundDrawList()->VtxBuffer.Size;
        ImGui::Render();
        return size > 0;
    };
    clearLive();
    env.swapTime = 0;
    cfg.fx.keepCombat = 1;
    cfg.fx.keepPeace = 0;
    assert(!idleFrame());
    rt.CharacterState = CS_IsInCombat;
    assert(idleFrame());
    cfg.fx.keepPeace = 1;
    assert(idleFrame());
    cfg.fx.keepCombat = 0;
    assert(!idleFrame());
    rt.CharacterState = 0;
    assert(idleFrame());
    cfg.fx.keepCombat = 1;
    rt.MountIndex = 1;
    assert(!idleFrame());
    rt.MountIndex = 0;
    ui.ui = 1;
    assert(!idleFrame());
    ui.ui = 0;
    cfg.enabled = false;
    assert(!idleFrame());
    cfg.enabled = true;
    cfg.fx.keepCombat = 0;
    rt.GameBuild = 0;
    ui.ui = 64;
    assert(!idleFrame());
    cfg.fx.keepCombat = 1;
    assert(idleFrame());
    ui.tick = 0;
    assert(idleFrame());
    assert(feed.stage == -1 && session.step == 0 && !session.flash && !session.waiting);
    cfg.fx.keepPeace = cfg.fx.keepCombat = 0;
    assert(!idleFrame());
    ImGui::NewFrame();
    auto list = GetBackgroundDrawList();
    for (int c : {73, 120, 121, 150, 113})
        list->AddRect({6, 6}, {10, 10}, IM_COL32(37, 181, c, 10));
    auto sample = linkpack::read(*list);
    assert(sample.connected && sample.pending == 4 && sample.quick && sample.range &&
           sample.weapons == (1u << 20));
    linkState.sample = sample;
    for (int i = 0; i < 3; i++)
        paint(list, {66, 66}, i, 0, 3, 70, 1300, false);
    ImGui::Begin("Studio");
    for (auto title : {"Combat feedback", "Visibility", "Settings", "Crystal preview", "Live tracking",
                       "Attack animation", "Movement and effects"})
        ImGui::GetStateStorage()->SetInt(GetID(title), 1);
    options();
    ImGui::End();
    ImGui::Render();
    assert(ImGui::GetDrawData()->TotalVtxCount > 300);
    ImGui::DestroyContext();
    puts("PASS: combat feedback, automatic Quickness and swaps, combat visibility, settings, undo, markers "
         "and repair");
}


