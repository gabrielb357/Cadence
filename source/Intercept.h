#pragma once
// Only handle requests for the foreground GW2 client on its owning thread.
// Keep animation handles out of the window class. Windows can retain that
// value beyond both cache eviction and addon unload.
namespace intercept {
using SetFn = decltype(&::SetCursor);
using ClassFn = decltype(&::SetClassLongPtrW);
SetFn nextCursor = nullptr;
ClassFn nextA = nullptr, nextW = nullptr;
atomic<bool> live{false};
atomic<unsigned> calls{0};
atomic<DWORD> owner{0};
atomic<unsigned> replacements{0};
bool attempted = false;
thread_local bool internal = false;
struct Bypass {
    bool saved = internal;
    Bypass() { internal = true; }
    ~Bypass() { internal = saved; }
};
struct Call {
    Call() { ++calls; }
    ~Call() { --calls; }
};
bool held = false;
ULONG_PTR savedClass = 0;
void releaseClass() {
    if (!held) return;
    Bypass bypass;
    if (window && IsWindow(window) && !GetClassLongPtrW(window,GCLP_HCURSOR))
        SetClassLongPtrW(window,GCLP_HCURSOR,LONG_PTR(savedClass));
    held = false;
    savedClass = 0;
}
void holdClass() {
    if (!live || !exclusive || !wanted || !applied) {
        releaseClass();
        return;
    }
    if (held) return;
    Bypass bypass;
    SetLastError(0);
    auto previous = SetClassLongPtrW(window,GCLP_HCURSOR,0);
    if (previous || !GetLastError()) {
        savedClass = previous;
        held = true;
    }
}
bool candidate() {
    return !internal && live && exclusive && GetCurrentThreadId()==owner.load();
}
bool inGame() {
    CURSORINFO ci{sizeof(ci)};
    RECT rect{};
    if (!window || GetForegroundWindow()!=window || !GetCursorInfo(&ci) ||
        !(ci.flags & CURSOR_SHOWING) || WindowFromPoint(ci.ptScreenPos)!=window)
        return false;
    POINT pt=ci.ptScreenPos;
    return ScreenToClient(window,&pt) && GetClientRect(window,&rect) && PtInRect(&rect,pt);
}
bool ours(HCURSOR h) {
    for (const auto &slot : cache)
        if (slot.handle && slot.handle==h) return true;
    return false;
}
// Called under guard. Use the requested shape to select the context before
// Windows sees the change, including the first visible request after a drag.
HCURSOR replacement(HCURSOR h, ULONGLONG now) {
    if (!h || !exclusive || now>deadline || lastTile<0 || ours(h)) return h;
    auto kind=context::observe(h);
    detected=kind;
    if (kind==Kind::Other) {
        desired=kind;
        original=applied=wanted=nullptr;
        releaseClass();
        return h;
    }
    if (desired!=kind || !wanted) {
        desired=kind;
        selectFrame(lastTile,lastSize,now,GetCursor(),lastAccent);
    }
    if (!wanted) return h;
    original=h;
    applied=wanted;
    holdClass();
    ++replacements;
    return wanted;
}
HCURSOR WINAPI cursor(HCURSOR h) {
    Call call;
    if (!h || !candidate()) return nextCursor(h);
    Bypass bypass;
    if (!inGame()) return nextCursor(h);
    lock_guard lk(guard);
    if (!live || !deadline) return nextCursor(h);
    if (GetTickCount64()>deadline) { releaseClass(); return nextCursor(h); }
    return nextCursor(replacement(h,GetTickCount64()));
}
ULONG_PTR change(ClassFn fn, HWND h, int index, LONG_PTR value) {
    if (index!=GCLP_HCURSOR || !candidate() || h!=window) return fn(h,index,value);
    Bypass bypass;
    bool inside=inGame();
    lock_guard lk(guard);
    if (!held || !live) return fn(h,index,value);
    auto before=savedClass;
    // Do not let a caller save a transient Cadence frame in the class.
    if (value && ours((HCURSOR)value)) {
        SetLastError(0);
        return before;
    }
    if (GetTickCount64()>deadline || !inside ||
        (value && context::observe((HCURSOR)value)==Kind::Other)) {
        releaseClass();
        return fn(h,index,value);
    }
    // The class stays null. Remember exactly what the game last requested.
    savedClass=ULONG_PTR(value);
    SetLastError(0);
    return before;
}
ULONG_PTR WINAPI classA(HWND h,int i,LONG_PTR v) { Call call; return change(nextA,h,i,v); }
ULONG_PTR WINAPI classW(HWND h,int i,LONG_PTR v) { Call call; return change(nextW,h,i,v); }
struct Hook {
    const char *name;
    LPVOID handler;
    LPVOID *next;
    LPVOID target=nullptr;
    bool owned=false, enabled=false;
};
Hook hooks[]={
    {"SetCursor",(LPVOID)cursor,(LPVOID*)&nextCursor},
    {"SetClassLongPtrA",(LPVOID)classA,(LPVOID*)&nextA},
    {"SetClassLongPtrW",(LPVOID)classW,(LPVOID*)&nextW}
};
void removeHooks() {
    live=false;
    for(auto &hook:hooks)
        if (hook.enabled) {
            api->MinHook_Disable(hook.target);
            hook.enabled=false;
        }
    while(calls.load()) Sleep(1);
    for(auto &hook:hooks)
        if (hook.owned) {
            api->MinHook_Remove(hook.target);
            hook.owned=false;
        }
    owner=0;
}
void install() {
    if (attempted || !registered || !exclusive) return;
    attempted=true;
    if (!api || !api->MinHook_Create || !api->MinHook_Enable ||
        !api->MinHook_Disable || !api->MinHook_Remove) return;
    owner=GetWindowThreadProcessId(window,nullptr);
    auto module=GetModuleHandleW(L"user32.dll");
    if (!module || !owner) return;
    for(auto &hook:hooks) {
        hook.target=(LPVOID)GetProcAddress(module,hook.name);
        if (!hook.target || api->MinHook_Create(hook.target,hook.handler,hook.next)!=MH_OK) {
            removeHooks();
            return;
        }
        hook.owned=true;
    }
    for(auto &hook:hooks) {
        if (api->MinHook_Enable(hook.target)!=MH_OK) {
            removeHooks();
            return;
        }
        hook.enabled=true;
    }
    live=true;
}
} // namespace intercept
