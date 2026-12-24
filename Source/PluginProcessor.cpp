#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
    const juce::StringArray kEngineNames {
        "Sickness Tearout", "Neuro Dual Notch", "Classic Hoover", "Dark Wobble", "Dirty Analog FM"
    };
    const juce::StringArray kSubWaves    { "Sine", "Tri", "Warm Sat" };
    const juce::StringArray kFilterModes { "LP24", "BP12", "Dual Notch", "Formant" };
    const juce::StringArray kDistModes   { "Soft Clip", "Tearout Fold", "Tube Warmth", "Bitcrush" };
    const juce::StringArray kLfoRates    { "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/32", "Free Hz" };
    const juce::StringArray kLfoWaves    { "Sine", "Tri", "Saw Down", "Square", "S&H" };
    const juce::StringArray kScModes     { "Off", "4/4 House", "Break 2-Step" };
    const juce::StringArray kTimeSigs    { "4/4", "3/4", "6/8" };
    const juce::StringArray kRootNames   { "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2", "G#2", "A2", "A#2", "B2" };
    const juce::StringArray kScaleNames  { "Minor", "Phrygian", "Dorian", "Harmonic Min", "Pentatonic" };
    const juce::StringArray kArpPatterns { "Off", "Up", "Down", "Up-Down", "Oct Jump", "Break Synco" };
    const juce::StringArray kArpRates    { "1/8", "1/8T", "1/16", "1/32" };

    juce::ParameterID pid (const char* id) { return juce::ParameterID { id, 1 }; }
}

juce::AudioProcessorValueTreeState::ParameterLayout ReeseLabAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Core v1 Reese Engine
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("engine"), "Engine", kEngineNames, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (pid ("subOctave"), "Sub Octave", -2, 0, -1));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("subWave"), "Sub Wave", kSubWaves, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("subLevel"), "Sub Level", juce::NormalisableRange<float> (0.0f, 1.5f, 0.01f), 0.88f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("subDrive"), "Sub Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.16f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("xoverHz"), "Xover Hz", juce::NormalisableRange<float> (70.0f, 200.0f, 1.0f), 125.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("reeseLevel"), "Reese Level", juce::NormalisableRange<float> (0.0f, 1.5f, 0.01f), 0.88f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("detuneCents"), "Detune ct", juce::NormalisableRange<float> (0.0f, 75.0f, 0.5f), 28.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("stereoWidth"), "Width", juce::NormalisableRange<float> (0.0f, 1.4f, 0.01f), 0.90f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("fmAmount"), "FM Bite", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.18f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("glideMs"), "Glide ms", juce::NormalisableRange<float> (0.0f, 350.0f, 1.0f, 0.6f), 65.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("pitchDive"), "Pitch Dive st", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.5f), 0.0f));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("filterMode"), "Filter Mode", kFilterModes, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("cutoffHz"), "Cutoff Hz", juce::NormalisableRange<float> (60.0f, 14000.0f, 1.0f, 0.30f), 1600.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("resonance"), "Resonance", juce::NormalisableRange<float> (0.0f, 0.96f, 0.01f), 0.35f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("morph"), "Morph / Vowel", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.45f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("envToFilter"), "Env to Filter", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.42f));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("distMode"), "Dist Mode", kDistModes, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("drive"), "Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.46f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("chorusMix"), "Chorus", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("ottDepth"), "OTT Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.36f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("inflator"), "Inflator", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.36f));

    // Dual Bar-Synced LFOs
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("lfo1Rate"), "LFO 1 Rate", kLfoRates, 5));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("lfo1Wave"), "LFO 1 Wave", kLfoWaves, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo1FreeHz"), "LFO 1 Free Hz", juce::NormalisableRange<float> (0.1f, 20.0f, 0.1f, 0.5f), 2.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo1ToFilter"), "LFO 1 Cut", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.28f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo1ToMorph"), "LFO 1 Morph", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.12f));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("lfo2Rate"), "LFO 2 Rate", kLfoRates, 2));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("lfo2Wave"), "LFO 2 Wave", kLfoWaves, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo2FreeHz"), "LFO 2 Free Hz", juce::NormalisableRange<float> (0.1f, 20.0f, 0.1f, 0.5f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo2ToPitch"), "LFO 2 Pitch", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo2ToGate"), "LFO 2 Gate", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("lfo2ToPan"), "LFO 2 Pan", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    // Sidechain & ADSR & Master
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("sidechainMode"), "Sidechain Mode", kScModes, 2));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("sidechainDepth"), "SC Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.55f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("attackMs"), "Attack ms", juce::NormalisableRange<float> (1.0f, 250.0f, 0.5f, 0.5f), 4.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("decayMs"), "Decay ms", juce::NormalisableRange<float> (20.0f, 2000.0f, 1.0f, 0.4f), 240.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("sustain"), "Sustain", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.80f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("releaseMs"), "Release ms", juce::NormalisableRange<float> (15.0f, 2000.0f, 1.0f, 0.4f), 140.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("masterGainDb"), "Master dB", juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -3.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("limiterOn"), "Limiter", true));

    // XY Pad
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("xyX"), "XY Morph X", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("xyY"), "XY Grit Y", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    // Compas / Arp / Gate / Performance FX
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("timeSig"), "Compas", kTimeSigs, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("internalBpm"), "Preview BPM", juce::NormalisableRange<float> (70.0f, 190.0f, 0.5f), 134.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("rootMidi"), "Root Note", kRootNames, 5));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("scaleType"), "Scale", kScaleNames, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("holdDrone"), "Hold Note", false));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("arpPattern"), "Arp Pattern", kArpPatterns, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (pid ("arpRate"), "Arp Rate", kArpRates, 2));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("gateEnabled"), "Gate On", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("gateSmoothMs"), "Gate Smooth ms", juce::NormalisableRange<float> (1.0f, 40.0f, 0.5f), 6.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (pid ("gateMix"), "Gate Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxStutter8"),  "FX Stutter 1/8",  false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxStutter16"), "FX Stutter 1/16", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxStutter32"), "FX Stutter 1/32", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxTapeStop"),  "FX Tape Stop",    false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxHpfRise"),   "FX HPF Rise",     false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (pid ("fxHalfSpeed"), "FX Half Speed",   false));

    return { p.begin(), p.end() };
}

ReeseLabAudioProcessor::ReeseLabAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      dsp (std::make_unique<reeselab::ReeseEngine>())
{
    pEngine      = apvts.getRawParameterValue ("engine");
    pSubOct      = apvts.getRawParameterValue ("subOctave");
    pSubWave     = apvts.getRawParameterValue ("subWave");
    pSubLevel    = apvts.getRawParameterValue ("subLevel");
    pSubDrive    = apvts.getRawParameterValue ("subDrive");
    pXover       = apvts.getRawParameterValue ("xoverHz");

    pReeseLevel  = apvts.getRawParameterValue ("reeseLevel");
    pDetune      = apvts.getRawParameterValue ("detuneCents");
    pWidth       = apvts.getRawParameterValue ("stereoWidth");
    pFmAmt       = apvts.getRawParameterValue ("fmAmount");
    pGlide       = apvts.getRawParameterValue ("glideMs");
    pPitchDive   = apvts.getRawParameterValue ("pitchDive");

    pFilterMode  = apvts.getRawParameterValue ("filterMode");
    pCutoff      = apvts.getRawParameterValue ("cutoffHz");
    pReso        = apvts.getRawParameterValue ("resonance");
    pMorph       = apvts.getRawParameterValue ("morph");
    pEnvToFilt   = apvts.getRawParameterValue ("envToFilter");

    pDistMode    = apvts.getRawParameterValue ("distMode");
    pDrive       = apvts.getRawParameterValue ("drive");
    pChorus      = apvts.getRawParameterValue ("chorusMix");
    pOtt         = apvts.getRawParameterValue ("ottDepth");
    pInflator    = apvts.getRawParameterValue ("inflator");

    pLfo1Rate    = apvts.getRawParameterValue ("lfo1Rate");
    pLfo1Wave    = apvts.getRawParameterValue ("lfo1Wave");
    pLfo1Free    = apvts.getRawParameterValue ("lfo1FreeHz");
    pLfo1Cut     = apvts.getRawParameterValue ("lfo1ToFilter");
    pLfo1Morph   = apvts.getRawParameterValue ("lfo1ToMorph");

    pLfo2Rate    = apvts.getRawParameterValue ("lfo2Rate");
    pLfo2Wave    = apvts.getRawParameterValue ("lfo2Wave");
    pLfo2Free    = apvts.getRawParameterValue ("lfo2FreeHz");
    pLfo2Pitch   = apvts.getRawParameterValue ("lfo2ToPitch");
    pLfo2Gate    = apvts.getRawParameterValue ("lfo2ToGate");
    pLfo2Pan     = apvts.getRawParameterValue ("lfo2ToPan");

    pScMode      = apvts.getRawParameterValue ("sidechainMode");
    pScDepth     = apvts.getRawParameterValue ("sidechainDepth");

    pAttack      = apvts.getRawParameterValue ("attackMs");
    pDecay       = apvts.getRawParameterValue ("decayMs");
    pSustain     = apvts.getRawParameterValue ("sustain");
    pRelease     = apvts.getRawParameterValue ("releaseMs");

    pMasterDb    = apvts.getRawParameterValue ("masterGainDb");
    pLimiterOn   = apvts.getRawParameterValue ("limiterOn");

    pXyX         = apvts.getRawParameterValue ("xyX");
    pXyY         = apvts.getRawParameterValue ("xyY");

    pTimeSig     = apvts.getRawParameterValue ("timeSig");
    pIntBpm      = apvts.getRawParameterValue ("internalBpm");
    pRootMidi    = apvts.getRawParameterValue ("rootMidi");
    pScaleType   = apvts.getRawParameterValue ("scaleType");
    pHoldDrone   = apvts.getRawParameterValue ("holdDrone");

    pArpPattern  = apvts.getRawParameterValue ("arpPattern");
    pArpRate     = apvts.getRawParameterValue ("arpRate");

    pGateEnabled = apvts.getRawParameterValue ("gateEnabled");
    pGateSmooth  = apvts.getRawParameterValue ("gateSmoothMs");
    pGateMix     = apvts.getRawParameterValue ("gateMix");

    pFxStut8     = apvts.getRawParameterValue ("fxStutter8");
    pFxStut16    = apvts.getRawParameterValue ("fxStutter16");
    pFxStut32    = apvts.getRawParameterValue ("fxStutter32");
    pFxTape      = apvts.getRawParameterValue ("fxTapeStop");
    pFxHpf       = apvts.getRawParameterValue ("fxHpfRise");
    pFxHalf      = apvts.getRawParameterValue ("fxHalfSpeed");

    for (auto& s : scopeBuf) s.store (0.0f, std::memory_order_relaxed);
    loadDefaultGatePattern();
}

void ReeseLabAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
    dsp->reset (sampleRate);
    syncParamsToDsp();
    syncGateFromAtomics();
}

void ReeseLabAudioProcessor::releaseResources()
{
    dsp->allNotesOff();
}

bool ReeseLabAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

bool ReeseLabAudioProcessor::getGateStep (int idx) const noexcept
{
    auto i = static_cast<std::size_t> (std::clamp (idx, 0, 15));
    return gateStepsAtomic[i].load (std::memory_order_relaxed) != 0;
}

void ReeseLabAudioProcessor::setGateStep (int idx, bool active) noexcept
{
    auto i = static_cast<std::size_t> (std::clamp (idx, 0, 15));
    gateStepsAtomic[i].store (active ? 1 : 0, std::memory_order_relaxed);
}

void ReeseLabAudioProcessor::loadDefaultGatePattern() noexcept
{
    static constexpr bool def[16] = {
        true, true, false, true,
        true, false, true, true,
        false, true, true, false,
        true, true, false, true
    };
    for (std::size_t i = 0; i < 16; ++i)
        gateStepsAtomic[i].store (def[i] ? 1 : 0, std::memory_order_relaxed);
}

void ReeseLabAudioProcessor::fillGatePattern (bool active) noexcept
{
    for (std::size_t i = 0; i < 16; ++i)
        gateStepsAtomic[i].store (active ? 1 : 0, std::memory_order_relaxed);
}

void ReeseLabAudioProcessor::syncGateFromAtomics() noexcept
{
    for (int i = 0; i < 16; ++i)
        dsp->setGateStep (i, gateStepsAtomic[static_cast<std::size_t> (i)].load (std::memory_order_relaxed) != 0);
}

void ReeseLabAudioProcessor::syncParamsToDsp() noexcept
{
    auto& prm = dsp->params;
    prm.engine         = static_cast<int> (pEngine->load (std::memory_order_relaxed));
    prm.subOctave      = static_cast<int> (pSubOct->load (std::memory_order_relaxed));
    prm.subWave        = static_cast<int> (pSubWave->load (std::memory_order_relaxed));
    prm.subLevel       = pSubLevel->load (std::memory_order_relaxed);
    prm.subDrive       = pSubDrive->load (std::memory_order_relaxed);
    prm.xoverHz        = pXover->load (std::memory_order_relaxed);

    prm.reeseLevel     = pReeseLevel->load (std::memory_order_relaxed);
    prm.detuneCents    = pDetune->load (std::memory_order_relaxed);
    prm.stereoWidth    = pWidth->load (std::memory_order_relaxed);
    prm.fmAmount       = pFmAmt->load (std::memory_order_relaxed);
    prm.glideMs        = pGlide->load (std::memory_order_relaxed);
    prm.pitchDive      = pPitchDive->load (std::memory_order_relaxed);

    prm.filterMode     = static_cast<int> (pFilterMode->load (std::memory_order_relaxed));
    prm.cutoffHz       = pCutoff->load (std::memory_order_relaxed);
    prm.resonance      = pReso->load (std::memory_order_relaxed);
    prm.morph          = pMorph->load (std::memory_order_relaxed);
    prm.envToFilter    = pEnvToFilt->load (std::memory_order_relaxed);

    prm.distMode       = static_cast<int> (pDistMode->load (std::memory_order_relaxed));
    prm.drive          = pDrive->load (std::memory_order_relaxed);
    prm.chorusMix      = pChorus->load (std::memory_order_relaxed);
    prm.ottDepth       = pOtt->load (std::memory_order_relaxed);
    prm.inflator       = pInflator->load (std::memory_order_relaxed);

    prm.lfo1Rate       = static_cast<int> (pLfo1Rate->load (std::memory_order_relaxed));
    prm.lfo1Wave       = static_cast<int> (pLfo1Wave->load (std::memory_order_relaxed));
    prm.lfo1FreeHz     = pLfo1Free->load (std::memory_order_relaxed);
    prm.lfo1ToFilter   = pLfo1Cut->load (std::memory_order_relaxed);
    prm.lfo1ToMorph    = pLfo1Morph->load (std::memory_order_relaxed);

    prm.lfo2Rate       = static_cast<int> (pLfo2Rate->load (std::memory_order_relaxed));
    prm.lfo2Wave       = static_cast<int> (pLfo2Wave->load (std::memory_order_relaxed));
    prm.lfo2FreeHz     = pLfo2Free->load (std::memory_order_relaxed);
    prm.lfo2ToPitch    = pLfo2Pitch->load (std::memory_order_relaxed);
    prm.lfo2ToGate     = pLfo2Gate->load (std::memory_order_relaxed);
    prm.lfo2ToPan      = pLfo2Pan->load (std::memory_order_relaxed);

    prm.sidechainMode  = static_cast<int> (pScMode->load (std::memory_order_relaxed));
    prm.sidechainDepth = pScDepth->load (std::memory_order_relaxed);

    prm.attackMs       = pAttack->load (std::memory_order_relaxed);
    prm.decayMs        = pDecay->load (std::memory_order_relaxed);
    prm.sustain        = pSustain->load (std::memory_order_relaxed);
    prm.releaseMs      = pRelease->load (std::memory_order_relaxed);

    prm.masterGainDb   = pMasterDb->load (std::memory_order_relaxed);
    prm.limiterOn      = pLimiterOn->load (std::memory_order_relaxed) > 0.5f;

    prm.xyX            = pXyX->load (std::memory_order_relaxed);
    prm.xyY            = pXyY->load (std::memory_order_relaxed);
    prm.pitchBendSemis = pitchBendSemis;
    prm.modWheel01     = modWheel01;

    prm.timeSig        = static_cast<int> (pTimeSig->load (std::memory_order_relaxed));
    prm.internalBpm    = pIntBpm->load (std::memory_order_relaxed);
    prm.rootMidi       = 36 + static_cast<int> (pRootMidi->load (std::memory_order_relaxed));
    prm.scaleType      = static_cast<int> (pScaleType->load (std::memory_order_relaxed));
    prm.holdDrone      = pHoldDrone->load (std::memory_order_relaxed) > 0.5f;

    prm.arpPattern     = static_cast<int> (pArpPattern->load (std::memory_order_relaxed));
    prm.arpRate        = static_cast<int> (pArpRate->load (std::memory_order_relaxed));

    prm.gateEnabled    = pGateEnabled->load (std::memory_order_relaxed) > 0.5f;
    prm.gateSmoothMs   = pGateSmooth->load (std::memory_order_relaxed);
    prm.gateMix        = pGateMix->load (std::memory_order_relaxed);

    prm.fxStutter8     = pFxStut8->load (std::memory_order_relaxed) > 0.5f;
    prm.fxStutter16    = pFxStut16->load (std::memory_order_relaxed) > 0.5f;
    prm.fxStutter32    = pFxStut32->load (std::memory_order_relaxed) > 0.5f;
    prm.fxTapeStop     = pFxTape->load (std::memory_order_relaxed) > 0.5f;
    prm.fxHpfRise      = pFxHpf->load (std::memory_order_relaxed) > 0.5f;
    prm.fxHalfSpeed    = pFxHalf->load (std::memory_order_relaxed) > 0.5f;
}

void ReeseLabAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    bool hostPlaying = false;
    double hostBpm = static_cast<double> (pIntBpm->load (std::memory_order_relaxed));
    double hostPpq = 0.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto b = pos->getBpm())
                if (*b > 20.0 && *b < 300.0) hostBpm = *b;
            if (auto ppq = pos->getPpqPosition())
                hostPpq = *ppq;
        }
    }
    liveHostPlaying.store (hostPlaying, std::memory_order_relaxed);
    liveBpm.store (hostBpm, std::memory_order_relaxed);

    syncParamsToDsp();
    syncGateFromAtomics();

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    int cursor = 0;
    double beatsPerSample = hostBpm / (60.0 * std::max (8000.0, currentSampleRate));

    for (const auto metadata : midiMessages)
    {
        int samplePos = std::clamp (metadata.samplePosition, 0, numSamples);
        if (samplePos > cursor)
        {
            dsp->renderBlock (outL + cursor, outR + cursor, samplePos - cursor,
                              hostPlaying, hostBpm, hostPpq + static_cast<double> (cursor) * beatsPerSample);
            cursor = samplePos;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            dsp->noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), false);
        }
        else if (msg.isNoteOff())
        {
            dsp->noteOff (msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            dsp->allNotesOff();
        }
        else if (msg.isPitchWheel())
        {
            float norm = (static_cast<float> (msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            pitchBendSemis = norm * 12.0f;
            dsp->params.pitchBendSemis = pitchBendSemis;
        }
        else if (msg.isControllerOfType (1))
        {
            modWheel01 = static_cast<float> (msg.getControllerValue()) / 127.0f;
            dsp->params.modWheel01 = modWheel01;
        }
    }

    if (cursor < numSamples)
    {
        dsp->renderBlock (outL + cursor, outR + cursor, numSamples - cursor,
                          hostPlaying, hostBpm, hostPpq + static_cast<double> (cursor) * beatsPerSample);
    }

    float blockPeak = 0.0f;
    int wp = scopeWritePos.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.5f * (outL[i] + outR[i]);
        blockPeak = std::max (blockPeak, std::max (std::abs (outL[i]), std::abs (outR[i])));
        scopeBuf[static_cast<std::size_t> (wp)].store (mono, std::memory_order_relaxed);
        wp = (wp + 1) % kScopeSize;
    }
    scopeWritePos.store (wp, std::memory_order_relaxed);
    livePeak.store (blockPeak, std::memory_order_relaxed);
    liveGateStep.store (dsp->getCurrentGateStep(), std::memory_order_relaxed);
    liveLfo1Val.store (dsp->getLfo1Value(), std::memory_order_relaxed);
    liveLfo2Val.store (dsp->getLfo2Value(), std::memory_order_relaxed);
    liveLfo1Phase.store (dsp->getLfo1Phase(), std::memory_order_relaxed);
    liveLfo2Phase.store (dsp->getLfo2Phase(), std::memory_order_relaxed);
}

void ReeseLabAudioProcessor::copyScopeData (float* dest, int numSamples) const noexcept
{
    int wp = scopeWritePos.load (std::memory_order_relaxed);
    int n = std::min (numSamples, kScopeSize);
    int start = (wp - n + kScopeSize) % kScopeSize;
    for (int i = 0; i < n; ++i)
        dest[i] = scopeBuf[static_cast<std::size_t> ((start + i) % kScopeSize)].load (std::memory_order_relaxed);
}

void ReeseLabAudioProcessor::setParamDenorm (const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
    {
        float norm = param->convertTo0to1 (value);
        param->beginChangeGesture();
        param->setValueNotifyingHost (norm);
        param->endChangeGesture();
    }
}

void ReeseLabAudioProcessor::applyEnginePreset (int idx)
{
    idx = std::clamp (idx, 0, 4);
    currentProgram = idx;
    setParamDenorm ("engine", static_cast<float> (idx));
    setParamDenorm ("xyX", 0.5f);
    setParamDenorm ("xyY", 0.5f);

    switch (idx)
    {
        case 0: // Sickness Tearout (EXACT v1)
            setParamDenorm ("subWave", 0); setParamDenorm ("subOctave", -1); setParamDenorm ("subLevel", 0.90f);
            setParamDenorm ("reeseLevel", 0.92f); setParamDenorm ("detuneCents", 30.0f); setParamDenorm ("stereoWidth", 0.95f);
            setParamDenorm ("fmAmount", 0.22f); setParamDenorm ("glideMs", 65.0f); setParamDenorm ("pitchDive", 0.0f);
            setParamDenorm ("filterMode", 0); setParamDenorm ("cutoffHz", 1900.0f); setParamDenorm ("resonance", 0.42f);
            setParamDenorm ("morph", 0.45f); setParamDenorm ("envToFilter", 0.50f);
            setParamDenorm ("distMode", 1); setParamDenorm ("drive", 0.55f); setParamDenorm ("chorusMix", 0.22f);
            setParamDenorm ("ottDepth", 0.45f); setParamDenorm ("inflator", 0.45f);
            setParamDenorm ("lfo1Rate", 5); setParamDenorm ("lfo1ToFilter", 0.22f);
            setParamDenorm ("sidechainMode", 2); setParamDenorm ("sidechainDepth", 0.58f);
            break;
        case 1: // Neuro Dual Notch (EXACT v1)
            setParamDenorm ("subWave", 0); setParamDenorm ("subOctave", -1); setParamDenorm ("subLevel", 0.85f);
            setParamDenorm ("reeseLevel", 0.95f); setParamDenorm ("detuneCents", 38.0f); setParamDenorm ("stereoWidth", 1.10f);
            setParamDenorm ("fmAmount", 0.14f); setParamDenorm ("glideMs", 85.0f); setParamDenorm ("pitchDive", 0.0f);
            setParamDenorm ("filterMode", 2); setParamDenorm ("cutoffHz", 1150.0f); setParamDenorm ("resonance", 0.62f);
            setParamDenorm ("morph", 0.60f); setParamDenorm ("envToFilter", 0.35f);
            setParamDenorm ("distMode", 1); setParamDenorm ("drive", 0.48f); setParamDenorm ("chorusMix", 0.38f);
            setParamDenorm ("ottDepth", 0.52f); setParamDenorm ("inflator", 0.38f);
            setParamDenorm ("lfo1Rate", 4); setParamDenorm ("lfo1ToFilter", 0.58f);
            setParamDenorm ("sidechainMode", 2); setParamDenorm ("sidechainDepth", 0.45f);
            break;
        case 2: // Classic Hoover (EXACT v1)
            setParamDenorm ("subWave", 2); setParamDenorm ("subOctave", -1); setParamDenorm ("subLevel", 0.78f);
            setParamDenorm ("reeseLevel", 0.95f); setParamDenorm ("detuneCents", 52.0f); setParamDenorm ("stereoWidth", 1.25f);
            setParamDenorm ("fmAmount", 0.05f); setParamDenorm ("glideMs", 150.0f); setParamDenorm ("pitchDive", 7.0f);
            setParamDenorm ("filterMode", 0); setParamDenorm ("cutoffHz", 3400.0f); setParamDenorm ("resonance", 0.25f);
            setParamDenorm ("morph", 0.35f); setParamDenorm ("envToFilter", 0.35f);
            setParamDenorm ("distMode", 2); setParamDenorm ("drive", 0.40f); setParamDenorm ("chorusMix", 0.58f);
            setParamDenorm ("ottDepth", 0.30f); setParamDenorm ("inflator", 0.35f);
            setParamDenorm ("lfo1Rate", 3); setParamDenorm ("lfo1ToFilter", 0.18f);
            setParamDenorm ("sidechainMode", 2); setParamDenorm ("sidechainDepth", 0.50f);
            break;
        case 3: // Dark Wobble (EXACT v1)
            setParamDenorm ("subWave", 0); setParamDenorm ("subOctave", -1); setParamDenorm ("subLevel", 1.00f);
            setParamDenorm ("reeseLevel", 0.85f); setParamDenorm ("detuneCents", 22.0f); setParamDenorm ("stereoWidth", 0.75f);
            setParamDenorm ("fmAmount", 0.18f); setParamDenorm ("glideMs", 45.0f); setParamDenorm ("pitchDive", 0.0f);
            setParamDenorm ("filterMode", 0); setParamDenorm ("cutoffHz", 520.0f); setParamDenorm ("resonance", 0.68f);
            setParamDenorm ("morph", 0.30f); setParamDenorm ("envToFilter", 0.25f);
            setParamDenorm ("distMode", 0); setParamDenorm ("drive", 0.42f); setParamDenorm ("chorusMix", 0.18f);
            setParamDenorm ("ottDepth", 0.38f); setParamDenorm ("inflator", 0.48f);
            setParamDenorm ("lfo1Rate", 5); setParamDenorm ("lfo1ToFilter", 0.78f);
            setParamDenorm ("sidechainMode", 2); setParamDenorm ("sidechainDepth", 0.45f);
            break;
        case 4: // Dirty Analog FM (EXACT v1)
            setParamDenorm ("subWave", 1); setParamDenorm ("subOctave", -1); setParamDenorm ("subLevel", 0.86f);
            setParamDenorm ("reeseLevel", 0.90f); setParamDenorm ("detuneCents", 24.0f); setParamDenorm ("stereoWidth", 0.85f);
            setParamDenorm ("fmAmount", 0.62f); setParamDenorm ("glideMs", 55.0f); setParamDenorm ("pitchDive", -5.0f);
            setParamDenorm ("filterMode", 3); setParamDenorm ("cutoffHz", 1450.0f); setParamDenorm ("resonance", 0.50f);
            setParamDenorm ("morph", 0.52f); setParamDenorm ("envToFilter", 0.48f);
            setParamDenorm ("distMode", 2); setParamDenorm ("drive", 0.60f); setParamDenorm ("chorusMix", 0.26f);
            setParamDenorm ("ottDepth", 0.48f); setParamDenorm ("inflator", 0.42f);
            setParamDenorm ("lfo1Rate", 7); setParamDenorm ("lfo1ToFilter", 0.32f);
            setParamDenorm ("sidechainMode", 2); setParamDenorm ("sidechainDepth", 0.52f);
            break;
    }
}

void ReeseLabAudioProcessor::setCurrentProgram (int index)
{
    applyEnginePreset (index);
}

const juce::String ReeseLabAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < kEngineNames.size())
        return kEngineNames[index];
    return "ReeseLab";
}

void ReeseLabAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    if (xml != nullptr)
    {
        auto* gateEl = xml->createNewChildElement ("GateSteps");
        for (int i = 0; i < 16; ++i)
            gateEl->setAttribute ("s" + juce::String (i), getGateStep (i) ? 1 : 0);
        copyXmlToBinary (*xml, destData);
    }
}

void ReeseLabAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml != nullptr)
    {
        if (auto* gateEl = xml->getChildByName ("GateSteps"))
        {
            for (int i = 0; i < 16; ++i)
                setGateStep (i, gateEl->getIntAttribute ("s" + juce::String (i), 1) != 0);
            xml->removeChildElement (gateEl, true);
        }
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessorEditor* ReeseLabAudioProcessor::createEditor()
{
    return new ReeseLabAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ReeseLabAudioProcessor();
}
