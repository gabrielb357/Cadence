#pragma once
void options();
namespace toolbar {
#include "Icons.inc"
constexpr char shortcut[] = "QA_CADENCE", bindId[] = "Cadence: Toggle settings";
constexpr char icon[] = "CADENCE_CRYSTAL_047", hover[] = "CADENCE_CRYSTAL_HOVER_047";
constexpr char window[] = "Cadence settings###CadenceOptions";
bool open = false, registered = false, added = false, escape = false;
std::atomic<unsigned> clicks{0};
void toggleSettings(const char *, bool released) {
    if (!released)
        clicks.fetch_add(1);
}
void start() {
    open = false;
    clicks = 0;
    if (!api->InputBinds_RegisterWithString || !api->InputBinds_Deregister ||
        !api->Textures_GetOrCreateFromMemory || !api->QuickAccess_Add || !api->QuickAccess_Remove)
        return;
    api->InputBinds_RegisterWithString(bindId, toggleSettings, "");
    registered = true;
    if (api->GUI_RegisterCloseOnEscape && api->GUI_DeregisterCloseOnEscape) {
        api->GUI_RegisterCloseOnEscape(window, &open);
        escape = true;
    }
}
void sync() {
    if (!registered || added == bool(cfg.showIcon))
        return;
    if (!cfg.showIcon) {
        api->QuickAccess_Remove(shortcut);
        added = false;
        return;
    }
    auto normalTexture = api->Textures_GetOrCreateFromMemory(icon, normal, sizeof normal);
    auto highlightTexture = api->Textures_GetOrCreateFromMemory(hover, highlight, sizeof highlight);
    if (!normalTexture || !highlightTexture)
        return;
    api->QuickAccess_Add(shortcut, icon, hover, bindId, "Cadence settings");
    added = true;
}
void draw() {
    sync();
    if (clicks.exchange(0) & 1)
        open = !open;
    if (!open)
        return;
    auto screen = GetIO().DisplaySize;
    SetNextWindowSize({min(540.f, screen.x * .9f), min(640.f, screen.y * .8f)}, ImGuiCond_FirstUseEver);
    if (Begin(window, &open, ImGuiWindowFlags_NoCollapse)) {
        PushItemWidth(GetContentRegionAvail().x * .47f);
        options();
        PopItemWidth();
    }
    End();
}
void stop() {
    if (added)
        api->QuickAccess_Remove(shortcut);
    if (escape)
        api->GUI_DeregisterCloseOnEscape(window);
    if (registered)
        api->InputBinds_Deregister(bindId);
    added = registered = escape = open = false;
    clicks = 0;
}
} // namespace toolbar
