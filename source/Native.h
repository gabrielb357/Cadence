#pragma once
// All SetCursor calls run on the game window thread. No system cursor settings,
// ShowCursor calls, synthetic input or changes to the window class.
#include "Context.h"
#include "ContextArt.h"
namespace native {
using context::Kind;
Kind desired = Kind::Pointer;
atomic<Kind> detected{Kind::Pointer};
struct Entry {
    int key = -1;
    HCURSOR handle = nullptr;
    ULONGLONG age = 0;
};
Entry cache[96]{};
mutex guard;
HWND window = nullptr;
UINT refresh = 0;
HCURSOR wanted = nullptr, applied = nullptr, original = nullptr;
ULONGLONG deadline = 0;
bool registered = false;
atomic<bool> failed{false};
bool movePending = false;
ULONGLONG movePosted = 0;
atomic<unsigned> moves{0}, repairs{0};
// Window thread writes client coordinates before GW2 can recenter the pointer.
// Read under guard on the render thread. Never move or unhide the OS cursor.
struct CameraDrag {
    UINT buttons = 0;
    POINT origin{};
    void event(UINT msg, LPARAM l) {
        switch (msg) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
            if (!buttons)
                origin = {short(LOWORD(l)), short(HIWORD(l))};
            buttons |= (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) ? MK_LBUTTON : MK_RBUTTON;
            break;
        case WM_LBUTTONUP: buttons &= ~MK_LBUTTON; break;
        case WM_RBUTTONUP: buttons &= ~MK_RBUTTON; break;
        case WM_CAPTURECHANGED: case WM_CANCELMODE: case WM_KILLFOCUS:
        case WM_DESTROY: case WM_ACTIVATEAPP: buttons = 0; break;
        }
    }
    bool position(POINT &tip) const {
        if (!buttons) return false;
        tip = origin;
        return true;
    }
} camera;
bool cameraPosition(POINT &tip) {
    lock_guard lk(guard);
    return camera.position(tip);
}

HCURSOR create(int tile, int size) {
    if (tile < 0 || tile >= 864 || size < 32 || size > 144)
        return nullptr;
    auto module = reinterpret_cast<HMODULE>(&__ImageBase);
    auto res = FindResourceW(module, MAKEINTRESOURCEW(502), MAKEINTRESOURCEW(10));
    if (!res)
        return nullptr;
    auto data = (BYTE *)LockResource(LoadResource(module, res));
    auto bytes = SizeofResource(module, res);
    if (!data || bytes < 865 * 4)
        return nullptr;
    DWORD a, b;
    memcpy(&a, data + 4 * tile, 4);
    memcpy(&b, data + 4 * (tile + 1), 4);
    if (a < 865 * 4 || b > bytes || b <= a || b - a < 32)
        return nullptr;
    int px = (size * 88 + 35) / 70;
    return (HCURSOR)CreateIconFromResourceEx(data + a, b - a, FALSE, 0x30000, px, px, LR_DEFAULTCOLOR);
}
// Called only on the window thread under guard. Never override a cursor
// already restored by GW2 or a hidden/null cursor during camera capture.
void restore() {
    if (applied && GetCursor() == applied) {
        SetCursor(original);
        if (GetCursor() == applied)
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
    }
    original = applied = nullptr;
}
// Keep context switches on the same window message even when rendering at low FPS.
int lastTile = -1, lastSize = 0;
unsigned lastAccent = 0;
bool selectFrame(int tile, int size, ULONGLONG now, HCURSOR current, unsigned accent) {
    auto key = (int(desired) * 864 + tile) * 256 + size;
    Entry *slot = nullptr;
    for (auto &entry : cache) {
        if (entry.key == key) {
            slot = &entry;
            break;
        }
        if (entry.handle &&
            (entry.handle == applied || entry.handle == wanted || entry.handle == current))
            continue;
        if (!slot || entry.age < slot->age)
            slot = &entry;
    }
    if (!slot)
        return false;
    if (slot->key != key) {
        auto handle = create(tile, size);
        if (handle && desired != Kind::Pointer) {
            auto replacement = context::decorate(handle, desired, accent, tile % 16);
            DestroyCursor(handle);
            handle = replacement;
        }
        if (slot->handle)
            DestroyCursor(slot->handle);
        *slot = {handle ? key : -1, handle, now};
    }
    slot->age = now;
    failed = !slot->handle;
    bool post = (!slot->handle && applied) || (current && (wanted != slot->handle || current != slot->handle));
    wanted = slot->handle;
    return post;
}
bool apply() {
    auto current = GetCursor();
    if (!wanted || !current)
        return false;
    if (current != applied) {
        for (auto &entry : cache)
            if (entry.handle == current)
                return false;
        original = current;
        detected = context::observe(current);
        if (detected != desired) {
            applied = nullptr;
            desired = detected.load();
            if (desired == Kind::Other || lastTile < 0) {
                wanted = nullptr;
                return false;
            }
            selectFrame(lastTile, lastSize, GetTickCount64(), current, lastAccent);
            if (!wanted)
                return false;
        }
    }
    if (current != wanted)
        SetCursor(wanted);
    if (GetCursor() != wanted)
        return false;
    applied = wanted;
    return true;
}
// Called with guard held. Nexus dispatches before GW2, which can choose its
// own pointer during WM_MOUSEMOVE. Recheck after the game handles the event.
// Never consume mouse input or queue more than one outstanding move check.
void moved(HWND h, ULONGLONG now) {
    if (!wanted || now > deadline)
        return;
    ++moves;
    if (movePending && now - movePosted < 100)
        return;
    movePending = PostMessageW(h, refresh, 1, 0) != FALSE;
    movePosted = now;
}
bool recheck(bool movement) {
    bool reset = movement && GetCursor() != wanted;
    bool ok = apply();
    if (ok && reset)
        ++repairs;
    return ok;
}
UINT callback(HWND h, UINT msg, WPARAM w, LPARAM l) {
    // GW2 owns visibility. Keep the chosen shape through both camera buttons.
    if (msg == WM_MOUSEMOVE || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP || msg == WM_LBUTTONDOWN ||
        msg == WM_LBUTTONUP || msg == WM_CAPTURECHANGED || msg == WM_CANCELMODE ||
        msg == WM_LBUTTONDBLCLK || msg == WM_RBUTTONDBLCLK) {
        lock_guard lk(guard);
        if (h == window) {
            if (msg != WM_MOUSEMOVE)
                camera.event(msg, l);
            moved(h, GetTickCount64());
        }
        return msg;
    }
    if (msg != refresh && msg != WM_SETCURSOR && msg != WM_KILLFOCUS && msg != WM_MOUSELEAVE &&
        msg != WM_DESTROY && msg != WM_ACTIVATEAPP)
        return msg;
    lock_guard lk(guard);
    if (h != window)
        return msg;
    if (msg == WM_ACTIVATEAPP && w)
        return msg;
    camera.event(msg, l);
    bool update = msg == refresh;
    bool movement = update && w == 1;
    if (movement)
        movePending = false;
    if (!update && (msg != WM_SETCURSOR || LOWORD(l) != HTCLIENT || (HWND)w != h)) {
        wanted = nullptr;
        restore();
        return msg;
    }
    POINT pt{};
    RECT rect{};
    if (!wanted || GetTickCount64() > deadline || GetForegroundWindow() != h || !GetCursorPos(&pt) ||
        !ScreenToClient(h, &pt) || !GetClientRect(h, &rect) || !PtInRect(&rect, pt)) {
        restore();
        return update ? 0 : msg;
    }
    CURSORINFO info{sizeof(CURSORINFO)};
    if (!GetCursorInfo(&info) || !(info.flags & CURSOR_SHOWING) || !info.hCursor)
        return update ? 0 : msg;
    if (!update) {
        // Recover a stock pointer immediately and recheck after GW2 selects its context.
        if (GetCursor() != wanted)
            recheck(false);
        moved(h, GetTickCount64());
        return msg;
    }
    recheck(movement);
    return 0;
}
void start() {
    failed = false;
    movePending = false;
    moves = repairs = 0;
    if (!api->WndProc_Register || !api->WndProc_Deregister || !api->SwapChain)
        return;
    DXGI_SWAP_CHAIN_DESC desc{};
    if (FAILED(static_cast<IDXGISwapChain *>(api->SwapChain)->GetDesc(&desc)) || !desc.OutputWindow)
        return;
    DWORD pid = 0;
    GetWindowThreadProcessId(desc.OutputWindow, &pid);
    if (pid != GetCurrentProcessId())
        return;
    window = desc.OutputWindow;
    refresh = RegisterWindowMessageW(L"Cadence.050.CursorRefresh.43414437");
    if (!refresh)
        return;
    api->WndProc_Register(callback);
    registered = true;
}
void release() {
    if (!registered)
        return;
    bool post = false;
    {
        lock_guard lk(guard);
        post = wanted != nullptr;
        wanted = nullptr;
    }
    if (post)
        PostMessageW(window, refresh, 0, 0);
}
void update(int tile, int size, ULONGLONG now, HCURSOR current, unsigned accent = 0xffffff) {
    if (!registered)
        return;
    bool post = false;
    {
        lock_guard lk(guard);
        if (current && current != applied) {
            bool ours = false;
            for (auto &entry : cache)
                if (entry.handle == current) {
                    ours = true;
                    break;
                }
            if (!ours)
                detected = context::observe(current);
        }
        desired = detected.load();
        if (desired == Kind::Other) {
            wanted = nullptr;
            failed = false;
            if (applied)
                PostMessageW(window, refresh, 0, 0);
            return;
        }
        lastTile = tile;
        lastSize = size;
        lastAccent = accent;
        post = selectFrame(tile, size, now, current, accent);
        deadline = now + 250;
    }
    if (post)
        PostMessageW(window, refresh, 0, 0);
}
void stop() {
    if (registered) {
        {
            lock_guard lk(guard);
            wanted = nullptr;
        }
        if (GetWindowThreadProcessId(window, nullptr) == GetCurrentThreadId()) {
            lock_guard lk(guard);
            restore();
        } else {
            DWORD_PTR unused = 0;
            SendMessageTimeoutW(window, refresh, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 200, &unused);
        }
        api->WndProc_Deregister(callback);
    }
    lock_guard lk(guard);
    for (auto &entry : cache) {
        if (entry.handle && entry.handle != applied)
            DestroyCursor(entry.handle);
        entry = {};
    }
    registered = false;
    camera = {};
    lastTile = -1;
    detected = desired = Kind::Pointer;
    for (auto &s : context::seen)
        s = {};
    window = nullptr;
    original = applied = wanted = nullptr;
}
} // namespace native
