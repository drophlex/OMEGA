// OMEGA — editor. Graphic system: Polaris "signal print" (see Design.h). Design: Dark Funk Durcal · Polaris Sound Lab.
#include "PluginEditor.h"

using namespace om;
using namespace psl;

namespace
{
const char* kBuyOmega  = "https://licencias.polarissoundlab.com/buy/OMEGA";
const char* kBuyBundle = "https://licencias.polarissoundlab.com/buy/BUNDLE";
const juce::Colour KEY = C::orange;

struct UStyle { juce::Colour col; const char* kana; const char* code; };
const UStyle kU[kNumUniverses] = {
    { C::magenta, "ネビュラ", "U-01 NBL" }, { C::cyan, "パルサー", "U-02 PLS" }, { C::yellow, "クエーサー", "U-03 QSR" },
    { C::orange, "スーパーノヴァ", "U-04 SNV" }, { C::paper, "イベントホライズン", "U-05 EVH" }, { C::green, "ピュアライト", "U-06 PRL" } };

juce::String fromU8 (const char* s) { return juce::String::fromUTF8 (s); }

juce::Path omegaGlyph (juce::Rectangle<float> r, float stroke)
{
    juce::Path p; const float cx = r.getCentreX(), w = r.getWidth(), h = r.getHeight();
    const float cy = r.getY() + h * 0.45f, rad = w * 0.36f;
    p.addCentredArc (cx, cy, rad, rad, 0.0f, juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    juce::Path s; juce::PathStrokeType (stroke, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (s, p);
    s.addRectangle (cx - w * 0.5f, r.getBottom() - stroke, w * 0.34f, stroke);
    s.addRectangle (cx + w * 0.16f, r.getBottom() - stroke, w * 0.34f, stroke);
    return s;
}

void paperSheet (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& code, const juce::String& title, const juce::String& kana)
{
    g.setColour (C::paper); g.fillRect (r);
    auto head = r.removeFromTop (54);
    g.setColour (KEY); g.fillRect (head);
    text (g, title.toUpperCase(), head.reduced (22, 4), display (34), C::ink);
    text (g, kana, head.reduced (22, 6), jp (15), C::ink, juce::Justification::bottomRight);
    tech (g, code, head.reduced (22, 6), C::ink, juce::Justification::topRight, 9);
    regMark (g, { r.getX() + 12, r.getBottom() - 12 }, 6, C::ink);
    regMark (g, { r.getRight() - 12, r.getBottom() - 12 }, 6, C::ink);
}

struct HelpOverlay : juce::Component
{
    void paint (juce::Graphics& g) override
    {
        g.fillAll (C::ink.withAlpha (0.93f));
        auto r = getLocalBounds().reduced (70, 46).toFloat();
        paperSheet (g, r, "OMG-HLP // 01", "OMEGA - " + juce::String (langFlag().load() ? "GUIA" : "GUIDE"), fromU8 ("ガイド"));
        r.removeFromTop (54);
        g.setColour (C::ink); g.setFont (body (14.5f));
        g.drawFittedText (tr ("help"), r.reduced (28, 22).toNearestInt(), juce::Justification::topLeft, 40, 1.0f);
    }
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
};

struct LicencePanel : juce::Component
{
    juce::TextEditor email, key;
    juce::TextButton buy, bundle, activate, close, deact;
    juce::String status; bool ok = false;
    static bool es() { return om::langFlag().load() == 1; }
    std::function<void()> onDone;
    LicencePanel()
    {
        for (auto* t : { &email, &key }) { addAndMakeVisible (*t); t->setFont (mono (14)); }
        key.setMultiLine (true); key.setReturnKeyStartsNewLine (false);
        for (auto* b : { &buy, &bundle, &activate, &close, &deact }) addAndMakeVisible (*b);
        buy.setColour (juce::TextButton::buttonOnColourId, KEY); buy.setToggleState (true, juce::dontSendNotification);
        bundle.setColour (juce::TextButton::buttonOnColourId, C::cyan); bundle.setToggleState (true, juce::dontSendNotification);
        activate.setColour (juce::TextButton::buttonOnColourId, C::ink); activate.setColour (juce::TextButton::textColourOnId, C::paper);
        activate.setToggleState (true, juce::dontSendNotification);
        buy.onClick = [] { juce::URL (kBuyOmega).launchInDefaultBrowser(); };
        bundle.onClick = [] { juce::URL (kBuyBundle).launchInDefaultBrowser(); };
        activate.onClick = [this]
        {
            status = psl::act::text ("wait", es()); ok = true; activate.setEnabled (false); repaint();
            const auto e = email.getText(), k = key.getText();
            juce::Component::SafePointer<LicencePanel> sp (this);
            juce::Thread::launch ([sp, e, k]
            {
                const auto r = OmegaProcessor::activate (e, k);
                juce::MessageManager::callAsync ([sp, r]
                {
                    if (sp == nullptr) return;
                    sp->ok = r.status == psl::act::Status::ok || r.status == psl::act::Status::offline;
                    sp->status = psl::act::resultText (r, es()); sp->activate.setEnabled (true); sp->refresh();
                    if (sp->ok && sp->onDone) sp->onDone();
                });
            });
        };
        deact.onClick = [this]
        {
            status = psl::act::text ("wait", es()); deact.setEnabled (false); repaint();
            juce::Component::SafePointer<LicencePanel> sp (this);
            juce::Thread::launch ([sp]
            {
                const bool done = OmegaProcessor::deactivate();
                juce::MessageManager::callAsync ([sp, done]
                {
                    if (sp == nullptr) return;
                    sp->ok = done; sp->status = psl::act::text (done ? "deactOk" : "deactFail", es()); sp->deact.setEnabled (true); sp->refresh();
                    if (sp->onDone) sp->onDone();
                });
            });
        };
        close.onClick = [this] { setVisible (false); };
        refresh();
    }
    void refresh()
    {
        buy.setButtonText (tr ("buyOmega")); bundle.setButtonText (tr ("buyBundle")); activate.setButtonText (tr ("activate")); close.setButtonText (tr ("close"));
        deact.setButtonText (psl::act::text ("deact", es())); deact.setVisible (OmegaProcessor::licence().licensed.load());
        email.setTextToShowWhenEmpty (tr ("email"), C::grey); key.setTextToShowWhenEmpty (tr ("key"), C::grey);
        repaint();
    }
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (juce::jmin (680, getWidth() - 40), juce::jmin (560, getHeight() - 40)); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (C::ink.withAlpha (0.93f));
        auto r = box().toFloat();
        paperSheet (g, r, "OMG-LIC // 15D TRIAL", tr ("licTitle"), fromU8 ("ライセンス"));
        auto in = r.reduced (26, 0); in.removeFromTop (66);
        auto& L = OmegaProcessor::licence();
        auto st = in.removeFromTop (24);
        g.setColour (L.licensed ? C::green : (L.expired() ? C::orange : C::ink)); g.fillRect (st.withWidth (12).reduced (0, 6));
        text (g, (L.licensed ? tr ("licensed") + ": " + L.owner : (L.expired() ? tr ("expired") : tr ("trial").replace ("%d", juce::String (L.daysLeft.load())))).toUpperCase(),
              st.withTrimmedLeft (20), ui (14), C::ink);
        g.setColour (C::ink); g.setFont (body (14));
        g.drawFittedText (tr ("licText"), in.removeFromTop (120).toNearestInt(), juce::Justification::topLeft, 12, 1.0f);
        if (status.isNotEmpty()) text (g, status, box().toFloat().reduced (26, 20).removeFromBottom (64).removeFromTop (22), ui (13), ok ? juce::Colour (0xff0a7a45) : KEY);
    }
    void resized() override
    {
        auto in = box().reduced (26, 20); in.removeFromTop (66 + 24 + 120 + 6);
        auto row = in.removeFromTop (40);
        buy.setBounds (row.removeFromLeft (220)); row.removeFromLeft (10); bundle.setBounds (row.removeFromLeft (320));
        in.removeFromTop (14); email.setBounds (in.removeFromTop (34)); in.removeFromTop (8); key.setBounds (in.removeFromTop (70));
        auto b = in.removeFromBottom (40);
        close.setBounds (b.removeFromRight (120)); b.removeFromRight (10); activate.setBounds (b.removeFromRight (170));
        deact.setBounds (b.removeFromLeft (170));
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }
};
} // namespace

// ───────────────────────────── Galaxy: flat, technical, alive ─────────────────────────────
Galaxy::Galaxy (OmegaProcessor& pr) : p (pr)
{
    juce::Random r (21);
    for (int i = 0; i < 900; ++i)
    {
        const int arm = i % 3;
        const float rr = std::pow (r.nextFloat(), 0.75f);
        stars.push_back ({ rr, (float) arm * 2.0944f + rr * 4.4f + (r.nextFloat() - 0.5f) * (0.35f + rr * 0.5f), (r.nextFloat() - 0.5f) * 0.06f,
                           r.nextFloat(), r.nextFloat() * 6.28f, arm });
    }
    for (int i = 0; i < 140; ++i) bg.push_back ({ r.nextFloat(), r.nextFloat(), r.nextFloat(), r.nextFloat() * 6.28f });
    setOpaque (true);
}

void Galaxy::setAmount (float v) { if (auto* prm = p.apvts.getParameter ("amount")) prm->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v)); }
void Galaxy::mouseDown (const juce::MouseEvent& e) { if (auto* prm = p.apvts.getParameter ("amount")) { prm->beginChangeGesture(); dragAmount = prm->getValue(); } dragStart = (float) e.position.y; }
void Galaxy::mouseDrag (const juce::MouseEvent& e) { setAmount (dragAmount + (dragStart - (float) e.position.y) / (e.mods.isShiftDown() ? 900.0f : 250.0f)); }
void Galaxy::mouseUp (const juce::MouseEvent&) { if (auto* prm = p.apvts.getParameter ("amount")) prm->endChangeGesture(); }
void Galaxy::mouseDoubleClick (const juce::MouseEvent&) { setAmount (0.5f); }
void Galaxy::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (auto* prm = p.apvts.getParameter ("amount")) setAmount (prm->getValue() + w.deltaY * 0.15f); }

void Galaxy::tick (float dt)
{
    time += dt;
    const float e = sat01 ((p.meterOut.shortTerm.load() + 40.0f) / 34.0f);
    energy += 0.08f * (e - energy);
    gr += 0.2f * (-p.engine.grLimit.load() - gr);
    sat += 0.1f * (sat01 (p.engine.satAct.load() * 6.0f) - sat);
    width += 0.05f * (p.engine.widthNow.load() - width);
    rot += dt * (0.04f + 0.5f * energy) * (p.playing.load() ? 1.0f : 0.3f);
    tint = kU[juce::jlimit (0, kNumUniverses - 1, (int) p.apvts.getRawParameterValue ("universe")->load())].col;
    repaint();
}

void Galaxy::paint (juce::Graphics& g)
{
    const auto R0 = getLocalBounds().toFloat();
    const float W = R0.getWidth(), H = R0.getHeight();
    g.fillAll (C::ink);
    dotGrid (g, R0, 16.0f, C::ink3);
    g.setColour (C::rule);
    for (float x = 0; x < W; x += 80) { g.fillRect (x, 0.0f, 1.0f, 6.0f); g.fillRect (x, H - 6.0f, 1.0f, 6.0f); tech (g, juce::String ((int) x).paddedLeft ('0', 4), { x + 3, H - 14, 40, 10 }, C::rule, juce::Justification::centredLeft, 8); }
    for (float y = 0; y < H; y += 80) { g.fillRect (0.0f, y, 6.0f, 1.0f); g.fillRect (W - 6.0f, y, 6.0f, 1.0f); }
    for (auto& s : bg)
    {
        const bool blink = std::sin (time * (0.6f + s.s) + s.ph) > 0.2f;
        g.setColour (C::paper.withAlpha (blink ? 0.55f : 0.18f));
        const float x = s.x * W, y = s.y * H;
        if (s.s > 0.85f) { g.fillRect (x - 3, y, 7.0f, 1.0f); g.fillRect (x, y - 3, 1.0f, 7.0f); } else g.fillRect (x, y, 1.0f, 1.0f);
    }

    const int ui_ = juce::jlimit (0, kNumUniverses - 1, (int) p.apvts.getRawParameterValue ("universe")->load());
    const auto& U = kUniverses[ui_];
    const bool es = langFlag().load() == 1;
    const float amount = p.apvts.getRawParameterValue ("amount")->load();

    {
        const float base = H - 20.0f, maxH = H * 0.13f, bw = W / 64.0f;
        for (int j = 0; j < 64; ++j)
        {
            const float v = sat01 ((p.spectrumLine[(size_t) j] + 70.0f) / 60.0f);
            const float hh = v * maxH, x = bw * (float) j + bw * 0.5f;
            g.setColour (C::paper.withAlpha (0.35f));
            g.fillRect (x - 0.5f, base - hh, 1.0f, hh);
            g.setColour (tint); g.fillRect (x - 2.0f, base - hh - 1.0f, 4.0f, 2.0f);
        }
        if (p.hasRef)
        {
            float rm = 0, mm = 0; for (int b = 1; b < 9; ++b) { rm += p.refBands[(size_t) b]; mm += p.specOutLong[(size_t) b]; } rm /= 8; mm /= 8;
            g.setColour (C::yellow);
            for (int b = 0; b < 10; ++b)
            {
                const float x = W * (std::log2 (kOct[b] / 30.0f) / 9.4f);
                const float lvl = p.refBands[(size_t) b] - rm + mm + 3.0f * std::log2 (kOct[b] / 1000.0f);
                const float y = base - sat01 ((lvl + 70.0f) / 60.0f) * maxH;
                g.fillRect (x - 12, y - 1, 24.0f, 3.0f);
            }
            tech (g, "REF // " + p.refName, { 12, base - maxH - 16, W * 0.6f, 12 }, C::yellow);
        }
        g.setColour (C::rule); g.fillRect (0.0f, base + 1, W, 1.0f);
    }

    const float cx = W * 0.58f, cy = H * 0.44f;
    const float R = juce::jmin (W * 0.30f, H * 0.38f);
    const float tilt = 0.40f;
    for (int b = 0; b < 3; ++b)
    {
        const float grb = sat01 (-p.engine.grBand[b].load() / 8.0f);
        const float rr = R * (0.62f + 0.2f * (float) b);
        const juce::Colour oc = b == 0 ? C::orange : (b == 1 ? C::yellow : C::cyan);
        juce::Path e; e.addEllipse (cx - rr, cy - rr * tilt, rr * 2, rr * 2 * tilt);
        juce::Path dashed; const float d[] = { 3, 5 }; juce::PathStrokeType (1.0f).createDashedStroke (dashed, e, d, 2);
        g.setColour (C::paper.withAlpha (0.28f)); g.fillPath (dashed);
        juce::Path seg; seg.addCentredArc (cx, cy, rr, rr * tilt, 0, juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi + 0.05f + grb * 2.6f, true);
        g.setColour (oc.withAlpha (0.2f)); g.strokePath (seg, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (oc); g.strokePath (seg, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        static const char* nm[3] = { "LO", "MID", "HI" };
        const float ly = cy + rr * tilt * 0.5f + 4.0f;
        g.setColour (oc); g.fillRect (cx + rr * 0.86f, ly + 5, 10.0f, 2.0f);
        tech (g, juce::String (nm[b]) + " " + juce::String (p.engine.grBand[b].load(), 1), { cx + rr * 0.86f + 14, ly, 80, 12 }, oc);
    }
    {
        // the galaxy itself: rendered once per Universe as real accumulated light, then tilted and turned
        const int S = juce::jlimit (256, 640, ((int) (R * 2.3f) / 64 + 1) * 64);
        const double nowMs = juce::Time::getMillisecondCounterHiRes();
        if (gal.isNull() || ((galU != ui_ || galS != S) && nowMs - galT > 250.0))   // at most 4 renders a second (automation storms)
        {
            galT = nowMs;
            static const int armsOf[] = { 2, 4, 2, 3, 2, 2 }; static const float twistOf[] = { 2.6f, 3.4f, 2.2f, 3.0f, 1.8f, 2.4f };
            gal = om::cosmos::galaxy (S, tint, armsOf[ui_ % 6], twistOf[ui_ % 6], 40 + ui_); galU = ui_; galS = S;
        }
        const float spread = 1.0f + (width - 1.0f) * 1.8f;
        const float scale = (R * 2.5f) / (float) S * (0.94f + 0.06f * energy);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        const float glow = juce::jmin (1.0f, 0.78f + 0.22f * amount + 0.1f * energy);
        g.setOpacity (glow);
        g.drawImageTransformed (gal, juce::AffineTransform::translation (-S * 0.5f, -S * 0.5f).rotated (rot * 0.6f)
                                        .scaled (scale * spread, scale * tilt).translated (cx, cy));
        g.setOpacity (1.0f);
    }
    for (auto& s : stars)
    {
        if (s.arm != 1 || s.tw < 5.5f) continue;                       // only a few foreground stars twinkle on top
        const float spread = 1.0f + (width - 1.0f) * 1.8f;
        const float ang = s.a + rot * (1.2f - s.r * 0.7f);
        const float rr = s.r * R * (0.95f + 0.1f * energy);
        const float x = cx + std::cos (ang) * rr * spread, y = cy + std::sin (ang) * rr * tilt + s.z * R;
        const float tw = 0.5f + 0.5f * std::sin (time * 1.7f + s.tw * 3.0f);
        g.setColour (C::paper.withAlpha (0.25f + 0.6f * tw * (0.4f + 0.6f * energy)));
        g.fillRect (x - 2.5f, y - 0.4f, 5.0f, 0.8f); g.fillRect (x - 0.4f, y - 2.5f, 0.8f, 5.0f);
    }
    const float core = R * 0.15f;
    if (const float wv = p.apvts.getRawParameterValue ("warmth")->load(); wv > 0.002f)
    {
        // the Sun lives in the galaxy's core: brighter = warmer
        const int SS = juce::jlimit (64, 256, ((int) (core * 5.0f) / 32 + 1) * 32);
        if (sunImg.isNull() || sunS != SS || std::abs (sunV - wv) > 0.04f)
        { sunImg = om::cosmos::sunDisc (SS / 3, wv); corImg = om::cosmos::corona (SS, (float) SS / 6.0f, wv); sunS = SS; sunV = wv; }
        const float k = core * (0.55f + 0.35f * wv) / ((float) SS / 6.0f);
        g.setOpacity (juce::jmin (1.0f, 0.35f + wv));
        g.drawImageTransformed (corImg, juce::AffineTransform::translation (-SS * 0.5f, -SS * 0.5f).rotated (time * 0.03f).scaled (k, k * 0.62f).translated (cx, cy));
        juce::ColourGradient hg (juce::Colours::white.withAlpha (0.9f), cx, cy, juce::Colour (0xffffa040).withAlpha (0.0f), cx + core * 0.9f, cy, true);
        g.setGradientFill (hg); g.fillEllipse (cx - core * 0.9f, cy - core * 0.56f, core * 1.8f, core * 1.12f);
        g.setOpacity (1.0f);
    }
    // the event horizon: grows with limiting; a photon ring lights up when the limiter works
    const float eh = core * (0.22f + 0.12f * juce::jmin (gr, 8.0f));
    if (gr > 0.05f)
    {
        juce::ColourGradient pr (KEY.withAlpha (0.0f), cx, cy, KEY.withAlpha (0.0f), cx + eh * 2.2f, cy, true);
        pr.addColour (0.42, KEY.withAlpha (0.0f)); pr.addColour (0.5, KEY.withAlpha (juce::jmin (0.9f, 0.3f + gr * 0.12f))); pr.addColour (0.7, KEY.withAlpha (0.0f));
        g.setGradientFill (pr); g.fillEllipse (cx - eh * 2.2f, cy - eh * 2.2f * 0.62f, eh * 4.4f, eh * 4.4f * 0.62f);
        g.setColour (juce::Colours::black); g.fillEllipse (cx - eh, cy - eh * 0.62f, eh * 2, eh * 1.24f);
    }
    {
        const float rr = R * 1.18f, ry = rr * 0.56f;
        for (int i = 0; i <= 20; ++i)
        {
            const float a = -2.4f + 4.8f * (float) i / 20.0f;
            const float sx = std::sin (a), sy = -std::cos (a);
            const float l = i % 5 == 0 ? 10.0f : 5.0f;
            g.setColour (i % 5 == 0 ? C::paper.withAlpha (0.7f) : C::rule);
            g.drawLine (cx + sx * rr, cy + sy * ry, cx + sx * (rr + l), cy + sy * (ry + l * 0.56f), 1.0f);
            if (i % 5 == 0) tech (g, juce::String (i * 5), { cx + sx * (rr + 22) - 14, cy + sy * (ry + 14) - 6, 28, 12 }, C::grey, juce::Justification::centred, 8);
        }
        juce::Path trk; trk.addCentredArc (cx, cy, rr - 4, ry - 4, 0, -2.4f, 2.4f, true);
        g.setColour (C::paper.withAlpha (0.08f)); g.strokePath (trk, juce::PathStrokeType (2.0f));
        juce::Path val; val.addCentredArc (cx, cy, rr - 4, ry - 4, 0, -2.4f, -2.4f + 4.8f * amount, true);
        g.setColour (tint.withAlpha (0.18f)); g.strokePath (val, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (tint); g.strokePath (val, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        { const float ae = -2.4f + 4.8f * amount; const float tx = cx + std::sin (ae) * (rr - 4), ty = cy - std::cos (ae) * (ry - 4);
          g.setColour (juce::Colours::white); g.fillEllipse (tx - 3.5f, ty - 3.5f, 7.0f, 7.0f); g.setColour (tint); g.drawEllipse (tx - 5.5f, ty - 5.5f, 11.0f, 11.0f, 1.2f); }
    }

    {
        sectionTab (g, { 16, 8, W - 32, 16 }, "03", es ? "UNIVERSO" : "UNIVERSE", fromU8 ("宇宙"), KEY);
        auto tb = juce::Rectangle<float> (16, 32, W * 0.36f, 150);
        tech (g, fromU8 (kU[ui_].code) + " // " + fromU8 (es ? U.tagEs : U.tagEn).toUpperCase(), tb.removeFromTop (14), tint);
        text (g, fromU8 (es ? U.es : U.en).toUpperCase(), tb.removeFromTop (52), display (54), C::paper);
        text (g, fromU8 (kU[ui_].kana), tb.removeFromTop (22), jp (15), C::grey);
        auto am = tb.removeFromTop (46);
        g.setColour (tint); g.fillRect (am.withWidth (6));
        text (g, juce::String (juce::roundToInt (amount * 100)).paddedLeft ('0', 3), am.withTrimmedLeft (14).withWidth (90), display (44), tint);
        tech (g, "% OMEGA", am.withTrimmedLeft (104).withTrimmedTop (24), C::grey);
    }
    tech (g, tr ("dragHint"), { W - 420, 32, 404, 12 }, C::grey, juce::Justification::centredRight);
    barcode (g, { W - 120, 48, 104, 14 }, 7 + ui_, C::paper.withAlpha (0.6f));
    regMark (g, { W - 12, H - 30 }, 6, C::rule);
    g.setColour (C::rule); g.drawRect (R0, 1.0f);
}

// ───────────────────────────── meters & panels ─────────────────────────────
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (C::ink2); g.fillRect (r);
    g.setColour (C::rule); g.drawRect (r, 1.0f);
    tech (g, label, r.removeFromTop (16).reduced (4, 0), C::grey, juce::Justification::centred, 8.5f);
    const float v = value ? value() : -100.0f;
    auto num = r.removeFromBottom (24);
    text (g, v > -60 ? juce::String (v, 1) : juce::String ("--.-"), num, display (20), C::paper, juce::Justification::centred);
    auto bar = r.reduced (6, 4);
    auto scale = bar.removeFromRight (20);
    auto yOf = [&] (float lufs) { return bar.getBottom() - sat01 ((lufs + 40.0f) / 40.0f) * bar.getHeight(); };
    if (zoneHi > zoneLo) { g.setColour (C::green.withAlpha (0.25f)); g.fillRect (bar.getX(), yOf (zoneHi), bar.getWidth(), yOf (zoneLo) - yOf (zoneHi)); }
    segBar (g, bar.reduced (3, 0), sat01 ((v + 40.0f) / 40.0f), col, C::ink3, 30);
    if (target > -60) { g.setColour (C::yellow); g.fillRect (bar.getX() - 2, yOf (target) - 1, bar.getWidth() + 4, 3.0f); }
    for (int l : { -36, -24, -14, -6 }) tech (g, juce::String (-l), { scale.getX(), yOf ((float) l) - 5, 20, 10 }, C::grey, juce::Justification::centredRight, 8);
}

// TONE meter — a backlit moving-coil meter: ivory face, printed scale, real ballistics, glass and screws.
void Compass::step (float dt)
{
    const float t = juce::jlimit (-1.08f, 1.08f, (p.toneSlope + 2.6f) / 2.4f);
    for (int k = 0; k < 4; ++k)                                   // 4 sub-steps: stable spring
    {
        const float h = dt * 0.25f;
        const float acc = 150.0f * (t - needle) - 17.0f * vel;
        vel += acc * h; needle += vel * h;
        if (needle > 1.12f) { needle = 1.12f; vel = -0.3f * vel; }          // the peg
        if (needle < -1.12f) { needle = -1.12f; vel = -0.3f * vel; }
    }
}

namespace
{
void screw (juce::Graphics& g, juce::Point<float> c, float r, float ang)
{
    juce::ColourGradient gr (juce::Colour (0xff8d8b86), c.x - r * 0.5f, c.y - r * 0.6f, juce::Colour (0xff2a2a2c), c.x + r * 0.5f, c.y + r, false);
    g.setGradientFill (gr); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);
    const auto a = c.getPointOnCircumference (r * 0.8f, ang), b = c.getPointOnCircumference (r * 0.8f, ang + juce::MathConstants<float>::pi);
    g.setColour (juce::Colour (0xff111113)); g.drawLine (a.x, a.y, b.x, b.y, 1.3f);
}
}

void Compass::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    // bezel
    {
        juce::ColourGradient bz (juce::Colour (0xff26262a), r.getX(), r.getY(), juce::Colour (0xff070708), r.getX(), r.getBottom(), false);
        g.setGradientFill (bz); g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (juce::Colours::black); g.drawRoundedRectangle (r.reduced (1.5f), 5.0f, 1.0f);
    }
    screw (g, { r.getX() + 8, r.getY() + 8 }, 3.4f, 0.6f);  screw (g, { r.getRight() - 8, r.getY() + 8 }, 3.4f, 2.1f);
    screw (g, { r.getX() + 8, r.getBottom() - 8 }, 3.4f, 1.3f); screw (g, { r.getRight() - 8, r.getBottom() - 8 }, 3.4f, 0.2f);

    auto face = r.reduced (16, 11);
    const float fx = face.getX(), fw = face.getWidth(), fh = face.getHeight();
    // backlit ivory face
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addRoundedRectangle (face, 3.0f); g.reduceClipRegion (clip);
        juce::ColourGradient bl (juce::Colour (0xfffff6dc), face.getCentreX(), face.getBottom() - fh * 0.1f,
                                 juce::Colour (0xffc9ab6c), fx, face.getY(), true);
        bl.addColour (0.55, juce::Colour (0xffeedba8));
        g.setGradientFill (bl); g.fillRect (face);

        const float px = face.getCentreX(), py = face.getBottom() + fh * 0.18f;     // pivot hidden under the plate
        const float rad = fh * 0.84f, span = 0.72f;
        auto at = [&] (float t, float rr) { return juce::Point<float> (px + std::sin (t * span) * rr, py - std::cos (t * span) * rr); };
        const juce::Colour inkC (0xff1b1712), red (0xffc8231a);
        // printed arcs: black main scale, red out-of-balance zones at both ends
        juce::Path arc; arc.addCentredArc (px, py, rad, rad, 0, -span, span, true);
        g.setColour (inkC); g.strokePath (arc, juce::PathStrokeType (1.1f));
        for (int side : { -1, 1 })
        {
            juce::Path z; z.addCentredArc (px, py, rad + 3.5f, rad + 3.5f, 0, side < 0 ? -span : span * 0.58f, side < 0 ? -span * 0.58f : span, true);
            g.setColour (red); g.strokePath (z, juce::PathStrokeType (4.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
        }
        // ticks every 0.5 dB/oct, numerals on whole numbers (|slope|)
        for (int k = 0; k <= 10; ++k)
        {
            const float slope = -5.0f + 0.5f * (float) k;
            const float t = (slope + 2.6f) / 2.4f;
            if (t < -1.001f || t > 1.001f) continue;
            const bool major = (k % 2) == 0;
            const auto a = at (t, rad), b = at (t, rad + (major ? 9.0f : 5.0f));
            g.setColour (std::abs (t) > 0.58f ? red : inkC); g.drawLine (a.x, a.y, b.x, b.y, major ? 1.4f : 1.0f);
            if (major)
            {
                const auto n = at (t, rad + 18.0f);
                text (g, juce::String ((int) std::abs (slope)), { n.x - 10, n.y - 6, 20, 12 }, ui (11.0f), std::abs (t) > 0.58f ? red : inkC, juce::Justification::centred);
            }
        }
        { const auto c = at (0.0f, rad + 13.0f); juce::Path d; d.addTriangle (c.x - 4, c.y - 4, c.x + 4, c.y - 4, c.x, c.y + 3); g.setColour (inkC); g.fillPath (d); }
        text (g, upper (tr ("toneWord")), { fx, face.getY() + fh * 0.56f - 12, fw, 22 }, display (22), inkC, juce::Justification::centred);
        text (g, fromU8 ("トーン · DB/OCT"), { fx, face.getY() + fh * 0.56f + 9, fw, 11 }, mono (8.0f, true), inkC.withAlpha (0.6f), juce::Justification::centred);
        const float ly0 = face.getBottom() - fh * 0.24f - 13.0f;
        tech (g, tr ("dark"), { fx + 6, ly0, 70, 11 }, inkC.withAlpha (0.75f), juce::Justification::centredLeft, 8.5f);
        tech (g, tr ("bright"), { face.getRight() - 76, ly0, 70, 11 }, inkC.withAlpha (0.75f), juce::Justification::centredRight, 8.5f);

        // needle (+ its shadow on the face)
        const float ang = needle * span;
        const auto tip = juce::Point<float> (px + std::sin (ang) * (rad + 6), py - std::cos (ang) * (rad + 6));
        g.setColour (juce::Colours::black.withAlpha (0.20f)); g.drawLine (px + 3, py + 3, tip.x + 3, tip.y + 3, 1.8f);
        juce::Path nd; nd.startNewSubPath (px, py); nd.lineTo (tip);
        g.setColour (inkC); g.strokePath (nd, juce::PathStrokeType (1.6f));
        g.setColour (red); g.drawLine (tip.x, tip.y, px + std::sin (ang) * (rad - 10), py - std::cos (ang) * (rad - 10), 1.6f);

        // lower cover plate hiding the pivot, with the live readout and a lamp
        auto plate = face.withTop (face.getBottom() - fh * 0.24f);
        juce::ColourGradient pg (juce::Colour (0xff2b2a28), plate.getX(), plate.getY(), juce::Colour (0xff0c0c0d), plate.getX(), plate.getBottom(), false);
        g.setGradientFill (pg); g.fillRect (plate);
        g.setColour (juce::Colours::white.withAlpha (0.18f)); g.fillRect (plate.withHeight (1.0f));
        const bool ok = std::abs (needle) < 0.34f;
        const juce::Colour lamp = ok ? C::green : (needle < 0 ? C::orange : C::cyan);
        const float ly = plate.getCentreY();
        g.setColour (lamp.withAlpha (0.25f)); g.fillEllipse (plate.getX() + 6, ly - 6, 12, 12);
        g.setColour (lamp); g.fillEllipse (plate.getX() + 9, ly - 3, 6, 6);
        text (g, upper (ok ? tr ("balanced") : (needle < 0 ? tr ("dark") : tr ("bright"))), plate.withTrimmedLeft (22).withTrimmedRight (6), ui (11.5f), lamp, juce::Justification::centredLeft);
        text (g, (p.toneSlope >= 0 ? "+" : "") + juce::String (p.toneSlope, 1), plate.withTrimmedRight (8), mono (11.0f, true), C::paper, juce::Justification::centredRight);

        // glass: soft top-left reflection
        juce::ColourGradient gl (juce::Colours::white.withAlpha (0.30f), fx, face.getY(), juce::Colours::transparentWhite, fx + fw * 0.55f, face.getY() + fh * 0.6f, false);
        juce::Path refl; refl.startNewSubPath (fx, face.getY()); refl.lineTo (fx + fw * 0.62f, face.getY());
        refl.quadraticTo (fx + fw * 0.30f, face.getY() + fh * 0.25f, fx, face.getY() + fh * 0.55f); refl.closeSubPath();
        g.setGradientFill (gl); g.fillPath (refl);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawRect (face, 1.0f);
    }
}

// ───────────────────────────── knob caption ─────────────────────────────
void KLabel::paint (juce::Graphics& g)
{
    const auto f = ui (13.0f);
    const auto t = upper (text);
    const float tw = juce::jmin ((float) getWidth() - 12.0f, juce::GlyphArrangement::getStringWidth (f, t));
    const float x0 = ((float) getWidth() - tw - 11.0f) * 0.5f, cy = (float) getHeight() * 0.5f;
    g.setColour (col); g.fillRect (x0, cy - 3.0f, 6.0f, 6.0f);
    g.setColour (C::paper); g.setFont (f);
    g.drawFittedText (t, juce::Rectangle<int> ((int) (x0 + 11), 0, (int) tw + 2, getHeight()), juce::Justification::centredLeft, 1, 0.7f);
}

// ───────────────────────────── PRO · the Sun ─────────────────────────────
SunDial::SunDial (OmegaProcessor& pr)
    : p (pr), att (*pr.apvts.getParameter ("warmth"), [this] (float v) { value = v; repaint(); }, &pr.undo)
{
    att.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}
void SunDial::mouseDown (const juce::MouseEvent& e) { att.beginGesture(); dragV = value; dragY = (float) e.position.y; }
void SunDial::mouseDrag (const juce::MouseEvent& e) { att.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, dragV + (dragY - (float) e.position.y) / (e.mods.isShiftDown() ? 700.0f : 180.0f))); }
void SunDial::mouseUp (const juce::MouseEvent&) { att.endGesture(); }
void SunDial::mouseDoubleClick (const juce::MouseEvent&) { att.setValueAsCompleteGesture (0.0f); }
void SunDial::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { att.setValueAsCompleteGesture (juce::jlimit (0.0f, 1.0f, value + w.deltaY * 0.12f)); }

void SunDial::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float v = value;
    g.setColour (C::ink2); g.fillRect (r); g.setColour (C::rule); g.drawRect (r, 1.0f);
    auto cap = r.removeFromBottom (34);
    const float cx = r.getCentreX(), cy = r.getCentreY() + 4, R = juce::jmin (r.getWidth(), r.getHeight()) * 0.21f;
    const auto kc = om::cosmos::kelvin (6200.0f - 3600.0f * v);
    const juce::Colour sunC = juce::Colour::fromFloatRGBA (kc.r, kc.g, kc.b, 1.0f);
    // photographic sky objects, rendered once per size / per 4 % of warmth
    const int D = juce::jmax (16, (int) (R * 4.0f));                 // 2× supersampled for crisp Retina edges
    if (cacheD != D || moonImg.isNull()) { moonImg = om::cosmos::moon (D); cacheD = D; cacheV = -1; }
    const float vq = std::round (v * 25.0f) / 25.0f;
    if (v > 0.002f && (disc.isNull() || std::abs (cacheV - vq) > 0.001f))
    {
        disc = om::cosmos::sunDisc (D, vq);
        cor = om::cosmos::corona (D * 3 / 2, (float) D * 0.25f, vq);     // soft light: half resolution is plenty
        cacheV = vq;
    }
    {
        juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.reduced (1).toNearestInt());
        // sky: deep night → warm dusk as the Sun brightens
        juce::ColourGradient sky (juce::Colour (0xff0b1020).interpolatedWith (juce::Colour (0xff2b1407), std::pow (v, 0.7f)), cx, cy,
                                  juce::Colour (0xff070708), cx, r.getY() - r.getHeight() * 0.2f, true);
        g.setGradientFill (sky); g.fillRect (r);
        juce::Random rnd (5);
        for (int i = 0; i < 60; ++i)
        {
            const float sx = r.getX() + rnd.nextFloat() * r.getWidth(), sy = r.getY() + rnd.nextFloat() * r.getHeight(), mag = rnd.nextFloat();
            const float tw = 0.6f + 0.4f * std::sin (t * (0.7f + rnd.nextFloat()) + (float) i);
            g.setColour (C::paper.withAlpha ((1.0f - std::pow (v, 0.5f)) * (0.15f + 0.6f * mag * mag) * tw));
            g.fillEllipse (sx, sy, 0.8f + mag * 1.2f, 0.8f + mag * 1.2f);
        }
        // value ring: a fine engraved scale with a lit arc
        const float ringR = R * 2.05f, a0 = -2.35f, a1 = 2.35f;
        const juce::Point<float> o (cx, cy);
        for (int i = 0; i <= 40; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 40.0f; const bool major = i % 10 == 0;
            const auto q1 = o.getPointOnCircumference (ringR + 4, a), q2 = o.getPointOnCircumference (ringR + (major ? 11.0f : 7.0f), a);
            g.setColour ((float) i / 40.0f <= v + 0.001f && v > 0.002f ? sunC.withAlpha (0.9f) : C::grey.withAlpha (major ? 0.7f : 0.35f));
            g.drawLine (q1.x, q1.y, q2.x, q2.y, major ? 1.3f : 0.9f);
        }
        juce::Path track; track.addCentredArc (cx, cy, ringR, ringR, 0, a0, a1, true);
        g.setColour (juce::Colours::black.withAlpha (0.65f)); g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (v > 0.002f)
        {
            juce::Path val; val.addCentredArc (cx, cy, ringR, ringR, 0, a0, a0 + (a1 - a0) * v, true);
            g.setColour (sunC.withAlpha (0.22f)); g.strokePath (val, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (sunC); g.strokePath (val, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const auto tip = o.getPointOnCircumference (ringR, a0 + (a1 - a0) * v);
            g.setColour (juce::Colours::white); g.fillEllipse (tip.x - 2.2f, tip.y - 2.2f, 4.4f, 4.4f);
        }
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        if (v > 0.002f)
        {
            // corona breathes and turns very slowly; the disc sits on top
            const float k = (R * 1.0f) / ((float) D * 0.5f);
            g.setOpacity (juce::jmin (1.0f, 0.45f + 0.8f * v));
            g.drawImageTransformed (cor, juce::AffineTransform::translation (-(float) cor.getWidth() * 0.5f, -(float) cor.getHeight() * 0.5f).rotated (t * 0.02f).scaled (k * 2.0f).translated (cx, cy));
            g.setOpacity (0.35f * v);
            g.drawImageTransformed (cor, juce::AffineTransform::translation (-(float) cor.getWidth() * 0.5f, -(float) cor.getHeight() * 0.5f).rotated (-t * 0.013f + 1.3f).scaled (k * 2.0f).translated (cx, cy));
            g.setOpacity (1.0f);
            g.drawImageTransformed (disc, juce::AffineTransform::translation (-D * 0.5f, -D * 0.5f).scaled (k).translated (cx, cy));
        }
        // the Moon: full at zero; as warmth rises it becomes the eclipse shadow sliding off the Sun
        const float slide = juce::jlimit (0.0f, 1.0f, v / 0.28f);
        if (slide < 1.0f)
        {
            const float mx = cx - slide * R * 2.4f, my = cy + slide * R * 0.35f;
            const float k = (R * 1.0f) / ((float) D * 0.5f);
            if (v <= 0.002f)
            {
                juce::ColourGradient halo (juce::Colour (0xffbfd0ff).withAlpha (0.20f), mx, my, juce::Colour (0xffbfd0ff).withAlpha (0.0f), mx + R * 1.9f, my, true);
                g.setGradientFill (halo); g.fillEllipse (mx - R * 1.9f, my - R * 1.9f, R * 3.8f, R * 3.8f);
                g.drawImageTransformed (moonImg, juce::AffineTransform::translation (-D * 0.5f, -D * 0.5f).scaled (k).translated (mx, my));
            }
            else
            {
                // eclipse: the dark limb, with the corona's light bending round it (a thin bright rim = diamond ring)
                g.setColour (juce::Colour (0xff09090c)); g.fillEllipse (mx - R * 1.01f, my - R * 1.01f, R * 2.02f, R * 2.02f);
                g.setColour (sunC.withAlpha (0.35f * (1.0f - slide))); g.drawEllipse (mx - R * 1.02f, my - R * 1.02f, R * 2.04f, R * 2.04f, 1.0f);
            }
        }
    }
    // caption
    const int kelvin = 6200 - juce::roundToInt (v * 36.0f) * 100;
    text (g, upper (tr ("sun")), cap.removeFromTop (17).reduced (8, 0), ui (13.0f), C::paper, juce::Justification::centred);
    text (g, v < 0.005f ? upper (tr ("moon")) + "  ·  0 %" : juce::String (juce::roundToInt (v * 100)) + " %  ·  " + juce::String (kelvin) + " K",
          cap.reduced (8, 0), mono (11.0f, true), v < 0.005f ? C::grey : sunC, juce::Justification::centred);
}

// ───────────────────────────── PRO · Magic ─────────────────────────────
MagicDisc::MagicDisc (OmegaProcessor& pr)
    : p (pr), att (*pr.apvts.getParameter ("magic"), [this] (float v) { value = v; repaint(); }, &pr.undo)
{
    att.sendInitialUpdate(); lastClicks = pr.clicksFixed();
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}
void MagicDisc::mouseDown (const juce::MouseEvent& e) { att.beginGesture(); dragV = value; dragY = (float) e.position.y; }
void MagicDisc::mouseDrag (const juce::MouseEvent& e) { att.setValueAsPartOfGesture (juce::jlimit (0.0f, 1.0f, dragV + (dragY - (float) e.position.y) / (e.mods.isShiftDown() ? 700.0f : 180.0f))); }
void MagicDisc::mouseUp (const juce::MouseEvent&) { att.endGesture(); }
void MagicDisc::mouseDoubleClick (const juce::MouseEvent&) { att.setValueAsCompleteGesture (0.0f); }
void MagicDisc::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { att.setValueAsCompleteGesture (juce::jlimit (0.0f, 1.0f, value + w.deltaY * 0.12f)); }

void MagicDisc::tick (float dt)
{
    spin += dt * (p.playing.load() ? 3.49f : 0.0f);                 // 33⅓ rpm
    const int c = p.clicksFixed();
    juce::Random& rnd = juce::Random::getSystemRandom();
    for (int i = 0; i < juce::jmin (6, c - lastClicks); ++i) sparks.push_back ({ rnd.nextFloat() * 6.283f, 0.45f + 0.5f * rnd.nextFloat(), 1.0f });
    lastClicks = c;
    for (auto& s : sparks) s.life -= dt * 1.4f;
    sparks.erase (std::remove_if (sparks.begin(), sparks.end(), [] (const Spark& s) { return s.life <= 0; }), sparks.end());
    repaint();
}

void MagicDisc::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (C::ink2); g.fillRect (r); g.setColour (C::rule); g.drawRect (r, 1.0f);
    auto cap = r.removeFromBottom (34);
    const float cx = r.getCentreX(), cy = r.getCentreY() + 4, R = juce::jmin (r.getWidth(), r.getHeight()) * 0.36f;
    const juce::Colour mc = C::magenta;
    // amount ring
    const float ringR = R + 9.0f, a0 = -2.35f, a1 = 2.35f;
    juce::Path track; track.addCentredArc (cx, cy, ringR, ringR, 0, a0, a1, true);
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (value > 0.002f)
    {
        juce::Path val; val.addCentredArc (cx, cy, ringR, ringR, 0, a0, a0 + (a1 - a0) * value, true);
        g.setColour (mc.withAlpha (0.25f)); g.strokePath (val, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (mc); g.strokePath (val, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // the record
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (cx - R + 2, cy - R + 4, R * 2, R * 2);
    g.setColour (juce::Colour (0xff0e0e10)); g.fillEllipse (cx - R, cy - R, R * 2, R * 2);
    for (float rr = R * 0.40f; rr < R * 0.97f; rr += 1.6f)
    { g.setColour (juce::Colours::white.withAlpha (std::fmod (rr * 7.31f, 1.0f) > 0.5f ? 0.045f : 0.02f)); g.drawEllipse (cx - rr, cy - rr, rr * 2, rr * 2, 0.7f); }
    // static light reflection (two opposite wedges)
    for (float base : { -0.75f, 2.39f })
    {
        juce::Path w; w.addPieSegment (cx - R * 0.97f, cy - R * 0.97f, R * 1.94f, R * 1.94f, base - 0.22f, base + 0.22f, 0.42f);
        juce::ColourGradient wg (juce::Colours::white.withAlpha (0.13f), cx, cy, juce::Colours::white.withAlpha (0.0f), cx + R, cy, true);
        g.setGradientFill (wg); g.fillPath (w);
    }
    // label (turns)
    const float lr = R * 0.36f;
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::rotation (spin, cx, cy));
        g.setColour (value > 0.002f ? mc : C::rule.brighter (0.2f)); g.fillEllipse (cx - lr, cy - lr, lr * 2, lr * 2);
        text (g, "MAGIC", { cx - lr, cy - lr * 0.62f, lr * 2, lr * 0.55f }, display (lr * 0.52f), C::ink, juce::Justification::centred);
        text (g, fromU8 ("マジック"), { cx - lr, cy + lr * 0.22f, lr * 2, lr * 0.4f }, jp (lr * 0.26f), C::ink, juce::Justification::centred);
    }
    g.setColour (C::paper); g.fillEllipse (cx - 2.2f, cy - 2.2f, 4.4f, 4.4f);
    // a spark for every click fixed
    for (auto& s : sparks)
    {
        const auto q = juce::Point<float> (cx, cy).getPointOnCircumference (R * s.r, s.a + spin);
        const float z = 3.0f + 6.0f * s.life;
        g.setColour (juce::Colours::white.withAlpha (s.life)); g.fillRect (q.x - z, q.y - 0.6f, z * 2, 1.2f); g.fillRect (q.x - 0.6f, q.y - z, 1.2f, z * 2);
        g.setColour (mc.withAlpha (0.5f * s.life)); g.fillEllipse (q.x - z * 0.5f, q.y - z * 0.5f, z, z);
    }
    text (g, upper (tr ("magic")), cap.removeFromTop (17).reduced (8, 0), ui (13.0f), C::paper, juce::Justification::centred);
    const int n = p.clicksFixed();
    text (g, value < 0.005f ? juce::String ("OFF") : juce::String (juce::roundToInt (value * 100)) + " %  ·  " + tr ("clicks").replace ("%d", juce::String (n)),
          cap.reduced (6, 0), mono (11.0f, true), value < 0.005f ? C::grey : mc, juce::Justification::centred);
}

void Path::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    auto& E = p.engine;
    struct St { const char* n; float act; juce::Colour c; juce::String v; };
    const float in = p.apvts.getRawParameterValue ("input")->load();
    const St st[] = {
        { "IN", sat01 (std::abs (in) / 12.0f), C::paper, juce::String (in, 1) },
        { "EQ", 0.5f, C::yellow, "" },
        { "TAME", sat01 (-E.tameAct.load() / 4.0f), C::magenta, juce::String (E.tameAct.load(), 1) },
        { "PUNCH", sat01 (E.punchAct.load() / 3.0f), C::orange, "+" + juce::String (E.punchAct.load(), 1) },
        { "GLUE", sat01 (-(E.grBand[0].load() + E.grBand[1].load() + E.grBand[2].load()) / 9.0f), C::yellow,
                  juce::String (E.grBand[0].load(), 1) + "/" + juce::String (E.grBand[1].load(), 1) + "/" + juce::String (E.grBand[2].load(), 1) },
        { "WIDTH", sat01 (std::abs (E.widthNow.load() - 1.0f) * 4.0f), C::cyan, juce::String (juce::roundToInt (E.widthNow.load() * 100)) + "%" },
        { "HARM", sat01 (E.satAct.load() * 8.0f), C::orange, "" },
        { "CLIP", sat01 (E.clipAct.load() / 1.5f), C::magenta, juce::String (E.clipAct.load(), 1) },
        { "LIMIT", sat01 (-E.grLimit.load() / 6.0f), C::green, juce::String (E.grLimit.load(), 1) },
        { "OUT", 0.5f, C::paper, juce::String (p.truePeakDb.load(), 1) + "TP" },
    };
    const int n = (int) (sizeof (st) / sizeof (st[0]));
    sectionTab (g, r.removeFromTop (16), "04", tr ("chain"), fromU8 ("信号"), KEY);
    r.removeFromTop (4);
    const float w = r.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        auto b = juce::Rectangle<float> (r.getX() + w * (float) i, r.getY(), w - 3, r.getHeight());
        g.setColour (C::ink2); g.fillRect (b);
        g.setColour (C::rule); g.drawRect (b, 1.0f);
        auto topr = b.removeFromTop (13);
        g.setColour (st[i].c.withAlpha (0.25f + 0.75f * st[i].act)); g.fillRect (topr);
        tech (g, juce::String (i + 1).paddedLeft ('0', 2), topr.reduced (3, 0), C::ink, juce::Justification::centredLeft, 8);
        text (g, st[i].n, b.removeFromTop (b.getHeight() * 0.5f).reduced (4, 0), ui (13), C::paper, juce::Justification::bottomLeft);
        tech (g, st[i].v, b.reduced (4, 0).withTrimmedBottom (6), C::grey, juce::Justification::topLeft, 8.5f);
        g.setColour (st[i].c); g.fillRect (b.getX() + 1, b.getBottom() - 4, (b.getWidth() - 2) * st[i].act, 3.0f);
    }
}

void Readout::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    if (++slow >= 10) { slow = 0; integ = p.getIntegrated(); range = p.getRange(); }
    g.setColour (C::ink2); g.fillRect (r); g.setColour (C::rule); g.drawRect (r, 1.0f);
    const float st = p.meterOut.shortTerm.load();
    auto top = r.removeFromTop (68).reduced (10, 4);
    text (g, st > -60 ? juce::String (st, 1) : juce::String ("--.-"), top.removeFromLeft (top.getWidth() * 0.66f), display (60), C::paper);
    tech (g, "LUFS", top.removeFromTop (top.getHeight() * 0.5f), KEY, juce::Justification::bottomLeft, 12);
    tech (g, tr ("short"), top, C::grey, juce::Justification::topLeft, 8);
    auto line = [&] (const juce::String& k, const juce::String& v, juce::Colour c)
    {
        auto l = r.removeFromTop (18).reduced (10, 0);
        const float kw = juce::GlyphArrangement::getStringWidth (mono (10), k.toUpperCase());
        tech (g, k, l, C::grey, juce::Justification::centredLeft, 10);
        text (g, v, l, mono (11, true), c, juce::Justification::centredRight);
        g.setColour (C::rule); for (float x = l.getX() + kw + 6; x < l.getRight() - 96; x += 4) g.fillRect (x, l.getCentreY() + 2, 1.0f, 1.0f);
    };
    const float m = p.meterOut.momentary.load(), tp = p.truePeakMax.load();
    line (tr ("momentary"), m > -60 ? juce::String (m, 1) + " LUFS" : "-", C::paper);
    line (tr ("integrated"), integ > -60 ? juce::String (integ, 1) + " LUFS" : "-", C::yellow);
    line (tr ("truepeak"), tp > -60 ? juce::String (tp, 2) + " dBTP" : "-", tp > p.apvts.getRawParameterValue ("ceiling")->load() + 0.05f ? KEY : C::green);
    line (tr ("range"), juce::String (range, 1) + " LU", C::paper);
    line ("PLR", integ > -60 ? juce::String (tp - integ, 1) + " dB" : "-", C::paper);
}

// ───────────────────────────── editor ─────────────────────────────
OmegaEditor::K* OmegaEditor::knob (std::vector<std::unique_ptr<K>>& v, const char* id, const char* key, juce::Colour c, const char*)
{
    auto k = std::make_unique<K>();
    k->key = key;
    k->s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 96, 18);
    k->s.setColour (juce::Slider::rotarySliderFillColourId, c);
    k->s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->s.setMouseDragSensitivity (220);
    k->s.setVelocityBasedMode (false);
    k->a = std::make_unique<SA> (proc.apvts, id, k->s);
    if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id)))
        k->s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));     // double-click = reset
    k->l.col = c;
    addAndMakeVisible (k->s); addAndMakeVisible (k->l);
    v.push_back (std::move (k));
    return v.back().get();
}

void OmegaEditor::layKnob (K& k, juce::Rectangle<int> cell)
{
    k.l.setBounds (cell.removeFromTop (18));
    k.s.setBounds (cell);
}

OmegaEditor::OmegaEditor (OmegaProcessor& p)
    : AudioProcessorEditor (p), proc (p), galaxy (p), compass (p), path (p), readout (p), sun (p), magic (p)
{
    setLookAndFeel (&lnf);
    for (auto* c : std::initializer_list<juce::Component*> { &galaxy, &inMeter, &outMeter, &compass, &path, &readout }) addAndMakeVisible (c);
    addChildComponent (sun); addChildComponent (magic);
    inMeter.value = [this] { return proc.meterIn.momentary.load() + proc.apvts.getRawParameterValue ("input")->load() + (proc.autopilotOn() ? proc.autoGainDb.load() : 0.0f); };
    inMeter.zoneLo = -21; inMeter.zoneHi = -13; inMeter.col = C::cyan;
    outMeter.value = [this] { return proc.meterOut.shortTerm.load(); };
    outMeter.zoneLo = 0; outMeter.zoneHi = 0; outMeter.col = KEY;

    auto tb = [this] (juce::TextButton& b, juce::Colour on, bool toggle = false) { b.setColour (juce::TextButton::buttonOnColourId, on); b.setClickingTogglesState (toggle); addAndMakeVisible (b); };
    for (int i = 0; i < kNumUniverses; ++i)
    {
        tb (uni[i], C::ink);
        uni[i].setColour (juce::TextButton::buttonColourId, KEY);
        uni[i].setColour (juce::TextButton::textColourOffId, C::ink);
        uni[i].setColour (juce::TextButton::textColourOnId, kU[i].col);
        uni[i].onClick = [this, i] { if (auto* prm = proc.apvts.getParameter ("universe")) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); prm->endChangeGesture(); } };
    }
    for (auto* b : { &snapA, &snapB, &undoBtn, &redoBtn, &langBtn, &helpBtn })
    {
        tb (*b, C::ink); b->setColour (juce::TextButton::buttonColourId, KEY);
        b->setColour (juce::TextButton::textColourOffId, C::ink); b->setColour (juce::TextButton::textColourOnId, C::paper);
    }
    snapA.setButtonText ("A"); snapB.setButtonText ("B");
    snapA.onClick = [this] { if (proc.currentSnapshot != 0) { proc.storeSnapshot (1); proc.recallSnapshot (0); proc.currentSnapshot = 0; } };
    snapB.onClick = [this] { if (proc.currentSnapshot != 1) { proc.storeSnapshot (0); proc.recallSnapshot (1); proc.currentSnapshot = 1; } };
    undoBtn.onClick = [this] { proc.undo.undo(); }; redoBtn.onClick = [this] { proc.undo.redo(); };
    tb (licBtn, C::yellow); licBtn.setColour (juce::TextButton::buttonColourId, C::ink); licBtn.setColour (juce::TextButton::textColourOffId, C::yellow);
    licBtn.onClick = [this] { showLicence(); };
    langBtn.onClick = [this] { langFlag() = langFlag().load() ? 0 : 1; };
    helpBtn.setButtonText ("?"); helpBtn.onClick = [this] { help->setVisible (true); help->toFront (false); };
    tb (autoIn, C::cyan); autoIn.onClick = [this] { proc.startAutoInput(); };
    tb (autopilotBtn, C::green, true);
    apAtt = std::make_unique<BA> (proc.apvts, "autopilot", autopilotBtn);
    for (auto* b : { &tabSculpt, &tabPro })
    {
        tb (*b, KEY); b->setRadioGroupId (77); b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonColourId, C::ink); b->setColour (juce::TextButton::textColourOnId, C::ink);
    }
    tabSculpt.setToggleState (true, juce::dontSendNotification);
    tabSculpt.onClick = [this] { proPage = 0; resized(); repaint(); };
    tabPro.onClick = [this] { proPage = 1; resized(); repaint(); };
    tb (saveSig, C::yellow);
    saveSig.onClick = [this]
    {
        auto* w = new juce::AlertWindow (tr ("saveSig"), tr ("sigPrompt"), juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", proc.currentSignature.isNotEmpty() ? proc.currentSignature : juce::String ("My OMEGA sound"));
        w->addButton (tr ("save"), 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton (tr ("close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<OmegaEditor> sp (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r)
        {
            if (sp != nullptr && r == 1) { sp->proc.saveSignature (w->getTextEditorContents ("name")); sp->refreshSignatures(); }
        }), true);
    };
    addAndMakeVisible (sigBox);
    sigBox.onChange = [this]
    {
        const int id = sigBox.getSelectedId();
        const auto list = proc.listSignatures();
        if (id >= 1 && id <= list.size()) proc.loadSignature (list[id - 1]);
    };
    tb (learnLoud, KEY); learnLoud.onClick = [this] { proc.startLoudnessMatch(); };
    tb (balanceBtn, C::green); balanceBtn.onClick = [this] { proc.balanceTone(); };
    tb (compareBtn, C::cyan, true); tb (deltaBtn, C::magenta, true);
    cmpAtt = std::make_unique<BA> (proc.apvts, "compare", compareBtn);
    delAtt = std::make_unique<BA> (proc.apvts, "delta", deltaBtn);
    tb (advBtn, C::paper, true); advBtn.onClick = [this] { advanced = advBtn.getToggleState(); resized(); repaint(); };
    tb (loadRef, C::yellow);
    loadRef.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (tr ("loadRef"), juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) proc.loadReference (fc.getResult()); });
    };
    tb (renderBtn, C::cyan);
    renderBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (tr ("surround"), juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Constellation Surround"), "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) proc.renderFile (fc.getResult()); });
    };
    addAndMakeVisible (target); target.addItemList ({ "Off", "Streaming -14", "Apple Music -16", "Loud -10", "Club -7" }, 1);
    tgtAtt = std::make_unique<CA> (proc.apvts, "target", target);
    addAndMakeVisible (quality); quality.addItemList ({ "2x", "4x", "8x" }, 1);
    qAtt = std::make_unique<CA> (proc.apvts, "quality", quality);
    for (auto* l : { &refLabel, &renderLabel, &streamLabel, &autoLabel }) { addAndMakeVisible (*l); l->setFont (mono (11.0f)); l->setColour (juce::Label::textColourId, C::grey); }
    autoLabel.setJustificationType (juce::Justification::centred); autoLabel.setColour (juce::Label::textColourId, C::green); autoLabel.setFont (ui (12.5f));
    renderLabel.addMouseListener (this, false);

    knob (mainKnobs, "input", "inGain", C::cyan);
    knob (mainKnobs, "output", "outGain", C::paper);
    knob (mainKnobs, "ceiling", "ceiling", C::green);
    knob (mainKnobs, "drive", "drive", KEY);
    knob (advKnobs, "low", "eqLow", C::orange);
    knob (advKnobs, "mid", "eqMid", C::yellow);
    knob (advKnobs, "high", "eqHigh", C::cyan);
    knob (advKnobs, "air", "eqAir", C::paper);
    knob (advKnobs, "tame", "tame", C::magenta);
    knob (advKnobs, "punch", "punch", C::orange);
    knob (advKnobs, "glue", "glue", C::yellow);
    knob (advKnobs, "harmonics", "harmonics", C::orange);
    knob (advKnobs, "width", "width", C::cyan);
    knob (advKnobs, "clip", "clip", C::magenta);
    knob (advKnobs, "bassmono", "bassMono", C::green);
    knob (advKnobs, "match", "match", C::yellow);
    knob (proKnobs, "stardust", "stardust", juce::Colour (0xffbfe9ff));
    knob (proKnobs, "character", "character", C::orange);
    knob (proKnobs, "derumble", "derumble", C::green);

    help = std::make_unique<HelpOverlay>(); addChildComponent (*help);
    auto lp = std::make_unique<LicencePanel>(); lp->onDone = [this] { refreshTexts(); }; lic = std::move (lp); addChildComponent (*lic);
    if (OmegaProcessor::licence().expired()) juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<OmegaEditor> (this)] { if (sp) sp->showLicence(); });

    refreshSignatures();
    refreshTexts();
    setResizable (true, true); setResizeLimits (1060, 700, 2200, 1400);
    setSize (1240, 800);
    startTimerHz (30);
}

OmegaEditor::~OmegaEditor() { stopTimer(); setLookAndFeel (nullptr); }

void OmegaEditor::showLicence() { static_cast<LicencePanel*> (lic.get())->refresh(); lic->setBounds (getLocalBounds()); lic->setVisible (true); lic->toFront (true); }
void OmegaEditor::filesDropped (const juce::StringArray& files, int, int) { if (! files.isEmpty()) proc.loadReference (juce::File (files[0])); }

void OmegaEditor::refreshTexts()
{
    lastLang = langFlag().load();
    const bool es = lastLang == 1;
    for (int i = 0; i < kNumUniverses; ++i) uni[i].setButtonText (fromU8 (es ? kUniverses[i].es : kUniverses[i].en));
    undoBtn.setButtonText (tr ("undo")); redoBtn.setButtonText (tr ("redo")); langBtn.setButtonText (tr ("lang"));
    autoIn.setButtonText (tr ("autoInput")); learnLoud.setButtonText (tr ("learnLoud")); balanceBtn.setButtonText (tr ("balance"));
    compareBtn.setButtonText (tr ("compare")); deltaBtn.setButtonText (tr ("delta"));
    advBtn.setButtonText (advanced ? tr ("simple") : tr ("advanced"));
    loadRef.setButtonText (tr ("loadRef")); renderBtn.setButtonText (tr ("surround"));
    for (auto* v : { &mainKnobs, &advKnobs, &proKnobs })
        for (auto& k : *v) { k->l.text = tr (k->key); k->l.repaint(); k->s.setTooltip (tr ((juce::String ("tt_") + k->key).toRawUTF8())); }
    autopilotBtn.setButtonText (tr ("autopilot")); tabSculpt.setButtonText (tr ("sculpt")); tabPro.setButtonText (tr ("pro"));
    saveSig.setButtonText (tr ("saveSig")); sigBox.setTextWhenNothingSelected (tr ("mySigs")); sigBox.setTextWhenNoChoicesAvailable (tr ("noSigs"));
    for (int i = 0; i < kNumUniverses; ++i) uni[i].setTooltip (fromU8 (es ? kUniverses[i].tagEs : kUniverses[i].tagEn));
    struct TT { juce::Component* c; const char* k; };
    for (auto t : { TT { &autoIn, "tt_autoIn" }, TT { &autopilotBtn, "tt_autopilot" }, TT { &learnLoud, "tt_learnLoud" }, TT { &balanceBtn, "tt_balance" },
                    TT { &compareBtn, "tt_compare" }, TT { &deltaBtn, "tt_delta" }, TT { &advBtn, "tt_adv" }, TT { &loadRef, "tt_loadRef" },
                    TT { &renderBtn, "tt_surround" }, TT { &target, "tt_target" }, TT { &quality, "tt_quality" }, TT { &sun, "tt_sun" },
                    TT { &magic, "tt_magic" }, TT { &saveSig, "tt_saveSig" }, TT { &sigBox, "tt_sigs" }, TT { &snapA, "tt_ab" }, TT { &snapB, "tt_ab" },
                    TT { &galaxy, "tt_galaxy" }, TT { &compass, "tt_compass" }, TT { &tabPro, "tt_pro" } })
        if (auto* st = dynamic_cast<juce::SettableTooltipClient*> (t.c)) st->setTooltip (tr (t.k));
    inMeter.label = "LUFS-M"; outMeter.label = "LUFS-S";
    if (help) help->repaint();
    if (lic) static_cast<LicencePanel*> (lic.get())->refresh();
    repaint();
}

void OmegaEditor::timerCallback()
{
    if (lastLang != langFlag().load()) refreshTexts();
    galaxy.tick (1.0f / 30.0f);
    compass.step (1.0f / 30.0f);
    if (advanced && proPage == 1) { sun.tick (1.0f / 30.0f); magic.tick (1.0f / 30.0f); }
    {
        const bool ap = proc.autopilotOn();
        autoLabel.setVisible (ap);
        const float ag = proc.autoGainDb.load();
        const bool locked = proc.autoLocked.load();
        autoLabel.setText (ap ? (tr (locked ? "apLocked" : "apLearning") + "  " + (ag >= 0 ? "+" : "") + juce::String (ag, 1) + " dB").toUpperCase() : juce::String(), juce::dontSendNotification);
        autoLabel.setColour (juce::Label::textColourId, locked ? C::green : C::yellow);
        if (ap != lastAp) { lastAp = ap; resized(); }
    }
    const int u = (int) proc.apvts.getRawParameterValue ("universe")->load();
    for (int i = 0; i < kNumUniverses; ++i) uni[i].setToggleState (i == u, juce::dontSendNotification);
    snapA.setToggleState (proc.currentSnapshot == 0, juce::dontSendNotification);
    snapB.setToggleState (proc.currentSnapshot == 1, juce::dontSendNotification);
    autoIn.setButtonText (proc.isAutoInput() ? tr ("learning") : (proc.autopilotOn() ? tr ("relearn") : tr ("autoInput"))); autoIn.setToggleState (proc.isAutoInput(), juce::dontSendNotification);
    learnLoud.setButtonText (proc.isLoudMatch() ? tr ("learning") : tr ("learnLoud")); learnLoud.setToggleState (proc.isLoudMatch(), juce::dontSendNotification);
    const int ti = (int) proc.apvts.getRawParameterValue ("target")->load();
    outMeter.target = ti > 0 ? OmegaProcessor::targetLufs (ti) : -100.0f;
    const float integ = readout.integ;
    if (integ > -60)
    {
        const float over = integ - (-14.0f);
        streamLabel.setText ((over > 0.5f ? tr ("stream").replace ("%s", juce::String (over, 1)) : tr ("streamOk")).toUpperCase(), juce::dontSendNotification);
        streamLabel.setColour (juce::Label::textColourId, over > 0.5f ? C::yellow : C::green);
    }
    else streamLabel.setText ({}, juce::dontSendNotification);
    refLabel.setText (proc.hasRef ? "REF // " + proc.refName + "  " + juce::String (proc.refLufs, 1) + " LUFS" : tr ("noRef").toUpperCase(), juce::dontSendNotification);
    const float rp = proc.renderProgress.load();
    renderLabel.setText (rp < 0 ? juce::String() : (rp > 1.5f ? tr ("rendered") + juce::File (proc.renderResult).getFileName() : tr ("rendering") + " " + juce::String (juce::roundToInt (rp * 100)) + "%"), juce::dontSendNotification);
    auto& L = OmegaProcessor::licence();
    licBtn.setVisible (! L.licensed.load());
    licBtn.setButtonText (L.expired() ? tr ("buy") : tr ("trial").replace ("%d", juce::String (L.daysLeft.load())));
    licBtn.setToggleState (L.expired(), juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &inMeter, &outMeter, &compass, &path, &readout }) c->repaint();
}

void OmegaEditor::refreshSignatures()
{
    sigBox.clear (juce::dontSendNotification);
    const auto list = proc.listSignatures();
    for (int i = 0; i < list.size(); ++i) sigBox.addItem (list[i].getFileNameWithoutExtension(), i + 1);
    for (int i = 0; i < list.size(); ++i)
        if (list[i].getFileNameWithoutExtension() == juce::File::createLegalFileName (proc.currentSignature)) sigBox.setSelectedId (i + 1, juce::dontSendNotification);
}

void OmegaEditor::paint (juce::Graphics& g)
{
    const auto R = getLocalBounds().toFloat();
    g.fillAll (C::ink);
    auto top = R.withHeight (64.0f);
    g.setColour (KEY); g.fillRect (top);
    g.setColour (C::ink); g.fillPath (omegaGlyph ({ 14, 12, 38, 40 }, 7.0f));
    text (g, "OMEGA", { 60, 4, 190, 54 }, display (54), C::ink);
    const float tx = 64.0f + juce::GlyphArrangement::getStringWidth (display (54), "OMEGA") + 10.0f;
    text (g, fromU8 ("オメガ"), { tx, 8, 80, 22 }, jp (15), C::ink);
    tech (g, "MSTR.PRCSSR", { tx, 30, 130, 12 }, C::ink, juce::Justification::centredLeft, 8.5f);
    tech (g, "PSL // MID.YUC // V1.3.3", { tx, 42, 140, 12 }, C::ink, juce::Justification::centredLeft, 8.5f);
    g.setColour (C::ink); g.fillRect (0.0f, 64.0f, R.getWidth(), 2.0f);
    auto L = R.withTrimmedTop (66).withWidth (240).reduced (12, 10);
    sectionTab (g, L.withHeight (16), "01", tr ("input"), fromU8 ("入力"), KEY);
    sectionTab (g, { L.getX(), (float) compass.getY() - 24, L.getWidth(), 16 }, "02", tr ("tone"), fromU8 ("周波数"), KEY);
    auto Rr = R.withTrimmedTop (66).withLeft (R.getRight() - 272).reduced (12, 10);
    sectionTab (g, Rr.withHeight (16), "05", tr ("output"), fromU8 ("音量"), KEY);
    if (advanced)
    {
        const float ax = (float) galaxy.getX(), aw = (float) galaxy.getWidth() - 236.0f;
        sectionTab (g, { ax, (float) path.getBottom() + 12, aw, 16 }, proPage == 0 ? "06" : "07", proPage == 0 ? tr ("advanced") : tr ("proTitle"),
                    fromU8 (proPage == 0 ? "設定" : "仕上げ"), proPage == 0 ? KEY : C::yellow);
        if (proPage == 1)
        {
            // PRO panel hairlines + legend under the knob row
            auto pr = juce::Rectangle<float> ((float) proKnobs[0]->l.getX(), (float) proKnobs[0]->l.getY() - 4, (float) (proKnobs[2]->s.getRight() - proKnobs[0]->l.getX()), 1.0f);
            g.setColour (C::rule); g.fillRect (pr);
            tech (g, tr ("tube"), { (float) proKnobs[1]->s.getX(), (float) proKnobs[1]->s.getBottom() - 4, 40, 10 }, C::orange, juce::Justification::centredLeft, 8);
            tech (g, tr ("tape"), { (float) proKnobs[1]->s.getRight() - 40, (float) proKnobs[1]->s.getBottom() - 4, 40, 10 }, C::orange, juce::Justification::centredRight, 8);
            tech (g, tr ("sigLine"), { (float) saveSig.getX(), (float) saveSig.getY() - 16, (float) (sigBox.getRight() - saveSig.getX()), 12 }, C::grey, juce::Justification::centredLeft, 8.5f);
        }
    }
    auto foot = R.withTop (R.getBottom() - 26);
    g.setColour (C::ink2); g.fillRect (foot);
    g.setColour (C::rule); g.fillRect (foot.withHeight (1));
    tech (g, tr ("footer"), foot.reduced (14, 0), C::grey, juce::Justification::centredLeft, 9);
    barcode (g, { foot.getRight() - 160, foot.getY() + 7, 120, 12 }, 99, C::grey);
    hatch (g, { foot.getRight() - 30, foot.getY() + 4, 18, 18 }, KEY, 4);
}

void OmegaEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == &renderLabel && proc.renderProgress.load() > 1.5f) juce::File (proc.renderResult).revealToUser();
}

void OmegaEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (66).withTrimmedBottom (2).reduced (10, 14);
    top.removeFromLeft (336);
    helpBtn.setBounds (top.removeFromRight (34)); top.removeFromRight (4);
    langBtn.setBounds (top.removeFromRight (40)); top.removeFromRight (4);
    licBtn.setBounds (top.removeFromRight (176)); top.removeFromRight (10);
    redoBtn.setBounds (top.removeFromRight (62)); top.removeFromRight (4);
    undoBtn.setBounds (top.removeFromRight (70)); top.removeFromRight (10);
    snapB.setBounds (top.removeFromRight (32)); top.removeFromRight (4);
    snapA.setBounds (top.removeFromRight (32)); top.removeFromRight (10);
    const int uw = top.getWidth() / kNumUniverses;
    for (int i = 0; i < kNumUniverses; ++i) uni[i].setBounds (top.removeFromLeft (uw).reduced (2, 0));

    r.removeFromBottom (26);
    auto bottom = r.removeFromBottom (56).reduced (12, 8);
    advBtn.setBounds (bottom.removeFromRight (140)); bottom.removeFromRight (10);
    compareBtn.setBounds (bottom.removeFromLeft (280)); bottom.removeFromLeft (6);
    deltaBtn.setBounds (bottom.removeFromLeft (180)); bottom.removeFromLeft (14);
    streamLabel.setBounds (bottom);

    auto left = r.removeFromLeft (240).reduced (12, 10);
    left.removeFromTop (24);
    auto lk = left.removeFromTop (140);
    layKnob (*mainKnobs[0], lk.withWidth (110));
    inMeter.setBounds (lk.withTrimmedLeft (118));
    left.removeFromTop (8);
    autopilotBtn.setBounds (left.removeFromTop (32)); left.removeFromTop (4);
    { auto row = left.removeFromTop (24);
      if (proc.autopilotOn()) { autoIn.setBounds (row.removeFromRight (86)); row.removeFromRight (4); autoLabel.setBounds (row); }
      else autoIn.setBounds (row); }
    left.removeFromTop (30);
    compass.setBounds (left.removeFromTop (156)); left.removeFromTop (6);
    balanceBtn.setBounds (left.removeFromTop (30));

    auto right = r.removeFromRight (272).reduced (12, 10);
    right.removeFromTop (24);
    readout.setBounds (right.removeFromTop (166)); right.removeFromTop (8);
    target.setBounds (right.removeFromTop (30)); right.removeFromTop (6);
    learnLoud.setBounds (right.removeFromTop (32)); right.removeFromTop (8);
    auto kr = right.removeFromTop (112);
    const int kw = kr.getWidth() / 3;
    for (int i : { 1, 2, 3 }) layKnob (*mainKnobs[(size_t) i], kr.removeFromLeft (kw));
    right.removeFromTop (6);
    outMeter.setBounds (right.withSizeKeepingCentre (90, right.getHeight()));

    auto centre = r.reduced (4, 10);
    const bool sculpt = advanced && proPage == 0, pro = advanced && proPage == 1;
    if (advanced)
    {
        auto adv = centre.removeFromBottom (240);
        auto head = adv.removeFromTop (30);
        auto tabs = head.removeFromRight (230).withTrimmedBottom (6);
        tabPro.setBounds (tabs.removeFromRight (112)); tabs.removeFromRight (6); tabSculpt.setBounds (tabs.removeFromRight (112));
        if (sculpt)
        {
            auto row1 = adv.removeFromTop (110);
            const int n1 = 8, w1 = row1.getWidth() / n1;
            for (int i = 0; i < n1; ++i) layKnob (*advKnobs[(size_t) i], row1.removeFromLeft (w1));
            adv.removeFromTop (4);
            auto row2 = adv.removeFromTop (96);
            auto kk = row2.removeFromLeft (w1 * 4);
            for (int i = 8; i < 12; ++i) layKnob (*advKnobs[(size_t) i], kk.removeFromLeft (w1));
            row2.removeFromLeft (10);
            row2.removeFromTop (10);
            auto a = row2.removeFromTop (30); loadRef.setBounds (a.removeFromLeft (200)); a.removeFromLeft (8); quality.setBounds (a.removeFromRight (74)); refLabel.setBounds (a);
            row2.removeFromTop (8);
            auto b = row2.removeFromTop (30); renderBtn.setBounds (b.removeFromLeft (270)); b.removeFromLeft (8); renderLabel.setBounds (b);
        }
        if (pro)
        {
            adv.removeFromTop (4);
            const int big = juce::jmin (200, adv.getWidth() / 4);
            sun.setBounds (adv.removeFromLeft (big)); adv.removeFromLeft (8);
            magic.setBounds (adv.removeFromLeft (big)); adv.removeFromLeft (14);
            auto kn = adv.removeFromTop (124); kn.removeFromTop (6);
            const int kw3 = kn.getWidth() / 3;
            for (int i = 0; i < 3; ++i) layKnob (*proKnobs[(size_t) i], kn.removeFromLeft (kw3));
            auto sg = adv.removeFromBottom (32);
            saveSig.setBounds (sg.removeFromLeft (juce::jmin (210, sg.getWidth() / 2))); sg.removeFromLeft (8); sigBox.setBounds (sg);
        }
    }
    for (auto& k : advKnobs) { k->s.setVisible (sculpt); k->l.setVisible (sculpt); }
    for (auto& k : proKnobs) { k->s.setVisible (pro); k->l.setVisible (pro); }
    for (juce::Component* c : { (juce::Component*) &loadRef, (juce::Component*) &quality, (juce::Component*) &refLabel, (juce::Component*) &renderBtn, (juce::Component*) &renderLabel }) c->setVisible (sculpt);
    for (juce::Component* c : { (juce::Component*) &sun, (juce::Component*) &magic, (juce::Component*) &saveSig, (juce::Component*) &sigBox }) c->setVisible (pro);
    tabSculpt.setVisible (advanced); tabPro.setVisible (advanced);
    path.setBounds (centre.removeFromBottom (72)); centre.removeFromBottom (8);
    galaxy.setBounds (centre);
    if (help) help->setBounds (getLocalBounds());
    if (lic) lic->setBounds (getLocalBounds());
    advBtn.setButtonText (advanced ? tr ("simple") : tr ("advanced"));
}
