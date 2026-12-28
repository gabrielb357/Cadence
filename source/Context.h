#pragma once
namespace context {
enum class Kind {
    Pointer,
    Enemy,
    Distant,
    Dismiss,
    Sample,
    Paint,
    Erase,
    Ally,
    Aim,
    AimBlocked,
    Use,
    UseFar,
    Hand,
    HandFar,
    Revive,
    ReviveFar,
    Inspect,
    Talk,
    TalkFar,
    Drag,
    Salvage,
    Blocked,
    Horizontal,
    Vertical,
    Rising,
    Falling,
    Details,
    Other
};
struct Profile {
    Kind kind;
    int r, g, b;
    const char *coverage;
};
// Mean foreground RGB and 8x8 alpha occupancy, in native file ID order.
// Reference observations: github.com/Archomeda/gw2-yolomouse-cursors/tree/master/originals
constexpr Profile profiles[] = {
#include "ContextProfiles.inc"
};
static_assert(size(profiles) == int(Kind::Other));
constexpr const char *labels[] = {"Pointer",
                                  "Hostile",
                                  "Out of range",
                                  "Dismiss",
                                  "Sample dye",
                                  "Apply dye",
                                  "Erase dye",
                                  "Friendly",
                                  "Ground target",
                                  "Invalid ground target",
                                  "Interact",
                                  "Interact out of range",
                                  "Use",
                                  "Use out of range",
                                  "Revive",
                                  "Revive out of range",
                                  "Inspect",
                                  "Talk",
                                  "Talk out of range",
                                  "Drag",
                                  "Salvage",
                                  "Cannot salvage",
                                  "Horizontal resize",
                                  "Vertical resize",
                                  "Diagonal resize",
                                  "Diagonal resize",
                                  "Details",
                                  "Native fallback"};
struct Bitmap {
    ICONINFO icon{};
    BITMAPINFO format{};
    vector<DWORD> pixels;
    int n = 0;
    explicit Bitmap(HCURSOR h) {
        if (!h || !GetIconInfo(h, &icon))
            return;
        BITMAP b{};
        if (!icon.hbmColor || !GetObject(icon.hbmColor, sizeof b, &b) || b.bmWidth != b.bmHeight ||
            b.bmWidth < 16 || b.bmWidth > 256)
            return;
        auto &f = format.bmiHeader;
        f.biSize = sizeof f;
        f.biWidth = b.bmWidth;
        f.biHeight = -b.bmHeight;
        f.biPlanes = 1;
        f.biBitCount = 32;
        f.biCompression = BI_RGB;
        pixels.resize(b.bmWidth * b.bmHeight);
        auto dc = CreateCompatibleDC(nullptr);
        if (dc) {
            if (GetDIBits(dc, icon.hbmColor, 0, b.bmHeight, pixels.data(), &format, DIB_RGB_COLORS) ==
                b.bmHeight)
                n = b.bmWidth;
            DeleteDC(dc);
        }
    }
    Bitmap(const Bitmap &) = delete;
    ~Bitmap() {
        if (icon.hbmColor)
            DeleteObject(icon.hbmColor);
        if (icon.hbmMask)
            DeleteObject(icon.hbmMask);
    }
};
Kind match(const Bitmap &b) {
    if (!b.n)
        return Kind::Other;
    int cells[64]{}, counts[64]{}, r = 0, g = 0, blue = 0, a = 0;
    for (int y = 0; y < b.n; y++)
        for (int x = 0; x < b.n; x++) {
            DWORD v = b.pixels[y * b.n + x];
            int i = (8 * y / b.n) * 8 + 8 * x / b.n;
            counts[i]++;
            cells[i] += v >> 24;
            a += v >> 24;
            // Windows can preserve arbitrary RGB under completely transparent pixels.
            if (!(v >> 24))
                continue;
            r += (v >> 16) & 255;
            g += (v >> 8) & 255;
            blue += v & 255;
        }
    if (a < 10 * b.n * b.n)
        return Kind::Other;
    for (int i = 0; i < 64; i++)
        cells[i] = int(round(cells[i] / (17.0 * counts[i])));
    r = int(r * 255.0 / a);
    g = int(g * 255.0 / a);
    blue = int(blue * 255.0 / a);
    int best = 360;
    Kind result = Kind::Other;
    for (auto &p : profiles) {
        int score = 0;
        for (int i = 0; i < 64; i++) {
            char c = p.coverage[i];
            int d = cells[i] - (c <= '9' ? c - '0' : 10 + c - 'a');
            score += d * d;
        }
        // Chroma separates the identical silhouettes used for valid/invalid actions.
        int dr = r - g - (p.r - p.g), db = blue - g - (p.b - p.g);
        score += (dr * dr + db * db) / 12 + abs(g - p.g) / 2;
        if (score < best) {
            best = score;
            result = p.kind;
        }
    }
    return result;
}
Kind identify(HCURSOR h) {
    if (!h)
        return Kind::Other;
    static const struct {
        int id;
        Kind kind;
    } system[] = {{32512, Kind::Pointer}, {32644, Kind::Horizontal}, {32645, Kind::Vertical},
                  {32643, Kind::Rising},  {32642, Kind::Falling},    {32649, Kind::Hand},
                  {32646, Kind::Drag},    {32648, Kind::Blocked},    {32515, Kind::Aim}};
    for (auto &s : system)
        if (h == LoadCursorW(nullptr, MAKEINTRESOURCEW(s.id)))
            return s.kind;
    return match(Bitmap(h));
}
// Only accessed under the native cursor mutex. Never sample Cadence's own frames.
struct Seen {
    HCURSOR handle;
    Kind kind;
};
Seen seen[64]{};
unsigned next = 0;
Kind observe(HCURSOR h) {
    if (!h)
        return Kind::Other;
    for (auto &s : seen)
        if (s.handle == h)
            return s.kind;
    auto k = identify(h);
    seen[next++ % size(seen)] = {h, k};
    return k;
}
bool precision(Kind k) {
    return k == Kind::Aim || k == Kind::AimBlocked || (k >= Kind::Horizontal && k <= Kind::Falling);
}
bool invalid(Kind k) {
    return k == Kind::Distant || k == Kind::AimBlocked || k == Kind::UseFar || k == Kind::HandFar ||
           k == Kind::ReviveFar || k == Kind::TalkFar || k == Kind::Blocked;
}
} // namespace context
