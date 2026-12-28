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
    if (fs::exists("migration045.bin")) {
        Setup existing{};
        assert(readSetup("migration045.bin", existing, sizeof(Setup046)));
        assert(atomicWrite("roundtrip.bin", &existing, sizeof existing));
        Setup check{};
        assert(readSetup("roundtrip.bin", check) && same(existing, check));
        puts("PASS: v0.4.5 settings preserved including target color, opacity, visibility and size");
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
    assert(pointerArt::completionPhase(900, log.finalAt)==0.f);
    assert(pointerArt::completionPhase(1319, log.finalAt)>0.f);
    assert(pointerArt::completionPhase(1320, log.finalAt)<0.f);
    combat::Sequence incomplete;
    incomplete.pulse(0,3,100,900);
    incomplete.pulse(2,3,500,900);
    assert(!incomplete.finalAt);
    incomplete.pulse(0,3,1000,900);
    incomplete.pulse(1,3,2200,900);
    incomplete.pulse(2,3,2300,900);
    assert(!incomplete.finalAt);
    puts("PASS: full ordered cast chain, ring lifetime, missing and expired steps");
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
    path = folder / "settings-056.bin";
    if (fs::exists("installed047.bin")) {
        fs::copy_file("installed047.bin",folder/"settings-047.bin");
        restoreDefault();
        Setup047 old{};
        ifstream("installed047.bin",ios::binary).read((char*)&old,sizeof old);
        assert(!memcmp(&old,&cfg,sizeof old) && cfg.cursor.display==0);
        cfg.cursor.display=1;
        cfg.cursor.profession=9;
        assert(save());
        cfg={};restoreDefault();
        assert(cfg.cursor.profession==9 && cfg.cursor.display==1);
        cfg.cursor.profession=10;assert(!valid(cfg));cfg={};
        fs::remove(path);fs::remove(folder/"settings-047.bin");
        puts("PASS: actual 0.4.7 settings, separate 0.5.0 settings and cursor defaults");
    }
    {
        namespace n=pointerArt::native;
        SharedUI testUI{};
        testUI.tick=1;env.mumble=&testUI;
        const int expected[]={0,0,1,5,3,4,6,7,8,2};
        for(int i=1;i<=9;i++){
            swprintf_s(testUI.identity,L"{\"name\":\"a\", \"profession\": %d, \"spec\": 1}",i);
            assert(pointerArt::profession()==i && pointerArt::sheet[i]==expected[i]);
        }
        env={};
        assert(pointerArt::rowFor(-1,3,false)==0 && pointerArt::rowFor(-1,3,true)==1);
        for(int k=0;k<3;k++)assert(pointerArt::rowFor(k,3,true)==2+k);
        cfg.cursor.display=1;
        cfg.cursor.oldMenus=1;cfg.cursor.oldNative=0;
        env.hidden=true;placement=true;
        assert(pointerArt::allowed());
        env.hidden=false;placement=false;
        env.combatKnown=true;
        linkState.sample.connected=linkState.sample.target=linkState.sample.ready=true;
        linkState.sample.visible=1;
        assert(pointerArt::targetReady(-1) && !pointerArt::targetReady(0));
        linkState.sample.range=true;assert(!pointerArt::targetReady(-1));
        linkState.sample.range=false;linkState.sample.target=false;assert(!pointerArt::targetReady(-1));
        linkState.sample.target=true;env.inCombat=true;assert(!pointerArt::targetReady(-1));
        env={};cfg={};linkState={};
        assert(!pointerArt::allowed());
        if(fs::exists("installed051.bin")){
            Setup current{};
            assert(readSetup("installed051.bin",current,sizeof(Setup050)));
            assert(current.cursorPulsePercent == 100);
            fs::copy_file("installed051.bin",folder/"settings-050.bin");
            restoreDefault();
            assert(same(cfg,current));
            fs::remove(folder/"settings-050.bin");
            current.cursorPulsePercent = 175;
            assert(atomicWrite("copy051.bin",&current,sizeof current));
            Setup check{};
            assert(readSetup("copy051.bin",check) && same(check,current));
        }
        puts("PASS: independent cursor visibility, current settings and target range gates");
        for(int i=0;i<864;i++){
            HCURSOR handle=n::create(i,70);
            assert(handle);
            ICONINFO info{};
            assert(GetIconInfo(handle,&info)&&!info.fIcon&&info.xHotspot==8&&info.yHotspot==8);
            DeleteObject(info.hbmColor);DeleteObject(info.hbmMask);
            assert(DestroyCursor(handle));
        }
        for(int sz:{32,48,56,64,80,96,144}){
            auto handle=n::create(0,sz);
            ICONINFO info{};
            assert(handle && GetIconInfo(handle,&info));
            BITMAP b{};
            assert(GetObject(info.hbmColor,sizeof b,&b));
            int px=(sz*88+35)/70;
            printf("Native size %d bitmap %ld hotspot %lu\n",sz,b.bmWidth,info.xHotspot);
            assert(b.bmWidth==px && abs(int(info.xHotspot)-px/11.f)<=1 && info.xHotspot==info.yHotspot);
            DeleteObject(info.hbmColor);DeleteObject(info.hbmMask);
            DestroyCursor(handle);
        }
        namespace ctx = pointerArt::context;
        assert(ctx::identify(LoadCursorW(nullptr, MAKEINTRESOURCEW(32513))) == ctx::Kind::Other);
        for (unsigned id = 1; id <= 9; id++) {
            auto base = n::create(pointerArt::sheet[id] * 96, 70);
            ctx::Bitmap originalArt(base);
            for (DWORD ink : {0xffff5954u, 0xff74ff93u}) {
                ctx::Bitmap glow(base);
                ctx::outerGlow(glow, ink);
                int halo = 0;
                for (size_t i = 0; i < glow.pixels.size(); ++i) {
                    auto before = originalArt.pixels[i], after = glow.pixels[i];
                    if ((before >> 24) >= 180)
                        assert(before == after);
                    if (!(before >> 24) && (after >> 24) > 8) {
                        assert((after >> 24) < 128);
                        assert(((after >> 16 & 255) > (after >> 8 & 255)) == (ink == 0xffff5954u));
                        ++halo;
                    }
                }
                assert(halo > 0);
            }
            for (auto &profile : ctx::profiles) {
                auto k = profile.kind;
                if (k == ctx::Kind::Pointer)
                    continue;
                auto h = ctx::decorate(base, k, pointerArt::accent[id], 7);
                ctx::Bitmap b(h);
                assert(h && b.n == 88 && b.icon.xHotspot == (ctx::precision(k) ? 44 : 8) &&
                       b.icon.yHotspot == b.icon.xHotspot);
                assert(b.pixels != ctx::Bitmap(base).pixels);
                DestroyCursor(h);
            }
            DestroyCursor(base);
        }
        puts("PASS: all nine professions, 26 context variations, precise hotspots and text fallback");
        // Optional offline regression corpus from Archomeda's originals directory.
        if (fs::exists("../ref/255329.png")) {
            int misses = 0, index = 0;
            for (int file : {255329, 255330, 255331, 255332, 255333, 255334, 255335, 255337, 255338,
                             255339, 255340, 255341, 255342, 255343, 255344, 255345, 255346, 255347,
                             255348, 255351, 255352, 255353, 255356, 255357, 255358, 255359, 547823}) {
                ifstream in("../ref/" + to_string(file) + ".png", ios::binary);
                assert(in);
                vector<BYTE> data(4);
                data.insert(data.end(), istreambuf_iterator<char>(in), istreambuf_iterator<char>());
                for (int px : {32, 48, 64, 96}) {
                    auto h = (HCURSOR)CreateIconFromResourceEx(data.data(), DWORD(data.size()), FALSE,
                                                               0x30000, px, px, LR_DEFAULTCOLOR);
                    assert(h);
                    auto actual = ctx::identify(h);
                    if (int(actual) != index) {
                        fprintf(stderr, "MISS %d at %d -> %s\n", file, px, ctx::labels[int(actual)]);
                        misses++;
                    }
                    DestroyCursor(h);
                }
                index++;
            }
            assert(!misses);
            puts("PASS: 27 native reference images at 32, 48, 64 and 96 px");
        }
        HWND wnd = CreateWindowExW(0, L"STATIC", L"Cadence native cursor test", 0, 0, 0, 64, 64, HWND_MESSAGE,
                                   nullptr, nullptr, nullptr);
        assert(wnd);
        auto prev = SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
        auto arrow = GetCursor();
        n::window=wnd;n::registered=true;n::refresh=RegisterWindowMessageW(L"CadenceTestRefresh");
        for(int i=0;i<140;i++){
            n::update(i,64,100+i,GetCursor());
            assert(n::apply()&&GetCursor()==n::wanted);
        }
        for(int systemId:{32644,32513,32512}){
            auto system=LoadCursorW(nullptr,MAKEINTRESOURCEW(systemId));
            SetCursor(system);
            n::update(139,64,GetTickCount64(),system);
            if (systemId == 32513) {
                assert(!n::wanted && !n::apply() && GetCursor() == system);
            } else {
                assert(n::apply() && GetCursor() == n::wanted && n::original == system);
                assert(n::desired == (systemId == 32644 ? ctx::Kind::Horizontal : ctx::Kind::Pointer));
            }
        }
        // Simulate the game setting its stock pointer after Nexus forwards movement.
        MSG msg{};
        while (PeekMessageW(&msg, wnd, n::refresh, n::refresh, PM_REMOVE)) {
        }
        n::deadline = GetTickCount64() + 10000;
        for (int i = 0; i < 400; i++)
            assert(n::callback(wnd, WM_MOUSEMOVE, 0, 0) == WM_MOUSEMOVE);
        assert(n::moves==400 && n::movePending);
        SetCursor(arrow);
        assert(PeekMessageW(&msg,wnd,n::refresh,n::refresh,PM_REMOVE) && msg.wParam==1);
        assert(!PeekMessageW(&msg,wnd,n::refresh,n::refresh,PM_REMOVE));
        assert(n::recheck(true) && GetCursor()==n::wanted && n::repairs==1);
        n::movePending=false;
        auto activeCursor=GetCursor();
        for(UINT event : {WM_RBUTTONDOWN,WM_MOUSEMOVE,WM_CAPTURECHANGED,WM_RBUTTONUP,
                          WM_LBUTTONDOWN,WM_MOUSEMOVE,WM_LBUTTONUP}){
            assert(n::callback(wnd,event,MK_RBUTTON,0)==event);
            assert(n::movePending && n::wanted==activeCursor && GetCursor()==activeCursor);
        }
        SetCursor(nullptr);
        assert(!n::recheck(true) && !GetCursor() && n::wanted==activeCursor);
        SetCursor(arrow);
        assert(n::recheck(true) && GetCursor()==activeCursor);
        n::update(139,64,GetTickCount64(),arrow);
        assert(n::apply());
        puts("PASS: 400 mouse moves forwarded, one deferred check, camera drag, hidden cursor and camera return");
        assert(n::callback(wnd,WM_KILLFOCUS,0,0)==WM_KILLFOCUS && GetCursor()==arrow);
        n::update(50,64,250,arrow);assert(n::apply());
        SetCursor(nullptr);n::restore();assert(!GetCursor());
        SetCursor(prev);n::registered=false;n::stop();DestroyWindow(wnd);
        puts("PASS: profession mapping, stages, 864 native frames, hotspot, cache eviction, restore and camera hide");
    }
    if (fs::exists("installed046.bin")) {
        fs::copy_file("installed046.bin", folder / "settings-045.bin");
        restoreDefault();
        Setup046 original{};
        ifstream("installed046.bin", ios::binary).read((char *)&original, sizeof original);
        assert(!memcmp(&original, &cfg, sizeof original) && cfg.showIcon == 1);
        cfg.showIcon = 0;
        assert(save());
        cfg = {};
        restoreDefault();
        assert(!cfg.showIcon && !memcmp(&original, &cfg, sizeof original));
        fs::remove(path);
        fs::remove(folder / "settings-045.bin");
        cfg = {};
        puts("PASS: real 0.4.6 settings migration and Quick Access preference persistence");
    }
    if (fs::exists("migration041.bin")) {
        fs::copy_file("migration041.bin", folder / "settings-041.bin");
        restoreDefault();
        Setup041 old{};
        ifstream("migration041.bin", ios::binary).read((char *)&old, sizeof old);
        assert(!memcmp(&old, &cfg, sizeof old));
        assert(cfg.ready.enabled == old.fx.keepPeace && cfg.ready.opacity == 45);
        assert(!memcmp(cfg.ready.rgb, old.m[0].rgb, sizeof cfg.ready.rgb));
        cfg.ready.opacity = 31;
        assert(save());
        cfg = {};
        restoreDefault();
        assert(cfg.ready.opacity == 31);
        puts("PASS: installed 0.4.4 settings migration and independent opacity persistence");
        cfg = {};
    }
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
    linkpack::Sample available{}, cooling{};
    available.connected = cooling.connected = true;
    available.swapReady = cooling.swapCooling = true;
    env.combatKnown = true;
    updateSwapSlot(available, 900);
    updateSwapSlot(cooling, 1000);
    assert(env.swapTime == 380);
    env.inCombat = true;
    updateSwapSlot(cooling, 1100);
    assert(env.swapTime == 380);
    updateSwapSlot(available, 1200);
    updateSwapSlot({}, 1250);
    updateSwapSlot(cooling, 1300);
    assert(env.swapTime == 380);
    session.pulse(0, 3, 1350, 900);
    updateSwapSlot(available, 1400);
    updateSwapSlot(cooling, 1450);
    assert(env.swapTime == 1450 && !session.step && env.weapons == 2);
    session.pulse(0, 3, 1460, 900);
    updateWeapon(4, 1470);
    updateWeapon(4, 1550);
    updateSwapSlot(cooling, 2400);
    assert(env.swapTime == 1450 && session.step && env.weapons == 4);
    clearLive();
    env = {};
    puts("PASS: same-type cooldown edge, initial cooldown, disconnect, out of combat and duplicate "
         "suppression");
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
    assert(session.finalAt==1100 && pointerArt::completionPhase(1100, session.finalAt)==0);
    cfg.cursor.confirm=0;
    assert(pointerArt::completionPhase(1100, session.finalAt)<0);
    cfg.cursor.confirm=1;
    observeFrame({}, 1200, 3, 1200, 5728);
    assert(!session.flash);
    observeFrame({}, 1250, 3, 1250, 51645);
    assert(session.flash == 1250);
    assert(session.finalAt==1100);
    clearLive();
    assert(!session.finalAt);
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
    env.rt = nullptr;
    ui.mountIndex = 10;
    env.refresh(11);
    assert(env.hidden);
    cfg.fx.hideMount = 0;
    env.refresh(11);
    assert(!env.hidden);
    cfg.fx.hideMount = 1;
    ui.mountIndex = 0;
    env.refresh(11);
    assert(!env.hidden);
    env.rt = &rt;
    rt.MountIndex = 1;
    env.refresh(11);
    assert(!env.hidden);
    rt.MountIndex = 0;
    puts("PASS: MumbleLink mount, dismount, disabled hiding, and precedence over RTAPI");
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
    unsigned alpha = 0;
    bool colored = false;
    auto idleFrame = [&]() {
        ImGui::NewFrame();
        render();
        colored = false;
        alpha = 0;
        for (auto &v : GetBackgroundDrawList()->VtxBuffer) {
            auto c = v.col;
            alpha = max(alpha, unsigned(c >> IM_COL32_A_SHIFT));
            if ((c & IM_COL32_A_MASK) && ((c & 255) != ((c >> 8) & 255) || (c & 255) != ((c >> 16) & 255)))
                colored = true;
        }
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
    ui.mountIndex = 1;
    assert(!idleFrame());
    ui.mountIndex = 0;
    ui.ui = 1;
    assert(!idleFrame());
    ui.ui = 0;
    cfg.enabled = false;
    assert(!idleFrame());
    cfg.enabled = true;
    cfg.fx.keepCombat = 0;
    cfg.fx.range = 0;
    assert(idleFrame() && !colored);
    auto &signal = linkState.sample;
    signal.connected = signal.ready = true;
    signal.visible = 1;
    assert(idleFrame() && !colored && alpha == 153);
    cfg.ready.enabled = 1;
    signal.target = true;
    assert(idleFrame() && colored && alpha == 115);
    cfg.fx.keepPeace = 0;
    assert(idleFrame() && colored && alpha == 115);
    cfg.ready.enabled = 0;
    assert(!idleFrame());
    cfg.fx.keepPeace = 1;
    assert(idleFrame() && !colored && alpha == 153);
    cfg.ready.enabled = 1;
    cfg.ready.opacity = 20;
    assert(idleFrame() && colored && alpha == 51);
    cfg.ready.opacity = 45;
    signal.range = true;
    signal.ready = false;
    assert(idleFrame() && !colored && alpha == 153);
    signal.range = false;
    signal.ready = true;
    assert(idleFrame() && colored && alpha == 115);
    feed.stage = 0;
    feed.when = GetTickCount64();
    assert(idleFrame() && colored && alpha == 255);
    signal.target = false;
    assert(idleFrame() && !colored && alpha == 153);
    clearLive();
    signal = {};
    session.flash = session.fracture = env.swapTime = GetTickCount64();
    feed.stage = 2;
    feed.when = GetTickCount64();
    assert(idleFrame() && !colored);
    clearLive();
    env.swapTime = 0;
    cfg.fx.keepCombat = 1;
    rt.CharacterState = CS_IsInCombat;
    assert(idleFrame() && colored);
    rt.CharacterState = 0;
    assert(idleFrame() && !colored);
    cfg.fx.keepCombat = 0;
    puts("PASS: living target and range, dim idle, attack, swap, confirmation and combat "
         "transition");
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
    for (int c : {73, 81, 122, 123, 124})
        list->AddRect({6, 6}, {10, 10}, IM_COL32(37, 181, c, 10));
    auto valid = linkpack::read(*list);
    for(unsigned id=1;id<=9;++id){
        int before=list->VtxBuffer.Size;
        pointerArt::ring(list,{80,80},64,id,0);
        auto rgb=pointerArt::accent[id];
        auto expected=IM_COL32(rgb>>16,(rgb>>8)&255,rgb&255,255);
        bool found=false;
        for(int i=before;i<list->VtxBuffer.Size;i++)found|=list->VtxBuffer[i].col==expected;
        assert(found);
    }
    puts("PASS: profession-colored ring vertices on all nine cursor designs");
    float lastRadius = 0.f;
    for (int percent : {50, 100, 200}) {
        cfg.cursorPulsePercent = percent;
        int first = list->VtxBuffer.Size;
        pointerArt::ring(list, {80,80}, 64, 1, 0);
        float extent = 0.f;
        for (int i = first; i < list->VtxBuffer.Size; ++i)
            extent = max(extent, list->VtxBuffer[i].pos.x - (80.f + .44f * 64));
        assert(extent > lastRadius + 12.f);
        lastRadius = extent;
    }
    cfg.cursorPulsePercent = 100;
    puts("PASS: independent cursor finish pulse sizing at 50, 100 and 200 percent");
    assert(valid.eligible() && valid.swapReady && !valid.swapCooling);
    auto absent = valid;
    absent.target = false;
    assert(!absent.eligible());
    absent.range = true;
    assert(!absent.eligible());
    absent = valid;
    absent.ready = false;
    assert(!absent.eligible());
    absent = valid;
    absent.visible = 0;
    assert(!absent.eligible());
    absent = valid;
    absent.connected = false;
    assert(!absent.eligible());
    for (int c : {73, 120, 121, 150, 113, 125})
        list->AddRect({6, 6}, {10, 10}, IM_COL32(37, 181, c, 10));
    auto sample = linkpack::read(*list);
    assert(sample.swapCooling && !sample.eligible() && sample.connected && sample.pending == 4 &&
           sample.quick && sample.range && sample.weapons == (1u << 20));
    linkState.sample = sample;
    for (int i = 0; i < 3; i++)
        paint(list, {66, 66}, i, 0, 3, 70, 1300, false);
    ImGui::Begin("Studio");
    for (auto title : {"Combat feedback", "Crystal target ready", "Crystal visibility", "Crystal position", "Profession cursor", "Settings", "Crystal preview",
                       "Live tracking", "Attack animation", "Movement and effects"})
        ImGui::GetStateStorage()->SetInt(GetID(title), 1);
    options();
    ImGui::End();
    ImGui::Render();
    assert(ImGui::GetDrawData()->TotalVtxCount > 300);
    static INPUTBINDS_PROCESS action;
    static int icons = 0;
    static Texture_t tex{64, 64, nullptr};
    static bool loaded = false;
    host.InputBinds_RegisterWithString = [](const char *, INPUTBINDS_PROCESS fn, const char *key) {
        assert(!*key);
        action = fn;
    };
    host.InputBinds_Deregister = [](const char *) { action = nullptr; };
    host.Textures_GetOrCreateFromMemory = [](const char *, void *p, uint64_t n) -> Texture_t * {
        assert(n > 100 && ((unsigned char *)p)[0] == 137);
        return loaded ? &tex : nullptr;
    };
    host.QuickAccess_Add = [](const char *, const char *idle, const char *hover, const char *bind,
                              const char *) {
        assert(strcmp(idle, hover) && !strcmp(bind, toolbar::bindId) && action);
        ++icons;
    };
    host.QuickAccess_Remove = [](const char *) { --icons; };
    cfg.enabled = false;
    cfg.showIcon = 1;
    toolbar::start();
    assert(action);
    idleFrame();
    assert(icons == 0);
    loaded = true;
    idleFrame();
    idleFrame();
    assert(icons == 1);
    action(toolbar::bindId, false);
    action(toolbar::bindId, true);
    idleFrame();
    assert(toolbar::open && !cfg.enabled);
    action(toolbar::bindId, false);
    idleFrame();
    assert(!toolbar::open);
    cfg.showIcon = 0;
    cfg.enabled = true;
    idleFrame();
    assert(!icons && cfg.enabled);
    cfg.showIcon = 1;
    idleFrame();
    assert(icons == 1);
    toolbar::stop();
    assert(!icons && !action);
    puts("PASS: delayed texture, one shortcut, settings open/close, HUD independence and cleanup");
    ImGui::DestroyContext();
    puts("PASS: combat feedback, automatic Quickness and swaps, combat visibility, settings, undo, markers "
         "and repair");
}
