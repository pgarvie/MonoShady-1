// MonoShady-1 - DSP core tests (no JUCE). Synthetic signals only.
#include "../Source/DSP/Engine.h"
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace ms;
static int g_fail = 0, g_pass = 0;
#define CHECK(name, cond, ...)                                                       \
    do {                                                                              \
        const bool ok_ = (cond);                                                      \
        std::printf ("[%s] %s  ", ok_ ? "PASS" : "FAIL", name);                       \
        std::printf (__VA_ARGS__); std::printf ("\n");                                \
        ok_ ? ++g_pass : ++g_fail;                                                    \
    } while (0)

// ---------- helpers ----------
static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * 3.14159265358979323846 / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
}
static std::vector<double> powerSpectrum (const std::vector<float>& x, size_t start, size_t n)
{
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * 3.14159265358979323846 * (double) i / (double) n);
        a[i] = (double) x[start + i] * w;
    }
    fft (a);
    std::vector<double> p (n / 2);
    for (size_t i = 0; i < n / 2; ++i) p[i] = std::norm (a[i]);
    return p;
}
// positive-going zero crossings with linear interpolation -> frequency
static double zeroCrossFreq (const std::vector<float>& x, double fs, size_t from = 0)
{
    double first = -1, last = -1; int cnt = 0;
    for (size_t i = from + 1; i < x.size(); ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + (double) (-x[i - 1]) / (double) (x[i] - x[i - 1]);
            if (first < 0) first = t; else ++cnt;
            last = t;
        }
    return cnt > 0 ? (double) cnt * fs / (last - first) : 0.0;
}
static std::vector<float> render (Engine& e, int n)
{
    std::vector<float> o ((size_t) n);
    for (int i = 0; i < n; i += 480) e.process (o.data() + i, std::min (480, n - i));
    return o;
}
static double rms (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (b - a));
}
static Params openParams()
{
    Params p; p.mixOsc1 = 1; p.vcaMode = 2; p.cutoff = 1.0f; p.kbdTrack = 0; p.masterVolume = 0.75f;
    p.octave = 0; p.ageYear = 1979.0f; return p;
}
static bool finiteAll (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static void settle (Engine& e, const Params& p, int n = 4800) { e.setParams (p); render (e, n); }

// ---------- tests ----------
static void testKeyboard()
{
    Service s;
    CHECK ("key voltage F2", std::fabs (Engine::keyVoltage (41, s)) < 1e-6, "%.4f V", Engine::keyVoltage (41, s));
    CHECK ("key voltage C5", std::fabs (Engine::keyVoltage (72, s) - 31.0 / 12.0) < 1e-5, "%.4f V (31/12 = 2.5833; manual: 2.58)", Engine::keyVoltage (72, s));
    Keyboard k;
    k.noteOn (60, 1); k.noteOn (50, 1); k.noteOn (55, 1);
    CHECK ("low-note priority", k.priorityKey() == 50 - kLowNote, "key %d", k.priorityKey());
    k.noteOff (50);
    CHECK ("fallback to lowest held", k.priorityKey() == 55 - kLowNote, "key %d", k.priorityKey());
    k.noteOff (55); k.noteOff (60);
    CHECK ("hold last priority key when released", k.priorityKey() == 60 - kLowNote && ! k.anyHeld(), "key %d", k.priorityKey());
    CHECK ("note 40 ignored", ! k.noteOn (40, 1) && ! k.anyHeld(), "below range");
    CHECK ("note 73 ignored", ! k.noteOn (73, 1) && ! k.anyHeld(), "above range");
}

// osc: 1 or 2 ; oct: 0 = 32', 1 = 16', 2 = 8'
static double measureOsc (double fs, int note, int osc, int oct)
{
    Engine e; e.prepare (fs);
    Params p = openParams(); p.octave = oct;
    if (osc == 2) { p.mixOsc1 = 0; p.mixOsc2 = 1; }
    e.setParams (p); e.noteOn (note, 100);
    auto x = render (e, (int) (fs * 0.8));
    return zeroCrossFreq (x, fs, (size_t) (0.2 * fs));
}
static void testPitch()
{
    const double F = 43.6535;
    double worst = 0;
    for (int note : { 41, 45, 53, 60, 69, 72 })
        for (int oct = 0; oct < 3; ++oct)
            for (int osc = 1; osc <= 2; ++osc)
            {
                const double want = F * std::pow (2.0, oct + (note - 41) / 12.0);
                worst = std::max (worst, std::fabs (measureOsc (48000, note, osc, oct) / want - 1.0));
            }
    CHECK ("OSC1/OSC2 pitch, 6 keys x 3 octaves x 2 sources", worst < 0.003, "worst error %.4f %%", worst * 100);
    const double a1 = measureOsc (48000, 45, 1, 0), a2 = measureOsc (48000, 69, 1, 0);
    CHECK ("32': low A 55 Hz / high A 220 Hz", std::fabs (a1 - 55) < 0.2 && std::fabs (a2 - 220) < 0.7, "%.2f / %.2f", a1, a2);
    double sr = 0;
    for (double fs : { 44100.0, 96000.0, 192000.0 }) sr = std::max (sr, std::fabs (measureOsc (fs, 57, 1, 1) / measureOsc (48000, 57, 1, 1) - 1.0));
    CHECK ("pitch identical at 44.1/96/192 kHz", sr < 0.003, "max deviation %.4f %%", sr * 100);
}

static void testTuning()
{
    Engine e; e.prepare (48000);
    Params p = openParams(); settle (e, p); e.noteOn (53, 100); render (e, 4800);
    const float f0 = e.osc1Frequency();
    auto st = [&] { return 12.0 * std::log2 (e.osc1Frequency() / f0); };
    p.tune = 1.0f; settle (e, p);  CHECK ("Tune +3 semitones", std::fabs (st() - 3.0) < 0.01, "%.3f st", st());
    p.tune = -1.0f; settle (e, p); CHECK ("Tune -3 semitones", std::fabs (st() + 3.0) < 0.01, "%.3f st", st());
    p.tune = 0; p.pitchWheel = 1.0f; settle (e, p); CHECK ("Pitch wheel +7 semitones", std::fabs (st() - 7.0) < 0.01, "%.3f st", st());
    p.pitchWheel = 0; e.setPitchBend (-1.0f); settle (e, p); CHECK ("Host pitch bend -7 semitones", std::fabs (st() + 7.0) < 0.01, "%.3f st", st());
    e.setPitchBend (0); p.interval = 1.0f / 6.0f + 7.0f / 18.0f; settle (e, p);
    double iv = 12.0 * std::log2 (e.osc2Frequency() / e.osc1Frequency());
    CHECK ("Interval 7 st above unison = perfect fifth (sync off)", std::fabs (iv - 7.0) < 0.01, "%.3f st", iv);
    p.interval = 1.0f; settle (e, p); iv = 12.0 * std::log2 (e.osc2Frequency() / e.osc1Frequency());
    CHECK ("Interval full = +15 st (sync off)", std::fabs (iv - 15.0) < 0.01, "%.3f st", iv);
    p.interval = 1.0f / 6.0f + 0.25f; p.sync = 1; settle (e, p); iv = 12.0 * std::log2 (e.osc2Frequency() / e.osc1Frequency());
    CHECK ("Interval +1/4 travel with sync = 12 st (H2: 48 st span)", std::fabs (iv - 12.0) < 0.01, "%.3f st", iv);
    p.interval = 1.0f / 6.0f; p.sync = 0; p.masterTuneCents = 50; settle (e, p);
    CHECK ("Master Tune +50 cents", std::fabs (st() - 0.5) < 0.01, "%.3f st", st());
}

static void testGlide()
{
    for (auto [pot, expect] : { std::pair<float, double> { 1.0f, 2.3 }, { 0.0f, 0.005 } })
    {
        Engine e; e.prepare (48000);
        Params p = openParams(); p.glide = pot; e.setParams (p);
        e.noteOn (41, 100); render (e, 48000);
        e.noteOn (72, 100); e.noteOff (41);
        double t90 = -1; const double target = 31.0 / 12.0;
        for (int i = 0; i < (int) (4 * 48000 / kChunk) && t90 < 0; ++i)
        {
            std::vector<float> tmp (kChunk); e.process (tmp.data(), kChunk);
            if (e.currentVoltage() >= 0.9 * target) t90 = (double) (i + 1) * kChunk / 48000.0;
        }
        CHECK ("glide time to 90 %", std::fabs (t90 / expect - 1.0) < 0.15, "pot %.1f: %.4f s (spec %.3f s)", pot, t90, expect);
    }
    Engine e; e.prepare (48000); Params p = openParams(); e.setParams (p); e.noteOn (60, 100); render (e, 4800); e.noteOff (60); render (e, 48000);
    CHECK ("pitch held after release (track and hold)", std::fabs (e.currentVoltage() - 19.0 / 12.0) < 1e-3, "%.4f V", e.currentVoltage());
}

static void testWaveforms()
{
    ToneSources t; t.reset();
    const float inc1 = 0.0123f; double sq = 0, pu = 0, saw = 0; const int N = 200000;
    for (int i = 0; i < N; ++i)
    {
        auto o = t.tick (inc1, 0.0371f, false);
        sq += o.ts1Sq; pu += (o.ts2Pulse > 0 ? 1.0 : 0.0); saw += o.ts1Saw;
    }
    CHECK ("OSC1 square duty 50 %", std::fabs (sq / N) < 0.01, "mean %.4f", sq / N);
    CHECK ("OSC2 pulse duty 85 %", std::fabs (pu / N - 0.85) < 0.005, "duty %.4f", pu / N);
    CHECK ("OSC1 saw mean zero", std::fabs (saw / N) < 0.01, "mean %.4f", saw / N);
    t.reset();
    std::vector<float> w ((size_t) 20000);
    const float i1 = 0.01f, i2 = 0.0237f;
    for (auto& v : w) v = t.tick (i1, i2, true).ts2Saw;
    double num = 0, d1 = 0, d2 = 0; const int lag = 100;
    for (size_t i = 2000; i + lag < w.size() - 100; ++i) { num += w[i] * w[i + lag]; d1 += w[i] * w[i]; d2 += w[i + lag] * w[i + lag]; }
    CHECK ("sync locks OSC2 to OSC1 period", num / std::sqrt (d1 * d2) > 0.98, "autocorr at OSC1 period %.4f", num / std::sqrt (d1 * d2));
    t.reset(); int pulseHigh = 0;
    for (int i = 0; i < 20000; ++i) pulseHigh += t.tick (0.02f, 0.004f, true).ts2Pulse > 0.5f;
    // OSC2 phase only reaches 0.2 before each reset: high from 0.15 to 0.2 = 25 % of the time (expected, not a bug)
    CHECK ("slower OSC2 under sync: pulse truncated (25 % high)", std::fabs (pulseHigh / 20000.0 - 0.25) < 0.02, "%.3f", pulseHigh / 20000.0);
}

static double aliasDb (bool oversampled, double f0)
{
    const double fs = 48000; ToneSources t; t.reset(); Decimator2x dec;
    std::vector<float> x (65536 + 256);
    for (auto& v : x)
    {
        if (oversampled) { const float a = t.tick ((float) (f0 / (2 * fs)), 0.02f, false).ts1Saw, b = t.tick ((float) (f0 / (2 * fs)), 0.02f, false).ts1Saw; v = dec.push2 (a, b); }
        else v = t.tick ((float) (f0 / fs), 0.02f, false).ts1Saw;
    }
    auto P = powerSpectrum (x, 128, 65536); const double binHz = fs / 65536.0; double fund = 0, alias = 0;
    for (size_t i = 1; i < P.size(); ++i)
    {
        const double f = (double) i * binHz, h = std::round (f / f0);
        if (h >= 1 && std::fabs (f - h * f0) < 6 * binHz) { if (h == 1) fund += P[i]; } else if (f < 16000.0) alias += P[i];   // audible band
    }
    return 10 * std::log10 (alias / fund);
}
static void testAliasing()
{
    double naive = 0; { const double fs = 48000, f0 = 3137.0; std::vector<float> n (65536 + 64); double ph = 0;
      for (auto& v : n) { ph += f0 / fs; ph -= std::floor (ph); v = (float) (1 - 2 * ph); }
      auto Q = powerSpectrum (n, 32, 65536); double fu = 0, al = 0; const double binHz = fs / 65536.0;
      for (size_t i = 1; i < Q.size(); ++i) { const double f = (double) i * binHz, h = std::round (f / f0); if (h >= 1 && std::fabs (f - h * f0) < 6 * binHz) { if (h == 1) fu += Q[i]; } else al += Q[i]; }
      naive = 10 * std::log10 (al / fu); }
    const double a1 = aliasDb (false, 3137.0), a2 = aliasDb (true, 3137.0), a3 = aliasDb (true, 1760.0);
    std::printf ("       (naive saw %.1f dB, polyBLEP 1x %.1f dB)\n", naive, a1);
    CHECK ("saw alias level < 16 kHz, polyBLEP at 2x (3.1 kHz)", a2 < -50, "alias/fund = %.1f dB", a2);
    CHECK ("saw alias level < 16 kHz, polyBLEP at 2x (1.76 kHz)", a3 < -50, "alias/fund = %.1f dB", a3);
}

static void testNoise()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        PinkNoise n; n.prepare ((float) fs);
        const size_t N = 1 << 15, blocks = 60;
        std::vector<double> acc (N / 2, 0.0);
        for (size_t b = 0; b < blocks; ++b)
        {
            std::vector<float> x (N); for (auto& v : x) v = n.tick();
            auto P = powerSpectrum (x, 0, N); for (size_t i = 0; i < N / 2; ++i) acc[i] += P[i];
        }
        // slope: regress dB over log2(f) between 100 Hz and 8 kHz in octave bands
        auto band = [&] (double f0, double f1) { double s = 0; int c = 0; for (size_t i = 1; i < N / 2; ++i) { const double f = (double) i * fs / N; if (f >= f0 && f < f1) { s += acc[i]; ++c; } } return 10 * std::log10 (s); };
        const double b1 = band (100, 200), b2 = band (800, 1600), b3 = band (6400, 8000 - 1);
        // energy per octave in a pink spectrum is constant; compare band energies per octave
        const double w3 = std::log2 (8000.0 / 6400.0);
        const double e1 = b1, e2 = b2, e3 = b3 - 10 * std::log10 (w3);
        CHECK ("noise is pink (equal energy per octave)", std::fabs (e1 - e2) < 1.0 && std::fabs (e2 - e3) < 1.2, "fs %.0f: %.2f / %.2f / %.2f dB", fs, e1, e2, e3);
    }
}

static double ladderGain (double fc, double f, double k, double fs)
{
    Ladder l; l.setCoeffs ((float) fc, (float) k, (float) fs);
    const int N = (int) (fs * 0.5); double acc = 0; int cnt = 0;
    for (int i = 0; i < N; ++i)
    {
        const float y = l.process (0.001f * (float) std::sin (2 * 3.14159265358979 * f * i / fs));
        if (i > N / 2) { acc += (double) y * y; ++cnt; }
    }
    return std::sqrt (acc / cnt) / (0.001 / std::sqrt (2.0));
}
static void testFilter()
{
    const double fs = 96000, fc = 1000;
    const double g4 = 20 * std::log10 (ladderGain (fc, 4000, 0, fs)), g8 = 20 * std::log10 (ladderGain (fc, 8000, 0, fs));
    CHECK ("filter slope >= 22 dB/oct", g4 - g8 > 22.0, "%.1f dB/oct (4k -> 8k)", g4 - g8);
    for (double k : { 1.0, 2.0, 3.0 })
    {
        const double g = ladderGain (5000, 100, k, fs);
        CHECK ("passband loss 1/(1+k)", std::fabs (g * (1 + k) - 1.0) < 0.05, "k=%.0f gain %.3f (want %.3f)", k, g, 1 / (1 + k));
    }
    // self-oscillation: kick then silence
    for (double fcO : { 200.0, 660.0, 3000.0 })
    {
        Ladder l; l.setCoeffs ((float) fcO, 6.25f, (float) fs);
        std::vector<float> x; float peak = 0; bool fin = true;
        for (int i = 0; i < (int) (fs * 3); ++i)
        {
            const float y = l.process (i == 0 ? 0.1f : 0.0f);
            if (i > (int) (fs * 2)) { x.push_back (y); peak = std::max (peak, std::fabs (y)); }
            fin = fin && std::isfinite (y);
        }
        const double fo = zeroCrossFreq (x, fs);
        CHECK ("self-oscillation frequency = cutoff, bounded", fin && peak > 0.05f && peak < 2.0f && std::fabs (fo / fcO - 1.0) < 0.03, "fc %.0f: f %.1f Hz, peak %.3f", fcO, fo, peak);
    }
}

static void testOversampler()
{
    Oversampler2x os; double fs = 48000;
    std::vector<float> y; const int N = 8000; const double f = 1000;
    for (int i = 0; i < N; ++i) y.push_back (os.process ((float) std::sin (2 * 3.14159265358979 * f * i / fs), [] (float v) { return v; }));
    CHECK ("oversampler passband gain 1 kHz", std::fabs (rms (y, 4000, 8000) * std::sqrt (2.0) - 1.0) < 0.01, "gain %.4f", rms (y, 4000, 8000) * std::sqrt (2.0));
    Oversampler2x o2; std::vector<float> z; // alias test: tanh-driven 15 kHz
    for (int i = 0; i < N; ++i) z.push_back (o2.process ((float) (3 * std::sin (2 * 3.14159265358979 * 15000.0 * i / fs)), [] (float v) { return std::tanh (v); }));
    auto P = powerSpectrum (z, 2048, 4096); double mx = 0, tot = 0; const double bin = fs / 4096;
    for (size_t i = 0; i < P.size(); ++i) { mx = std::max (mx, P[i]); }
    // 3rd harmonic of 15 kHz (45 kHz) folds to 3 kHz at 1x: must be strongly reduced
    double h3 = 0; for (int d = -3; d <= 3; ++d) h3 = std::max (h3, P[(size_t) (3000 / bin + d)]);
    (void) tot;
    CHECK ("oversampled tanh: folded 3rd harmonic suppressed", 10 * std::log10 (h3 / mx) < -35, "%.1f dB rel. fundamental", 10 * std::log10 (h3 / mx));
}


// ---------- contour (H1: linear ramps) ----------
static double contourTime (float attackPot, float decayPot, bool rising, float level, bool sustainIn = true)
{
    const float fs = 48000; Contour c; c.reset(); c.setTimes (attackPot, decayPot, fs);
    int n = 0;
    if (rising) { while (c.tick (true, sustainIn) < level && n < (int) (10 * fs)) ++n; }
    else { while (c.tick (true, true) < 1.0f && n < (int) (10 * fs)) {} n = 0; while (c.tick (false, true) > level && n < (int) (30 * fs)) ++n; }
    return (double) n / fs;
}
static void testContour()
{
    const double a0 = contourTime (0, 0, true, 1.0f), a1 = contourTime (1, 0, true, 1.0f);
    CHECK ("attack 4 ms .. 6 s", std::fabs (a0 - 0.004) < 0.0006 && std::fabs (a1 / 6.0 - 1) < 0.01, "%.4f s / %.3f s", a0, a1);
    const double d0 = contourTime (0, 0, false, 0.0f), d1 = contourTime (0, 1, false, 0.0f);
    CHECK ("decay 10 ms .. 20 s", std::fabs (d0 - 0.010) < 0.0008 && std::fabs (d1 / 20.0 - 1) < 0.01, "%.4f s / %.3f s", d0, d1);
    const double half = contourTime (0.8f, 0, true, 0.5f), full = contourTime (0.8f, 0, true, 1.0f);
    CHECK ("attack ramp is linear (H1)", std::fabs (half / full - 0.5) < 0.01, "t(50%%)/t(100%%) = %.3f", half / full);
    const double dh = contourTime (0, 0.8f, false, 0.5f), df = contourTime (0, 0.8f, false, 0.0f);
    CHECK ("decay ramp is linear (H1)", std::fabs (dh / df - 0.5) < 0.01, "t(50%%)/t(100%%) = %.3f", dh / df);
    Contour c; c.reset(); c.setTimes (0.8f, 0.8f, 48000);
    for (int i = 0; i < 20000; ++i) c.tick (true, true);
    for (int i = 0; i < 3000; ++i) c.tick (false, true);
    const float lower = c.value(); c.tick (true, true);
    CHECK ("re-trigger resumes from the present level", lower > 0.0f && c.value() >= lower, "%.3f -> %.3f", lower, c.value());
    Contour s; s.reset(); s.setTimes (0, 0.0f, 48000); float last = 0; for (int i = 0; i < 4800; ++i) last = s.tick (true, false);
    CHECK ("Sustain OUT: falls right after the peak", last < 0.01f, "level %.3f after 100 ms", last);
    Contour h; h.reset(); h.setTimes (0, 0.5f, 48000); float lh = 0; for (int i = 0; i < 48000; ++i) lh = h.tick (true, true);
    CHECK ("Sustain IN: stays at 100 % while held", lh > 0.999f, "level %.4f", lh);
}

static void testLfo()
{
    CHECK ("LFO rate range 0.3 .. 31 Hz", std::fabs (Lfo::rateHz (0) - 0.3) < 1e-4 && std::fabs (Lfo::rateHz (1) - 31.0) < 1e-3, "%.3f / %.3f Hz", Lfo::rateHz (0), Lfo::rateHz (1));
    Lfo l; l.prepare (48000);
    int edges = 0; bool prev = l.squareHigh(); float mn = 9, mx = -9;
    for (int i = 0; i < 48000 * 10 / kChunk; ++i) { l.advance (0.5f, 0, kChunk); if (l.squareHigh() && ! prev) ++edges; prev = l.squareHigh(); mn = std::min (mn, l.value()); mx = std::max (mx, l.value()); }
    CHECK ("LFO 3 Hz: ~30 cycles in 10 s, triangle +-0.5", edges >= 29 && edges <= 32 && mn < -0.48f && mx > 0.48f, "%d cycles, %.2f..%.2f", edges, mn, mx);
    Lfo q; q.prepare (48000); float a = 9, b = -9; for (int i = 0; i < 3000; ++i) { q.advance (0.5f, 1, kChunk); a = std::min (a, q.value()); b = std::max (b, q.value()); }
    CHECK ("LFO square swings 0..1", a == 0.0f && b == 1.0f, "%.1f..%.1f", a, b);
    Lfo r; r.prepare (48000); int changes = 0; float lastv = 99, rmn = 9, rmx = -9;
    for (int i = 0; i < 48000 * 10 / kChunk; ++i) { r.advance (0.5f, 2, kChunk); if (r.value() != lastv) { ++changes; lastv = r.value(); } rmn = std::min (rmn, r.value()); rmx = std::max (rmx, r.value()); }
    CHECK ("Random: held between edges, bounded +-0.5", changes < 80 && changes > 20 && rmn >= -0.5f && rmx <= 0.5f && rmx - rmn > 0.3f, "%d changes, %.2f..%.2f", changes, rmn, rmx);
}

static double fcRatio (Params p, int note, int note2 = -1)
{
    Engine e; e.prepare (96000); e.setParams (p); e.noteOn (note, 100); render (e, 9600);
    const double f1 = e.filterCutoffHz();
    if (note2 < 0) return f1;
    e.noteOff (note); e.noteOn (note2, 100); render (e, 96000);
    return e.filterCutoffHz() / f1;
}
static void testEngineFilter()
{
    Params p = openParams(); p.cutoff = 0.5f;
    const double c = fcRatio (p, 53);
    CHECK ("filter centred: 740 Hz", std::fabs (c / 740.0 - 1) < 0.01, "%.1f Hz", c);
    p.cutoff = 0.0f; const double lo = fcRatio (p, 53); p.cutoff = 1.0f; const double hi = fcRatio (p, 53);
    CHECK ("filter range 11 octaves", std::fabs (std::log2 (hi / lo) - 11.0) < 0.05, "%.2f oct (%.1f .. %.0f Hz)", std::log2 (hi / lo), lo, hi);
    p.cutoff = 0.5f; p.kbdTrack = 1.0f;
    const double tr = fcRatio (p, 53, 65);
    CHECK ("keyboard track 1 = 1 oct/oct (H5)", std::fabs (tr - 2.0) < 0.02, "ratio %.3f", tr);
    p.kbdTrack = 0.5f; const double tr2 = fcRatio (p, 53, 65);
    CHECK ("keyboard track 0.5 = half", std::fabs (tr2 - std::sqrt (2.0)) < 0.02, "ratio %.3f", tr2);
    p.kbdTrack = 0; p.cutoff = 0.2f; p.contourAmt = 1.0f; p.vcaMode = 1; p.attack = 0; p.decay = 0.5f;
    Engine e; e.prepare (96000); e.setParams (p); e.noteOn (53, 100); render (e, 48000);
    const double base = 740.0 * std::exp2 (-3.3);
    CHECK ("contour amount: 6.3 octaves", std::fabs (std::log2 (e.filterCutoffHz() / base) - 6.3) < 0.05, "%.2f oct", std::log2 (e.filterCutoffHz() / base));
    p.contourAmt = 0; p.modVcf = true; p.lfoRate = 0.5f; p.modWheel = 1.0f; p.lfoWave = 0;
    Engine m; m.prepare (96000); m.setParams (p); m.noteOn (53, 100); render (m, 24000);
    double mn = 1e9, mxv = 0; std::vector<float> b (16);
    for (int i = 0; i < 96000 * 4 / 16; ++i) { m.process (b.data(), 16); mn = std::min (mn, (double) m.filterCutoffHz()); mxv = std::max (mxv, (double) m.filterCutoffHz()); }
    CHECK ("LFO to filter: 4 octaves at full wheel", std::fabs (std::log2 (mxv / mn) - 4.0) < 0.1, "%.2f oct", std::log2 (mxv / mn));
    p.modVcf = false; p.modOsc = true;
    Engine o; o.prepare (48000); o.setParams (p); o.noteOn (53, 100); render (o, 12000); mn = 1e9; mxv = 0;
    for (int i = 0; i < 48000 * 4 / 16; ++i) { o.process (b.data(), 16); mn = std::min (mn, (double) o.osc1Frequency()); mxv = std::max (mxv, (double) o.osc1Frequency()); }
    CHECK ("LFO to oscillators: 18 semitones at full wheel", std::fabs (12 * std::log2 (mxv / mn) - 18.0) < 0.3, "%.2f st", 12 * std::log2 (mxv / mn));
    p.modWheel = 0; Engine z; z.prepare (48000); z.setParams (p); z.noteOn (53, 100); render (z, 12000); mn = 1e9; mxv = 0;
    for (int i = 0; i < 48000 * 2 / 16; ++i) { z.process (b.data(), 16); mn = std::min (mn, (double) z.osc1Frequency()); mxv = std::max (mxv, (double) z.osc1Frequency()); }
    CHECK ("mod wheel at 0 = no modulation", mxv / mn < 1.0001, "ratio %.5f", mxv / mn);
    // self-oscillation of the whole engine at centred cutoff
    Params s; s.mixNoise = 0.0f; s.vcaMode = 2; s.cutoff = 0.5f; s.emphasis = 1.0f; s.ageYear = 1979.0f; s.masterVolume = 0.75f;
    Engine so; so.prepare (48000); so.setParams (s); so.noteOn (53, 100);
    auto x = render (so, 48000 * 4);
    const double fo = zeroCrossFreq (x, 48000, 48000 * 3), pk = [&] { float m = 0; for (size_t i = 48000 * 3; i < x.size(); ++i) m = std::max (m, std::fabs (x[i])); return (double) m; }();
    CHECK ("emphasis max: self-oscillates near 740 Hz, bounded", finiteAll (x) && std::fabs (fo / 740.0 - 1) < 0.04 && pk > 0.01 && pk <= 1.0001, "%.1f Hz, peak %.3f", fo, pk);
}

static void testSync()
{
    auto f2 = [&] (int sync, float amt) {
        Engine e; e.prepare (48000);
        Params p = openParams(); p.mixOsc1 = 0; p.mixOsc2 = 1; p.sync = sync; p.contourAmt = amt; p.vcaMode = 2; p.attack = 0; p.decay = 0.5f; p.sustainIn = true;
        e.setParams (p); e.noteOn (41, 100);
        auto x = render (e, 48000);
        return zeroCrossFreq (x, 48000, 24000);
    };
    const double a = f2 (1, 1.0f), b = f2 (2, 1.0f), c = f2 (2, 0.5f), d = f2 (2, 0.0f);
    CHECK ("sync ON: OSC2 follows OSC1 period", std::fabs (a / 43.6535 - 1) < 0.02, "%.2f Hz", a);
    CHECK ("contoured sync, Amt max: OSC2 swept up 4 octaves (H7)", std::fabs (b / (43.6535 * 16) - 1) < 0.03, "%.1f Hz (want %.1f)", b, 43.6535 * 16);
    CHECK ("contoured sync, Amt half: 2 octaves", std::fabs (c / (43.6535 * 4) - 1) < 0.03, "%.1f Hz (want %.1f)", c, 43.6535 * 4);
    CHECK ("contoured sync, Amt 0: no sweep", std::fabs (d / 43.6535 - 1) < 0.02, "%.2f Hz", d);
}

static void testEngine()
{
    // VCA modes
    Params p = openParams(); p.mixOsc1 = 1; p.cutoff = 0.8f;
    { Engine e; e.prepare (48000); p.vcaMode = 1; e.setParams (p); e.noteOn (53, 100); auto x = render (e, 24000); e.noteOff (53); auto y = render (e, 24000);
      CHECK ("Keyed: sounds while held, silent after release", rms (x, 12000, 24000) > 0.02 && rms (y, 12000, 24000) < 1e-4, "%.4f / %.6f", rms (x, 12000, 24000), rms (y, 12000, 24000)); }
    { Engine e; e.prepare (48000); p.vcaMode = 2; e.setParams (p); auto x = render (e, 24000);
      CHECK ("Bypass: VCA always open (drone without a key)", rms (x, 12000, 24000) > 0.02, "%.4f", rms (x, 12000, 24000)); }
    { Engine e; e.prepare (48000); p.vcaMode = 0; p.attack = 0; p.decay = 0.3f; p.sustainIn = false; e.setParams (p); e.noteOn (53, 100); auto x = render (e, 96000);
      CHECK ("Contour VCA, Sustain OUT: percussive decay", rms (x, 2000, 6000) > 4 * rms (x, 90000, 96000) && rms (x, 2000, 6000) > 0.02, "%.4f -> %.4f", rms (x, 2000, 6000), rms (x, 90000, 96000)); }
    { Engine e; e.prepare (48000); p.vcaMode = 0; p.sustainIn = true; p.attack = 0.5f; e.setParams (p); e.noteOn (53, 100); auto x = render (e, 96000);
      CHECK ("Contour VCA, Sustain IN: slow attack then holds", rms (x, 0, 2400) < 0.5 * rms (x, 90000, 96000) && rms (x, 90000, 96000) > 0.02, "%.4f -> %.4f", rms (x, 0, 2400), rms (x, 90000, 96000)); }
    { Engine e; e.prepare (48000); p.vcaMode = 0; p.attack = 0; p.decay = 0.1f; p.sustainIn = false; p.autoTrig = true; p.lfoRate = 0.6f; e.setParams (p); auto x = render (e, 96000);
      CHECK ("Auto Trig: contour retriggers at the LFO rate without a key", rms (x, 48000, 96000) > 0.01, "rms %.4f", rms (x, 48000, 96000)); }
    { Engine e; e.prepare (48000); p.autoTrig = false; p.vcaMode = 1; e.setParams (p); e.noteOn (40, 100); e.noteOn (73, 100); auto x = render (e, 24000);
      CHECK ("notes outside F..C ignored", rms (x, 12000, 24000) < 1e-4, "rms %.6f", rms (x, 12000, 24000)); }
    // overdrive: output grows less than proportionally above the middle of the slider
    auto lvl = [&] (float m) { Engine e; e.prepare (48000); Params q = openParams(); q.mixOsc1 = m; q.cutoff = 0.7f; q.masterVolume = 0.5f; e.setParams (q); e.noteOn (53, 100); auto x = render (e, 24000); return rms (x, 12000, 24000); };
    const double l10 = lvl (1.0f), l5 = lvl (0.5f), l2 = lvl (0.2f);
    CHECK ("mixer: clean at low levels", std::fabs ((l5 / l2) / 2.5 - 1) < 0.1, "x2.5 slider -> x%.2f", l5 / l2);
    CHECK ("mixer: overdrive (compression) at the top", l10 / l5 < 1.95, "x2 slider -> x%.2f", l10 / l5);
    // output peak with everything wide open
    Params w = openParams(); w.mixOsc1 = w.mixOsc2 = w.mixNoise = 1; w.masterVolume = 1.0f; w.emphasis = 0.8f; w.cutoff = 0.5f; w.octave = 0;
    Engine e; e.prepare (48000); e.setParams (w); e.noteOn (41, 127); auto x = render (e, 96000); float pk = 0; for (float v : x) pk = std::max (pk, std::fabs (v));
    CHECK ("everything wide open: finite, peak <= 1", finiteAll (x) && pk <= 1.0001f, "peak %.3f", pk);
    // age/drift
    Params a = openParams(); a.ageYear = 1979.0f; Engine n1; n1.prepare (48000); n1.setParams (a); n1.noteOn (53, 100); render (n1, 9600); const double f79 = n1.osc1Frequency();
    a.ageYear = 2026.0f; Engine n2; n2.prepare (48000); n2.setParams (a); n2.noteOn (53, 100); render (n2, 96000); const double f26 = n2.osc1Frequency();
    CHECK ("Age/Drift: 1979 exact, 2026 drifts by a few cents", f79 > 0 && std::fabs (1200 * std::log2 (f26 / f79)) > 0.2 && std::fabs (1200 * std::log2 (f26 / f79)) < 30, "%.2f cents", 1200 * std::log2 (f26 / f79));
    // service trimmers
    Params sv = openParams(); sv.service.range1Hz = 43.6535f * std::exp2 (20.0f / 1200.0f); Engine s1; s1.prepare (48000); s1.setParams (sv); s1.noteOn (41, 100); render (s1, 9600);
    CHECK ("Service: Range 1 trimmer shifts OSC 1 by +20 cents", std::fabs (1200 * std::log2 (s1.osc1Frequency() / 43.6535) - 20) < 0.5, "%.2f cents", 1200 * std::log2 (s1.osc1Frequency() / 43.6535));
}

static void testStress()
{
    Rng r; r.seed (42); Engine e; e.prepare (48000); bool fin = true; float peak = 0;
    for (int it = 0; it < 400; ++it)
    {
        Params p;
        p.masterVolume = r.uni(); p.glide = r.uni(); p.tune = r.bi(); p.pitchWheel = r.bi(); p.modWheel = r.uni();
        p.lfoRate = r.uni(); p.lfoWave = (int) (r.uni() * 2.99f); p.modOsc = r.uni() > 0.5f; p.modVcf = r.uni() > 0.5f; p.autoTrig = r.uni() > 0.8f;
        p.octave = (int) (r.uni() * 2.99f); p.waveform = r.uni() > 0.5f; p.sync = (int) (r.uni() * 2.99f); p.interval = r.uni();
        p.attack = r.uni(); p.decay = r.uni(); p.sustainIn = r.uni() > 0.5f; p.vcaMode = (int) (r.uni() * 2.99f);
        p.cutoff = r.uni(); p.emphasis = r.uni(); p.contourAmt = r.uni(); p.kbdTrack = r.uni();
        p.mixOsc1 = r.uni(); p.mixOsc2 = r.uni(); p.mixNoise = r.uni();
        p.ageYear = 1979.0f + 47.0f * r.uni(); p.masterTuneCents = 50 * r.bi(); p.velocityAmount = r.uni();
        e.setParams (p); e.setPitchBend (r.bi()); e.setModWheel (r.uni());
        if (r.uni() > 0.3f) e.noteOn ((int) (38 + r.uni() * 38), (int) (1 + r.uni() * 126)); else e.noteOff ((int) (38 + r.uni() * 38));
        auto x = render (e, 1000 + (int) (r.uni() * 2000));
        fin = fin && finiteAll (x); for (float v : x) peak = std::max (peak, std::fabs (v));
    }
    CHECK ("stress: 400 random patches, no NaN/inf, output bounded", fin && peak <= 1.0001f, "peak %.4f", peak);
    Engine q; q.prepare (48000); q.setParams (Params {}); auto z = render (q, 48000);
    CHECK ("silence when nothing is played", rms (z, 24000, 48000) < 1e-4, "rms %.6f", rms (z, 24000, 48000));
    Engine pf; pf.prepare (48000); Params p = openParams(); p.emphasis = 1.0f; pf.setParams (p); pf.noteOn (60, 100);
    const auto t0 = std::chrono::steady_clock::now(); auto x = render (pf, 48000 * 10);
    const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    CHECK ("performance (10 s of audio)", sec < 5.0, "%.2f s (real-time x%.1f)", sec, 10.0 / sec); (void) x;
}

int main()
{
    testKeyboard(); testPitch(); testTuning(); testGlide(); testWaveforms(); testAliasing(); testNoise();
    testFilter(); testOversampler(); testContour(); testLfo(); testEngineFilter(); testSync(); testEngine(); testStress();
    std::printf ("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
