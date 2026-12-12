// OMEGA — mix-bus / mastering engine. Polaris Sound Lab. Channel-count agnostic (stereo … 7.1.4).
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include <vector>
#include <deque>
#include <cmath>

namespace om
{
constexpr float kPi = 3.14159265358979f;
inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float sat01 (float x)     noexcept { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

// ───────────────────────────── Biquad (RBJ, TDF-II) ─────────────────────────────
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float process (float x) noexcept { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void clear() noexcept { z1 = z2 = 0; }
    void set (float nb0, float nb1, float nb2, float na0, float na1, float na2) noexcept { const float i = 1.0f / na0; b0 = nb0 * i; b1 = nb1 * i; b2 = nb2 * i; a1 = na1 * i; a2 = na2 * i; }
    static float fc (double sr, float f) { return juce::jlimit (10.0f, (float) (sr * 0.45), f); }
    void lowpass (double sr, float f, float q = 0.7071f)  { f = fc (sr, f); const float w = 2 * kPi * f / (float) sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    void highpass (double sr, float f, float q = 0.7071f) { f = fc (sr, f); const float w = 2 * kPi * f / (float) sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    void bandpass (double sr, float f, float q)          { f = fc (sr, f); const float w = 2 * kPi * f / (float) sr, c = std::cos (w), al = std::sin (w) / (2 * q); set (al, 0, -al, 1 + al, -2 * c, 1 - al); }
    void peak (double sr, float f, float q, float db)
    {
        f = fc (sr, f); const float A = std::pow (10.0f, db / 40.0f), w = 2 * kPi * f / (float) sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, float f, float db, float S = 0.8f)
    {
        f = fc (sr, f); const float A = std::pow (10.0f, db / 40.0f), w = 2 * kPi * f / (float) sr, c = std::cos (w), s = std::sin (w);
        const float al = s / 2 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    void highShelf (double sr, float f, float db, float S = 0.8f)
    {
        f = fc (sr, f); const float A = std::pow (10.0f, db / 40.0f), w = 2 * kPi * f / (float) sr, c = std::cos (w), s = std::sin (w);
        const float al = s / 2 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2), sa = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
    }
};

// Linkwitz–Riley 4th order (two cascaded Butterworth) — LP + HP sum flat in magnitude
struct LR4
{
    Biquad lp1, lp2, hp1, hp2;
    void set (double sr, float f) { lp1.lowpass (sr, f); lp2.lowpass (sr, f); hp1.highpass (sr, f); hp2.highpass (sr, f); }
    void clear() { lp1.clear(); lp2.clear(); hp1.clear(); hp2.clear(); }
    inline void split (float x, float& lo, float& hi) noexcept { lo = lp2.process (lp1.process (x)); hi = hp2.process (hp1.process (x)); }
};

// ───────────────────────────── Universes (character presets) ─────────────────────────────
struct Universe
{
    const char* en; const char* es; const char* tagEn; const char* tagEs;
    float low, mid, high, air;           // dB at amount = 1
    float glue;                          // multiband compression depth 0..1
    float attackMs, releaseMs;
    float punch, harmonics, width, clip, tame; // 0..1 (width: 0..1 → +0..+40 %)
    uint32_t colour;
};
inline const Universe kUniverses[] = {
    { "Nebula", "Nebulosa", "Warm glue, smooth top", "Pegamento cálido, agudos suaves", 1.6f, 0.0f, 0.8f, 1.2f, 0.55f, 18.f, 160.f, 0.15f, 0.45f, 0.20f, 0.20f, 0.45f, 0xffb67cff },
    { "Pulsar", "Púlsar", "Punch and groove", "Golpe y groove",              2.2f, -0.6f, 1.4f, 1.0f, 0.60f, 32.f, 110.f, 0.60f, 0.35f, 0.15f, 0.45f, 0.35f, 0xff58e1ff },
    { "Quasar", "Cuásar", "Bright, wide, modern", "Brillante, ancho, moderno", 2.6f, -1.0f, 2.2f, 2.6f, 0.70f, 22.f, 120.f, 0.35f, 0.50f, 0.40f, 0.45f, 0.30f, 0xffffd166 },
    { "Supernova", "Supernova", "Loud and dense", "Fuerte y denso",          2.2f, -0.4f, 1.8f, 1.8f, 0.85f, 15.f, 90.f, 0.40f, 0.60f, 0.25f, 0.75f, 0.40f, 0xffff5a4e },
    { "Event Horizon", "Horizonte", "Dark, vintage, heavy", "Oscuro, vintage, pesado", 2.4f, 0.4f, -1.4f, -0.6f, 0.65f, 25.f, 180.f, 0.25f, 0.70f, 0.10f, 0.35f, 0.70f, 0xffff4fd8 },
    { "Pure Light", "Luz pura", "Transparent mastering", "Mastering transparente", 0.0f, 0.0f, 0.0f, 0.3f, 0.30f, 30.f, 200.f, 0.0f, 0.05f, 0.0f, 0.10f, 0.25f, 0xffe8ecff },
};
inline constexpr int kNumUniverses = (int) (sizeof (kUniverses) / sizeof (kUniverses[0]));
// Loudness calibration (LU added by each Universe at 50 % and 100 %), measured with Tests/OmegaTest measure
// on a full-band programme at the −18 LUFS sweet spot. The engine removes it, so switching Universes or moving
// the galaxy never fools your ears with "louder = better": you hear only the character.
inline constexpr float kLoudCal[][2] = { { 0.06f, -0.05f }, { 0.64f, 1.05f }, { 0.35f, 0.40f }, { 0.11f, -0.15f }, { 0.12f, -0.27f }, { -0.12f, -0.24f } };

// Settings the processor computes once per block from parameters
struct Settings
{
    int   universe = 0;
    float amount = 0.5f;
    float inputDb = 0, outputDb = 0;
    float low = 0, mid = 0, high = 0, air = 0;            // user offsets dB
    float tame = 0, punch = 0, glue = 0, harmonics = 0, width = 0, clip = 0; // user offsets -1..1
    float bassMonoHz = 0;                                 // 0 = off
    float ceilingDb = -1.0f, driveDb = 0;
    float match = 0;
    std::array<float, 10> matchDb {};                    // reference match curve (dB per octave band)
    // PRO (1.3): restoration & polish
    float magic = 0;                                      // 0..1 click & pop removal sensitivity
    float stardust = 0;                                   // 0..1 cymbal air (harmonic exciter above ~7 kHz)
    float warmth = 0;                                     // 0..1 the Sun: 0 = moon (off)
    float derumbleHz = 0;                                 // 0 = off, 10..40 Hz subsonic clean-up
    float character = 0;                                  // -1 tube (even) … +1 tape (odd) harmonics
};

constexpr int kMaxCh = 16;
inline constexpr float kOct[10] = { 31.5f, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };

// ───────────────────────────── Loudness (ITU-R BS.1770 / EBU R128) ─────────────────────────────
struct LoudnessMeter
{
    double sr = 48000; int numCh = 2;
    Biquad pre[kMaxCh], rlb[kMaxCh];
    std::vector<double> blocks;          // 100 ms block mean-square sums (weighted, summed channels)
    double acc = 0; int accN = 0, blockLen = 4800;
    std::vector<float> weights;
    std::atomic<float> momentary { -100.f }, shortTerm { -100.f };
    std::deque<double> hist;             // block powers for integrated (message thread copies)
    juce::SpinLock histLock;
    std::vector<double> histAudio; int histCount = 0;

    void prepare (double s, int ch, const juce::AudioChannelSet& set)
    {
        sr = s; numCh = juce::jmin (ch, kMaxCh);
        // K-weighting (approximation of BS.1770 at any rate): high shelf +4 dB @1.68k, HPF 38 Hz
        // exact BS.1770-4 K-weighting at any sample rate (bilinear design, as in libebur128)
        {
            double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            double K = std::tan (juce::MathConstants<double>::pi * f0 / sr), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            double a0 = 1.0 + K / Q + K * K;
            const float pb0 = (float) ((Vh + Vb * K / Q + K * K) / a0), pb1 = (float) (2.0 * (K * K - Vh) / a0), pb2 = (float) ((Vh - Vb * K / Q + K * K) / a0);
            const float pa1 = (float) (2.0 * (K * K - 1.0) / a0), pa2 = (float) ((1.0 - K / Q + K * K) / a0);
            f0 = 38.13547087602444; Q = 0.5003270373238773; K = std::tan (juce::MathConstants<double>::pi * f0 / sr);
            a0 = 1.0 + K / Q + K * K;
            const float ra1 = (float) (2.0 * (K * K - 1.0) / a0), ra2 = (float) ((1.0 - K / Q + K * K) / a0);
            for (int c = 0; c < numCh; ++c)
            {
                pre[c].set (pb0, pb1, pb2, 1.0f, pa1, pa2); rlb[c].set (1.0f, -2.0f, 1.0f, 1.0f, ra1, ra2);
                pre[c].clear(); rlb[c].clear();
            }
        }
        blockLen = (int) (sr * 0.1); blocks.assign (30, 0.0); acc = 0; accN = 0;
        weights.assign ((size_t) numCh, 1.0f);
        using CS = juce::AudioChannelSet;
        for (int c = 0; c < numCh && c < set.size(); ++c)
        {
            const auto t = set.getTypeOfChannel (c);
            if (t == CS::LFE || t == CS::LFE2) weights[(size_t) c] = 0.0f;
            else if (t == CS::leftSurround || t == CS::rightSurround || t == CS::leftSurroundSide || t == CS::rightSurroundSide
                     || t == CS::leftSurroundRear || t == CS::rightSurroundRear) weights[(size_t) c] = 1.41f;
        }
        histAudio.assign (36000, 0.0); histCount = 0;
        { const juce::SpinLock::ScopedLockType sl (histLock); hist.clear(); }
        momentary = -100.f; shortTerm = -100.f;
    }
    static float toLufs (double ms) { return ms <= 1e-12 ? -100.0f : (float) (-0.691 + 10.0 * std::log10 (ms)); }

    void process (const float* const* ch, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            double s = 0;
            for (int c = 0; c < numCh; ++c) { const float y = rlb[c].process (pre[c].process (ch[c][i])); s += (double) weights[(size_t) c] * y * y; }
            acc += s; ++accN;
            if (accN >= blockLen)
            {
                const double ms = acc / accN; acc = 0; accN = 0;
                std::rotate (blocks.begin(), blocks.begin() + 1, blocks.end()); blocks.back() = ms;
                double m4 = 0; for (size_t k = blocks.size() - 4; k < blocks.size(); ++k) m4 += blocks[k];
                double m30 = 0; for (auto b : blocks) m30 += b;
                momentary = toLufs (m4 / 4.0); shortTerm = toLufs (m30 / 30.0);
                const juce::SpinLock::ScopedTryLockType tl (histLock);
                if (tl.isLocked()) { hist.push_back (m4 / 4.0); if (hist.size() > 36000) hist.pop_front(); }
            }
        }
    }
    // integrated loudness with absolute (-70) and relative (-10 LU) gates — message thread
    float integrated()
    {
        std::vector<double> h;
        { const juce::SpinLock::ScopedLockType sl (histLock); h.assign (hist.begin(), hist.end()); }
        double s = 0; int n = 0;
        for (auto v : h) if (toLufs (v) > -70.0f) { s += v; ++n; }
        if (n == 0) return -100.0f;
        const float rel = toLufs (s / n) - 10.0f;
        s = 0; n = 0;
        for (auto v : h) if (toLufs (v) > -70.0f && toLufs (v) > rel) { s += v; ++n; }
        return n == 0 ? -100.0f : toLufs (s / n);
    }
    // loudness range (EBU Tech 3342, from 3 s windows approximated by momentary history)
    float range()
    {
        std::vector<double> h;
        { const juce::SpinLock::ScopedLockType sl (histLock); h.assign (hist.begin(), hist.end()); }
        std::vector<float> st;
        for (size_t i = 30; i < h.size(); i += 10) { double m = 0; for (size_t k = i - 30; k < i; ++k) m += h[k]; st.push_back (toLufs (m / 30)); }
        std::vector<float> g; for (auto v : st) if (v > -70) g.push_back (v);
        if (g.size() < 4) return 0;
        double s = 0; for (auto v : g) s += std::pow (10.0, v / 10.0);
        const float rel = (float) (10 * std::log10 (s / g.size())) - 20.0f;
        std::vector<float> r; for (auto v : g) if (v > rel) r.push_back (v);
        if (r.size() < 4) return 0;
        std::sort (r.begin(), r.end());
        return r[(size_t) (0.95 * (r.size() - 1))] - r[(size_t) (0.10 * (r.size() - 1))];
    }
    size_t blockCount() { const juce::SpinLock::ScopedLockType sl (histLock); return hist.size(); }
    void resetIntegrated() { const juce::SpinLock::ScopedLockType sl (histLock); hist.clear(); }
};

// ───────────────────────────── MAGIC: click & pop removal ─────────────────────────────
// Looks ≈1 ms ahead. A moment is a click when its curvature (2nd difference) jumps far above BOTH the half
// millisecond before it and the half millisecond after it: a click is an isolated spike, while a real
// transient (kick, snare, hats) keeps sounding afterwards and is left alone. Only the ~1.5 ms around each
// click is repaired, with a running median (removes the spike, keeps the music's shape); the rest is untouched.
struct Declicker
{
    static constexpr int N = 2048, M = N - 1;
    struct Ch { float x[N] {}, ah[N] {}; float x1 = 0, x2 = 0, env = 1e-4f; double sb = 0, sa = 0; long long repairUntil = -1, repairFrom = 0; float wgt = 0; };
    std::vector<Ch> ch; int D = 48, R = 38, K = 17, G = 14, W = 29; long long pos = 0;
    std::atomic<int> clicks { 0 };
    long long lastCounted = -100000;
    float med[128] {};

    void prepare (double sr, int numCh)
    {
        ch.assign ((size_t) numCh, Ch {});
        G = juce::jlimit (3, 120, (int) std::round (sr * 0.0003));
        W = juce::jlimit (8, 200, (int) std::round (sr * 0.0006));
        R = juce::jlimit (6, 300, (int) std::round (sr * 0.0008));
        K = juce::jlimit (3, 60, (int) std::round (sr * 0.00035));
        D = G + W + 4;
        pos = 0; lastCounted = -100000;
    }
    int latency() const noexcept { return D + R; }

    // in-place: output is delayed by latency(); amount 0 = transparent delay
    void process (float* x, int n, int c, float amount, bool detect)
    {
        auto& s = ch[(size_t) c];
        const float thr = 9.0f - 3.5f * amount;                     // spike vs its neighbourhood
        const float strength = 0.75f + 0.25f * amount;
        for (int i = 0; i < n; ++i)
        {
            const long long p = pos + i;
            const float v = x[i];
            const float h = std::abs (v - 2.0f * s.x1 + s.x2); s.x2 = s.x1; s.x1 = v;
            s.x[(size_t) (p & M)] = v; s.ah[(size_t) (p & M)] = h;
            s.env += (h > s.env ? 0.0004f : 0.004f) * (h - s.env);    // slow floor follower
            const long long q = p - D;                                 // the sample being judged
            // sliding sums: after = (q+G+1 … q+G+W), before = (q-G-W … q-G-1)
            s.sa += (double) s.ah[(size_t) ((q + G + W) & M)] - (double) s.ah[(size_t) ((q + G) & M)];
            s.sb += (double) s.ah[(size_t) ((q - G - 1) & M)] - (double) s.ah[(size_t) ((q - G - W - 1) & M)];
            if (detect && amount > 0.001f && p > N)
            {
                const float spike = s.ah[(size_t) (q & M)];
                const float around = (float) std::max (s.sa, s.sb) / (float) W;
                if (spike > thr * around && spike > 3.5f * s.env && spike > 2.0e-4f)
                {
                    if (s.repairUntil < q - R)
                    {
                        s.repairFrom = q - R;
                        if (q - lastCounted > 2 * R) { clicks.fetch_add (1, std::memory_order_relaxed); lastCounted = q; }   // one per event, all channels
                    }
                    s.repairUntil = std::max (s.repairUntil, q + R);
                }
            }
            // output the sample D + R back; inside a repair window use a running median
            const long long o = p - D - R;
            float y = s.x[(size_t) (o & M)];
            const bool in = o >= s.repairFrom && o <= s.repairUntil;
            s.wgt += 0.35f * ((in ? strength : 0.0f) - s.wgt);
            if (s.wgt > 0.002f)
            {
                int m = 0; for (int k = -K; k <= K; ++k) med[m++] = s.x[(size_t) ((o + k) & M)];
                std::nth_element (med, med + K, med + m);
                y += s.wgt * (med[K] - y);
            }
            x[i] = y;
        }
    }
    void advance (int n) { pos += n; }
};

// ───────────────────────────── The OMEGA chain ─────────────────────────────
class Engine
{
public:
    // live analysis (read by UI)
    std::atomic<float> grBand[3] { {0}, {0}, {0} };  // dB (<=0)
    std::atomic<float> grLimit { 0 }, clipAct { 0 }, satAct { 0 }, tameAct { 0 }, punchAct { 0 }, widthNow { 1 }, corr { 1 };
    std::atomic<float> sunAct { 0 }, dustAct { 0 };
    Declicker declick;

    void prepare (double sampleRate, int maxBlock, int channels, int oversampleFactorLog2, const juce::AudioChannelSet& set)
    {
        sr = sampleRate; numCh = juce::jlimit (1, kMaxCh, channels); osLog2 = oversampleFactorLog2;
        declick.prepare (sr, numCh);
        for (int c = 0; c < kMaxCh; ++c) { for (auto& f : rumble[c]) f.clear(); warmLp1[c] = warmLp2[c] = 0; warmDc[c].highpass (sr, 12.0f); warmDc[c].clear(); }
        for (int c = 0; c < kMaxCh; ++c) for (auto& f : dustHp[c]) f.clear();
        for (int c = 0; c < kMaxCh; ++c) { sunLow[c].clear(); sunHigh[c].clear(); dustShelf[c].clear(); }
        lastWarm = lastDust = -1;
        effInit = false; lastInG = lastOutG = lastDrive = -1.0f; lastRumble = -1;
        lfe = -1;
        for (int c = 0; c < set.size() && c < numCh; ++c)
            if (set.getTypeOfChannel (c) == juce::AudioChannelSet::LFE) lfe = c;
        // L/R pair for stereo processing
        lch = 0; rch = numCh > 1 ? 1 : 0;
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> ((size_t) numCh, (size_t) osLog2,
                          juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);   // linear phase: exact latency, nulls, no phase smear
        oversampler->initProcessing ((size_t) maxBlock);
        osRate = sr * (double) (1 << osLog2);
        // lookahead limiter at the oversampled rate (1.5 ms)
        laLen = juce::jmax (4, (int) std::round (0.0015 * osRate));
        {
            // make the total delay a whole number of samples at the host rate, so the reported latency is exact
            const double f = (double) (1 << osLog2);
            // measure the oversampler's real group delay (an impulse through an identical up/down pair)
            double osLat = oversampler->getLatencyInSamples();
            {
                juce::dsp::Oversampling<float> t (1, (size_t) osLog2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
                t.initProcessing (256);
                std::vector<float> resp; juce::AudioBuffer<float> ib (1, 256);
                for (int k = 0; k < 4; ++k)
                {
                    ib.clear(); if (k == 0) ib.setSample (0, 0, 1.0f);
                    juce::dsp::AudioBlock<float> blk (ib); auto up = t.processSamplesUp (blk); juce::ignoreUnused (up); t.processSamplesDown (blk);
                    for (int i = 0; i < 256; ++i) resp.push_back (ib.getSample (0, i));
                }
                int pk = 0; for (int i = 1; i < (int) resp.size(); ++i) if (std::abs (resp[(size_t) i]) > std::abs (resp[(size_t) pk])) pk = i;
                double frac = 0;
                if (pk > 0 && pk + 1 < (int) resp.size())
                {
                    const double a = resp[(size_t) pk - 1], b = resp[(size_t) pk], c = resp[(size_t) pk + 1], den = a - 2 * b + c;
                    if (std::abs (den) > 1e-12) frac = 0.5 * (a - c) / den;
                }
                osLat = (double) pk + frac;
            }
            osLatency = osLat;
            const double want = std::ceil (osLat + (double) laLen / f - 1e-6);
            laLen = juce::jmax (4, (int) std::round ((want - osLat) * f));
        }
        laDelay.assign ((size_t) numCh, std::vector<float> ((size_t) laLen + 2, 0.0f));
        laPos = 0;
        minQ.assign ((size_t) laLen * 4 + 8, { 0, 1.0f }); qHead = qTail = 0; idx = 0;
        boxBuf.assign ((size_t) laLen, 1.0f); boxSum = (double) laLen; boxPos = 0;
        limGain = 1.0f; limEnv = 1.0f; trFast = trSlow = 0;
        for (auto& x : xo1) x.clear();
        for (auto& x : xo2) x.clear();
        for (auto& x : ap) x.clear();
        for (int c = 0; c < kMaxCh; ++c) { xo1[c].set (sr, 150.0f); xo2[c].set (sr, 3000.0f); ap[c].set (sr, 3000.0f); }
        for (auto& b : bandEnv) b = 0;
        for (int b = 0; b < 3; ++b) { bandLong[b] = grSlow[b] = bandGr[b] = 0; }
        for (auto& b : bandGr) b = 0;
        for (int c = 0; c < kMaxCh; ++c) { dcBlock[c].set (osRate, 5.0); dcBlock[c].clear(); sideHp[0].clear(); }
        tameDet.bandpass (sr, 4200.0f, 0.9f); tameDet.clear(); broadDet = tameEnv = 0; tameGrDb = 0;
        sideHp[0].highpass (sr, 120.0f); sideHp[1].highpass (sr, 120.0f);
        punchFast = punchSlow = 0;
        dryDelay.assign ((size_t) numCh, std::vector<float> (16384, 0.0f)); dryPos = 0;
        tmp.setSize (numCh, maxBlock * 2);
        last = {}; force = true;
        corrN = 0; corrD1 = corrD2 = 1e-9f;
        updateLatency();
    }

    int getLatency() const noexcept { return latency; }
    double getOsRate() const noexcept { return osRate; }

    void process (juce::AudioBuffer<float>& buf, const Settings& s)
    {
        const int n = buf.getNumSamples();
        const int nc = juce::jmin (numCh, buf.getNumChannels());
        if (n == 0) return;
        // every derived amount glides (≈60 ms) so Universe changes and automation never click or zipper
        smoothTargets (s, n);
        updateCoeffs (s);
        const Eff& e = eff;

        // keep the dry signal (for level-matched bypass / delta)
        for (int c = 0; c < nc; ++c)
        {
            auto& d = dryDelay[(size_t) c]; const float* x = buf.getReadPointer (c);
            for (int i = 0; i < n; ++i) d[(size_t) ((dryPos + i) & 16383)] = x[i];
        }

        // ── 0. MAGIC: click & pop removal (constant small lookahead, so latency never changes) ──
        for (int c = 0; c < nc; ++c) declick.process (buf.getWritePointer (c), n, c, s.magic, c != lfe);
        declick.advance (n);

        // ── 1. input gain (ramped) + derumble + tone EQ + the Sun + reference match ──
        const float inG1 = dbToGain (s.inputDb), inG0 = lastInG < 0 ? inG1 : lastInG; lastInG = inG1;
        const bool rumbleOn = s.derumbleHz >= 10.0f;
        const float wm = e.warm;
        const float wLp = 1.0f - std::exp (-2.0f * kPi * 700.0f / (float) sr);
        float sunMax = 0;
        for (int c = 0; c < nc; ++c)
        {
            float* x = buf.getWritePointer (c);
            if (c == lfe) { for (int i = 0; i < n; ++i) x[i] *= inG0 + (inG1 - inG0) * (float) i / (float) n; continue; }
            for (int i = 0; i < n; ++i)
            {
                float v = x[i] * (inG0 + (inG1 - inG0) * (float) i / (float) n);
                if (rumbleOn) { v = rumble[c][0].process (v); v = rumble[c][1].process (v); }
                v = eqLow[c].process (v); v = eqMid[c].process (v); v = eqHigh[c].process (v); v = eqAir[c].process (v);
                if (wm > 0.001f)
                {
                    // the Sun: low-mid bloom + softer top (shelves) + even harmonics of the body (< 700 Hz)
                    v = sunLow[c].process (v); v = sunHigh[c].process (v);
                    warmLp1[c] += wLp * (v - warmLp1[c]); warmLp2[c] += wLp * (warmLp1[c] - warmLp2[c]);
                    const float body = warmLp2[c], g = 1.0f + 2.5f * wm;
                    const float soft = std::tanh (g * body) / g - body;              // gentle rounding
                    const float even = warmDc[c].process (body * body * 1.6f);       // 2nd harmonic, DC-free
                    const float add = wm * (0.55f * soft + 0.30f * even);
                    sunMax = std::max (sunMax, std::abs (add));
                    v += add;
                }
                if (matchOn) for (int b = 0; b < 10; ++b) v = eqMatch[c][b].process (v);
                x[i] = v;
            }
        }
        sunAct.store (sunMax);

        // ── 2. tame (dynamic de-harsh 2.5–7 kHz), punch (transient shaper), 3-band glue ──
        const float tameAmt = e.tame, punchAmt = e.punch, glueAmt = e.glue;
        const float atkC = std::exp (-1.0f / (e.atk * 0.001f * (float) sr));
        const float relC = std::exp (-1.0f / (e.rel * 0.001f * (float) sr));
        const float detC = std::exp (-1.0f / (0.008f * (float) sr));
        const float pfA = std::exp (-1.0f / (0.0008f * (float) sr)), pfR = std::exp (-1.0f / (0.05f * (float) sr));
        const float psA = std::exp (-1.0f / (0.02f * (float) sr)), psR = std::exp (-1.0f / (0.2f * (float) sr));
        const float tA = std::exp (-1.0f / (0.004f * (float) sr)), tR = std::exp (-1.0f / (0.08f * (float) sr));
        static constexpr float thrOff[3] = { 0.0f, 0.5f, 1.5f };          // dB above the band's long-term peak power
        const float longC = std::exp (-1.0f / (2.5f * (float) sr)), fastLongC = std::exp (-1.0f / (0.15f * (float) sr)), slowC = std::exp (-1.0f / (1.2f * (float) sr));
        static constexpr float ratioMax[3] = { 3.0f, 2.6f, 2.8f };
        float bandGrMin[3] { 0, 0, 0 }, tameMax = 0, punchMax = 0;
        float* ch[kMaxCh] {}; for (int c = 0; c < nc; ++c) ch[c] = buf.getWritePointer (c);

        for (int i = 0; i < n; ++i)
        {
            // linked detection on the max of L/R (all non-LFE channels for surround)
            float peak = 0, tameIn = 0;
            for (int c = 0; c < nc; ++c) if (c != lfe) peak = std::max (peak, std::abs (ch[c][i]));
            // punch
            const float pIn = peak;
            punchFast = pIn > punchFast ? pfA * punchFast + (1 - pfA) * pIn : pfR * punchFast + (1 - pfR) * pIn;
            punchSlow = pIn > punchSlow ? psA * punchSlow + (1 - psA) * pIn : psR * punchSlow + (1 - psR) * pIn;
            float pg = 1.0f;
            if (punchAmt > 0.001f && punchSlow > 1e-5f)
            {
                const float ratio = punchFast / punchSlow;
                pg = juce::jlimit (0.7f, 1.8f, std::pow (ratio, 0.7f * punchAmt));
                punchMax = std::max (punchMax, gainToDb (pg));
            }
            // tame detector on the mono sum
            float mono = 0; for (int c = 0; c < nc; ++c) if (c != lfe) mono += ch[c][i];
            mono /= (float) juce::jmax (1, nc - (lfe >= 0 ? 1 : 0));
            const float th = tameDet.process (mono);
            tameEnv = th * th > tameEnv ? tA * tameEnv + (1 - tA) * th * th : tR * tameEnv + (1 - tR) * th * th;
            broadDet = mono * mono > broadDet ? tA * broadDet + (1 - tA) * mono * mono : tR * broadDet + (1 - tR) * mono * mono;
            tameIn = 10.0f * std::log10 ((tameEnv + 1e-12f) / (broadDet + 1e-12f)); // band-to-broadband ratio (dB)
            const float over = tameIn + 9.0f;                                             // harsh when 2.5–7k is within 9 dB of the full band
            const float tgt = over > 0 ? -juce::jmin (6.0f, over * 0.8f) * tameAmt : 0.0f;
            tameGrDb += 0.002f * (tgt - tameGrDb);
            tameMax = std::min (tameMax, tameGrDb);
            if (std::abs (tameGrDb - tameApplied) > 0.1f) { tameApplied = tameGrDb; for (int c = 0; c < nc; ++c) tameEq[c].peak (sr, 4200.0f, 0.8f, tameApplied); }

            // per-channel split into 3 bands
            float lo[kMaxCh], mi[kMaxCh], hi[kMaxCh];
            float bpk[3] { 0, 0, 0 };
            for (int c = 0; c < nc; ++c)
            {
                float v = ch[c][i] * pg;
                v = tameEq[c].process (v);
                if (c == lfe) { lo[c] = v; mi[c] = hi[c] = 0; continue; }
                // phase-coherent complementary split: low = LR4 low-pass, rest = input − low, so the three bands
                // always sum back to the exact input (no crossover phase rotation, kick and bass stay locked)
                float l, h0; xo1[c].split (v, l, h0); const float rest = v - l;
                float m, h1; xo2[c].split (rest, m, h1); const float h = rest - m;
                juce::ignoreUnused (h0, h1);
                lo[c] = l; mi[c] = m; hi[c] = h;
                bpk[0] = std::max (bpk[0], std::abs (l)); bpk[1] = std::max (bpk[1], std::abs (m)); bpk[2] = std::max (bpk[2], std::abs (h));
            }
            float bg[3];
            for (int b = 0; b < 3; ++b)
            {
                // program-adaptive glue: the threshold rides a few dB above the band's own long-term level,
                // so every genre, mix balance and input level gets the same amount of glue for the same setting
                bandEnv[b] = detC * bandEnv[b] + (1 - detC) * bpk[b] * bpk[b];
                { const float lc = bandLong[b] < 0.25f * bandEnv[b] ? fastLongC : longC; bandLong[b] = lc * bandLong[b] + (1 - lc) * bpk[b] * bpk[b]; }
                const float lvl = 10.0f * std::log10 (bandEnv[b] + 1e-12f);
                const float ref = 10.0f * std::log10 (bandLong[b] + 1e-12f);
                const float thr = juce::jlimit (-60.0f, -3.0f, ref + thrOff[b] - glueAmt * 10.0f);
                const float ratio = 1.0f + (ratioMax[b] - 1.0f) * glueAmt;
                const float knee = 8.0f, ov = lvl - thr;
                float gr = 0;
                if (glueAmt > 0.001f && ref > -80.0f)
                {
                    if (ov > knee * 0.5f) gr = -(ov) * (1 - 1 / ratio);
                    else if (ov > -knee * 0.5f) gr = -(1 - 1 / ratio) * (ov + knee * 0.5f) * (ov + knee * 0.5f) / (2 * knee);
                }
                // program-dependent release: faster when the band is far over threshold
                const float rc = gr < bandGr[b] ? atkC : (relC * (1.0f - 0.4f * sat01 (-bandGr[b] / 12.0f)));
                bandGr[b] = rc * bandGr[b] + (1 - rc) * gr;
                bandGrMin[b] = std::min (bandGrMin[b], bandGr[b]);
#ifdef OM_DEBUG_GLUE
                if (b == 0 && (++dbgN % 96000) == 0) std::printf ("DBG lvl %.1f ref %.1f thr %.1f gr %.2f glue %.2f atk %.1f\n", lvl, ref, thr, bandGr[b], glueAmt, e.atk);
#endif
                // auto makeup = most of the band's average reduction: glue changes dynamics, not the tonal balance
                grSlow[b] = slowC * grSlow[b] + (1 - slowC) * bandGr[b];
                bg[b] = dbToGain (bandGr[b] - 0.85f * grSlow[b]);
            }
            for (int c = 0; c < nc; ++c) ch[c][i] = c == lfe ? lo[c] : lo[c] * bg[0] + mi[c] * bg[1] + hi[c] * bg[2];
        }
        for (int b = 0; b < 3; ++b) grBand[b].store (bandGrMin[b]);
        tameAct.store (tameMax); punchAct.store (punchMax);

        // ── 3. stereo: width on the sides above ~120 Hz, mono bass, correlation guard ──
        const float wAmt = e.width;
        float widthTarget = 1.0f + 0.4f * wAmt;
        if (nc >= 2)
        {
            float* L = ch[lch]; float* R = ch[rch];
            // sample-accurate (independent of the host's block size): correlation follower + phase guard
            const float cK = std::exp (-1.0f / (0.07f * (float) sr)), wK = 1.0f - std::exp (-1.0f / (0.04f * (float) sr));
            const float wBase = widthTarget;
            float cc = corr.load();
            for (int i = 0; i < n; ++i)
            {
                const float l = L[i], r = R[i];
                corrN = l * r + cK * (corrN - l * r);
                corrD1 = l * l + cK * (corrD1 - l * l);
                corrD2 = r * r + cK * (corrD2 - r * r);
                if ((++corrTick & 15) == 0)
                {
                    cc = corrN / std::sqrt (corrD1 * corrD2 + 1e-12f);
                    // guard: never let the widener push correlation below ~0.15
                    widthGuard = cc < 0.35f ? std::min (wBase, 1.0f + 0.4f * wAmt * sat01 ((cc - 0.15f) / 0.2f)) : wBase;
                }
                widthSm += wK * (widthGuard - widthSm);
                const float mid = 0.5f * (l + r); float side = 0.5f * (l - r);
                const float sideHi = sideHp[0].process (side);
                const float sideLo = side - sideHi;
                side = (monoBassOn ? 0.0f : sideLo) + sideHi * widthSm;
                L[i] = mid + side; R[i] = mid - side;
            }
            corr.store (cc);
            widthNow.store (widthSm);
        }

        // ── 4. oversampled harmonics + clipper + true-peak-aware lookahead limiter ──
        const float harm = e.harm;
        const float clipAmt = e.clip;
        const float drive1 = dbToGain (s.driveDb + eff.comp), drive0 = lastDrive < 0 ? drive1 : lastDrive; lastDrive = drive1;
        const float ceiling = dbToGain (s.ceilingDb - 0.25f);              // margin for the downsampling filter
        const float clipThr = ceiling * (1.0f + (1.0f - clipAmt) * 1.2f);
        juce::dsp::AudioBlock<float> block (buf.getArrayOfWritePointers(), (size_t) nc, (size_t) n);
        auto os = oversampler->processSamplesUp (block);
        const int on = (int) os.getNumSamples();
        float satMax = 0, clipMax = 0, grMin = 0, dustMax = 0;
        // character: −1 tube (even, rounder) … +1 tape (odd, denser, softer top)
        const float chr = juce::jlimit (-1.0f, 1.0f, s.character);
        const float k = (1.0f + 3.5f * harm) * (1.0f + 0.45f * std::max (0.0f, chr));
        const float asym = harm * (0.08f + 0.16f * std::max (0.0f, -chr)) * (1.0f - 0.85f * std::max (0.0f, chr));
        const float dust = e.dust;
        const float limRel = std::exp (-1.0f / (0.12f * (float) osRate));
        const float limRelFast = std::exp (-1.0f / (0.035f * (float) osRate));
        const float trAtk = std::exp (-1.0f / (0.0005f * (float) osRate)), trRelF = std::exp (-1.0f / (0.030f * (float) osRate)), trSlowC = std::exp (-1.0f / (0.040f * (float) osRate)), trSlowR = std::exp (-1.0f / (0.250f * (float) osRate));
        for (int i = 0; i < on; ++i)
        {
            float pk = 0;
            const float drive = drive0 + (drive1 - drive0) * (float) i / (float) on;
            // transient-aware saturation: on the attack of a hit the saturator backs off, so kicks and snares
            // keep their crack while the sustain and body still get the density (linked: mono stays mono)
            float kEff = k, wetScale = 1.0f;
            if (harm > 0.001f)
            {
                float lev = 0; for (int c = 0; c < nc; ++c) if (c != lfe) lev = std::max (lev, std::abs (os.getSample (c, i)));
                lev *= drive;
                trFast = lev > trFast ? trAtk * trFast + (1 - trAtk) * lev : trRelF * trFast + (1 - trRelF) * lev;
                trSlow = lev > trSlow ? trSlowC * trSlow + (1 - trSlowC) * lev : trSlowR * trSlow + (1 - trSlowR) * lev;
                const float tr = juce::jlimit (0.0f, 1.0f, (trFast / (trSlow + 1e-6f) - 1.1f) * 1.6f);
                kEff = 1.0f + (k - 1.0f) * (1.0f - 0.85f * tr);
                wetScale = 1.0f - 0.6f * tr;
            }
            for (int c = 0; c < nc; ++c)
            {
                float v = os.getSample (c, i) * drive;
                if (dust > 0.001f && c != lfe)
                {
                    // STARDUST: cymbal air — the band above ~7 kHz drives a soft exciter whose new
                    // harmonics (only the ones above ~11 kHz survive) add shimmer without harshness
                    const float h7 = dustHp[c][1].process (dustHp[c][0].process (v));
                    const float ex = h7 - std::tanh (12.0f * h7) / 12.0f;                 // only the new harmonics
                    const float air = dustHp[c][3].process (dustHp[c][2].process (ex));
                    const float lifted = dustShelf[c].process (v);                       // + a clean air shelf
                    const float add = (lifted - v) + 2.8f * dust * air;
                    dustMax = std::max (dustMax, std::abs (add));
                    v += add;
                }
                if (harm > 0.001f && c != lfe)
                {
                    // tape/tube blend: asymmetric soft saturation, level-compensated
                    const float sh = std::tanh (kEff * (v + asym * v * v)) / kEff;
                    const float wet = (0.35f + 0.65f * harm) * wetScale;
                    const float y = v + wet * (sh - v);
                    satMax = std::max (satMax, std::abs (y - v));
                    v = dcBlock[c].process (y);
                }
                // soft clipper
                const float av = std::abs (v);
                if (av > clipThr * 0.7f)
                {
                    const float knee0 = clipThr * 0.7f, span = clipThr - knee0;
                    const float t = (av - knee0) / span;
                    const float out = knee0 + span * std::tanh (t);
                    clipMax = std::max (clipMax, av - out);
                    v = std::copysign (out, v);
                }
                os.setSample (c, i, v);
                pk = std::max (pk, std::abs (v));
            }
            // lookahead limiter: required gain → sliding window min → box smoothing (no overshoot)
            const float req = pk > ceiling ? ceiling / pk : 1.0f;
            while (qTail > qHead && minQ[(size_t) ((qTail - 1) % minQ.size())].second >= req) --qTail;
            minQ[(size_t) (qTail % minQ.size())] = { idx, req }; ++qTail;
            while (minQ[(size_t) (qHead % minQ.size())].first <= idx - laLen - 1) ++qHead;
            const float wmin = minQ[(size_t) (qHead % minQ.size())].second;
            ++idx;
            float tgt = wmin;
            // release: adaptive (long GR → slower)
            limEnv = tgt < limEnv ? tgt : (limEnv * (limEnv < 0.8f ? limRel : limRelFast) + (1 - (limEnv < 0.8f ? limRel : limRelFast)) * tgt);
            boxSum += (double) limEnv - (double) boxBuf[(size_t) boxPos]; boxBuf[(size_t) boxPos] = limEnv; boxPos = (boxPos + 1) % laLen;
            const float g = (float) (boxSum / laLen);
            grMin = std::min (grMin, gainToDb (g));
            for (int c = 0; c < nc; ++c)
            {
                auto& d = laDelay[(size_t) c];
                const float delayed = d[(size_t) laPos];
                d[(size_t) laPos] = os.getSample (c, i);
                os.setSample (c, i, delayed * g);
            }
            laPos = (laPos + 1) % laLen;
        }
        oversampler->processSamplesDown (block);
        satAct.store (satMax); clipAct.store (gainToDb (1.0f + clipMax)); grLimit.store (grMin); dustAct.store (dustMax);

        // ── 5. output trim (ramped) + final sample-peak safety at the ceiling ──
        const float outG1 = dbToGain (s.outputDb), outG0 = lastOutG < 0 ? outG1 : lastOutG; lastOutG = outG1;
        const float hard = dbToGain (s.ceilingDb);
        for (int c = 0; c < nc; ++c)
        {
            float* x = buf.getWritePointer (c);
            for (int i = 0; i < n; ++i) x[i] = juce::jlimit (-hard, hard, x[i] * (outG0 + (outG1 - outG0) * (float) i / (float) n));
        }
        dryPos = (dryPos + n) & 16383;
    }

    // dry signal aligned with the processed output (same latency)
    void readDry (juce::AudioBuffer<float>& dst, int n)
    {
        const int nc = juce::jmin (numCh, dst.getNumChannels());
        const int start = dryPos - n - latency;
        for (int c = 0; c < nc; ++c)
        {
            auto& d = dryDelay[(size_t) c]; float* y = dst.getWritePointer (c);
            for (int i = 0; i < n; ++i) y[i] = d[(size_t) ((start + i) & 16383)];
        }
    }

private:
    void updateLatency()
    {
        latency = declick.latency() + (int) std::round (osLatency + (double) laLen / (double) (1 << osLog2));
    }

    // effective amounts (Universe × OMEGA amount + user offsets), smoothed between blocks
    struct Eff { float low, mid, high, air, tame, punch, glue, atk, rel, width, harm, clip, warm, dust, comp; };
    Eff eff {}; bool effInit = false;
    float lastInG = -1, lastOutG = -1, lastDrive = -1;

    void smoothTargets (const Settings& s, int n)
    {
        const auto& U = kUniverses[juce::jlimit (0, kNumUniverses - 1, s.universe)];
        const float a = s.amount;
        Eff t;
        t.low = U.low * a + s.low; t.mid = U.mid * a + s.mid; t.high = U.high * a + s.high; t.air = U.air * a + s.air;
        t.tame  = sat01 (U.tame * a + s.tame * 0.5f);                       // amount 0 = clean
        t.punch = juce::jlimit (0.0f, 1.0f, U.punch * a + s.punch * 0.5f);
        t.glue  = juce::jlimit (0.0f, 1.0f, U.glue * a + s.glue * 0.4f);
        t.atk = U.attackMs; t.rel = U.releaseMs;
        t.width = juce::jlimit (-1.0f, 1.0f, U.width * a + s.width * 0.6f);
        t.harm  = juce::jlimit (0.0f, 1.0f, U.harmonics * a + s.harmonics * 0.5f);
        t.clip  = juce::jlimit (0.0f, 1.0f, U.clip * a + s.clip * 0.5f);
        t.warm  = sat01 (s.warmth); t.dust = sat01 (s.stardust);
        {
            const float g50 = kLoudCal[juce::jlimit (0, kNumUniverses - 1, s.universe)][0], g100 = kLoudCal[juce::jlimit (0, kNumUniverses - 1, s.universe)][1];
            const float B = 2.0f * (g100 - 2.0f * g50), A = g100 - B;
            t.comp = -(A * a + B * a * a);
        }
        if (! effInit) { eff = t; effInit = true; return; }
        const float k = 1.0f - std::exp (-(float) n / (0.06f * (float) sr));
        float* d = &eff.low; const float* src = &t.low;
        for (int i = 0; i < (int) (sizeof (Eff) / sizeof (float)); ++i) d[i] += k * (src[i] - d[i]);
    }

    void updateCoeffs (const Settings& s)
    {
        const float low = eff.low, mid = eff.mid, high = eff.high, air = eff.air;
        // the Sun's shelves follow its brightness
        if (force || std::abs (eff.warm - lastWarm) > 0.004f)
        {
            for (int c = 0; c < numCh; ++c) { sunLow[c].lowShelf (sr, 240.0f, 3.0f * eff.warm, 0.7f); sunHigh[c].highShelf (sr, 7500.0f, -1.8f * eff.warm, 0.7f); }
            lastWarm = eff.warm;
        }
        if (force || std::abs (s.derumbleHz - lastRumble) > 0.25f)
        {
            const float f = juce::jmax (10.0f, s.derumbleHz);
            for (int c = 0; c < numCh; ++c) { rumble[c][0].highpass (sr, f, 0.54f); rumble[c][1].highpass (sr, f, 1.31f); }   // 4th-order Butterworth
            lastRumble = s.derumbleHz;
        }
        if (force || std::abs (eff.dust - lastDust) > 0.004f)
        {
            for (int c = 0; c < numCh; ++c) dustShelf[c].highShelf (osRate, 10000.0f, 4.5f * eff.dust, 0.9f);
            lastDust = eff.dust;
        }
        if (force)
            for (int c = 0; c < numCh; ++c)
            { dustHp[c][0].highpass (osRate, 7000.0f); dustHp[c][1].highpass (osRate, 7000.0f); dustHp[c][2].highpass (osRate, 11000.0f); dustHp[c][3].highpass (osRate, 11000.0f); }
        const bool changed = force || std::abs (low - last.low) > 0.01f || std::abs (mid - last.mid) > 0.01f || std::abs (high - last.high) > 0.01f
                          || std::abs (air - last.air) > 0.01f;
        if (changed)
            for (int c = 0; c < numCh; ++c)
            { eqLow[c].lowShelf (sr, 90.0f, low); eqMid[c].peak (sr, 1100.0f, 0.6f, mid); eqHigh[c].highShelf (sr, 5500.0f, high); eqAir[c].highShelf (sr, 14000.0f, air, 1.0f); }
        last.low = low; last.mid = mid; last.high = high; last.air = air;

        bool mChanged = force || std::abs (s.match - lastMatch) > 0.005f;
        for (int b = 0; b < 10; ++b) if (std::abs (s.matchDb[(size_t) b] - lastMatchDb[(size_t) b]) > 0.02f) mChanged = true;
        if (mChanged)
        {
            matchOn = s.match > 0.005f;
            for (int c = 0; c < numCh; ++c)
                for (int b = 0; b < 10; ++b) eqMatch[c][b].peak (sr, kOct[b], 1.1f, juce::jlimit (-4.0f, 4.0f, s.matchDb[(size_t) b]) * s.match);
            lastMatch = s.match; lastMatchDb = s.matchDb;
        }
        const bool monoBass = s.bassMonoHz >= 20.0f;
        if (force || std::abs (s.bassMonoHz - lastMono) > 0.5f)
        {
            sideHp[0].highpass (sr, monoBass ? s.bassMonoHz : 120.0f);
            lastMono = s.bassMonoHz;
        }
        monoBassOn = monoBass;
        monoSubOn = false;
        force = false;
    }

    double sr = 48000, osRate = 192000;
    int numCh = 2, osLog2 = 2, lfe = -1, lch = 0, rch = 1, latency = 0;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    Biquad eqLow[kMaxCh], eqMid[kMaxCh], eqHigh[kMaxCh], eqAir[kMaxCh], eqMatch[kMaxCh][10], subHp[kMaxCh], tameEq[kMaxCh];
    // DC blocker after the saturator: one pole in double precision (a float biquad at 8 Hz / 192 kHz is noisy
    // and made the two channels of a mono source drift apart by up to −40 dB)
    struct DcBlock { double x1 = 0, y1 = 0, R = 0.9997; void set (double fs, double f) { R = std::exp (-2.0 * juce::MathConstants<double>::pi * f / fs); } void clear() { x1 = y1 = 0; }
                     inline float process (float x) noexcept { const double y = (double) x - x1 + R * y1; x1 = x; y1 = y; return (float) y; } } dcBlock[kMaxCh];
    Biquad tameDet, sideHp[2];
    Biquad rumble[kMaxCh][2], sunLow[kMaxCh], sunHigh[kMaxCh], warmDc[kMaxCh], dustHp[kMaxCh][4];
    float warmLp1[kMaxCh] {}, warmLp2[kMaxCh] {}, lastWarm = -1, lastRumble = -1, lastDust = -1;
    Biquad dustShelf[kMaxCh];
    LR4 xo1[kMaxCh], xo2[kMaxCh], ap[kMaxCh];
    float bandEnv[3] {}, bandGr[3] {}, bandLong[3] {}, grSlow[3] {}; long dbgN = 0;
    float tameEnv = 0, broadDet = 0, tameGrDb = 0, tameApplied = 0;
    float punchFast = 0, punchSlow = 0;
    float widthSm = 1.0f, corrN = 0, corrD1 = 1e-9f, corrD2 = 1e-9f;
    bool monoBassOn = false, monoSubOn = false, matchOn = false, force = true;
    Settings last; float lastMatch = -1, lastMono = -1; std::array<float, 10> lastMatchDb {};
    // limiter
    int laLen = 64, laPos = 0; double osLatency = 0; unsigned corrTick = 0; float widthGuard = 1.0f;
    std::vector<std::vector<float>> laDelay;
    std::vector<std::pair<long long, float>> minQ; long long qHead = 0, qTail = 0, idx = 0;
    std::vector<float> boxBuf; double boxSum = 0; int boxPos = 0;
    float limGain = 1, limEnv = 1;
    float trFast = 0, trSlow = 0;   // transient-aware saturation (linked across channels)
    // dry
    std::vector<std::vector<float>> dryDelay; int dryPos = 0;
    juce::AudioBuffer<float> tmp;
};
} // namespace om
