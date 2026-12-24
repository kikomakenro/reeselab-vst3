#include "PluginEditor.h"

namespace {
    const juce::Colour kBg         (0xff0b0b0e);
    const juce::Colour kCard       (0xff14141a);
    const juce::Colour kCardBorder (0xff2a2a36);
    const juce::Colour kAccent     (0xffc92a42);
    const juce::Colour kAccentDark (0xff7d192a);
    const juce::Colour kCyan       (0xff2aa9c9);
    const juce::Colour kTextMain   (0xfff0f0f5);
    const juce::Colour kTextMuted  (0xff9494a8);

    juce::Font makeFont (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
}

ReeseLookAndFeel::ReeseLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, kTextMain);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0e0e13));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff101016));
    setColour (juce::ComboBox::textColourId, kTextMain);
    setColour (juce::ComboBox::outlineColourId, kCardBorder);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff14141c));
    setColour (juce::PopupMenu::textColourId, kTextMain);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccentDark);
}

void ReeseLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider&)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (3.0f);
    auto radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto cx = bounds.getCentreX();
    auto cy = bounds.getCentreY();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff252530));
    g.strokePath (bgArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (kAccent);
    g.strokePath (valArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto innerR = radius * 0.72f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a35), cx, cy - innerR,
                                             juce::Colour (0xff101015), cx, cy + innerR, false));
    g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour (juce::Colour (0xff3a3a48));
    g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    juce::Path needle;
    needle.addRoundedRectangle (-1.4f, -innerR * 0.90f, 2.8f, innerR * 0.50f, 1.4f);
    needle.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (kTextMain);
    g.fillPath (needle);
}

void ReeseLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                             const juce::Colour&, bool over, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    bool toggled = button.getToggleState();
    auto base = toggled ? kAccentDark : juce::Colour (0xff1c1c25);
    if (down)      base = kAccent;
    else if (over) base = base.brighter (0.16f);

    g.setColour (base);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (toggled ? kAccent : kCardBorder);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void ReeseLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
    g.setColour (juce::Colour (0xff101016));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    juce::Path arrow;
    float ax = static_cast<float> (width - 12);
    float ay = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (kTextMuted);
    g.fillPath (arrow);
}

// ==================================================================
// XYPadComponent
// ==================================================================
XYPadComponent::XYPadComponent (juce::AudioProcessorValueTreeState& state) : apvts (state) {}

void XYPadComponent::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0e0e14));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    g.setColour (juce::Colour (0xff1f1f29));
    g.drawVerticalLine (static_cast<int> (r.getCentreX()), r.getY() + 2.0f, r.getBottom() - 2.0f);
    g.drawHorizontalLine (static_cast<int> (r.getCentreY()), r.getX() + 2.0f, r.getRight() - 2.0f);

    float px = apvts.getRawParameterValue ("xyX")->load (std::memory_order_relaxed);
    float py = apvts.getRawParameterValue ("xyY")->load (std::memory_order_relaxed);
    float cx = r.getX() + px * r.getWidth();
    float cy = r.getBottom() - py * r.getHeight();

    g.setGradientFill (juce::ColourGradient (kAccent.withAlpha (0.45f), cx, cy,
                                             kAccent.withAlpha (0.0f), cx + 26.0f, cy, true));
    g.fillEllipse (cx - 26.0f, cy - 26.0f, 52.0f, 52.0f);

    g.setColour (kAccent);
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour (kTextMain);
    g.drawEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f, 1.4f);

    g.setColour (kTextMuted);
    g.setFont (makeFont (10.0f, true));
    g.drawText ("FILTER / VOWEL", r.toNearestInt().reduced (6, 3), juce::Justification::bottomLeft);
    g.drawText ("GRIT / FM",      r.toNearestInt().reduced (6, 3), juce::Justification::topLeft);
}

void XYPadComponent::setFromPoint (juce::Point<float> pt)
{
    auto r = getLocalBounds().toFloat();
    float nx = std::clamp (pt.x / std::max (1.0f, r.getWidth()), 0.0f, 1.0f);
    float ny = std::clamp (1.0f - pt.y / std::max (1.0f, r.getHeight()), 0.0f, 1.0f);
    if (auto* pX = apvts.getParameter ("xyX")) { pX->beginChangeGesture(); pX->setValueNotifyingHost (nx); pX->endChangeGesture(); }
    if (auto* pY = apvts.getParameter ("xyY")) { pY->beginChangeGesture(); pY->setValueNotifyingHost (ny); pY->endChangeGesture(); }
    repaint();
}

void XYPadComponent::mouseDown (const juce::MouseEvent& e) { setFromPoint (e.position); }
void XYPadComponent::mouseDrag (const juce::MouseEvent& e) { setFromPoint (e.position); }

// ==================================================================
// ScopeComponent
// ==================================================================
ScopeComponent::ScopeComponent (ReeseLabAudioProcessor& proc) : processor (proc) {}

void ScopeComponent::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0a0a0f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    float midY = r.getCentreY();
    g.setColour (juce::Colour (0xff20202b));
    g.drawHorizontalLine (static_cast<int> (midY), r.getX() + 2.0f, r.getRight() - 2.0f);

    std::array<float, ReeseLabAudioProcessor::kScopeSize> data {};
    processor.copyScopeData (data.data(), ReeseLabAudioProcessor::kScopeSize);

    juce::Path wave;
    float w = r.getWidth() - 12.0f;
    float h = r.getHeight() * 0.42f;
    for (std::size_t i = 0; i < ReeseLabAudioProcessor::kScopeSize; ++i)
    {
        float x = r.getX() + 3.0f + (static_cast<float> (i) / static_cast<float> (ReeseLabAudioProcessor::kScopeSize - 1)) * w;
        float y = midY - std::clamp (data[i], -1.0f, 1.0f) * h;
        if (i == 0) wave.startNewSubPath (x, y);
        else        wave.lineTo (x, y);
    }
    g.setColour (kAccent.brighter (0.15f));
    g.strokePath (wave, juce::PathStrokeType (1.8f));

    float pk = std::clamp (processor.getPeakLevel(), 0.0f, 1.0f);
    auto barBg = juce::Rectangle<float> (r.getRight() - 8.0f, r.getY() + 4.0f, 4.5f, r.getHeight() - 8.0f);
    g.setColour (juce::Colour (0xff1d1d26));
    g.fillRect (barBg);
    float barH = barBg.getHeight() * pk;
    g.setColour (pk > 0.94f ? juce::Colours::orangered : kAccent);
    g.fillRect (barBg.getX(), barBg.getBottom() - barH, barBg.getWidth(), barH);

    auto status = juce::String (processor.getDisplayBpm(), 1) + " BPM" + (processor.isHostPlaying() ? "  [HOST]" : "");
    g.setColour (kTextMuted);
    g.setFont (makeFont (10.0f, true));
    g.drawText (status, r.toNearestInt().reduced (6, 2), juce::Justification::topLeft);
}

// ==================================================================
// PerfPadComponent
// ==================================================================
PerfPadComponent::PerfPadComponent (juce::AudioProcessorValueTreeState& state,
                                    const juce::String& id,
                                    const juce::String& labelText,
                                    bool* latchFlagPtr)
    : apvts (state), paramId (id), label (labelText), latchFlag (latchFlagPtr)
{
}

void PerfPadComponent::setParam (bool on)
{
    if (auto* p = apvts.getParameter (paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p->endChangeGesture();
    }
    repaint();
}

void PerfPadComponent::paint (juce::Graphics& g)
{
    bool active = apvts.getRawParameterValue (paramId)->load (std::memory_order_relaxed) > 0.5f;
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (active ? kAccent : juce::Colour (0xff1b1b26));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (active ? kTextMain : kCardBorder);
    g.drawRoundedRectangle (r, 6.0f, active ? 1.5f : 1.0f);

    g.setColour (active ? kTextMain : kTextMuted);
    g.setFont (makeFont (11.0f, true));
    g.drawText (label, getLocalBounds(), juce::Justification::centred);
}

void PerfPadComponent::mouseDown (const juce::MouseEvent&)
{
    if (latchFlag != nullptr && *latchFlag)
    {
        bool cur = apvts.getRawParameterValue (paramId)->load (std::memory_order_relaxed) > 0.5f;
        setParam (!cur);
    }
    else
    {
        mouseHeld = true;
        setParam (true);
    }
}

void PerfPadComponent::mouseUp (const juce::MouseEvent&)
{
    if (mouseHeld)
    {
        mouseHeld = false;
        setParam (false);
    }
}

void PerfPadComponent::mouseExit (const juce::MouseEvent&)
{
    if (mouseHeld)
    {
        mouseHeld = false;
        setParam (false);
    }
}

// ==================================================================
// ReeseLabAudioProcessorEditor
// ==================================================================
ReeseLabAudioProcessorEditor::ReeseLabAudioProcessorEditor (ReeseLabAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), xyPad (p.apvts), scope (p)
{
    setLookAndFeel (&lnf);

    static const char* engLabels[5] = { "SICKNESS", "NEURO", "HOOVER", "WOBBLE", "FM GRIT" };
    for (std::size_t i = 0; i < 5; ++i)
    {
        engineButtons[i] = std::make_unique<juce::TextButton> (engLabels[i]);
        engineButtons[i]->onClick = [this, i] {
            processor.applyEnginePreset (static_cast<int> (i));
            repaint();
        };
        addAndMakeVisible (*engineButtons[i]);
    }

    configureCombo (cbTimeSig, { "4/4", "3/4", "6/8" }, "timeSig");
    configureCombo (cbRoot,    { "C2","C#2","D2","D#2","E2","F2","F#2","G2","G#2","A2","A#2","B2" }, "rootMidi");
    configureCombo (cbScale,   { "Minor", "Phrygian", "Dorian", "Harm.Min", "Pent" }, "scaleType");

    addAndMakeVisible (btnHold);
    attHold = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "holdDrone", btnHold);

    addAndMakeVisible (xyPad);
    addAndMakeVisible (scope);

    auto setupPack = [this](KnobPack& kp, const juce::String& name, const juce::String& id) {
        configureKnob (kp.slider, kp.label, name);
        kp.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, kp.slider);
    };

    setupPack (kSubLvl,     "SUB LVL",  "subLevel");
    setupPack (kSubDrv,     "SUB DRV",  "subDrive");
    setupPack (kXover,      "XOVER",    "xoverHz");

    setupPack (kReeseLvl,   "REESE",    "reeseLevel");
    setupPack (kDetune,     "DETUNE",   "detuneCents");
    setupPack (kWidth,      "WIDTH",    "stereoWidth");
    setupPack (kFm,         "FM BITE",  "fmAmount");
    setupPack (kGlide,      "GLIDE",    "glideMs");
    setupPack (kDive,       "DIVE",     "pitchDive");

    setupPack (kCut,        "CUTOFF",   "cutoffHz");
    setupPack (kReso,       "RESO",     "resonance");
    setupPack (kMorph,      "MORPH",    "morph");
    setupPack (kEnvFilt,    "ENV AMT",  "envToFilter");

    setupPack (kDrive,      "DRIVE",    "drive");
    setupPack (kChorus,     "CHORUS",   "chorusMix");
    setupPack (kOtt,        "OTT",      "ottDepth");
    setupPack (kInflator,   "INFLATE",  "inflator");

    setupPack (kLfo1Cut,    "L1->CUT",  "lfo1ToFilter");
    setupPack (kLfo1Morph,  "L1->MRPH", "lfo1ToMorph");
    setupPack (kLfo1Free,   "L1 HZ",    "lfo1FreeHz");

    setupPack (kLfo2Pit,    "L2->PIT",  "lfo2ToPitch");
    setupPack (kLfo2Gate,   "L2->GAT",  "lfo2ToGate");
    setupPack (kLfo2Pan,    "L2->PAN",  "lfo2ToPan");
    setupPack (kLfo2Free,   "L2 HZ",    "lfo2FreeHz");

    setupPack (kScDepth,    "SC DEPTH", "sidechainDepth");
    setupPack (kAtk,        "ATK",      "attackMs");
    setupPack (kDec,        "DEC",      "decayMs");
    setupPack (kSus,        "SUS",      "sustain");
    setupPack (kRel,        "REL",      "releaseMs");
    setupPack (kMaster,     "MASTER",   "masterGainDb");

    setupPack (kGateSmooth, "SMOOTH",   "gateSmoothMs");
    setupPack (kGateMix,    "MIX",      "gateMix");
    setupPack (kIntBpm,     "PREV BPM", "internalBpm");

    configureCombo (cbSubWave,  { "Sine", "Tri", "Warm" }, "subWave");
    configureCombo (cbSubOct,   { "-2 Oct", "-1 Oct", "0 Oct" }, "subOctave");
    configureCombo (cbFiltMode, { "LP24", "BP12", "Dual Notch", "Formant" }, "filterMode");
    configureCombo (cbDistMode, { "Soft Clip", "Fold", "Tube", "Crush" }, "distMode");
    configureCombo (cbScMode,   { "SC Off", "SC 4/4", "SC Break" }, "sidechainMode");

    configureCombo (cbLfo1Rate, { "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/32", "Free" }, "lfo1Rate");
    configureCombo (cbLfo1Wave, { "Sine", "Tri", "SawDn", "Sq", "S&H" }, "lfo1Wave");
    configureCombo (cbLfo2Rate, { "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/32", "Free" }, "lfo2Rate");
    configureCombo (cbLfo2Wave, { "Sine", "Tri", "SawDn", "Sq", "S&H" }, "lfo2Wave");

    configureCombo (cbArpPat,   { "Off", "Up", "Down", "Up-Down", "Oct Jump", "Break Synco" }, "arpPattern");
    configureCombo (cbArpRate,  { "1/8", "1/8T", "1/16", "1/32" }, "arpRate");

    addAndMakeVisible (btnLimiter);
    addAndMakeVisible (btnGateOn);
    addAndMakeVisible (btnGateDef);
    addAndMakeVisible (btnGateAll);
    addAndMakeVisible (btnLatchMode);

    attLimiter = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "limiterOn", btnLimiter);
    attGateOn  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "gateEnabled", btnGateOn);

    btnGateDef.onClick = [this] { processor.loadDefaultGatePattern(); repaint (cardGate); };
    btnGateAll.onClick = [this] { processor.fillGatePattern (true); repaint (cardGate); };
    btnLatchMode.setClickingTogglesState (true);
    btnLatchMode.onClick = [this] { fxLatchMode = btnLatchMode.getToggleState(); };

    padStut8  = std::make_unique<PerfPadComponent> (processor.apvts, "fxStutter8",  "STUT 1/8",  &fxLatchMode);
    padStut16 = std::make_unique<PerfPadComponent> (processor.apvts, "fxStutter16", "STUT 1/16", &fxLatchMode);
    padStut32 = std::make_unique<PerfPadComponent> (processor.apvts, "fxStutter32", "STUT 1/32", &fxLatchMode);
    padTape   = std::make_unique<PerfPadComponent> (processor.apvts, "fxTapeStop",  "TAPE STOP", &fxLatchMode);
    padHpf    = std::make_unique<PerfPadComponent> (processor.apvts, "fxHpfRise",   "HPF RISE",  &fxLatchMode);
    padHalf   = std::make_unique<PerfPadComponent> (processor.apvts, "fxHalfSpeed", "HALF SPD",  &fxLatchMode);

    addAndMakeVisible (*padStut8);
    addAndMakeVisible (*padStut16);
    addAndMakeVisible (*padStut32);
    addAndMakeVisible (*padTape);
    addAndMakeVisible (*padHpf);
    addAndMakeVisible (*padHalf);

    setSize (1080, 680);
    startTimerHz (30);
}

ReeseLabAudioProcessorEditor::~ReeseLabAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ReeseLabAudioProcessorEditor::configureKnob (juce::Slider& s, juce::Label& lbl, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 50, 14);
    addAndMakeVisible (s);

    lbl.setText (name, juce::dontSendNotification);
    lbl.setFont (makeFont (9.5f, true));
    lbl.setColour (juce::Label::textColourId, kTextMuted);
    lbl.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (lbl);
}

void ReeseLabAudioProcessorEditor::configureCombo (juce::ComboBox& cb, const juce::StringArray& items,
                                                   const juce::String& paramId)
{
    cb.addItemList (items, 1);
    addAndMakeVisible (cb);
    comboAttachments.push_back (
        std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, paramId, cb));
}

void ReeseLabAudioProcessorEditor::timerCallback()
{
    scope.repaint();
    xyPad.repaint();
    repaint (lfo1MeterRect);
    repaint (lfo2MeterRect);

    padStut8->repaint();
    padStut16->repaint();
    padStut32->repaint();
    padTape->repaint();
    padHpf->repaint();
    padHalf->repaint();

    int curEng = static_cast<int> (processor.apvts.getRawParameterValue ("engine")->load (std::memory_order_relaxed));
    for (std::size_t i = 0; i < 5; ++i)
        engineButtons[i]->setToggleState (static_cast<int> (i) == curEng, juce::dontSendNotification);

    int curGate = processor.getCurrentGateStep();
    if (curGate != lastGateStep)
    {
        lastGateStep = curGate;
        repaint (cardGate);
    }
}

void ReeseLabAudioProcessorEditor::paintCard (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title)
{
    auto r = bounds.toFloat();
    g.setColour (kCard);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawHorizontalLine (bounds.getY() + 1, r.getX() + 8.0f, r.getRight() - 8.0f);

    g.setColour (kAccent);
    g.fillRect (bounds.getX() + 10, bounds.getY() + 9, 3, 11);
    g.setColour (kTextMain);
    g.setFont (makeFont (10.5f, true));
    g.drawText (title, bounds.getX() + 18, bounds.getY() + 5, bounds.getWidth() - 24, 18, juce::Justification::centredLeft);
}

void ReeseLabAudioProcessorEditor::paintLfoBar (juce::Graphics& g, juce::Rectangle<int> r, float phase, float val, const juce::String& tag)
{
    auto rf = r.toFloat();
    g.setColour (juce::Colour (0xff0c0c12));
    g.fillRoundedRectangle (rf, 4.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (rf, 4.0f, 1.0f);

    // Phase bar
    float phW = std::clamp (phase, 0.0f, 1.0f) * (rf.getWidth() - 4.0f);
    g.setColour (kCyan.withAlpha (0.28f));
    g.fillRect (rf.getX() + 2.0f, rf.getY() + 2.0f, phW, rf.getHeight() - 4.0f);

    // Value marker dot
    float midY = rf.getCentreY();
    float mx = rf.getX() + 2.0f + phW;
    float my = midY - std::clamp (val, -1.0f, 1.0f) * (rf.getHeight() * 0.36f);
    g.setColour (kCyan);
    g.fillEllipse (mx - 3.0f, my - 3.0f, 6.0f, 6.0f);

    g.setColour (kTextMuted);
    g.setFont (makeFont (9.0f, true));
    g.drawText (tag, r.reduced (4, 0), juce::Justification::centredLeft);
}

void ReeseLabAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    int timeSig = static_cast<int> (processor.apvts.getRawParameterValue ("timeSig")->load (std::memory_order_relaxed));
    int numSteps = reeselab::ReeseEngine::stepsPerBar (timeSig);
    for (int i = 0; i < numSteps; ++i)
    {
        if (gateStepRects[static_cast<std::size_t> (i)].contains (e.getPosition()))
        {
            processor.setGateStep (i, !processor.getGateStep (i));
            repaint (gateStepRects[static_cast<std::size_t> (i)]);
            return;
        }
    }
    AudioProcessorEditor::mouseDown (e);
}

void ReeseLabAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    g.setColour (juce::Colour (0xff101016));
    g.fillRect (0, 0, getWidth(), 52);
    g.setColour (kCardBorder);
    g.drawHorizontalLine (52, 0.0f, static_cast<float> (getWidth()));

    g.setColour (kTextMain);
    g.setFont (makeFont (19.0f, true));
    g.drawText ("REESELAB", 16, 5, 130, 24, juce::Justification::centredLeft);
    g.setColour (kAccent);
    g.setFont (makeFont (9.5f, true));
    g.drawText ("CORE V1 + FX // VST3", 17, 29, 145, 14, juce::Justification::centredLeft);

    paintCard (g, cardSub,    "SUB (MONO LOCK)");
    paintCard (g, cardReese,  "REESE CORE (V1 STEREO)");
    paintCard (g, cardVisual, "XY MORPH & SCOPE");
    paintCard (g, cardFilter, "FILTER & FORMANT");
    paintCard (g, cardDist,   "DIST / OTT / INFLATOR");
    paintCard (g, cardLfo,    "DUAL LFO (COMPAS SYNC)");
    paintCard (g, cardEnv,    "SIDECHAIN / ENV / MASTER");
    paintCard (g, cardGate,   "STUTTER / GATE MATRIX");
    paintCard (g, cardArp,    "ARPEGGIATOR");
    paintCard (g, cardPads,   "PERFORMANCE PADS");

    paintLfoBar (g, lfo1MeterRect, processor.getLfo1Phase(), processor.getLfo1Val(), "LFO 1");
    paintLfoBar (g, lfo2MeterRect, processor.getLfo2Phase(), processor.getLfo2Val(), "LFO 2");

    int timeSig = static_cast<int> (processor.apvts.getRawParameterValue ("timeSig")->load (std::memory_order_relaxed));
    int numSteps = reeselab::ReeseEngine::stepsPerBar (timeSig);
    int curGate = processor.getCurrentGateStep();

    for (int i = 0; i < 16; ++i)
    {
        auto r = gateStepRects[static_cast<std::size_t> (i)];
        bool visibleStep = (i < numSteps);
        bool on = visibleStep && processor.getGateStep (i);
        bool active = visibleStep && (i == curGate);

        auto rf = r.toFloat();
        if (!visibleStep)
        {
            g.setColour (juce::Colour (0xff0f0f15));
            g.fillRoundedRectangle (rf, 4.0f);
            g.setColour (juce::Colour (0xff1d1d26));
            g.drawRoundedRectangle (rf, 4.0f, 1.0f);
            continue;
        }
        g.setColour (on ? (active ? kAccent.brighter (0.25f) : kAccent) : (active ? juce::Colour (0xff3a202c) : juce::Colour (0xff1b1b25)));
        g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (active ? kTextMain : (i % 4 == 0 ? juce::Colour (0xff4a4a5e) : kCardBorder));
        g.drawRoundedRectangle (rf, 4.0f, active ? 1.6f : 1.0f);

        g.setColour (on ? kTextMain : kTextMuted);
        g.setFont (makeFont (9.0f, i % 4 == 0));
        g.drawText (juce::String (i + 1), r, juce::Justification::centred);
    }
}

void ReeseLabAudioProcessorEditor::resized()
{
    // Header (y=0..52)
    int hx = 172;
    for (std::size_t i = 0; i < 5; ++i)
    {
        engineButtons[i]->setBounds (hx, 13, 82, 26);
        hx += 87;
    }
    cbTimeSig.setBounds (622, 13, 66, 26);
    cbRoot.setBounds    (696, 13, 66, 26);
    cbScale.setBounds   (770, 13, 102, 26);
    kIntBpm.label.setBounds  (880, 5, 78, 12);
    kIntBpm.slider.setBounds (880, 17, 78, 26);
    kIntBpm.slider.setSliderStyle (juce::Slider::LinearHorizontal);
    kIntBpm.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 34, 16);
    btnHold.setBounds   (966, 13, 100, 26);

    auto placeKnob = [](KnobPack& kp, int x, int y, int w, int h) {
        kp.label.setBounds (x, y, w, 12);
        kp.slider.setBounds (x, y + 11, w, h - 11);
    };

    // Row 1 (y=62, h=196)
    cardSub    = { 12, 62, 252, 196 };
    cardReese  = { 276, 62, 462, 196 };
    cardVisual = { 750, 62, 318, 196 };

    cbSubWave.setBounds (cardSub.getX() + 12, cardSub.getY() + 30, 108, 23);
    cbSubOct.setBounds  (cardSub.getX() + 132, cardSub.getY() + 30, 108, 23);
    placeKnob (kSubLvl, cardSub.getX() + 12,  cardSub.getY() + 74, 72, 92);
    placeKnob (kSubDrv, cardSub.getX() + 90,  cardSub.getY() + 74, 72, 92);
    placeKnob (kXover,  cardSub.getX() + 168, cardSub.getY() + 74, 72, 92);

    placeKnob (kReeseLvl, cardReese.getX() + 20,  cardReese.getY() + 30, 130, 74);
    placeKnob (kDetune,   cardReese.getX() + 166, cardReese.getY() + 30, 130, 74);
    placeKnob (kWidth,    cardReese.getX() + 312, cardReese.getY() + 30, 130, 74);
    placeKnob (kFm,       cardReese.getX() + 20,  cardReese.getY() + 112, 130, 74);
    placeKnob (kGlide,    cardReese.getX() + 166, cardReese.getY() + 112, 130, 74);
    placeKnob (kDive,     cardReese.getX() + 312, cardReese.getY() + 112, 130, 74);

    xyPad.setBounds (cardVisual.getX() + 10, cardVisual.getY() + 28, cardVisual.getWidth() - 20, 96);
    scope.setBounds (cardVisual.getX() + 10, cardVisual.getY() + 130, cardVisual.getWidth() - 20, 56);

    // Row 2 (y=268, h=222)
    cardFilter = { 12, 268, 206, 222 };
    cardDist   = { 230, 268, 206, 222 };
    cardLfo    = { 448, 268, 366, 222 };
    cardEnv    = { 826, 268, 242, 222 };

    cbFiltMode.setBounds (cardFilter.getX() + 12, cardFilter.getY() + 28, 182, 22);
    placeKnob (kCut,     cardFilter.getX() + 14,  cardFilter.getY() + 58, 86, 74);
    placeKnob (kReso,    cardFilter.getX() + 106, cardFilter.getY() + 58, 86, 74);
    placeKnob (kMorph,   cardFilter.getX() + 14,  cardFilter.getY() + 138, 86, 74);
    placeKnob (kEnvFilt, cardFilter.getX() + 106, cardFilter.getY() + 138, 86, 74);

    cbDistMode.setBounds (cardDist.getX() + 12, cardDist.getY() + 28, 182, 22);
    placeKnob (kDrive,    cardDist.getX() + 14,  cardDist.getY() + 58, 86, 74);
    placeKnob (kChorus,   cardDist.getX() + 106, cardDist.getY() + 58, 86, 74);
    placeKnob (kOtt,      cardDist.getX() + 14,  cardDist.getY() + 138, 86, 74);
    placeKnob (kInflator, cardDist.getX() + 106, cardDist.getY() + 138, 86, 74);

    // Dual LFO card (LFO1 top strip, LFO2 bottom strip)
    lfo1MeterRect = { cardLfo.getX() + 10, cardLfo.getY() + 28, 146, 20 };
    cbLfo1Rate.setBounds (cardLfo.getX() + 162, cardLfo.getY() + 28, 98, 21);
    cbLfo1Wave.setBounds (cardLfo.getX() + 266, cardLfo.getY() + 28, 90, 21);
    placeKnob (kLfo1Cut,   cardLfo.getX() + 16,  cardLfo.getY() + 52, 82, 66);
    placeKnob (kLfo1Morph, cardLfo.getX() + 114, cardLfo.getY() + 52, 82, 66);
    placeKnob (kLfo1Free,  cardLfo.getX() + 212, cardLfo.getY() + 52, 82, 66);

    lfo2MeterRect = { cardLfo.getX() + 10, cardLfo.getY() + 124, 146, 20 };
    cbLfo2Rate.setBounds (cardLfo.getX() + 162, cardLfo.getY() + 124, 98, 21);
    cbLfo2Wave.setBounds (cardLfo.getX() + 266, cardLfo.getY() + 124, 90, 21);
    placeKnob (kLfo2Pit,  cardLfo.getX() + 10,  cardLfo.getY() + 148, 82, 66);
    placeKnob (kLfo2Gate, cardLfo.getX() + 98,  cardLfo.getY() + 148, 82, 66);
    placeKnob (kLfo2Pan,  cardLfo.getX() + 186, cardLfo.getY() + 148, 82, 66);
    placeKnob (kLfo2Free, cardLfo.getX() + 274, cardLfo.getY() + 148, 82, 66);

    // Sidechain / Env / Master
    cbScMode.setBounds (cardEnv.getX() + 12, cardEnv.getY() + 28, 126, 22);
    placeKnob (kScDepth, cardEnv.getX() + 146, cardEnv.getY() + 22, 84, 58);

    placeKnob (kAtk, cardEnv.getX() + 12,  cardEnv.getY() + 84, 52, 60);
    placeKnob (kDec, cardEnv.getX() + 68,  cardEnv.getY() + 84, 52, 60);
    placeKnob (kSus, cardEnv.getX() + 124, cardEnv.getY() + 84, 52, 60);
    placeKnob (kRel, cardEnv.getX() + 180, cardEnv.getY() + 84, 52, 60);

    placeKnob (kMaster, cardEnv.getX() + 16, cardEnv.getY() + 150, 88, 66);
    btnLimiter.setBounds (cardEnv.getX() + 114, cardEnv.getY() + 168, 114, 30);

    // Row 3 (y=502, h=166)
    cardGate = { 12, 502, 514, 166 };
    cardArp  = { 538, 502, 200, 166 };
    cardPads = { 750, 502, 318, 166 };

    btnGateOn.setBounds  (cardGate.getX() + 12,  cardGate.getY() + 30, 84, 24);
    btnGateDef.setBounds (cardGate.getX() + 102, cardGate.getY() + 30, 50, 24);
    btnGateAll.setBounds (cardGate.getX() + 158, cardGate.getY() + 30, 50, 24);
    placeKnob (kGateSmooth, cardGate.getX() + 228, cardGate.getY() + 24, 68, 60);
    placeKnob (kGateMix,    cardGate.getX() + 308, cardGate.getY() + 24, 68, 60);

    int gx = cardGate.getX() + 12;
    int gy = cardGate.getY() + 92;
    int gw = 28;
    int gap = 3;
    for (std::size_t i = 0; i < 16; ++i)
        gateStepRects[i] = { gx + static_cast<int> (i) * (gw + gap), gy, gw, 58 };

    // Arpeggiator Card
    cbArpPat.setBounds  (cardArp.getX() + 16, cardArp.getY() + 48, 168, 28);
    cbArpRate.setBounds (cardArp.getX() + 16, cardArp.getY() + 96, 168, 28);

    // Performance Pads Card (2x3 grid + LATCH toggle)
    btnLatchMode.setBounds (cardPads.getRight() - 74, cardPads.getY() + 6, 62, 20);
    int px = cardPads.getX() + 12;
    int py = cardPads.getY() + 36;
    int pw = 94;
    int ph = 54;
    padStut8->setBounds  (px,             py,          pw, ph);
    padStut16->setBounds (px + pw + 6,    py,          pw, ph);
    padStut32->setBounds (px + 2*(pw+6),  py,          pw, ph);
    padTape->setBounds   (px,             py + ph + 8, pw, ph);
    padHpf->setBounds    (px + pw + 6,    py + ph + 8, pw, ph);
    padHalf->setBounds   (px + 2*(pw+6),  py + ph + 8, pw, ph);
}
