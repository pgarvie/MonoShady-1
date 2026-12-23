# MonoShady-1 — version 0.1.2

A monophonic analog-style synthesizer plugin (VST3 / Standalone, JUCE 8 + CMake) by PLEXIS Labs,
inspired by a 1979 32-key monosynth from the same family as the MegaGamma-1 (circuit documentation
only: the instrument's brand and model names never appear in the plugin or its interface).
Circuit-faithful modelling; where the owner's manual and the service-manual circuit disagree, the circuit wins.

## Build
- Windows (CI): see `.github/workflows/build.yml` — DSP tests run first (`-DMS1_TESTS_ONLY=ON`), then
  `cmake -S . -B build -A x64` and `cmake --build build --config Release --target MonoShady1_VST3`.
- Local DSP tests: `g++ -std=c++20 -O2 -ISource/DSP Tests/dsp_tests.cpp -o dsp_tests && ./dsp_tests` (78 checks; also clean under ASan/UBSan).
- Tools: `-DMS1_BUILD_TOOLS=ON` adds `ms1_screenshot` (offscreen UI PNG) and `ms1_smoke` (all presets finite/audible/bounded, state round trip).

## Instrument
- Keyboard F2–C5 (32 keys, MIDI 41–72), low-note priority, linear glide (5 ms – 2.3 s) with track-and-hold. Notes outside the range are ignored (option: fold octaves).
- Pitch wheel ±7 st (also host pitch bend), Mod wheel (also CC 1), Tune ±3 st.
- Two oscillators: Octave 32'/16'/8' and Waveform (saw / pulse) are shared; OSC 1 square 50 %, OSC 2 pulse 85 %. Interval knob, Sync Off / On / Contoured (the contour sweeps OSC 2 up to 4 octaves, scaled by the filter Amt slider).
- Mixer (Osc 1, Osc 2, Noise) with overdrive in the upper half of the sliders. Pink noise.
- 24 dB ladder filter: cutoff (11 octaves, 740 Hz centred), emphasis up to self-oscillation, keyboard track 0–1, contour amount (6.3 oct), LFO to filter (4 oct).
- Contour: one retriggerable ASR for VCA, filter and contoured sync. Attack 4 ms – 6 s, Decay 10 ms – 20 s, Sustain Out/In, VCA Contour/Keyed/Bypass.
- LFO 0.3–31 Hz (triangle / square / random S&H), to oscillators (18 st) and filter, scaled by the Mod wheel; Auto Trig retriggers the contour at the LFO rate.
- Quality: PolyBLEP oscillators, 2× oversampled sources + filter, stable self-oscillation.

## Panels
- **PRESETS** bar: Init + 19 factory patches transcribed from the owner's manual sound charts, and user presets (`*.ms1preset`, in your user application-data folder under PLEXIS Labs/MonoShady-1/Presets).
- **OPTIONS** (neutral by default): Age/Drift (1979–2026, default 1983), Master Tune, Velocity amount, out-of-range notes (Ignore / Fold octaves).
- **SERVICE**: the nine trimmers of the service manual (Range 1/2, Scale 1/2, Osc 1/2 Hi-End, Octave, Keyboard Scale, VCA) at nominal values + "Reset to nominal".

## Notes / known caveats
- Factory preset transcription is approximate (about ±1 graduation, switch positions read from the chart dots): verify by ear.
- Two charts ("Poly S&H" and "Tremolo") process an external audio input in the original; the plugin has no Audio In, so they use OSC 1 as a stand-in source.
- Charts with the mod wheel drawn partly raised (Bass I "Humanizer", Violin, Bassoon, Flute, the two interfacing charts) set the Mod wheel to a small value of my choosing.
- The Interval knob maps UNISON at 1/6 and OCTAVE at 5/6 of its travel (as printed on the panel): −3…+15 st (×48/18 with Sync). This is a modelling hypothesis.
- Keyboard Scale trimmer defaults to exactly 31/12 V (2.5833 V) instead of the manual's 2.58 V (≈4 cents at C5).
- Contour ramps are linear (U12A integrator with constant currents in the schematic); the MG-1 contour is a different, RC-based circuit.
- Modelling hypotheses H1–H8 are listed in the specification document.
- Never abbreviate the product name in the UI; original-instrument references belong in documentation only.
