// OMEGA offline test: loudness accuracy, ceiling, assistants, level-matched compare, surround render, licence, speed.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
#include <thread>
#include <atomic>
using namespace om;

struct Head : juce::AudioPlayHead
{
    bool play = true; juce::int64 pos = 0;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (play); i.setTimeInSamples (pos); return i; }
};
static void setP (OmegaProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }

// a "mix": kick, bass, hats, chords, noise bed — fixed seed
struct Mix
{
    double t = 0, sr = 48000; juce::Random r { 3 };
    float lpL = 0, lpR = 0;
    void fill (juce::AudioBuffer<float>& b, float gain)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double beat = std::fmod (t * 2.0, 1.0);
            const float kick = (float) (std::sin (2 * M_PI * (50 + 90 * std::exp (-beat * 30)) * beat) * std::exp (-beat * 7));
            const float bass = (float) (0.35 * std::sin (2 * M_PI * 55 * t) * (0.6 + 0.4 * std::sin (2 * M_PI * 0.5 * t)));
            const double h = std::fmod (t * 8.0, 1.0);
            const float hat = (r.nextFloat() * 2 - 1) * (float) std::exp (-h * 40) * 0.25f;
            const float ch = (float) (0.12 * (std::sin (2 * M_PI * 329.6 * t) + std::sin (2 * M_PI * 392 * t) + std::sin (2 * M_PI * 493.9 * t)));
            lpL += 0.05f * ((r.nextFloat() * 2 - 1) - lpL); lpR += 0.05f * ((r.nextFloat() * 2 - 1) - lpR);
            b.setSample (0, i, gain * (kick + bass + hat + ch * 0.9f + 0.2f * lpL));
            b.setSample (1, i, gain * (kick + bass + hat * 0.6f + ch * 1.1f + 0.2f * lpR));
            t += 1.0 / sr;
        }
    }
};


// a more realistic programme: kick, snare, hats, bass, chords with harmonics, a lead, room noise.
// Spectrum close to a finished commercial mix (≈ −2.6 dB/oct); 'tilt' makes it darker (<0) or harsher (>0).
struct Song
{
    double t = 0, sr = 48000; juce::Random r { 11 }; float tilt = 0;
    float lp1 = 0, lp2 = 0, nL = 0, nR = 0, hp = 0, snLp = 0, prev = 0;
    float tone (double f, double ph) { double v = 0; for (int h = 1; h <= 8; ++h) v += std::sin (2 * M_PI * f * h * ph) / (h * h * 0.7 + 0.3); return (float) v; }
    void fill (juce::AudioBuffer<float>& b, float gain)
    {
        static const double prog[4] = { 110.0, 87.31, 130.81, 98.0 };
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double bt = t * 2.0, beat = std::fmod (bt, 1.0); const int bar = (int) (bt / 4.0) % 4, step = (int) bt % 4;
            const float kick = (float) (std::sin (2 * M_PI * (48 + 110 * std::exp (-beat * 28)) * beat) * std::exp (-beat * 6)) * 0.9f;
            const float nz = r.nextFloat() * 2 - 1;
            snLp += 0.35f * (nz - snLp);
            const float snare = (step == 1 || step == 3) ? (float) ((0.55 * snLp + 0.25 * std::sin (2 * M_PI * 190 * beat)) * std::exp (-beat * 14)) : 0.0f;
            const double h = std::fmod (t * 8.0, 1.0); hp = nz - prev; prev = nz;
            const float hat = hp * (float) std::exp (-h * 35) * 0.16f;
            const double root = prog[bar];
            const float bass = 0.42f * tone (root / 2, t) * (float) (0.7 + 0.3 * std::exp (-beat * 3));
            const float pad = 0.07f * (tone (root * 2, t) + tone (root * 2 * 1.26, t) + tone (root * 3, t));
            const double nb = std::fmod (t * 4.0, 1.0); const int note = (int) (t * 4.0) % 8;
            const double lf = root * 4 * std::pow (2.0, (double) ((note * 5) % 12) / 12.0);
            const float lead = 0.08f * tone (lf, t) * (float) std::exp (-nb * 2.5) * (float) (1.0 + 0.2 * std::sin (2 * M_PI * 5.5 * t));
            nL += 0.08f * ((r.nextFloat() * 2 - 1) - nL); nR += 0.08f * ((r.nextFloat() * 2 - 1) - nR);
            float L = kick + snare + hat + bass + pad * 0.9f + lead * 1.1f + 0.05f * nL;
            float R = kick + snare * 0.95f + hat * 0.7f + bass + pad * 1.1f + lead * 0.9f + 0.05f * nR;
            // tilt: one-pole shelf split at ~1.5 kHz
            lp1 += 0.18f * (L - lp1); lp2 += 0.18f * (R - lp2);
            const float g = std::pow (10.0f, tilt / 20.0f);
            L = lp1 + (L - lp1) * g; R = lp2 + (R - lp2) * g;
            b.setSample (0, i, gain * L); b.setSample (1, i, gain * R);
            t += 1.0 / sr;
        }
    }
};

static float slope (const std::array<float, 10>& s)
{
    double sx = 0, sy = 0, sxx = 0, sxy = 0; int c = 0;
    for (int k = 1; k <= 8; ++k) { sx += k; sy += s[(size_t) k]; sxx += k * k; sxy += k * s[(size_t) k]; ++c; }
    return (float) ((c * sxy - sx * sy) / (c * sxx - sx * sx));
}

// measure every Universe × amount on the same programme at the −18 LUFS sweet spot
static int measure (float tilt)
{
    const double sr = 48000; const int bs = 512; juce::MidiBuffer midi;
    // calibrate the programme to −18 LUFS integrated
    float gain = 0.3f;
    { LoudnessMeter m; m.prepare (sr, 2, juce::AudioChannelSet::stereo()); Song s; s.tilt = tilt; juce::AudioBuffer<float> b (2, bs);
      for (int k = 0; k < 900; ++k) { s.fill (b, gain); m.process (b.getArrayOfReadPointers(), bs); }
      gain *= std::pow (10.0f, (-18.0f - m.integrated()) / 20.0f); }
    std::printf ("tilt %+.0f dB  |  universe        amt   LUFS-out  gain   TP     PLR   slope-in slope-out  GR(lo/mid/hi)  lim   width  tame  punch\n", tilt);
    for (int u = 0; u < kNumUniverses; ++u)
        for (float a : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
        {
            OmegaProcessor q; Head hq; q.setPlayHead (&hq); q.setPlayConfigDetails (2, 2, sr, bs); q.prepareToPlay (sr, bs);
            setP (q, "autopilot", 0.0f); setP (q, "universe", (float) u); setP (q, "amount", a); setP (q, "target", 0.0f); setP (q, "ceiling", -1.0f);
            Song s; s.tilt = tilt; juce::AudioBuffer<float> b (2, bs);
            double gr[3] = {}, lim = 0, wid = 0, tame = 0, punch = 0; int n = 0;
            for (int k = 0; k < 1700; ++k)
            {
                if (k == 300) q.resetMeters();
                s.fill (b, gain); q.processBlock (b, midi); hq.pos += bs;
                if (k % 4 == 0) pump (0);
                if (k >= 300) { for (int j = 0; j < 3; ++j) gr[j] += q.engine.grBand[j].load(); lim += q.engine.grLimit.load(); wid += q.engine.widthNow.load(); tame += q.engine.tameAct.load(); punch += q.engine.punchAct.load(); ++n; }
            }
            for (int k = 0; k < 20; ++k) pump (5);
            const float I = q.getIntegrated(), tp = q.truePeakMax.load();
            std::printf ("               %-14s %4.0f%%  %7.2f  %+5.2f  %5.2f  %5.2f  %7.2f  %7.2f    %4.1f/%4.1f/%4.1f  %5.2f  %4.2f  %5.2f %5.2f\n",
                         kUniverses[u].en, a * 100, I, I + 18.0f, tp, tp - I, slope (q.specInLong), slope (q.specOutLong),
                         gr[0] / n, gr[1] / n, gr[2] / n, lim / n, wid / n, tame / n, punch / n);
            q.setPlayHead (nullptr);
        }
    return 0;
}


// render a real mix offline at a loudness target: render in.wav out.wav universe amount targetLUFS [ceiling] [key=value ...]
static int renderFile (int argc, char** argv)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (juce::String (argv[2]))));
    if (! rd) { std::printf ("cannot read\n"); return 1; }
    const double sr = rd->sampleRate; const int len = (int) rd->lengthInSamples, bs = 512;
    juce::AudioBuffer<float> in (2, len); rd->read (&in, 0, len, 0, true, true);
    const int uni = juce::String (argv[4]).getIntValue(); const float amt = juce::String (argv[5]).getFloatValue();
    const float tgt = juce::String (argv[6]).getFloatValue(); const float ceil = argc > 7 ? juce::String (argv[7]).getFloatValue() : -1.0f;
    float drive = 0; juce::AudioBuffer<float> out;
    float lastI = 0, lastD = 0; bool have = false;
    for (int it = 0; it < 7; ++it)
    {
        OmegaProcessor q; Head hq; q.setPlayHead (&hq); q.setPlayConfigDetails (2, 2, sr, bs); q.prepareToPlay (sr, bs);
        setP (q, "autopilot", 0.0f); setP (q, "universe", (float) uni); setP (q, "amount", amt); setP (q, "target", 0.0f);
        setP (q, "ceiling", ceil); setP (q, "drive", drive);
        for (int a = 8; a < argc; ++a) { auto kv = juce::StringArray::fromTokens (argv[a], "=", ""); if (kv.size() == 2) setP (q, kv[0].toRawUTF8(), kv[1].getFloatValue()); }
        q.setNonRealtime (true);
        const int lat = q.getLatencySamples();
        out.setSize (2, len + lat); juce::MidiBuffer midi; juce::AudioBuffer<float> b (2, bs);
        for (int p = 0; p < len + lat; p += bs)
        {
            const int n = std::min (bs, len + lat - p); b.setSize (2, n, false, false, true); b.clear();
            for (int c = 0; c < 2; ++c) if (p < len) b.copyFrom (c, 0, in, c, p, std::min (n, len - p));
            q.processBlock (b, midi); hq.pos += n;
            for (int c = 0; c < 2; ++c) out.copyFrom (c, p, b, c, 0, n);
        }
        LoudnessMeter m; m.prepare (sr, 2, juce::AudioChannelSet::stereo());
        m.process (out.getArrayOfReadPointers(), out.getNumSamples());
        const float I = m.integrated();
        std::printf ("  drive %+6.2f dB -> %.2f LUFS (latency %d)\n", drive, I, lat);
        if (std::abs (I - tgt) < 0.05f) { lastD = drive; break; }
        float nd;
        if (have && std::abs (I - lastI) > 1e-3f) nd = drive + (tgt - I) * (drive - lastD) / (I - lastI); else nd = drive + (tgt - I);
        lastI = I; lastD = drive; have = true; drive = juce::jlimit (-24.0f, 24.0f, nd);
        q.setPlayHead (nullptr);
        if (it == 6) break;
        // keep trimmed result of this pass for the final write
        juce::ignoreUnused (lat);
        out.setSize (2, len + lat, true);
        if (it < 6) continue;
    }
    // trim latency and write 24-bit wav
    OmegaProcessor q0; q0.setPlayConfigDetails (2, 2, sr, bs); q0.prepareToPlay (sr, bs); const int lat = q0.getLatencySamples();
    juce::AudioBuffer<float> res (2, len); for (int c = 0; c < 2; ++c) res.copyFrom (c, 0, out, c, lat, len);
    juce::File of { juce::String (argv[3]) }; of.deleteFile();
    std::unique_ptr<juce::FileOutputStream> os (of.createOutputStream());
    juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0));
    if (w) { os.release(); w->writeFromAudioSampleBuffer (res, 0, len); }
    return 0;
}

static bool actOk (const psl::act::Result& r) { return r.status == psl::act::Status::ok || r.status == psl::act::Status::offline; }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "measure") { for (int i = 2; i < argc; ++i) measure (juce::String (argv[i]).getFloatValue()); if (argc == 2) measure (0.0f); return 0; }
    if (argc > 6 && juce::String (argv[1]) == "render") return renderFile (argc, argv);
    int fails = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "[ok]  " : "[FAIL]", what); if (! ok) ++fails; };
    const double sr = 48000; const int bs = 512;

    // 1. loudness meter accuracy: 997 Hz sine at -20 dBFS stereo → -20 LUFS (+ -3.01 per channel + summing = -20.0)
    {
        LoudnessMeter m; m.prepare (sr, 2, juce::AudioChannelSet::stereo());
        juce::AudioBuffer<float> b (2, bs); double ph = 0;
        for (int k = 0; k < 400; ++k) { for (int i = 0; i < bs; ++i) { const float v = 0.1f * (float) std::sin (ph); ph += 2 * M_PI * 997 / sr; b.setSample (0, i, v); b.setSample (1, i, v); } m.process (b.getArrayOfReadPointers(), bs); }
        std::printf ("        997 Hz @ -20 dBFS stereo: short-term %.2f LUFS, integrated %.2f\n", m.shortTerm.load(), m.integrated());
        check (std::abs (m.integrated() - (-20.0f)) < 0.3f, "BS.1770 meter reads -20 LUFS (±0.3)");
    }

    OmegaProcessor p; Head head; p.setPlayHead (&head);
    p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
    std::printf ("        latency: %d samples (%.2f ms)\n", p.getLatencySamples(), p.getLatencySamples() * 1000.0 / sr);
    check (p.getLatencySamples() > 0 && p.getLatencySamples() < 400, "latency reported and small");

    Mix mix; juce::AudioBuffer<float> b (2, bs); juce::MidiBuffer midi;
    auto run = [&] (int blocks, float g, std::function<void()> each = {})
    {
        float mx = 0; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            mix.fill (b, g); p.processBlock (b, midi); head.pos += bs;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < bs; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v)) finite = false; mx = std::max (mx, std::abs (v)); }
            if (k % 8 == 0) { pump (1); if (each) each(); }
        }
        return std::make_pair (mx, finite);
    };

    // 2. assistants (manual mode): auto input then match target −14
    setP (p, "autopilot", 0.0f);
    p.startAutoInput();
    for (int k = 0; k < 220 && (k < 5 || p.isAutoInput()); ++k) { run (6, 0.25f); pump (34); }
    std::printf ("        auto input set to %.1f dB (input momentary ≈ %.1f LUFS)\n", p.apvts.getRawParameterValue ("input")->load(), p.meterIn.momentary.load() + p.apvts.getRawParameterValue ("input")->load());
    for (int u : { 0, 1, 2, 3, 4, 5 })
    {
        setP (p, "universe", (float) u); setP (p, "amount", 0.7f); setP (p, "drive", 0.0f);
        p.startLoudnessMatch();
        for (int k = 0; k < 280 && p.isLoudMatch(); ++k) { run (6, 0.25f); pump (34); }
        auto res = run (400, 0.25f);
        p.resetMeters(); run (600, 0.25f);
        const float integ = p.getIntegrated();
        std::printf ("        %-14s drive %.1f dB → integrated %.2f LUFS, true peak max %.2f dBTP, sample peak %.2f dBFS\n", kUniverses[u].en,
                     p.apvts.getRawParameterValue ("drive")->load(), integ, p.truePeakMax.load(), gainToDb (res.first));
        check (res.second, "finite output");
        check (std::abs (integ - (-14.0f)) < 1.2f, "  loudness assistant lands on −14 LUFS (±1.2)");
        check (p.truePeakMax.load() <= -1.0f + 0.35f, "  true peak stays at the −1 dBTP ceiling (≤ −0.65)");
        check (gainToDb (res.first) <= -1.0f + 0.001f, "  sample peak never above the ceiling");
    }

    // 3. level-matched compare
    {
        const float before = p.meterOut.shortTerm.load();
        setP (p, "compare", 1.0f); run (300, 0.25f);
        // measure what the user hears
        LoudnessMeter heard; heard.prepare (sr, 2, juce::AudioChannelSet::stereo());
        for (int k = 0; k < 300; ++k) { mix.fill (b, 0.25f); p.processBlock (b, midi); heard.process (b.getArrayOfReadPointers(), bs); if (k % 8 == 0) pump (1); }
        std::printf ("        compare: OMEGA %.1f LUFS vs bypass heard %.1f LUFS\n", before, heard.shortTerm.load());
        check (std::abs (heard.shortTerm.load() - before) < 1.0f, "COMPARE plays the dry mix at the same loudness (±1 LU)");
        setP (p, "compare", 0.0f);
    }

    // 2b. match target started on a quiet intro: the follow-up trim brings the song's integrated loudness to the target
    {
        setP (p, "universe", 0.0f); setP (p, "amount", 0.5f); setP (p, "drive", 0.0f);
        p.startLoudnessMatch();
        for (int k = 0; k < 280 && p.isLoudMatch(); ++k) { run (6, 0.08f); pump (34); }
        const float d0 = p.apvts.getRawParameterValue ("drive")->load();
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        while (juce::Time::getMillisecondCounterHiRes() - t0 < 60000.0) { run (6, 0.16f); pump (30); }
        p.resetMeters(); run (600, 0.16f);
        const float integ = p.getIntegrated();
        std::printf ("        quiet intro: drive %.1f → %.1f dB, loud part integrated %.2f LUFS\n", d0, p.apvts.getRawParameterValue ("drive")->load(), integ);
        check (std::abs (integ - (-14.0f)) < 0.8f, "match target keeps listening and fixes a quiet-intro guess (±0.8 LU)");
    }

    // 4. speed
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        run (2000, 0.25f);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        const double audioMs = 2000.0 * bs * 1000.0 / sr;
        std::printf ("        CPU: %.1f ms for %.0f ms of audio (%.1f%% of one core, 4x oversampling)\n", ms, audioMs, 100.0 * ms / audioMs);
        check (ms / audioMs < 0.25, "realtime-safe CPU (< 25% of one core in a debug-ish build)");
    }

    // 5. surround file mastering (CONSTELLATION 7.1.4 export)
    {
        juce::File src ("/home/claude/constellation/build/test_7.1.4.wav");
        if (src.existsAsFile())
        {
            p.renderFile (src);
            for (int k = 0; k < 400 && p.renderProgress.load() < 1.5f; ++k) pump (25);
            juce::WavAudioFormat w;
            std::unique_ptr<juce::AudioFormatReader> a (w.createReaderFor (src.createInputStream().release(), true));
            std::unique_ptr<juce::AudioFormatReader> o (w.createReaderFor (juce::File (p.renderResult).createInputStream().release(), true));
            check (o != nullptr && a != nullptr && o->numChannels == 12 && o->lengthInSamples == a->lengthInSamples, "7.1.4 file mastered: same channels, same length (latency compensated)");
            if (o) std::printf ("        rendered %s: %d ch, %lld samples, layout %s\n", juce::File (p.renderResult).getFileName().toRawUTF8(), (int) o->numChannels, (long long) o->lengthInSamples, o->getChannelLayout().getDescription().toRawUTF8());
        }
    }

    // 6. licence
    {
        auto& L = OmegaProcessor::licence();
        std::printf ("        trial days left %d\n", L.daysLeft.load());
        check (! L.expired() && L.daysLeft.load() == 15, "15-day trial on first run");
        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (1240, 800);
            dynamic_cast<OmegaEditor*> (ed.get())->showLicence();
            for (int k = 0; k < 20; ++k) { mix.fill (b, 0.25f); p.processBlock (b, midi); pump (34); }
            juce::Image img (juce::Image::ARGB, 1240, 800, true); { juce::Graphics g (img); ed->paintEntireComponent (g, true); }
            juce::File f ("/home/claude/omega/build/omega_licence.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        }
        check (! actOk (OmegaProcessor::activate ("someone@example.com", "ABCDEF12")), "bad key rejected");
        const auto tk = juce::SystemStats::getEnvironmentVariable ("OMEGA_TEST_KEY", {}), te = juce::SystemStats::getEnvironmentVariable ("OMEGA_TEST_EMAIL", {});
        if (tk.isNotEmpty()) check (actOk (OmegaProcessor::activate (te.toUpperCase(), tk)), "valid OMEGA key accepted (case-insensitive e-mail)");
        else std::printf ("        (no OMEGA_TEST_KEY: activation test skipped)\n");
    }


    // 8. PRO stages on the engine itself
    {
        auto bandEnergy = [&] (float star, float warm, float magicAmt, float chr, float rumbleHz, bool clicks, int* fixed, float* lowR, float* hiR, float* clickResidue)
        {
            Engine e; e.prepare (sr, bs, 2, 2, juce::AudioChannelSet::stereo());
            Settings st; st.universe = 5; st.amount = 0.0f; st.ceilingDb = -0.1f; st.stardust = star; st.warmth = warm; st.magic = magicAmt; st.character = chr; st.derumbleHz = rumbleHz;
            Mix m2; juce::AudioBuffer<float> bb (2, bs);
            Biquad lo, hi; lo.lowpass (sr, 250.0f); hi.highpass (sr, 11000.0f);
            double eLo = 0, eHi = 0, eAll = 0, resid = 0; long long n = 0; const int lat = e.getLatency();
            std::vector<long long> clickAt;
            for (int k = 0; k < 900; ++k)
            {
                m2.fill (bb, 0.12f);
                if (clicks && k % 23 == 5) { const int at = 100 + (k % 7) * 40; bb.setSample (0, at, bb.getSample (0, at) + 0.45f); bb.setSample (1, at, bb.getSample (1, at) - 0.3f); clickAt.push_back ((long long) k * bs + at + lat); }
                e.process (bb, st);
                for (int i = 0; i < bs; ++i)
                {
                    const float v = bb.getSample (0, i);
                    const float l = lo.process (v), h = hi.process (v);
                    if (k > 40) { eLo += l * l; eHi += h * h; eAll += v * v; }
                    ++n;
                }
                // residue: largest jump around each click position that has come out
                for (auto ca : clickAt)
                {
                    const long long base = (long long) k * bs;
                    if (ca >= base + 1 && ca < base + bs - 1) { const int i = (int) (ca - base); resid = std::max (resid, (double) std::abs (bb.getSample (0, i) - 0.5f * (bb.getSample (0, i - 1) + bb.getSample (0, i + 1)))); }
                }
            }
            if (fixed) *fixed = e.declick.clicks.load();
            if (lowR) *lowR = (float) (10 * std::log10 (eLo / eAll)); if (hiR) *hiR = (float) (10 * std::log10 (eHi / eAll + 1e-12));
            if (clickResidue) *clickResidue = (float) resid;
        };
        float lo0, hi0, lo1, hi1, r0, r1; int f0 = 0, f1 = 0, fClean = 0;
        bandEnergy (0, 0, 0, 0, 0, false, nullptr, &lo0, &hi0, nullptr);
        bandEnergy (1, 0, 0, 0, 0, false, nullptr, nullptr, &hi1, nullptr);
        std::printf ("        STARDUST: energy above 11 kHz %.1f dB → %.1f dB\n", hi0, hi1);
        check (hi1 > hi0 + 1.0f, "STARDUST adds air above 11 kHz");
        bandEnergy (0, 1, 0, 0, 0, false, nullptr, &lo1, &hi1, nullptr);
        std::printf ("        SUN: lows %.1f → %.1f dB, top %.1f → %.1f dB\n", lo0, lo1, hi0, hi1);
        check ((lo1 - hi1) > (lo0 - hi0) + 2.0f, "SUN: warmer (low-to-top tilt +2 dB or more)");
        bandEnergy (0, 0, 0, 0, 0, true, &f0, nullptr, nullptr, &r0);
        bandEnergy (0, 0, 1, 0, 0, true, &f1, nullptr, nullptr, &r1);
        bandEnergy (0, 0, 1, 0, 0, false, &fClean, nullptr, nullptr, nullptr);
        std::printf ("        MAGIC: 40 clicks injected → %d fixed (click residue %.3f → %.3f); clean mix false detections: %d in 9.6 s\n", f1, r0, r1, fClean);
        check (f1 >= 34, "MAGIC finds the clicks (≥ 85 %)");
        check (r1 < r0 * 0.35f, "MAGIC removes most of each click");
        check (fClean <= 6, "MAGIC leaves clean music (hats, kick) alone");
        float loR; bandEnergy (0, 0, 0, 0, 30, false, nullptr, &loR, nullptr, nullptr);
        check (std::isfinite (loR), "DERUMBLE stable");
        float hiT; bandEnergy (0, 0, 0, 1, 0, false, nullptr, nullptr, &hiT, nullptr);
        check (std::isfinite (hiT), "CHARACTER (tape) stable");
    }

    // 9. automation is smooth: a +12 dB output jump in one block is ramped, never a step
    {
        OmegaProcessor q; Head hq; q.setPlayHead (&hq); q.setPlayConfigDetails (2, 2, sr, bs); q.prepareToPlay (sr, bs);
        setP (q, "autopilot", 0.0f); setP (q, "amount", 0.0f); setP (q, "universe", 5.0f); setP (q, "ceiling", 0.0f); setP (q, "output", -12.0f);
        juce::AudioBuffer<float> bb (2, bs); double ph = 0; float maxStep = 0, last = 0;
        for (int k = 0; k < 200; ++k)
        {
            if (k == 120) setP (q, "output", 0.0f);
            for (int i = 0; i < bs; ++i) { const float v = 0.05f * (float) std::sin (ph); ph += 2 * M_PI * 100.0 / sr; bb.setSample (0, i, v); bb.setSample (1, i, v); }
            q.processBlock (bb, midi);
            for (int i = 0; i < bs; ++i) { const float y = bb.getSample (0, i); if (k > 100) maxStep = std::max (maxStep, std::abs (y - last)); last = y; }
        }
        const float theory = 0.05f * 2.2f * (float) (2 * M_PI * 100.0 / sr) * 1.3f;   // max slope of the final sine (+ margin)
        std::printf ("        output automation: largest sample step %.5f (smooth limit %.5f)\n", maxStep, theory);
        check (maxStep < theory, "no zipper / click when automating Output");
        // host text entry understands units
        auto* o = q.apvts.getParameter ("output"); auto* w = q.apvts.getParameter ("warmth");
        check (std::abs (o->convertFrom0to1 (o->getValueForText ("+3 dB")) - 3.0f) < 0.01f && std::abs (w->getValueForText ("50 %") - 0.5f) < 0.01f, "host text entry: \"+3 dB\", \"50 %\"");
        std::printf ("        warmth 0.62 shows as \"%s\", tame -0.4 as \"%s\"\n", w->getText (0.62f, 20).toRawUTF8(), q.apvts.getParameter ("tame")->getText (0.3f, 20).toRawUTF8());
        q.setPlayHead (nullptr);
    }

    // 10. AUTOPILOT: no knob touched, quiet or hot mix → sweet spot + Target
    for (float g : { 0.04f, 0.7f })
    {
        OmegaProcessor q; Head hq; q.setPlayHead (&hq); q.setPlayConfigDetails (2, 2, sr, bs); q.prepareToPlay (sr, bs);
        setP (q, "universe", 1.0f);
        Mix m3; juce::AudioBuffer<float> bb (2, bs);
        for (int k = 0; k < 1500; ++k) { m3.fill (bb, g); q.processBlock (bb, midi); hq.pos += bs; if (k % 3 == 0) pump (1); if (k % 6 == 0) pump (30); }
        q.resetMeters();
        for (int k = 0; k < 600; ++k) { m3.fill (bb, g); q.processBlock (bb, midi); if (k % 6 == 0) pump (30); }
        const float inLvl = q.meterIn.shortTerm.load() + q.autoGainDb.load(), integ = q.getIntegrated();
        std::printf ("        autopilot, mix gain %.2f: input correction %+.1f dB → %.1f LUFS in; drive %.1f dB → %.2f LUFS out, TP %.2f\n",
                     g, q.autoGainDb.load(), inLvl, q.apvts.getRawParameterValue ("drive")->load(), integ, q.truePeakMax.load());
        check (std::abs (inLvl - (-16.5f)) < 2.0f, "  AUTOPILOT puts the input in the sweet spot");
        check (std::abs (integ - (-14.0f)) < 1.5f, "  AUTOPILOT learns the −14 Target by itself");
        q.setPlayHead (nullptr);
    }

    // 12. the sky renders fast enough to switch Universes without a hitch
    {
        auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto gi = om::cosmos::galaxy (512, juce::Colours::orange, 3, 2.6f, 4);
        const double gms = juce::Time::getMillisecondCounterHiRes() - t0; t0 = juce::Time::getMillisecondCounterHiRes();
        auto sd = om::cosmos::sunDisc (160, 0.6f); auto co = om::cosmos::corona (120, 20.0f, 0.6f); auto mo = om::cosmos::moon (160);
        const double sms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("        galaxy 512 px: %.0f ms · sun + corona + moon: %.0f ms\n", gms, sms);
        check (gms < 400 && sms < 120 && gi.isValid() && mo.isValid(), "sky images render fast");
    }


    // 13. ENGINEERING BATTERY — what a mastering engineer (and Logic / auval / pluginval) will check
    {
        auto makeP = [&] (OmegaProcessor& q, Head& hq, double rate, int block, juce::AudioChannelSet in, juce::AudioChannelSet out)
        {
            q.setPlayHead (&hq);
            juce::AudioProcessor::BusesLayout L; L.inputBuses.add (in); L.outputBuses.add (out);
            q.setBusesLayout (L);
            q.setPlayConfigDetails (in.size(), out.size(), rate, block); q.prepareToPlay (rate, block);
            setP (q, "autopilot", 0.0f); setP (q, "target", 0.0f);
        };
        // 13a. latency is exact at every quality and sample rate (impulse lands on the reported sample)
        bool latOk = true; juce::String latTxt;
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int qq = 0; qq < 3; ++qq)
            {
                OmegaProcessor q; Head hq;
                q.apvts.getParameter ("quality")->setValueNotifyingHost (q.apvts.getParameter ("quality")->convertTo0to1 ((float) qq));
                makeP (q, hq, rate, 256, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
                setP (q, "amount", 0.0f); setP (q, "universe", 5.0f); setP (q, "ceiling", 0.0f);
                const int lat = q.getLatencySamples();
                // music in → find the delay where output lines up best with input (what PDC must match)
                juce::Random nr (3); juce::AudioBuffer<float> b (2, 256); std::vector<float> xin, yout;
                for (int k = 0; k < 400; ++k) { for (int i = 0; i < 256; ++i) { const float v = 0.03f * (nr.nextFloat() * 2 - 1); b.setSample (0, i, v); b.setSample (1, i, v); } for (int i = 0; i < 256; ++i) xin.push_back (b.getSample (0, i)); q.processBlock (b, midi); for (int i = 0; i < 256; ++i) yout.push_back (b.getSample (0, i)); }
                int pk = -1; double best = -1e9;
                for (int d = lat - 20; d <= lat + 20; ++d)
                {
                    double c = 0; for (size_t i = 20000; i < xin.size() - 1000; ++i) c += (double) xin[i] * yout[i + (size_t) d];
                    if (c > best) { best = c; pk = d; }
                }
                if (pk != lat) latOk = false;
                latTxt << (int) (rate / 1000) << "k/" << (1 << (qq + 1)) << "x:" << lat << (pk == lat ? "" : "(peak " + juce::String (pk) + ")") << " ";
                q.setPlayHead (nullptr);
            }
        std::printf ("        latency (samples): %s\n", latTxt.toRawUTF8());
        check (latOk, "latency reported = real delay (±1 sample) at 44.1/48/96/192 kHz × 2x/4x/8x");

        // 13b. transparency at 0 %: frequency response flat, and the compare signal is sample-aligned
        {
            OmegaProcessor q; Head hq; makeP (q, hq, 48000, 512, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
            setP (q, "amount", 0.0f); setP (q, "universe", 5.0f); setP (q, "ceiling", 0.0f);
            float worst = 0; juce::String resp;
            for (double f : { 30.0, 100.0, 1000.0, 5000.0, 10000.0, 16000.0, 19000.0 })
            {
                juce::AudioBuffer<float> b (2, 512); double ph = 0, eIn = 0, eOut = 0;
                for (int k = 0; k < 120; ++k)
                {
                    for (int i = 0; i < 512; ++i) { const float v = 0.1f * (float) std::sin (ph); ph += 2 * M_PI * f / 48000; b.setSample (0, i, v); b.setSample (1, i, v); if (k >= 40) eIn += v * v; }
                    q.processBlock (b, midi);
                    for (int i = 0; i < 512; ++i) if (k >= 40) eOut += b.getSample (0, i) * b.getSample (0, i);
                }
                const float db = (float) (10 * std::log10 (eOut / eIn));
                worst = std::max (worst, std::abs (db)); resp << (int) f << "Hz " << juce::String (db, 2) << "  ";
            }
            std::printf ("        response at 0 %%: %s\n", resp.toRawUTF8());
            check (worst < 0.25f, "0 %: flat response 30 Hz – 19 kHz (±0.25 dB)");
        }
        // 13c. odd and oversized blocks (Logic bounces with bigger blocks) give the same result as normal blocks
        {
            int cfg = 0;
            auto render = [&] (std::vector<int> sizes)
            {
                OmegaProcessor q; Head hq; makeP (q, hq, 48000, 512, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
                setP (q, "universe", cfg >= 10 && cfg < 20 ? 0.0f : 3.0f); setP (q, "amount", cfg == 1 ? 0.0f : 0.8f); setP (q, "drive", cfg >= 1 ? 0.0f : 6.0f);
                if (cfg >= 20) { setP (q, "universe", 5.0f); setP (q, "amount", 0.0f); setP (q, cfg == 20 ? "glue" : cfg == 21 ? "punch" : cfg == 22 ? "tame" : cfg == 23 ? "harmonics" : cfg == 24 ? "clip" : "width", 1.0f); }
                if (cfg == 0) { setP (q, "magic", 0.5f); setP (q, "warmth", 0.5f); setP (q, "stardust", 0.5f); }
                Song sg; std::vector<float> out; size_t si = 0;
                for (int done = 0; done < 48000 * 4; )
                {
                    const int n = sizes[si++ % sizes.size()];
                    juce::AudioBuffer<float> b (2, n); sg.fill (b, 0.2f); q.processBlock (b, midi);
                    for (int i = 0; i < n; ++i) out.push_back (b.getSample (0, i));
                    done += n;
                }
                q.setPlayHead (nullptr);
                return out;
            };
            cfg = 0;
            auto a = render ({ 512 }), b2 = render ({ 1, 7, 33, 997, 4096, 64, 2048 });
            double maxd = 0; bool fin = true;
            for (size_t i = 0; i < std::min (a.size(), b2.size()); ++i) { maxd = std::max (maxd, (double) std::abs (a[i] - b2[i])); fin = fin && std::isfinite (b2[i]); }
            std::printf ("        block sizes 1…4096 vs 512: max difference %.2e\n", maxd);
            check (fin && maxd < 2e-3, "any block size (1 … 4096, bigger than announced) → same sound, no crash");
        }
        // 13d. mono, mono→stereo and 7.1.4 layouts
        {
            OmegaProcessor q; Head hq; makeP (q, hq, 48000, 512, juce::AudioChannelSet::mono(), juce::AudioChannelSet::mono());
            setP (q, "universe", 1.0f); setP (q, "amount", 0.7f);
            juce::AudioBuffer<float> b (1, 512); Song sg; bool ok = true;
            for (int k = 0; k < 200; ++k) { juce::AudioBuffer<float> t (2, 512); sg.fill (t, 0.2f); b.copyFrom (0, 0, t, 0, 0, 512); q.processBlock (b, midi); for (int i = 0; i < 512; ++i) ok = ok && std::isfinite (b.getSample (0, i)) && std::abs (b.getSample (0, i)) <= 1.0f; }
            check (ok && q.isBusesLayoutSupported (q.getBusesLayout()), "mono track: supported and clean");
            q.setPlayHead (nullptr);
            OmegaProcessor m; Head hm; makeP (m, hm, 48000, 512, juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo());
            setP (m, "universe", 0.0f); setP (m, "amount", 0.5f);
            juce::AudioBuffer<float> s2 (2, 512); bool same = true; bool fin = true;
            for (int k = 0; k < 200; ++k) { juce::AudioBuffer<float> t (2, 512); sg.fill (t, 0.2f); s2.copyFrom (0, 0, t, 0, 0, 512); s2.clear (1, 0, 512); m.processBlock (s2, midi);
                for (int i = 0; i < 512; ++i) { fin = fin && std::isfinite (s2.getSample (1, i)); if (k > 20) same = same && std::abs (s2.getSample (0, i) - s2.getSample (1, i)) < 1e-4f; } }
            check (fin && same, "mono → stereo insert (Logic): both sides carry the signal");
            m.setPlayHead (nullptr);
        }
        // 13e. garbage in (NaN / inf) never poisons the master bus
        {
            OmegaProcessor q; Head hq; makeP (q, hq, 48000, 512, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
            juce::AudioBuffer<float> b (2, 512); Song sg; bool ok = true;
            for (int k = 0; k < 100; ++k)
            {
                sg.fill (b, 0.2f);
                if (k == 30) { b.setSample (0, 10, std::numeric_limits<float>::quiet_NaN()); b.setSample (1, 11, std::numeric_limits<float>::infinity()); }
                q.processBlock (b, midi);
                if (k > 40) for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) ok = ok && std::isfinite (b.getSample (c, i));
            }
            check (ok, "a NaN / inf from another plug-in is absorbed (audio recovers immediately)");
            q.setPlayHead (nullptr);
        }
        // 13f. offline bounce is deterministic: two bounces of the same song with AUTOPILOT on are bit-identical
        {
            auto bounce = [&]
            {
                OmegaProcessor q; Head hq; makeP (q, hq, 48000, 1024, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
                setP (q, "autopilot", 1.0f); setP (q, "target", 1.0f); q.setNonRealtime (true);
                Song sg; std::vector<float> out; juce::AudioBuffer<float> b (2, 1024);
                for (int k = 0; k < 600; ++k) { sg.fill (b, 0.15f); q.processBlock (b, midi); hq.pos += 1024; if (k % 3 == 0) pump (1); for (int i = 0; i < 1024; i += 7) out.push_back (b.getSample (0, i)); }
                const float g = q.autoGainDb.load(), d = q.apvts.getRawParameterValue ("drive")->load();
                q.setPlayHead (nullptr);
                return std::make_tuple (out, g, d);
            };
            auto [o1, g1, d1] = bounce(); auto [o2, g2, d2] = bounce();
            check (o1 == o2 && g1 == 0.0f && d1 == 0.0f, "offline bounce: nothing moves by itself, two bounces are identical");
        }
        // 13g. every setting survives save → reopen exactly
        {
            OmegaProcessor a; juce::Random r (99);
            for (auto* prm : a.getParameters()) prm->setValueNotifyingHost (r.nextFloat());
            juce::MemoryBlock mb; a.getStateInformation (mb);
            OmegaProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            bool same = true; juce::String bad;
            auto pa = a.getParameters(), pb = b.getParameters();
            for (int i = 0; i < pa.size(); ++i) if (pa[i]->getText (pa[i]->getValue(), 40) != pb[i]->getText (pb[i]->getValue(), 40) && ! pa[i]->getName (40).startsWith ("Compare") && ! pa[i]->getName (40).startsWith ("Delta")) { same = false; bad << pa[i]->getName (30) << " "; }
            if (! same) std::printf ("        not restored: %s\n", bad.toRawUTF8());
            check (same, "save / reopen restores every parameter exactly");
        }
        // 13h. random automation of everything at once: never above the ceiling, never NaN
        {
            OmegaProcessor q; Head hq; makeP (q, hq, 44100, 256, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
            juce::Random r (7); Song sg; juce::AudioBuffer<float> b (2, 256); bool ok = true; float tpMax = -100;
            for (int k = 0; k < 3000; ++k)
            {
                if (k % 8 == 0) for (auto* prm : q.getParameters()) if (prm->isAutomatable() && prm->getName (20) != "Compare (level-matched)" && ! prm->getName (20).startsWith ("Delta")) prm->setValueNotifyingHost (r.nextFloat());
                const float ceil = q.apvts.getRawParameterValue ("ceiling")->load();
                sg.fill (b, 0.4f); q.processBlock (b, midi);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) { const float v = b.getSample (c, i); ok = ok && std::isfinite (v) && std::abs (v) <= juce::Decibels::decibelsToGain (ceil) * 1.0001f + 1e-6f; }
                tpMax = std::max (tpMax, juce::Decibels::gainToDecibels (b.getMagnitude (0, 256)));
            }
            check (ok, "3000 blocks of random automation: finite and never over the ceiling (sample peak)");
            q.setPlayHead (nullptr);
        }
    }


    // 14. editor open while a host thread automates every parameter and audio runs (pluginval "Editor Automation")
    {
        OmegaProcessor q; Head hq; q.setPlayHead (&hq); q.setPlayConfigDetails (2, 2, 48000, 512); q.prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (q.createEditor()); ed->setVisible (true); ed->addToDesktop (0);
        std::atomic<bool> stop { false };
        std::thread audio ([&] { Song sg; juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; while (! stop) { sg.fill (b, 0.2f); { const juce::ScopedLock sl (q.getCallbackLock()); if (! q.isSuspended()) q.processBlock (b, m); } std::this_thread::sleep_for (std::chrono::microseconds (300)); } });
        std::thread automate ([&] { juce::Random r (5); while (! stop) { for (auto* prm : q.getParameters()) prm->setValueNotifyingHost (r.nextFloat()); std::this_thread::sleep_for (std::chrono::milliseconds (2)); } });
        const auto t0 = juce::Time::getMillisecondCounter();
        while (juce::Time::getMillisecondCounter() - t0 < 6000) pump (20);
        stop = true; audio.join(); automate.join();
        ed = nullptr; q.setPlayHead (nullptr);
        check (true, "editor survives 6 s of automation storms on every parameter while audio runs");
    }

    // 11. signatures survive across instances
    {
        setP (p, "universe", 3.0f); setP (p, "amount", 0.81f); setP (p, "warmth", 0.4f); setP (p, "stardust", 0.25f);
        check (p.saveSignature ("Test Signature"), "signature saved");
        setP (p, "universe", 0.0f); setP (p, "amount", 0.2f); setP (p, "warmth", 0.0f);
        OmegaProcessor q;
        bool found = false;
        for (auto& f : q.listSignatures()) if (f.getFileNameWithoutExtension() == "Test Signature") { found = q.loadSignature (f); }
        check (found && (int) q.apvts.getRawParameterValue ("universe")->load() == 3 && std::abs (q.apvts.getRawParameterValue ("warmth")->load() - 0.4f) < 0.01f,
               "signature recalled in another instance");
        OmegaProcessor::signatureFolder().getChildFile ("Test Signature.omegasig").deleteFile();
    }

    // 7. screenshots
    auto shot = [&] (const char* file, std::function<void (OmegaEditor&)> prep)
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (1240, 800);
        auto* oe = dynamic_cast<OmegaEditor*> (ed.get());
        if (prep) prep (*oe);
        for (int k = 0; k < 40; ++k) { mix.fill (b, 0.25f); p.processBlock (b, midi); pump (34); }
        juce::Image img (juce::Image::ARGB, 1240, 800, true);
        { juce::Graphics g (img); ed->paintEntireComponent (g, true); }
        juce::File f (juce::String ("/home/claude/omega/build/") + file); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    };
    setP (p, "universe", 2.0f); setP (p, "amount", 0.7f); setP (p, "autopilot", 1.0f);
    shot ("omega_main.png", {});
    auto click = [] (OmegaEditor& e, const char* t) { for (auto* c : e.getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText() == t) { b->triggerClick(); pump (20); return; } };
    shot ("omega_adv.png", [&] (OmegaEditor& e) { click (e, "ADVANCED"); });
    setP (p, "warmth", 0.62f); setP (p, "magic", 0.55f); setP (p, "stardust", 0.35f); setP (p, "character", -0.3f);
    shot ("omega_pro.png", [&] (OmegaEditor& e) { click (e, "ADVANCED"); click (e, "PRO"); });
    setP (p, "warmth", 0.0f);
    shot ("omega_moon.png", [&] (OmegaEditor& e) { click (e, "ADVANCED"); click (e, "PRO"); });
    langFlag() = 1; setP (p, "universe", 4.0f);
    shot ("omega_es.png", {});
    langFlag() = 0;

    std::printf (fails == 0 ? "\nALL TESTS PASSED\n" : "\n%d FAILURES\n", fails);
    p.setPlayHead (nullptr);
    return fails;
}
