#pragma once
#include "Common.h"

namespace ms
{
// Contour generator: retriggerable, unconditional ASR (hypothesis H1: constant-current ramps into a 6.8 uF
// capacitor, so attack and decay are linear). Output 0..1 (1 = 4.8 V, the sustain level with Sustain IN).
//   Attack 4 ms .. 6 s, Decay/Release 10 ms .. 20 s (full-scale ramp times, service manual).
// Once triggered the attack always completes; a re-trigger resumes from the present level.
class Contour
{
public:
    void reset() { v = 0.0; phase = Idle; prevTrig = false; }
    static float attackSeconds (float pot) { return 0.004f + (6.0f - 0.004f) * audioTaper (pot); }
    static float decaySeconds (float pot)  { return 0.010f + (20.0f - 0.010f) * audioTaper (pot); }
    void setTimes (float attackPot, float decayPot, float sampleRate)
    {
        rise = 1.0 / ((double) attackSeconds (attackPot) * sampleRate);
        fall = 1.0 / ((double) decaySeconds (decayPot) * sampleRate);
    }
    float tick (bool trig, bool sustainIn)
    {
        if (trig && ! prevTrig) phase = Rising;
        prevTrig = trig;
        switch (phase)
        {
            case Rising:
                v += rise;
                if (v >= 1.0) { v = 1.0; phase = (sustainIn && trig) ? Holding : Falling; }
                break;
            case Holding:
                if (! trig || ! sustainIn) phase = Falling;
                break;
            case Falling:
                v -= fall;
                if (v <= 0.0) { v = 0.0; phase = Idle; }
                break;
            default: break;
        }
        return (float) v;
    }
    float value() const { return (float) v; }
private:
    enum Phase { Idle, Rising, Holding, Falling };
    double v = 0.0, rise = 0.01, fall = 0.01; Phase phase = Idle; bool prevTrig = false;
};

// Modulation oscillator, 0.3 .. 31 Hz. The output is a swing of 3 V peak-to-peak (= 1.0 here):
// triangle and random are centred on 0 (+-0.5), the square sits between 0 and 1 (trills go up from the note).
class Lfo
{
public:
    void prepare (float sampleRate, uint32_t seed = 0xBEEF1u) { fs = sampleRate; rng.seed (seed); reset(); }
    void reset() { ph = 0; u = 0; sq = true; held = 0.0f; lp = 0; }
    static float rateHz (float pos01) { return 0.3f * std::pow (31.0f / 0.3f, clampf (pos01, 0.0f, 1.0f)); }
    void advance (float rate01, int wave, int samples)
    {
        ph += rateHz (rate01) * (float) samples / fs;
        const bool wrapped = ph >= 1.0f;
        if (wrapped) ph -= 1.0f;
        // noise low-passed at 154 Hz (H5) sampled on every square edge
        const float a = std::exp (-kTwoPi * 154.0f * (float) samples / fs);
        lp = a * lp + (1.0f - a) * rng.bi() * std::sqrt (1.0f / (1.0f - a * a)) * 0.35f;
        const bool newSq = ph < 0.5f;
        if (newSq != sq || wrapped) held = clampf (lp * 0.6f, -0.5f, 0.5f);
        sq = newSq;
        switch (wave)
        {
            case 0: u = (ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph) - 0.5f; break; // triangle -0.5..+0.5
            case 1: u = sq ? 0.0f : 1.0f; break;                                   // square 0..1
            default: u = held; break;                                              // random -0.5..+0.5
        }
    }
    float value() const { return u; }
    bool squareHigh() const { return sq; }
private:
    float fs = 48000, ph = 0, u = 0, held = 0, lp = 0; bool sq = true; Rng rng;
};
} // namespace ms
