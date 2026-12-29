#pragma once
// Cadence Link v1. Reffect draws low-alpha colored outlines on the shared
// ImGui background list. Read only the current frame, never change the list.
namespace linkpack {
// Group numbers also drive MakeLink.ps1. Keep the original three marker colors.
struct Attack { int stage, length; };
constexpr Attack decode(int group) {
    if (group >= 1 && group <= 3) return {group-1,3};
    if (group >= 4 && group <= 7) return {group-4,4};
    if (group >= 8 && group <= 9) return {group-8,2};
    if (group == 10) return {0,1}; // Conjured Flame attacks are conditional.
    return {-1,0};
}
struct Sample {
    bool connected = false;
    unsigned visible = 0, pending = 0, weapons = 0;
    bool swapReady = false, swapCooling = false;
    bool quick = false, range = false, ready = false, target = false;
    // NoRange alone cannot distinguish an in-range target from no selection.
    bool eligible() const { return connected && visible && target && ready && !range; }
};
inline Sample read(const ImDrawList &list) {
    Sample result;
    int counts[21] = {}, flags[32] = {};
    for (const auto &vertex : list.VtxBuffer) {
        auto c = vertex.col;
        if (!(c & IM_COL32_A_MASK) || (c & 0xffff) != (IM_COL32(37, 181, 0, 0) & 0xffff))
            continue;
        if (vertex.pos.x < 0 || vertex.pos.x > 128 || vertex.pos.y < 0 || vertex.pos.y > 80)
            continue;
        int key = (c >> IM_COL32_B_SHIFT) & 255;
        if (key >= 120 && key <= 151)
            ++flags[key - 120];
        if (key == 73)
            ++counts[0];
        if (key >= 81 && key <= 90)
            ++counts[key - 80];
        if (key >= 111 && key <= 119)
            ++counts[key - 100];
        if (key == 160) ++counts[20];
    }
    result.connected = counts[0] >= 4;
    if (result.connected) {
        result.quick = flags[0] >= 4;
        result.range = flags[1] >= 4;
        result.ready = flags[2] >= 4;
        result.target = flags[3] >= 4;
        result.swapReady = flags[4] >= 4;
        result.swapCooling = flags[5] >= 4;
        for (int i = 0; i < 22; i++)
            if (flags[10 + i] >= 4)
                result.weapons |= 1u << i;
    }
    if (result.connected)
        for (int i = 0; i < 10; i++) {
            if (counts[11 + i] >= 4)
                result.pending |= 1u << i;
            if (counts[1 + i] >= 4 || counts[11 + i] >= 4)
                result.visible |= 1u << i;
        }
    return result;
}
struct Tracker {
    Sample sample{};
    int length = 3;
    unsigned pulses = 0, last = 0, logged = 0;
    bool announced = false, seenSkill = false;
    int update(Sample next) {
        unsigned edge = next.pending & ~sample.pending;
        sample = next;
        if (!next.connected || !edge || (edge & (edge - 1)))
            return -1;
        int group = 1;
        while (edge >>= 1) ++group;
        auto [stage, size] = decode(group);
        if (!size) return -1;
        length = size;
        ++pulses;
        last = stage + 1;
        return stage;
    }
};
} // namespace linkpack
