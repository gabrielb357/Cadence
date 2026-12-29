#pragma once
struct SharedUI {
    uint32_t version, tick;
    float avatar[9];
    wchar_t name[256];
    float camera[9];
    wchar_t identity[256];
    uint32_t length;
    unsigned char addr[28];
    uint32_t map, type, shard, instance, build, ui;
    uint16_t compassWidth, compassHeight;
    float compassRotation, playerX, playerY, centerX, centerY, mapScale;
    uint32_t processId;
    uint8_t mountIndex;
};
static_assert(offsetof(SharedUI, ui) == 1156);
// GW2 reports 48 for the shard identity portion, including when the extended fields are populated.
static_assert(offsetof(SharedUI, mountIndex) == 1192);
struct Environment {
    unsigned profession = 0;
    bool inCombat = false, combatKnown = false;
    unsigned map = 0, weapons = 0, proposed = 0;
    bool hidden = false, swapArmed = false;
    ULONGLONG next = 0, weaponSince = 0, swapTime = 0;
    RealTimeData *rt = nullptr;
    SharedUI *mumble = nullptr;
    void refresh(ULONGLONG now) {
        if (now >= next) {
            next = now + 1000;
            auto data = api->DataLink_Get(DL_RTAPI);
            auto ui = api->DataLink_Get(DL_MUMBLE_LINK);
            rt = data != linkData ? static_cast<RealTimeData *>(data) : nullptr;
            mumble = ui != linkData ? static_cast<SharedUI *>(ui) : nullptr;
        }
        bool r = rt && rt->GameBuild, m = mumble && mumble->tick && mumble->length >= 48;
        map = r ? rt->MapID : m ? mumble->map : 0;
        profession = r ? rt->Profession : 0;
        combatKnown = r || m;
        inCombat = r ? bool(rt->CharacterState & CS_IsInCombat) : (m && (mumble->ui & 64u));
        hidden = (linkData && !linkData->IsGameplay) ||
                 (cfg.fx.hideMount && (m ? mumble->mountIndex != 0 : r && rt->MountIndex != 0)) ||
                 (cfg.fx.hideMenus && ((r && rt->GameState != GS_Gameplay) || (m && (mumble->ui & 1))));
    }
    bool keepVisible() const {
        if (hidden || !cfg.enabled)
            return false;
        if (!combatKnown)
            return cfg.fx.keepCombat && cfg.fx.keepPeace;
        return inCombat ? cfg.fx.keepCombat : cfg.fx.keepPeace;
    }
} env;
combat::Sequence session;
unsigned lastMap = 0;
int previousStage = -1;
ULONGLONG previousWhen = 0;

void clearLive() {
    feed = {feed.self};
    lastFinalHit = 0;
    lastFinalID = 0;
    previousWhen = 0;
    previousStage = -1;
    session.cancel(false, 0);
    session.finalAt = session.flash = session.fracture = 0;
}
void refreshLive(ULONGLONG now) {
    env.refresh(now);
    if (dirty && cfg.fx.autosave && !editing && now - touched > 600) {
        if (save())
            dirty = false;
        touched = now;
    }
    if (lastMap != env.map) {
        if (lastMap) {
            lock_guard lock(guardFeed);
            clearLive();
            env.weapons = env.proposed = 0;
            env.swapArmed = false;
            env.swapTime = 0;
        }
        lastMap = env.map;
    }
    if (env.hidden || mode != Live) {
        if (previousWhen) {
            lock_guard lock(guardFeed);
            clearLive();
        }
        return;
    }
    if (editing && !IsAnyItemActive())
        commit();
}
void signalSwap(ULONGLONG now) {
    // Type changes and the cooldown can arrive in separate frames.
    if (env.swapTime && now - env.swapTime < 500)
        return;
    lock_guard lock(guardFeed);
    bool interrupted = session.step != 0;
    clearLive();
    if (interrupted)
        session.fracture = now;
    env.swapTime = now;
}
void updateSwapSlot(const linkpack::Sample &s, ULONGLONG now) {
    bool active = env.combatKnown && env.inCombat && s.connected;
    bool edge = active && env.swapArmed && s.swapCooling && !s.swapReady;
    env.swapArmed = active && s.swapReady && !s.swapCooling;
    if (edge) {
        signalSwap(now);
        if (api && api->Log)
            api->Log(LOGL_INFO, "Cadence", "Weapon swap cooldown started in combat");
    }
}
void updateWeapon(unsigned mask, ULONGLONG now) {
    if (!mask) {
        env.proposed = 0;
        return;
    }
    if (mask != env.proposed) {
        env.proposed = mask;
        env.weaponSince = now;
    }
    if (mask == env.weapons || now - env.weaponSince < 70)
        return;
    if (env.weapons)
        signalSwap(now);
    env.weapons = mask;
}

void observeFrame(const Feed &snap, ULONGLONG now, int length, ULONGLONG hit, unsigned id) {
    session.tick(now, cfg.ttl);
    if (snap.stage >= 0 && now >= snap.when && now - snap.when <= cfg.ttl &&
        (previousWhen != snap.when || previousStage != snap.stage)) {
        previousWhen = snap.when;
        previousStage = snap.stage;
        if (length == 1 && (!cfg.custom || usingLink())) session.cancel(false, snap.when);
        else session.pulse(snap.stage, length, snap.when, cfg.ttl);
    }
    // Require a separate player strike of the mapped finisher, never just AA3.
    if (hit && ((cfg.custom && !usingLink()) || attackFor(id).length == session.chainLength) && (!(env.weapons & (1u << 20)) || env.profession != 1 || id == 51645)) {
        session.landed(hit);
    }
}
