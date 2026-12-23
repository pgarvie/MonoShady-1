#pragma once
#include "Common.h"

namespace ms
{
// Service-panel trimmers (the nine adjustments of the service manual). Defaults = nominal values.
struct Service
{
    float range1Hz  = 43.6535f;       // "Range 1 Trim": OSC 1 frequency at F2, octave 32'
    float scale1    = 1.0f;           // "Scale 1 Trim": OSC 1 volts-per-octave scale
    float hiEnd1    = 0.0f;           // "Osc 1 Hi-End Trim": cents of error four octaves above the reference
    float range2Hz  = 43.6535f;       // "Range 2 Trim": OSC 2 frequency at F2, octave 32'
    float scale2    = 1.0f;           // "Scale 2 Trim"
    float hiEnd2    = 0.0f;           // "Osc 2 Hi-End Trim"
    float octaveTrim = 0.0f;          // "Octave Trim": cents of error at 8' (half of it at 16')
    float kbdSpan   = 31.0f / 12.0f;  // "Keyboard Scale Trim": volts between low F and high C
    float vcaBalance = 0.0f;          // "VCA Trim": control feed-through / DC offset of the VCA

    // Fixed circuit values (not adjustable on the instrument).
    float filterCentreHz = 740.0f;    // regeneration frequency, cutoff centred
    float filterScale    = 1.0f;
    float emphasisKmax   = 4.6f;      // loop gain at full Emphasis (self-oscillates above k = 4)
    float duty1          = 0.5f;      // OSC 1 square
    float duty2          = 0.85f;     // OSC 2 pulse
};

// Panel + off-panel controls. Normalised 0..1 unless noted.
struct Params
{
    float masterVolume = 0.75f;
    // Controllers
    float tune       = 0.0f;   // -1..1 -> +-3 semitones
    float glide      = 0.0f;   // pot position 0..1 (audio taper): 5 ms .. 2.3 s
    float pitchWheel = 0.0f;   // -1..1 -> +-7 semitones
    float modWheel   = 0.0f;   // 0..1
    // Modulation
    float lfoRate    = 0.5f;   // 0..1 geometric 0.3 .. 31 Hz
    int   lfoWave    = 0;      // 0 triangle, 1 square, 2 random (sample & hold)
    bool  modOsc     = false;
    bool  modVcf     = false;
    bool  autoTrig   = false;
    // Oscillators
    int   octave     = 1;      // 0 = 32', 1 = 16', 2 = 8' (both oscillators)
    int   waveform   = 0;      // 0 sawtooth, 1 pulse (OSC 1 square 50 %, OSC 2 pulse 85 %)
    int   sync       = 0;      // 0 off, 1 on, 2 contoured
    float interval   = 1.0f / 6.0f;   // knob travel 0..1; UNISON at 1/6, OCTAVE at 5/6: -3..+15 st (x 48/18 with sync)
    // Contour generator
    float attack     = 0.0f;   // pot position (audio taper)
    float decay      = 0.5f;
    bool  sustainIn  = true;
    int   vcaMode    = 1;      // 0 contour, 1 keyed, 2 bypass
    // Filter
    float cutoff     = 1.0f;
    float emphasis   = 0.0f;   // audio taper
    float contourAmt = 0.0f;
    float kbdTrack   = 0.0f;   // 0..1
    // Mixer
    float mixOsc1 = 0.0f, mixOsc2 = 0.0f, mixNoise = 0.0f;
    // Off-faceplate options (neutral by default except the age slider)
    float ageYear    = 1983.0f; // 1979..2026 (1979 = new)
    float masterTuneCents = 0.0f;
    float velocityAmount  = 0.0f;
    Service service;
};
} // namespace ms
