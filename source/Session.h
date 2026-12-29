#pragma once
#include <cstdint>
namespace combat {
using Tick = uint64_t;
struct Sequence {
    Tick last = 0, finalAt = 0, flash = 0, fracture = 0;
    int step = 0, chainLength = 0;
    bool waiting = false;
    void cancel(bool count, Tick t) {
        if (count && step) {

            fracture = t;
        }
        step = 0;
        waiting = false;
    }
    void tick(Tick t, int ttl) {
        if (step && t - last > Tick(ttl))
            cancel(true, t);
        if (waiting && t - finalAt > 1600)
            waiting = false;
    }
    void pulse(int stage, int length, Tick now, int ttl) {
        tick(now, ttl);
        if (step && chainLength != length) cancel(true, now);
        chainLength = length;
        if (stage != step) {
            cancel(true, now);
            if (stage != 0)
                return;
        }
        last = now;
        if (++step == length) {

            step = 0;
            waiting = true;
            finalAt = now;
        }
    }
    void landed(Tick t) {
        if (waiting && t >= finalAt && t - finalAt <= 1600) {

            flash = t;
            waiting = false;
        }
    }
};

struct AnimationClock {
    Tick last = 0;
    float age = 0;
    void reset(Tick now) {
        last = now;
        age = 0;
    }
    float advance(Tick now, bool quick) {
        if (now > last) {
            age += float(now - last) * (quick ? 1.5f : 1.f);
            last = now;
        }
        return age;
    }
};
} // namespace combat
