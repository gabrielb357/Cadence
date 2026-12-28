#pragma once
namespace context {
// Coordinates are local to the medallion. Paths are rasterized only on a cache miss.
struct Glyph {
    struct Line {
        float x, y, dx, dy, inv;
    };
    Line lines[32]{};
    int count = 0;
    void line(float x, float y, float a, float b) {
        float dx = a - x, dy = b - y;
        lines[count++] = {x, y, dx, dy, 1.f / max(.001f, dx * dx + dy * dy)};
    }
    void circle(float x, float y, float r, int sides = 12) {
        for (int i = 0; i < sides; i++) {
            float a = 6.2831853f * i / sides, b = 6.2831853f * (i + 1) / sides;
            line(x + r * cos(a), y + r * sin(a), x + r * cos(b), y + r * sin(b));
        }
    }
    float distance(float x, float y) const {
        float d = 1000;
        for (int i = 0; i < count; i++) {
            auto &l = lines[i];
            float u = x - l.x, v = y - l.y, t = clamp((u * l.dx + v * l.dy) * l.inv, 0.f, 1.f);
            u -= t * l.dx;
            v -= t * l.dy;
            d = min(d, u * u + v * v);
        }
        return sqrt(d);
    }
    Glyph(Kind k, int frame) {
        using enum Kind;
        switch (k) {
        case Enemy:
        case Distant:
            line(-5, 5, 5, -5);
            line(-5, -5, 5, 5);
            line(-5, 1, -1, 5);
            line(5, 1, 1, 5);
            break;
        case Dismiss:
            line(-4, -4, 4, 4);
            line(4, -4, -4, 4);
            break;
        case Sample:
            line(-5, 5, 4, -4);
            line(-1, -5, 5, 1);
            line(1, -3, 3, -5);
            break;
        case Paint:
            line(0, -6, -4, 1);
            line(0, -6, 4, 1);
            line(-4, 1, -3, 4);
            line(4, 1, 3, 4);
            line(-3, 4, 3, 4);
            break;
        case Erase:
            line(-6, 1, 1, -6);
            line(1, -6, 6, -1);
            line(6, -1, 0, 5);
            line(0, 5, -3, 5);
            line(-3, 5, -6, 1);
            line(-2, -2, 3, 3);
            break;
        case Ally:
            line(-5, -4, 0, -5);
            line(0, -5, 5, -4);
            line(-5, -4, -4, 2);
            line(5, -4, 4, 2);
            line(-4, 2, 0, 6);
            line(4, 2, 0, 6);
            break;
        case Aim:
        case AimBlocked:
            circle(0, 0, 6, 24);
            for (int i : {-1, 1}) {
                line(0, i * 4, 0, i * 9);
                line(i * 4, 0, i * 9, 0);
            }
            line(0, 0, 0, 0);
            break;
        case Use:
        case UseFar:
            circle(0, 0, 3.8f);
            for (int i = 0; i < 8; i++) {
                float t = .785398f * (i + frame / 16.f);
                line(4 * cos(t), 4 * sin(t), 6 * cos(t), 6 * sin(t));
            }
            break;
        case Hand:
        case HandFar:
        case Drag:
            for (int i = 0; i < 4; i++)
                line(-3 + 2 * i, 1, -3 + 2 * i, k == Drag ? -4.f + abs(i - 1) : i == 0 ? -6.f : -1.f);
            line(-6, 0, -2, 5);
            line(-2, 5, 2, 5);
            line(2, 5, 3, 1);
            break;
        case Revive:
        case ReviveFar:
            line(0, -5, 0, 5);
            line(-5, 0, 5, 0);
            break;
        case Inspect:
        case Details:
            circle(-1, -1, 4.5f);
            line(2, 2, 5, 5);
            line(-3, -1, 1, -1);
            line(-1, -3, -1, 1);
            break;
        case Talk:
        case TalkFar:
            line(-5, -4, 5, -4);
            line(-5, -4, -5, 2);
            line(5, -4, 5, 2);
            line(-5, 2, -3, 2);
            line(-3, 2, -3, 5);
            line(-3, 5, 0, 2);
            line(0, 2, 5, 2);
            break;
        case Salvage:
        case Blocked:
            line(-5, 5, 2, -2);
            line(-2, -5, 5, 2);
            line(-3, -4, -1, -6);
            line(4, 3, 6, 1);
            break;
        case Horizontal:
        case Vertical:
        case Rising:
        case Falling: {
            float dx = k == Vertical     ? 0
                       : k == Horizontal ? 1
                                         : .7071f,
                  dy = k == Horizontal ? 0
                       : k == Vertical ? 1
                       : k == Rising   ? -.7071f
                                       : .7071f;
            line(-8 * dx, -8 * dy, 8 * dx, 8 * dy);
            for (int s : {-1, 1})
                for (int t : {-1, 1})
                    line(8 * s * dx, 8 * s * dy, 4 * s * dx - 3 * t * dy, 4 * s * dy + 3 * t * dx);
            break;
        }
        default:
            break;
        }
        if (invalid(k))
            line(-6, 6, 6, -6);
    }
};
DWORD over(DWORD bg, DWORD rgb, float opacity) {
    unsigned a = unsigned(clamp(opacity, 0.f, 1.f) * 255 + .5f);
    auto channel = [&](int s) {
        return (((bg >> s & 255) * (255 - a) + (rgb >> s & 255) * a + 127) / 255) << s;
    };
    return channel(0) | channel(8) | channel(16) | channel(24);
}
// Two distance passes follow the animated silhouette without sampling the badge.
// Composite behind the premultiplied cursor, leaving solid artwork untouched.
void outerGlow(Bitmap &b, DWORD ink) {
    const int n = b.n;
    const float radius = max(4.f, n * .095f);
    vector<float> dist(n * n, radius);
    for (int i = 0; i < n * n; ++i)
        if ((b.pixels[i] >> 24) >= 180)
            dist[i] = 0;
    for (int step : {1, -1}) {
        for (int i = step > 0 ? 0 : n * n - 1; i >= 0 && i < n * n; i += step) {
            int x = i % n, prev = i - step * n;
            float &d = dist[i];
            if (unsigned(x - step) < unsigned(n))
                d = min(d, dist[i - step] + 1.f);
            if (prev < 0 || prev >= n * n)
                continue;
            d = min(d, dist[prev] + 1.f);
            if (x > 0)
                d = min(d, dist[prev - 1] + 1.4142f);
            if (x + 1 < n)
                d = min(d, dist[prev + 1] + 1.4142f);
        }
    }
    for (int i = 0; i < n * n; ++i) {
        if (dist[i] == 0 || dist[i] >= radius)
            continue;
        DWORD &v = b.pixels[i];
        float falloff = 1.f - dist[i] / radius;
        float opacity = .54f * falloff * falloff * (1.f - (v >> 24) / 255.f);
        if (!(v >> 24))
            v = 0;
        v += over(0, ink, opacity);
    }
}
HCURSOR decorate(HCURSOR base, Kind k, unsigned accent, int frame) {
    using enum Kind;
    Bitmap b(base);
    if (!b.n)
        return nullptr;
    bool center = precision(k), bad = invalid(k);
    Glyph glyph(k, frame);
    unsigned ink = bad || k == Enemy ? 0xff5954 : k == Ally ? 0x74ff93 : k == Revive ? 0xffd568 : accent;
    ink |= 0xff000000;
    if (k == Enemy || k == Ally)
        outerGlow(b, ink);
    float scale = b.n / (center ? 32.f : 56.f), cx = center ? float(b.n / 2) : .755f * b.n,
          cy = center ? cx : .28f * b.n;
    float width = max(center ? .50f : 1.05f, 1.05f / scale);
    if (k == Revive)
        width += .35f * (1 + sin(frame * .392699f));
    for (int j = 0; j < b.n; j++)
        for (int i = 0; i < b.n; i++) {
            auto &v = b.pixels[j * b.n + i];
            if (center)
                v = 0;
            else if (bad) {
                unsigned l = ((v & 255) + (v >> 8 & 255) + (v >> 16 & 255)) / 4;
                v = (v & 0xff000000) | l * 0x10101u;
            }
            float x = (i - cx) / scale, y = (j - cy) / scale, r = sqrt(x * x + y * y);
            if (r > 12)
                continue;
            auto fill = [&](float d, DWORD color) { v = over(v, color, .5f + d * scale); };
            if (!center) {
                fill(11 - r, 0xff08101b);
                fill(10 - r, ink);
                fill(9 - r, 0xff111625);
            }
            float d = glyph.distance(x, y);
            fill(width + 1.3f / scale - d, 0xff080c14);
            fill(width - d, ink);
            if (!bad)
                fill(width * .35f - d, 0xfff5fcff);
        }
    void *bits = nullptr;
    HBITMAP color = CreateDIBSection(nullptr, &b.format, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!color)
        return nullptr;
    memcpy(bits, b.pixels.data(), b.pixels.size() * 4);
    ICONINFO icon = b.icon;
    icon.hbmColor = color;
    if (center)
        icon.xHotspot = icon.yHotspot = b.n / 2;
    // Supply a mask matching the new alpha, including the transparent reticle interior.
    int stride = ((b.n + 15) / 16) * 2;
    vector<BYTE> mask(stride * b.n);
    for (int y = 0; y < b.n; y++)
        for (int x = 0; x < b.n; x++)
            if (!(b.pixels[y * b.n + x] >> 24))
                mask[y * stride + x / 8] |= BYTE(128 >> (x % 8));
    icon.hbmMask = CreateBitmap(b.n, b.n, 1, 1, mask.data());
    auto result = icon.hbmMask ? (HCURSOR)CreateIconIndirect(&icon) : nullptr;
    if (icon.hbmMask)
        DeleteObject(icon.hbmMask);
    DeleteObject(color);
    return result;
}
} // namespace context
