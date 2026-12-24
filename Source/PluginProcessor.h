#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include "ReeseDSP.h"

class ReeseLabAudioProcessor : public juce::AudioProcessor
{
public:
    ReeseLabAudioProcessor();
    ~ReeseLabAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void applyEnginePreset (int engineIndex);

    // Wait-free Stutter / Gate matrix accessors
    bool getGateStep (int idx) const noexcept;
    void setGateStep (int idx, bool active) noexcept;
    void loadDefaultGatePattern() noexcept;
    void fillGatePattern (bool active) noexcept;

    // Live telemetry for Editor
    static constexpr int kScopeSize = 512;
    void copyScopeData (float* dest, int numSamples) const noexcept;
    int getCurrentGateStep() const noexcept { return liveGateStep.load (std::memory_order_relaxed); }
    float getPeakLevel() const noexcept { return livePeak.load (std::memory_order_relaxed); }
    float getLfo1Val() const noexcept { return liveLfo1Val.load (std::memory_order_relaxed); }
    float getLfo2Val() const noexcept { return liveLfo2Val.load (std::memory_order_relaxed); }
    float getLfo1Phase() const noexcept { return liveLfo1Phase.load (std::memory_order_relaxed); }
    float getLfo2Phase() const noexcept { return liveLfo2Phase.load (std::memory_order_relaxed); }
    double getDisplayBpm() const noexcept { return liveBpm.load (std::memory_order_relaxed); }
    bool isHostPlaying() const noexcept { return liveHostPlaying.load (std::memory_order_relaxed); }

private:
    void syncParamsToDsp() noexcept;
    void syncGateFromAtomics() noexcept;
    void setParamDenorm (const juce::String& id, float value);

    std::unique_ptr<reeselab::ReeseEngine> dsp;
    int currentProgram = 0;
    double currentSampleRate = 44100.0;
    float pitchBendSemis = 0.0f;
    float modWheel01 = 0.0f;

    // Cached atomic pointers to APVTS params (lock-free audio thread reads)
    std::atomic<float>* pEngine = nullptr;
    std::atomic<float>* pSubOct = nullptr;
    std::atomic<float>* pSubWave = nullptr;
    std::atomic<float>* pSubLevel = nullptr;
    std::atomic<float>* pSubDrive = nullptr;
    std::atomic<float>* pXover = nullptr;

    std::atomic<float>* pReeseLevel = nullptr;
    std::atomic<float>* pDetune = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pFmAmt = nullptr;
    std::atomic<float>* pGlide = nullptr;
    std::atomic<float>* pPitchDive = nullptr;

    std::atomic<float>* pFilterMode = nullptr;
    std::atomic<float>* pCutoff = nullptr;
    std::atomic<float>* pReso = nullptr;
    std::atomic<float>* pMorph = nullptr;
    std::atomic<float>* pEnvToFilt = nullptr;

    std::atomic<float>* pDistMode = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pChorus = nullptr;
    std::atomic<float>* pOtt = nullptr;
    std::atomic<float>* pInflator = nullptr;

    std::atomic<float>* pLfo1Rate = nullptr;
    std::atomic<float>* pLfo1Wave = nullptr;
    std::atomic<float>* pLfo1Free = nullptr;
    std::atomic<float>* pLfo1Cut = nullptr;
    std::atomic<float>* pLfo1Morph = nullptr;

    std::atomic<float>* pLfo2Rate = nullptr;
    std::atomic<float>* pLfo2Wave = nullptr;
    std::atomic<float>* pLfo2Free = nullptr;
    std::atomic<float>* pLfo2Pitch = nullptr;
    std::atomic<float>* pLfo2Gate = nullptr;
    std::atomic<float>* pLfo2Pan = nullptr;

    std::atomic<float>* pScMode = nullptr;
    std::atomic<float>* pScDepth = nullptr;

    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pDecay = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pRelease = nullptr;

    std::atomic<float>* pMasterDb = nullptr;
    std::atomic<float>* pLimiterOn = nullptr;

    std::atomic<float>* pXyX = nullptr;
    std::atomic<float>* pXyY = nullptr;

    std::atomic<float>* pTimeSig = nullptr;
    std::atomic<float>* pIntBpm = nullptr;
    std::atomic<float>* pRootMidi = nullptr;
    std::atomic<float>* pScaleType = nullptr;
    std::atomic<float>* pHoldDrone = nullptr;

    std::atomic<float>* pArpPattern = nullptr;
    std::atomic<float>* pArpRate = nullptr;

    std::atomic<float>* pGateEnabled = nullptr;
    std::atomic<float>* pGateSmooth = nullptr;
    std::atomic<float>* pGateMix = nullptr;

    std::atomic<float>* pFxStut8 = nullptr;
    std::atomic<float>* pFxStut16 = nullptr;
    std::atomic<float>* pFxStut32 = nullptr;
    std::atomic<float>* pFxTape = nullptr;
    std::atomic<float>* pFxHpf = nullptr;
    std::atomic<float>* pFxHalf = nullptr;

    std::array<std::atomic<int>, 16> gateStepsAtomic {};

    std::array<std::atomic<float>, kScopeSize> scopeBuf {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<int> liveGateStep { -1 };
    std::atomic<float> livePeak { 0.0f };
    std::atomic<float> liveLfo1Val { 0.0f };
    std::atomic<float> liveLfo2Val { 0.0f };
    std::atomic<float> liveLfo1Phase { 0.0f };
    std::atomic<float> liveLfo2Phase { 0.0f };
    std::atomic<double> liveBpm { 134.0 };
    std::atomic<bool> liveHostPlaying { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReeseLabAudioProcessor)
};
