#pragma once
#include "Common.h"
#include "Params.h"
#include "Keyboard.h"
#include "Sources.h"
#include "Filter.h"
#include "Modulation.h"

namespace ms
{
// Monophonic engine: 32-key keyboard (low-note priority, glide with track-and-hold), OSC 1 + OSC 2
// (sync off / on / contoured) + pink noise -> mixer with overdrive -> 4-pole ladder -> VCA.
class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        kb.reset(); tones.reset(); noise.prepare (2.0f * fs); lfo.prepare (fs);
        contour.reset(); ladder.reset(); dec.reset();
        vGlide = 0.0f; gateHold = 0;
        vcaGain = 0.0f; dcZ = dcIn = 0.0f; outHp = outHpIn = 0.0f;
        bend = 0.0f; wheel = 0.0f; chunkPhase = 0; sweepOct = 0.0f;
        dcCoef = std::exp (-kTwoPi * 5.0f / (2.0f * fs));
        gainCoef = 1.0f - std::exp (-1.0f / (0.001f * fs));
        for (int i = 0; i < 4; ++i) { driftState[i] = 0; driftRng[i].seed (0x1234u + (uint32_t) i * 977u); driftFixed[i] = driftRng[i].bi(); }
        control (true);
    }

    void setParams (const Params& p) { P = p; tones.setDuty (p.service.duty1, p.service.duty2); }
    void noteOn (int note, int velocity) { kb.noteOn (note, (float) velocity / 127.0f); }
    void noteOff (int note) { kb.noteOff (note); }
    void allNotesOff() { for (int n = kLowNote; n <= kHighNote; ++n) kb.noteOff (n); }
    void setPitchBend (float b) { bend = clampf (b, -1.0f, 1.0f); }   // host pitch bend, added to the Pitch wheel
    void setModWheel (float w) { wheel = clampf (w, 0.0f, 1.0f); }    // host CC1, combined with the Mod wheel (max)

    bool lfoLed() const { return lfo.squareHigh(); }
    float contourValue() const { return contour.value(); }
    float currentVoltage() const { return vGlide; }
    float filterCutoffHz() const { return fcHz; }
    float osc1Frequency() const { return inc1 * 2.0f * fs; }
    float osc2Frequency() const { return inc2base * 2.0f * fs; }

    void process (float* out, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (chunkPhase == 0) control (false);
            chunkPhase = (chunkPhase + 1) % kChunk;
            out[i] = tickSample();
        }
    }

    // keyboard voltage of a MIDI note: 0 V at low F, kbdSpan volts at high C
    static float keyVoltage (int note, const Service& s)
    {
        return s.kbdSpan * (float) (note - kLowNote) / (float) (kNumKeys - 1);
    }

private:
    void control (bool first)
    {
        const Service& sv = P.service;
        // ---- trigger ----
        const bool anyKey = kb.anyHeld();
        if (anyKey) gateHold = (int) (0.05f * fs); else if (gateHold > 0) gateHold -= kChunk;
        const bool keyTrig = anyKey || gateHold > 0;
        trig = P.autoTrig ? lfo.squareHigh() : keyTrig;

        // ---- keyboard voltage + glide (RC lag on the pitch voltage, track-and-hold) ----
        const float vTarget = keyVoltage (kLowNote + kb.priorityKey(), sv);
        const float t90 = 0.005f + (2.3f - 0.005f) * audioTaper (P.glide);
        const float tau = t90 / 2.302585f;
        if (first) vGlide = vTarget;
        else vGlide += (vTarget - vGlide) * (1.0f - std::exp (-(float) kChunk / (tau * fs)));

        // ---- LFO and mod wheel ----
        lfo.advance (P.lfoRate, P.lfoWave, kChunk);
        const float swing = lfo.value();
        const float mw = std::max (wheel, P.modWheel);

        // ---- age / drift (new unit = 1979, 2026 = fully aged) ----
        const float age = clampf ((P.ageYear - 1979.0f) / 47.0f, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i)
            driftState[i] += (driftRng[i].bi() * 0.02f - driftState[i] * 0.0004f) * ((float) kChunk / 48000.0f) * 20.0f;
        auto drift = [&] (int i, float maxCents) { return age * maxCents * (0.6f * driftFixed[i] + 0.4f * clampf (driftState[i], -1.0f, 1.0f)) / 1200.0f; };

        // ---- oscillator pitch (octaves relative to the F2 reference at 32') ----
        const float bendOct = clampf (P.pitchWheel + bend, -1.0f, 1.0f) * 7.0f / 12.0f;
        const float masterOct = P.masterTuneCents / 1200.0f;
        const float tuneOct = P.tune * 3.0f / 12.0f;
        const float modOct = P.modOsc ? mw * 18.0f * swing / 12.0f : 0.0f;
        const float common = bendOct + masterOct + tuneOct + modOct;
        auto hf = [&] (float cents) { return (cents / 1200.0f) * std::max (0.0f, vGlide) / 4.0f; };
        const float octSw = (float) P.octave;                              // 32', 16', 8'
        const float octErr = sv.octaveTrim / 1200.0f * octSw * 0.5f;       // trim acts on the 8' range, half on 16'
        const float intervalOct = (P.interval - 1.0f / 6.0f) * (P.sync == 0 ? 18.0f : 48.0f) / 12.0f;  // H2 (revised): UNISON at 1/6 of the travel, OCTAVE at 5/6 (as printed on the panel)
        const float f1 = sv.range1Hz * std::exp2 (octSw + sv.scale1 * vGlide + hf (sv.hiEnd1) + common + octErr + drift (0, 10.0f));
        const float f2 = sv.range2Hz * std::exp2 (octSw + sv.scale2 * vGlide + hf (sv.hiEnd2) + common + octErr + intervalOct + drift (1, 10.0f));
        inc1     = clampf (f1 / (2.0f * fs), 1.0e-6f, 0.45f);   // sources run at 2x the host rate
        inc2base = clampf (f2 / (2.0f * fs), 1.0e-6f, 0.45f);

        // ---- contour ----
        contour.setTimes (P.attack, P.decay, fs);

        // ---- mixer (H4): linear sliders, noise 8 dB above a sawtooth (+6 dB vs -2 dB) ----
        gOsc1 = P.mixOsc1; gOsc2 = P.mixOsc2; gNoise = P.mixNoise * 2.5f;

        // ---- filter ----
        const float cv = (P.cutoff - 0.5f) * 11.0f
                       + P.kbdTrack * sv.filterScale * (vGlide - sv.kbdSpan * 0.5f)   // H5
                       + P.contourAmt * 6.3f * contour.value()
                       + (P.modVcf ? mw * 4.0f * swing : 0.0f)
                       + drift (3, 120.0f);
        fcHz = clampf (sv.filterCentreHz * std::exp2 (cv), 14.0f, 0.45f * 2.0f * fs);
        fcHz = std::min (fcHz, 40000.0f);
        kFb = sv.emphasisKmax * audioTaper (P.emphasis);
        ladder.setCoeffs (fcHz, kFb, 2.0f * fs);

        // ---- VCA ----
        float tgt = 1.0f;
        if (P.vcaMode == 0) tgt = contour.value();
        else if (P.vcaMode == 1) tgt = trig ? 1.0f : 0.0f;
        vcaTarget = tgt;
        velGain = 1.0f - P.velocityAmount * (1.0f - kb.velocity());
        masterGain = 2.0f * P.masterVolume * P.masterVolume;
    }

    // One host-rate sample = two sub-samples at 2x: sources, mixer and ladder all run oversampled
    // (polyBLEP aliasing and the overdrive non-linearity are both handled), then one half-band decimation.
    float tickSample()
    {
        contour.tick (trig, P.sustainIn);
        if (P.vcaMode == 0) vcaTarget = contour.value();
        // Contoured sync: the contour sweeps OSC 2 by up to four octaves, scaled by the Amt slider
        sweepOct = P.sync == 2 ? 4.0f * P.contourAmt * contour.value() : 0.0f;
        const float inc2 = clampf (inc2base * (sweepOct > 0.0f ? std::exp2 (sweepOct) : 1.0f), 1.0e-6f, 0.45f);

        float sub[2];
        for (int j = 0; j < 2; ++j)
        {
            const ToneSources::Out t = tones.tick (inc1, inc2, P.sync != 0);
            const float w1 = P.waveform == 0 ? t.ts1Saw : t.ts1Sq;
            const float w2 = P.waveform == 0 ? t.ts2Saw : t.ts2Pulse;
            float mix = (gOsc1 * w1 + gOsc2 * w2 + gNoise * noise.tick()) * kMixDrive;
            const float hp = mix - dcIn + dcCoef * dcZ; dcIn = mix; dcZ = hp;   // AC coupling
            sub[j] = ladder.process (hp + 1.0e-6f * noise.white());              // tiny seed lets self-oscillation start
        }
        const float y = dec.push2 (sub[0], sub[1]);
        vcaGain += (vcaTarget - vcaGain) * gainCoef;
        const float o = (y + P.service.vcaBalance) * vcaGain * velGain * masterGain * 1.0f;
        const float ohp = o - outHpIn + 0.9993f * outHp; outHpIn = o; outHp = ohp;
        const float a = std::fabs (ohp);
        return a < 0.9f ? ohp : (ohp < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f));
    }

    static constexpr float kMixDrive = 0.7f;   // filter-input drive: sliders above ~5 start to overdrive (tanh in the ladder)

    float fs = 48000.0f;
    Params P;
    Keyboard kb; ToneSources tones; PinkNoise noise; Lfo lfo; Contour contour;
    Ladder ladder; Decimator2x dec;
    float vGlide = 0, inc1 = 0.001f, inc2base = 0.001f, fcHz = 740, kFb = 0, sweepOct = 0;
    float gOsc1 = 0, gOsc2 = 0, gNoise = 0;
    float vcaTarget = 0, vcaGain = 0, velGain = 1, masterGain = 1, gainCoef = 0.02f;
    float dcZ = 0, dcIn = 0, dcCoef = 0.999f, outHp = 0, outHpIn = 0;
    float bend = 0, wheel = 0;
    int gateHold = 0, chunkPhase = 0; bool trig = false;
    float driftState[4] = {}, driftFixed[4] = {}; Rng driftRng[4];
};
} // namespace ms
