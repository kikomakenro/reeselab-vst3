#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cstddef>
#include <memory>
#include <vector>
#include "PluginProcessor.h"

class ReeseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ReeseLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;
    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;
};

class XYPadComponent : public juce::Component
{
public:
    explicit XYPadComponent (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

private:
    void setFromPoint (juce::Point<float> pt);
    juce::AudioProcessorValueTreeState& apvts;
};

class ScopeComponent : public juce::Component
{
public:
    explicit ScopeComponent (ReeseLabAudioProcessor& proc);
    void paint (juce::Graphics& g) override;

private:
    ReeseLabAudioProcessor& processor;
};

// Live Performance Pad: Hold (momentary) OR Latch (toggle) bound directly to APVTS
class PerfPadComponent : public juce::Component
{
public:
    PerfPadComponent (juce::AudioProcessorValueTreeState& state,
                      const juce::String& paramId,
                      const juce::String& labelText,
                      bool* latchFlagPtr);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

private:
    void setParam (bool on);
    juce::AudioProcessorValueTreeState& apvts;
    juce::String paramId;
    juce::String label;
    bool* latchFlag = nullptr;
    bool mouseHeld = false;
};

class ReeseLabAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit ReeseLabAudioProcessorEditor (ReeseLabAudioProcessor&);
    ~ReeseLabAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob (juce::Slider& s, juce::Label& lbl, const juce::String& name);
    void configureCombo (juce::ComboBox& cb, const juce::StringArray& items, const juce::String& paramId);
    void paintCard (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title);
    void paintLfoBar (juce::Graphics& g, juce::Rectangle<int> r, float phase, float val, const juce::String& tag);
    void mouseDown (const juce::MouseEvent& e) override;

    ReeseLabAudioProcessor& processor;
    ReeseLookAndFeel lnf;

    // Header
    std::array<std::unique_ptr<juce::TextButton>, 5> engineButtons;
    juce::ComboBox cbTimeSig, cbRoot, cbScale;
    juce::ToggleButton btnHold { "HOLD NOTE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attHold, attLimiter, attGateOn;

    // Visuals
    XYPadComponent xyPad;
    ScopeComponent scope;

    struct KnobPack {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    // Row 1: Sub & Reese Core
    KnobPack kSubLvl, kSubDrv, kXover;
    KnobPack kReeseLvl, kDetune, kWidth, kFm, kGlide, kDive;

    // Row 2: Filter, Dist/OTT/Inflator, Dual LFO, Env/Master
    KnobPack kCut, kReso, kMorph, kEnvFilt;
    KnobPack kDrive, kChorus, kOtt, kInflator;
    KnobPack kLfo1Cut, kLfo1Morph, kLfo1Free;
    KnobPack kLfo2Pit, kLfo2Gate, kLfo2Pan, kLfo2Free;
    KnobPack kScDepth, kAtk, kDec, kSus, kRel, kMaster;

    // Row 3: Gate + Arp + Perf FX
    KnobPack kGateSmooth, kGateMix, kIntBpm;

    juce::ComboBox cbSubWave, cbSubOct, cbFiltMode, cbDistMode, cbScMode;
    juce::ComboBox cbLfo1Rate, cbLfo1Wave, cbLfo2Rate, cbLfo2Wave;
    juce::ComboBox cbArpPat, cbArpRate;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;

    juce::ToggleButton btnLimiter { "LIMIT -0.3dB" };
    juce::ToggleButton btnGateOn  { "GATE ON" };
    juce::TextButton btnGateDef   { "DEF" };
    juce::TextButton btnGateAll   { "ALL" };
    juce::TextButton btnLatchMode { "LATCH" };
    bool fxLatchMode = false;

    std::unique_ptr<PerfPadComponent> padStut8, padStut16, padStut32, padTape, padHpf, padHalf;

    juce::Rectangle<int> cardSub, cardReese, cardVisual;
    juce::Rectangle<int> cardFilter, cardDist, cardLfo, cardEnv;
    juce::Rectangle<int> cardGate, cardArp, cardPads;
    juce::Rectangle<int> lfo1MeterRect, lfo2MeterRect;
    std::array<juce::Rectangle<int>, 16> gateStepRects {};
    int lastGateStep = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReeseLabAudioProcessorEditor)
};
