// OMEGA — editor: a living universe on top of honest, complete metering.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Cosmos.h"
#include "Lang.h"
#include "Design.h"

namespace om
{


class Galaxy : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Galaxy (OmegaProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (float dt);
private:
    OmegaProcessor& p;
    struct Star { float r, a, z, s, tw; int arm; };
    std::vector<Star> stars;
    struct Bg { float x, y, s, ph; };
    std::vector<Bg> bg;
    float rot = 0, energy = 0, gr = 0, sat = 0, width = 1, time = 0, dragStart = 0, dragAmount = 0;
    juce::Colour tint { 0xffb67cff };
    void setAmount (float v);
    juce::Image gal, sunImg, corImg; int galU = -1, galS = 0, sunS = 0; float sunV = -1; double galT = 0;
};

class Meter : public juce::Component       // vertical LUFS meter with target / sweet-spot zone
{
public:
    std::function<float()> value;           // LUFS
    float zoneLo = -20, zoneHi = -14, target = -100; juce::Colour col { 0xff58e1ff };
    juce::String label;
    void paint (juce::Graphics&) override;
};

class Compass : public juce::Component, public juce::SettableTooltipClient     // TONE meter: a real moving-coil meter, backlit, with ballistics
{
public:
    explicit Compass (OmegaProcessor& pr) : p (pr) {}
    void paint (juce::Graphics&) override;
    void step (float dt);                   // spring-mass needle (slight overshoot, like the real thing)
    OmegaProcessor& p; float needle = -1.0f, vel = 0;
};

class KLabel : public juce::Component       // knob caption: colour chip + readable name
{
public:
    juce::String text; juce::Colour col { 0xffede9df };
    KLabel() { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};

class SunDial : public juce::Component, public juce::SettableTooltipClient      // PRO · the Sun: warmth. Off = the moon, brighter = warmer
{
public:
    explicit SunDial (OmegaProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (float dt) { t += dt; repaint(); }
private:
    OmegaProcessor& p; juce::ParameterAttachment att; float value = 0, dragV = 0, dragY = 0, t = 0;
    juce::Image disc, cor, moonImg; int cacheD = 0; float cacheV = -1;
};

class MagicDisc : public juce::Component, public juce::SettableTooltipClient    // PRO · Magic: a spinning record; every fixed click flashes a spark
{
public:
    explicit MagicDisc (OmegaProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (float dt);
private:
    OmegaProcessor& p; juce::ParameterAttachment att; float value = 0, dragV = 0, dragY = 0, spin = 0;
    int lastClicks = 0; struct Spark { float a, r, life; }; std::vector<Spark> sparks;
};

class Path : public juce::Component        // signal path: every stage shows its activity
{
public:
    explicit Path (OmegaProcessor& pr) : p (pr) {}
    void paint (juce::Graphics&) override;
    OmegaProcessor& p;
};

class Readout : public juce::Component     // loudness numbers
{
public:
    explicit Readout (OmegaProcessor& pr) : p (pr) {}
    void paint (juce::Graphics&) override;
    OmegaProcessor& p; float integ = -100, range = 0; int slow = 0;
};
} // namespace om

class OmegaEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit OmegaEditor (OmegaProcessor&);
    ~OmegaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;
    void showLicence();
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void refreshTexts();
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    OmegaProcessor& proc;
    psl::FlatLnF lnf { psl::C::orange };
    om::Galaxy galaxy;
    om::Meter inMeter, outMeter;
    om::Compass compass;
    om::Path path;
    om::Readout readout;

    juce::TextButton uni[om::kNumUniverses];
    juce::TextButton snapA, snapB, undoBtn, redoBtn, licBtn, langBtn, helpBtn;
    juce::TextButton autoIn, learnLoud, balanceBtn, compareBtn, deltaBtn, advBtn, loadRef, renderBtn;
    juce::TextButton autopilotBtn, tabSculpt, tabPro, saveSig;
    juce::ComboBox target, quality, sigBox;
    juce::Label refLabel, renderLabel, streamLabel, autoLabel;
    om::SunDial sun;
    om::MagicDisc magic;
    juce::TooltipWindow tips { this, 650 };

    struct K { juce::Slider s; om::KLabel l; std::unique_ptr<SA> a; const char* key; };
    std::vector<std::unique_ptr<K>> mainKnobs, advKnobs, proKnobs;
    std::unique_ptr<BA> cmpAtt, delAtt, apAtt;
    int proPage = 0;           // 0 SCULPT, 1 PRO
    bool lastAp = true;
    void refreshSignatures();
    void layKnob (K& k, juce::Rectangle<int> cell);
    std::unique_ptr<CA> tgtAtt, qAtt;
    std::unique_ptr<juce::Component> help, lic;
    std::unique_ptr<juce::FileChooser> chooser;
    bool advanced = false;
    int lastLang = -1;

    K* knob (std::vector<std::unique_ptr<K>>& v, const char* id, const char* key, juce::Colour c, const char* suffix = "");

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OmegaEditor)
};
