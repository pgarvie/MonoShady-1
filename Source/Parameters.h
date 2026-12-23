#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstring>
#include "DSP/Params.h"

// Parameter table. Panel sliders use the units printed on the faceplate (0..10, 1..5, +-2).
// IDs are stored in DAW projects: never rename them.
namespace pid
{
enum class Kind { Float, Choice, Bool };
struct Spec
{
    const char* id; const char* name; Kind kind;
    float lo, hi, def, step;
    const char* choices;   // '|'-separated (Choice kind)
};

inline const std::vector<Spec>& all()
{
    static const std::vector<Spec> v = {
        // ---- panel ----
        { "volume",     "Master Volume",   Kind::Float, 0, 10, 7.5f, 0.01f, "" },
        { "tune",       "Tune",            Kind::Float, -3, 3, 0, 0.01f, "" },
        { "glide",      "Glide",           Kind::Float, 0, 10, 0, 0.01f, "" },
        { "pitchWheel", "Pitch Wheel",     Kind::Float, -1, 1, 0, 0.001f, "" },
        { "modWheel",   "Mod Wheel",       Kind::Float, 0, 1, 0, 0.001f, "" },
        { "lfoRate",    "LFO Rate",        Kind::Float, 0, 10, 5, 0.01f, "" },
        { "lfoWave",    "LFO Shape",       Kind::Choice, 0, 2, 0, 1, "Triangle|Square|Random" },
        { "modOsc",     "Mod to Oscillators", Kind::Bool, 0, 1, 0, 1, "" },
        { "modVcf",     "Mod to Filter",   Kind::Bool, 0, 1, 0, 1, "" },
        { "autoTrig",   "Auto Trigger",    Kind::Bool, 0, 1, 0, 1, "" },
        { "octave",     "Octave",          Kind::Choice, 0, 2, 1, 1, "32'|16'|8'" },
        { "waveform",   "Waveform",        Kind::Choice, 0, 1, 0, 1, "Saw|Pulse" },
        { "sync",       "Sync",            Kind::Choice, 0, 2, 0, 1, "Off|On|Contoured" },
        { "interval",   "Interval",        Kind::Float, 0, 10, 1.6667f, 0.01f, "" },
        { "attack",     "Attack",          Kind::Float, 0, 10, 0, 0.01f, "" },
        { "decay",      "Decay",           Kind::Float, 0, 10, 5, 0.01f, "" },
        { "sustain",    "Sustain",         Kind::Choice, 0, 1, 1, 1, "Out|In" },
        { "vcaMode",    "VCA Mode",        Kind::Choice, 0, 2, 1, 1, "Contour|Keyed|Bypass" },
        { "cutoff",     "Cutoff",          Kind::Float, 0, 10, 10, 0.01f, "" },
        { "emphasis",   "Emphasis",        Kind::Float, 0, 10, 0, 0.01f, "" },
        { "contourAmt", "Contour Amount",  Kind::Float, 0, 10, 0, 0.01f, "" },
        { "kbdTrack",   "Keyboard Track",  Kind::Float, 0, 10, 0, 0.01f, "" },
        { "mixOsc1",    "Mixer Osc 1",     Kind::Float, 0, 10, 7, 0.01f, "" },
        { "mixOsc2",    "Mixer Osc 2",     Kind::Float, 0, 10, 0, 0.01f, "" },
        { "mixNoise",   "Mixer Noise",     Kind::Float, 0, 10, 0, 0.01f, "" },
        // ---- off-faceplate options (neutral by default, except the age) ----
        { "ageYear",    "Unit Age (year)", Kind::Float, 1979, 2026, 1983, 1, "" },
        { "masterTune", "Master Tune (cents)", Kind::Float, -100, 100, 0, 0.1f, "" },
        { "velocity",   "Velocity Amount", Kind::Float, 0, 1, 0, 0.01f, "" },
        { "outOfRange", "Out-of-range Notes", Kind::Choice, 0, 1, 0, 1, "Ignore|Fold octaves" },
        // ---- SERVICE trimmers (defaults = nominal values) ----
        { "svRange1",   "Range 1 (R58) Hz",     Kind::Float, 42.3f, 45.0f, 43.6535f, 0.0001f, "" },
        { "svScale1",   "Scale 1 (R54)",        Kind::Float, 0.97f, 1.03f, 1, 0.0005f, "" },
        { "svHiEnd1",   "Osc 1 Hi-End (R97) cents", Kind::Float, -50, 50, 0, 0.1f, "" },
        { "svRange2",   "Range 2 (R51) Hz",     Kind::Float, 42.3f, 45.0f, 43.6535f, 0.0001f, "" },
        { "svScale2",   "Scale 2 (R48)",        Kind::Float, 0.97f, 1.03f, 1, 0.0005f, "" },
        { "svHiEnd2",   "Osc 2 Hi-End (R72) cents", Kind::Float, -50, 50, 0, 0.1f, "" },
        { "svOctave",   "Octave (R155) cents",  Kind::Float, -50, 50, 0, 0.1f, "" },
        { "svKbdScale", "Keyboard Scale (R24) V", Kind::Float, 2.45f, 2.7f, 31.0f / 12.0f, 0.0001f, "" },
        { "svVca",      "VCA (R139)",           Kind::Float, -0.05f, 0.05f, 0, 0.0005f, "" },
    };
    return v;
}
inline bool isOption (const char* id) { return ! std::strcmp (id, "ageYear") || ! std::strcmp (id, "masterTune") || ! std::strcmp (id, "velocity") || ! std::strcmp (id, "outOfRange"); }
inline bool isService (const char* id) { return std::strncmp (id, "sv", 2) == 0 && id[2] >= 'A' && id[2] <= 'Z'; }
} // namespace pid

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : pid::all())
    {
        const juce::ParameterID id { s.id, 1 };
        switch (s.kind)
        {
            case pid::Kind::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, s.name, juce::NormalisableRange<float> (s.lo, s.hi, s.step), s.def));
                break;
            case pid::Kind::Choice:
            {
                juce::StringArray c = juce::StringArray::fromTokens (s.choices, "|", "");
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, s.name, c, (int) s.def));
                break;
            }
            case pid::Kind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (id, s.name, s.def > 0.5f));
                break;
        }
    }
    return layout;
}
