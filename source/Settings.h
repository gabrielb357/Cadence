struct Extras {
    int autosave = 1, hideMount = 1, hideMenus = 1, keepCombat = 0, keepPeace = 0;
    int recoil = 1, expire = 1, range = 1, confirm = 1;
};
struct Setup041 : Preferences {
    Extras fx;
};
static_assert(sizeof(Setup041) == 316);
struct ReadyStyle {
    int enabled = 0, opacity = 45, size = 64, reserved = 0; // Retain the v0.4.5 color offset.
    float rgb[3] = {.325f, .808f, 1.f};
};
struct Setup046 : Setup041 {
    ReadyStyle ready;
};
static_assert(sizeof(Setup046) == 344);
struct Setup047 : Setup046 {
    int showIcon = 1;
};
static_assert(sizeof(Setup047)==348);
// Retired overlay and menu flags are reserved for binary compatibility with 0.5.0.
struct CursorPrefs {
    int display=0, profession=0, size=64, opacity=100, glow=35, outline=1, motion=100;
    int combat=1, attacks=1, confirm=1, oldMenus=1, offset=0, oldNative=1;
};
struct Setup050 : Setup047 { CursorPrefs cursor; };
static_assert(sizeof(Setup050)==400);
struct Setup056 : Setup050 { int cursorPulsePercent = 100; };
static_assert(sizeof(Setup056)==404);
struct Setup057 : Setup056 { int cursorCancel = 1; };
static_assert(sizeof(Setup057)==408);
struct Setup058 : Setup057 { int cameraCursor = 0; };
static_assert(sizeof(Setup058)==412);
struct Setup : Setup058 { int exclusiveCursor = 1; };
static_assert(sizeof(Setup)==416);
Setup cfg;
bool saved = false;
fs::path folder;
std::string message;
constexpr char packData[] =
#include "Pack.inc"
    ;
bool valid(const Setup &c) {
    if (c.exclusiveCursor != 0 && c.exclusiveCursor != 1) return false;
    if (c.cameraCursor != 0 && c.cameraCursor != 1)
        return false;
    if (c.cursorCancel != 0 && c.cursorCancel != 1)
        return false;
    if (c.cursorPulsePercent < 50 || c.cursorPulsePercent > 200)
        return false;
    for (auto b : {&c.enabled, &c.number, &c.wave, &c.custom, &c.hits})
        if (*(const unsigned char *)b > 1)
            return false;
    if (c.count < 1 || c.count > 5 || c.period < 200 || c.period > 1400 || c.size < 24 || c.size > 180 ||
        c.ttl < 250 || c.ttl > 4000 || c.recover < 100 || c.waveMs < 100)
        return false;
    for (int k : {c.x, c.y, c.breath, c.hover, c.trail, c.tilt, c.burst, c.waveMs, c.recoil, c.recover})
        if (k < -5000 || k > 5000)
            return false;
    if (c.trail < 0 || c.trail > 40 || c.recoil < 0 || c.recoil > 90 || c.burst < 0 || c.burst > 100)
        return false;
    for (auto &m : c.m) {
        for (float v : m.rgb)
            if (!(v >= 0 && v <= 1))
                return false;
        for (int k : {m.scale, m.morph, m.smooth, m.fade, m.pulse, m.duration})
            if (k < 0 || k > 500)
                return false;
        if (m.scale < 50 || m.scale > 150 || m.duration < 50 || m.smooth > 100 || m.pulse > 40)
            return false;
    }
    if (c.follow < 0 || c.follow > 1 || c.autoHits < 0 || c.autoHits > 2 || c.dx < -500 || c.dx > 500 ||
        c.dy < -500 || c.dy > 500)
        return false;
    if (c.showIcon < 0 || c.showIcon > 1)
        return false;
    auto &p=c.cursor;
    if(p.display<0 || p.display>2 || p.profession<0 || p.profession>9 ||
       p.size<32 || p.size>144 || p.opacity<15 || p.opacity>100 ||
       p.glow<0 || p.glow>100 || p.outline<0 || p.outline>4 ||
       p.motion<0 || p.motion>200 || p.offset<0 || p.offset>96) return false;
    for(int k : {p.combat,p.attacks,p.confirm,p.oldMenus,p.oldNative}) if(k<0 || k>1) return false;
    auto &r = c.ready;
    if (r.enabled < 0 || r.enabled > 1 || r.opacity < 1 || r.opacity > 100 || r.size < 24 || r.size > 180)
        return false;
    for (float channel : r.rgb)
        if (!(channel >= 0 && channel <= 1))
            return false;
    auto &x = c.fx;

    for (int v : {x.autosave, x.hideMount, x.hideMenus, x.keepCombat, x.keepPeace, x.recoil, x.expire,
                  x.range, x.confirm})
        if (v < 0 || v > 1)
            return false;
    return true;
}
bool readSetup(const fs::path &file, Setup &out, size_t bytes = sizeof(Setup)) {
    Setup val{};
    std::ifstream in(file, std::ios::binary);
    if (!in.read((char *)&val, bytes) || in.peek() != EOF || !valid(val))
        return false;
    out = val;
    return true;
}
bool atomicWrite(const fs::path &file, const void *ptr, size_t count) {
    auto tmp = file;
    tmp += ".pending";
    std::ofstream out(tmp, std::ios::binary);
    out.write((const char *)ptr, count);
    out.close();
    return out && MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
bool save() {
    if (path.empty())
        return false;
    saved = valid(cfg) && atomicWrite(path, &cfg, sizeof cfg);
    if (!saved)
        message = "Save failed. Check the settings or directory.";
    return saved;
}
// Migrate the old default without interpreting the retired flags as visibility.
bool read040(const fs::path &file, Setup &out) {
    struct Legacy : Preferences {
        int autosave, mount, menus, retired[3], recoil, expire, range, confirm;
    };
    static_assert(sizeof(Legacy) == 320);
    Legacy old{};
    ifstream input(file, ios::binary);
    if (!input.read((char *)&old, sizeof old) || input.peek() != EOF)
        return false;
    Setup next{};
    memcpy(static_cast<Preferences *>(&next), static_cast<const Preferences *>(&old), sizeof(Preferences));
    next.fx = {old.autosave, old.mount, old.menus, 0, 0, old.recoil, old.expire, old.range, old.confirm};
    if (!valid(next))
        return false;
    out = next;
    return true;
}
void restoreDefault() {
    if (readSetup(path, cfg) || readSetup(folder / "settings-058.bin", cfg, sizeof(Setup058)) ||
         readSetup(folder / "settings-057.bin", cfg, sizeof(Setup057)) ||
        readSetup(folder / "settings-056.bin", cfg, sizeof(Setup056)) ||
        readSetup(folder / "settings-050.bin", cfg, sizeof(Setup050)) ||
        readSetup(folder / "settings-047.bin", cfg, sizeof(Setup047)) || readSetup(folder / "settings-045.bin", cfg, sizeof(Setup046)))
        return;
    if (!readSetup(folder / "settings-041.bin", cfg, sizeof(Setup041)) &&
        !read040(folder / "default-040.bin", cfg) &&
        !readSetup(folder / "settings-031.bin", cfg, sizeof(Preferences)) &&
        !readSetup(folder / "settings-03.bin", cfg, sizeof(Config))) {
        cfg = Setup{};
        if (folder.is_absolute())
            cfg.autoHits = 2;
    }
    cfg.ready.enabled = cfg.fx.keepPeace;
    cfg.ready.size = clamp((cfg.size * cfg.m[0].scale + 50) / 100, 24, 180);
    copy_n(cfg.m[0].rgb, 3, cfg.ready.rgb);
}
// Upgrade only matching stock lists from 0.5.8/9. Preserve Reffect options,
// formatting, position and any unrelated elements. The caller backs up first.
bool upgradeChains(std::string &json) {
    static const std::string old[] = {
        "[5541,5621,5726,5992,9105,9109,9122,9137,9159,9205,10170,10289,10315,10692,10698,10702,12410,12422,12432,12471,12474,12553,13004,13009,13119,14356,14358,14364,14369,14376,14437,14485,27066,29057,29180,29442,29705,30501,30614,39964,41052,42745,43476,43616,44260,44588,44681,44791,45047,45426,62865,62913,62966,63066,63118,63186,70514,71933,71986,72024,72088,72922,72944,73012,73154]",
        "[5727,5993,9106,9110,9138,9160,10171,10290,10316,10693,10699,10703,12472,12487,12555,13087,13088,13120,14365,14370,14373,14377,14384,14438,14486,21646,26730,29256,29331,29458,29785,30135,30799,40301,40326,40560,41800,42475,43080,44602,44840,45259,45581,45756,45983,50399,51660,62688,62694,62772,63077,63182,63222,69906,71850,71930,72001,72044,73040,73066,73109,73112]",
        "[5728,5746,5994,9108,9139,9161,9227,10172,10291,10317,10552,10617,10704,12421,12423,12433,12473,12488,12556,13108,13116,13121,14363,14371,14374,14378,14385,14439,14487,26666,28964,29002,29867,30278,30434,30489,40229,40275,41164,41684,43199,43657,43826,44278,45216,45890,45979,46024,50392,51645,62752,62862,62918,63134,63174,63337,70771,71885,71942,72049,72051,73001,73047,73087,73095]"
    };
    const std::string current(packData);
    std::string compact;
    std::vector<size_t> offsets;
    for (size_t i=0; i<json.size(); ++i) {
        if (std::string_view(" \r\n\t").find(json[i]) != std::string_view::npos) continue;
        offsets.push_back(i);
        compact += json[i];
    }
    if (compact.find("\"name\":\"CadenceLink\"")==std::string::npos) return false;
    struct Patch { size_t pos, len; std::string value; };
    std::vector<Patch> patches;
    for (auto kind : {"Attack", "Range"}) {
        auto name = std::string("\"name\":\"")+kind;
        for (int i=1; i<=10; ++i) {
            auto tag = name+std::to_string(i)+"\"";
            auto pos = compact.find(tag);
            if (i>3) {
                if (pos!=std::string::npos) return false;
                continue;
            }
            if (pos==std::string::npos || compact.find(tag,pos+1)!=std::string::npos) return false;
            auto from = compact.find("\"ids\":[",compact.find("\"trigger\":",pos));
            if (from==std::string::npos || from>compact.find("\"name\":",pos+1)) return false;
            from+=6;
            auto end=compact.find(']',from);
            if (end==std::string::npos) return false;
            auto list=compact.substr(from,end-from+1);
            if (i==3 && list.find(",72920,")!=std::string::npos) list.erase(list.find(",72920,"),6);
            if (list!=old[i-1]) return false;
            auto element=current.find(name+" "+std::to_string(i)+"\"");
            auto start=current.find("\"ids\":[",current.find("\"trigger\":",element));
            if (start==std::string::npos) return false;
            start+=6;
            if (current[start+1]==']') return false;
            patches.push_back({offsets[from],offsets[end]-offsets[from]+1,
                               current.substr(start,current.find(']',start)-start+1)});
        }
    }
    auto elements=compact.find("\"elements\":[");
    if (elements==std::string::npos) return false;
    auto insertAt=offsets[elements+11]+1;
    auto marker=[](const std::string &n){return "{\"name\":\""+n+"\"";};
    for (auto pair : {std::pair{"Attack 4","Quickness"},std::pair{"Range 4","Living target"}}) {
        auto first=current.find(marker(pair.first)), end=current.find(marker(pair.second));
        if (first>=end || end==std::string::npos || current[end-1]!=',') return false;
        patches.push_back({insertAt,0,current.substr(first,end-first)});
    }
    std::sort(patches.begin(),patches.end(),[](auto &a,auto &b){return a.pos>b.pos;});
    for (auto &p:patches) json.replace(p.pos,p.len,p.value);
    return true;
}
void repair(bool missingOnly) {
    if (folder.empty() || !folder.is_absolute())
        return;
    auto target = folder.parent_path() / "reffect" / "packs" / "Cadence Link.json";
    std::error_code ec;
    if (!fs::is_directory(target.parent_path(), ec)) {
        if (!missingOnly)
            message = "Install Reffect first.";
        return;
    }
    std::string upgrade;
    if (fs::exists(target, ec)) {
        if (missingOnly) {
            auto bytes=fs::file_size(target,ec);
            if (ec || bytes>512*1024) return;
            std::ifstream in(target, std::ios::binary);
            upgrade.resize(size_t(bytes));
            if (!in.read(upgrade.data(),bytes) || !upgradeChains(upgrade)) return;
        }
        // Multiple repairs can share a Windows timer tick. Never overwrite an earlier backup.
        static std::atomic<unsigned> sequence{0};
        auto backup = folder / ("Link-before-repair-" + std::to_string(GetTickCount64()) + "-" +
                                std::to_string(sequence++) + ".json.bak");
        if (!fs::copy_file(target, backup, ec)) {
            message = "Cannot back up the pack. No change made.";
            return;
        }
    }
    if (!upgrade.empty()) {
        message = atomicWrite(target,upgrade.data(),upgrade.size())
                    ? "Chain tracking updated. Reload Reffect if it was already running."
                    : "Could not update Cadence Link.";
        return;
    }
    message = atomicWrite(target, packData, sizeof(packData) - 1)
                  ? "Pack installed. Reload Reffect to activate it."
                  : "Could not write Cadence Link.";
}
std::vector<Setup> past, future;
Setup original;
bool editing = false, dirty = false;
ULONGLONG touched = 0;
bool same(const Setup &a, const Setup &b) { return memcmp(&a, &b, sizeof a) == 0; }
void markDirty() {
    dirty = true;
    saved = false;
    touched = GetTickCount64();
}
void commit() {
    if (!editing)
        return;
    if (!same(original, cfg)) {
        if (past.size() >= 40)
            past.erase(past.begin());
        past.push_back(original);
        future.clear();
    }
    editing = false;
}
void remember(const Setup &before, bool held) {
    if (!same(before, cfg)) {
        if (!editing) {
            original = before;
            editing = true;
        }
        markDirty();
    }
    if (!held)
        commit();
}
void undoChange(bool redo) {
    commit();
    auto &from = redo ? future : past;
    auto &to = redo ? past : future;
    if (from.empty())
        return;
    to.push_back(cfg);
    cfg = from.back();
    from.pop_back();
    markDirty();
}
