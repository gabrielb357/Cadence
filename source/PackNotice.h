#pragma once
// Compare the pack's functional groups, independent of Reffect's serialization,
// visual preferences, object order and the order of IDs within each group.
namespace packNotice {
constexpr char url[]="https://github.com/gabrielb357/Cadence/blob/main/Cadence%20Link.json";
bool open=false, copied=false;
ULONGLONG nextCheck=0;
using View=std::string_view;
void trim(View &v) {
    v.remove_prefix(std::min(v.size(),v.find_first_not_of(" \t\r\n")));
}
View take(View &v) {
    trim(v);
    if (v.empty()) return {};
    unsigned depth=0;
    bool quoted=false;
    for (size_t i=0;i<v.size();++i) {
        char c=v[i];
        if (quoted && c=='\\') { ++i; continue; }
        if (c=='"') quoted=!quoted;
        else if (!quoted) {
            if (c=='[' || c=='{') ++depth;
            else if (c==']'||c=='}') { if (!depth) break; --depth; }
            else if (!depth && (c==','||c==':'||c==' '||c=='\r'||c=='\n'||c=='\t')) {
                auto result=v.substr(0,i); v.remove_prefix(i); return result;
            }
        }
        if (!depth && !quoted && (c=='"'||c==']'||c=='}')) {
            auto result=v.substr(0,i+1); v.remove_prefix(i+1); return result;
        }
    }
    auto result=v; v={};
    return quoted || depth ? View{} : result;
}
bool consume(View &v,char c) {
    trim(v);
    if (v.empty() || v.front()!=c) return false;
    v.remove_prefix(1); return true;
}
View field(View obj,View key) {
    if (!consume(obj,'{')) return {};
    do {
        auto name=take(obj);
        if (!consume(obj,':')) return {};
        auto value=take(obj);
        if (name==key) return value;
    } while (consume(obj,','));
    return {};
}
using List=std::vector<View>;
List members(View v) {
    List list;
    if (v.size()<2 || v.front()!='[' || v.back()!=']') return {};
    v.remove_prefix(1); v.remove_suffix(1);
    do {
        auto item=take(v);
        if (item.empty()) return {};
        list.push_back(item);
    } while (consume(v,','));
    trim(v);
    return v.empty()?list:List{};
}
List ids(View item) {
    auto list=members(field(field(field(item,"\"trigger\""),"\"source\""),"\"ids\""));
    std::sort(list.begin(),list.end());
    return list;
}
bool current(View json) {
    if (json.starts_with("\xef\xbb\xbf")) json.remove_prefix(3);
    const auto actual=members(field(json,"\"elements\""));
    if (actual.empty()) return false;
    const auto expected=members(field(packData,"\"elements\""));
    if (expected.empty()) return false;
    for (auto group:expected) {
        auto key=field(group,"\"name\"");
        bool found=false;
        for (auto item:actual) {
            if (field(item,"\"name\"")!=key) continue;
            if (key.starts_with("\"Attack ") || key.starts_with("\"Range ")) {
                if (ids(item)!=ids(group)) continue;
            }
            found=true; break;
        }
        if (!found) return false;
    }
    return true;
}
bool needsUpdate() {
    if (folder.empty() || !folder.is_absolute()) return false;
    auto packs=folder.parent_path()/"reffect"/"packs";
    std::error_code ec;
    if (!fs::is_directory(packs,ec)) return false;
    // A player can rename the pack file or keep multiple copies.
    for (fs::directory_iterator it(packs,ec),end; !ec && it!=end; it.increment(ec)) {
        auto file=it->path();
        if (_wcsicmp(file.extension().c_str(),L".json")) continue;
        std::error_code err;
        auto n=it->file_size(err);
        if (err || n>2*1024*1024) continue;
        std::ifstream in(file,std::ios::binary);
        std::string data(size_t(n),'\0');
        if (in.read(data.data(),n) && data.find("Attack 10")!=std::string::npos && current(data))
            return false;
    }
    return !ec;
}
void check() {
    open=needsUpdate();
    copied=false;
    nextCheck=GetTickCount64()+5000;
}
void draw() {
    if (!open || !cfg.enabled || !usingLink()) return;
    if (GetTickCount64()>=nextCheck) {
        nextCheck=GetTickCount64()+5000;
        if (!needsUpdate()) { open=false; return; }
    }
    auto screen=GetIO().DisplaySize;
    SetNextWindowPos({screen.x*.5f,screen.y*.35f},ImGuiCond_Appearing,{.5f,.5f});
    if (Begin("Cadence  /  Reffect pack update",&open,ImGuiWindowFlags_AlwaysAutoResize |
              ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse)) {
        PushTextWrapPos(GetCursorPosX()+GetFontSize()*26);
        TextUnformatted("Download the latest Cadence Link.json from GitHub for complete auto-attack tracking.");
        Spacing();
        TextUnformatted("Back up the old file, replace it in addons\\reffect\\packs, then reload Reffect and enable Cadence Link.");
        PopTextWrapPos();
        Separator();
        if (Button("Open GitHub"))
            ShellExecuteA(nullptr,"open",url,nullptr,nullptr,SW_SHOWNORMAL);
        SameLine();
        if (Button(copied?"Link copied":"Copy GitHub link")) { SetClipboardText(url); copied=true; }
        SameLine();
        if (Button("Check again")) check();
        SameLine();
        if (Button("Close")) open=false;
    }
    End();
}
} // namespace packNotice
