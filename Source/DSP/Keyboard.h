#pragma once
#include "Common.h"

namespace ms
{
// 32-key keyboard (F2..C5), single pitch bus with LOW-NOTE priority and track-and-hold:
// the pitch voltage stays on the last priority key when everything is released.
// Notes outside the 32 keys are ignored (nothing sounds beyond the real machine's range).
class Keyboard
{
public:
    void reset() { held.fill (false); target = 0; lastVelocity = 1.0f; }

    bool noteOn (int note, float velocity01)
    {
        if (note < kLowNote || note > kHighNote) return false;
        held[(size_t) (note - kLowNote)] = true;
        lastVelocity = velocity01;
        refresh();
        return true;
    }
    bool noteOff (int note)
    {
        if (note < kLowNote || note > kHighNote) return false;
        held[(size_t) (note - kLowNote)] = false;
        refresh();
        return true;
    }
    bool isHeld (int key) const { return held[(size_t) key]; }
    bool anyHeld() const { for (bool b : held) if (b) return true; return false; }
    // Lowest held key index 0..31, or the last priority key when nothing is held.
    int priorityKey() const { return target; }
    float velocity() const { return lastVelocity; }

private:
    void refresh()
    {
        for (int k = 0; k < kNumKeys; ++k)
            if (held[(size_t) k]) { target = k; return; }
        // nothing held: hold previous target
    }
    std::array<bool, kNumKeys> held {};
    int target = 0;
    float lastVelocity = 1.0f;
};
} // namespace ms
