Motion clipboardMotion{};
bool copied = false;
void toggle(const char *name, int &v) {
    bool value = v != 0;
    if (Checkbox(name, &value))
        v = value;
}
void studio() {
    if (Button("Undo")) {
        undoChange(false);
        clearLive();
        edit = stage = prior = 0;
    }
    SameLine();
    if (Button("Redo")) {
        undoChange(true);
        clearLive();
        edit = stage = prior = 0;
    }
    SameLine();
    if (Button(placement ? "Done positioning" : "Drag crystal")) {
        dragStarted = false;
        placement = !placement;
        if (placement) {
            auto c = cfg;
            cfg.follow = 0;
            cfg.enabled = true;
            remember(c, false);
            mode = Live;
        }
    }
    if (placement)
        TextWrapped("Drag the crystal, then release. Fixed positioning is active. Escape exits.");
    if (!message.empty())
        TextWrapped("%s", message.c_str());
    auto initial = cfg;
    if (CollapsingHeader("Combat feedback")) {
        toggle("Recoil on an incomplete sequence", cfg.fx.recoil);
        toggle("Green ring on final strike", cfg.fx.confirm);
        toggle("Dim near the display timeout", cfg.fx.expire);
        toggle("Mute colors when out of range", cfg.fx.range);
        TextWrapped("Pending can be queued. Recoil uses observed restarts and the display timeout. The green "
                    "ring requires a matching hit after a full sequence.");
        Text("Link: %s | Quickness: %s | Range: %s", linkState.sample.connected ? "online" : "offline",
             linkState.sample.quick ? "yes" : "no", linkState.sample.range ? "out" : "-");
    }
    if (CollapsingHeader("Visibility")) {
        toggle("Always show in combat", cfg.fx.keepCombat);
        toggle("Always show out of combat", cfg.fx.keepPeace);
        TextWrapped(
            "Keep a dim crystal between attacks. Enable both for continuous display during gameplay.");
        toggle("Hide on mounts", cfg.fx.hideMount);
        toggle("Hide on map and outside gameplay", cfg.fx.hideMenus);
    }
    if (CollapsingHeader("Settings")) {
        toggle("Autosave changes", cfg.fx.autosave);
        if (Button("Repair Cadence Link"))
            repair(false);
        TextWrapped("Repair saves a backup before replacing the companion pack. Reload Reffect afterwards.");
    }
    if (!same(initial, cfg))
        remember(initial, false);
    if (CollapsingHeader("Crystal preview")) {
        auto p = GetCursorScreenPos();
        float width = GetContentRegionAvail().x;
        float height = float(cfg.size * 2 + 24);
        Dummy({width, height});
        auto now = GetTickCount64();
        int n = usingLink() ? 3 : cfg.count;
        int interval = max(200, cfg.period);
        int number = int(now / interval % n);
        paint(GetWindowDrawList(), {p.x + width / 2, p.y + height / 2}, number, (number + n - 1) % n, n,
              float(now % interval), now, true);
    }
}
