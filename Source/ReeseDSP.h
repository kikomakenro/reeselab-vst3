#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace reeselab {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float clampf(float x, float lo, float hi) noexcept {
    return x < lo ? lo : (x > hi ? hi : x);
}

inline double clampd(double x, double lo, double hi) noexcept {
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float midiToHz(float midiNote) noexcept {
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

inline float dbToGain(float db) noexcept {
    return std::pow(10.0f, db / 20.0f);
}

inline float safeTanh(float x) noexcept {
    if (!std::isfinite(x)) return 0.0f;
    return std::tanh(clampf(x, -12.0f, 12.0f));
}

inline float polyBlep(double t, double dt) noexcept {
    if (dt <= 0.0) return 0.0f;
    if (t < dt) {
        double x = t / dt;
        return static_cast<float>(x + x - x * x - 1.0);
    } else if (t > 1.0 - dt) {
        double x = (t - 1.0) / dt;
        return static_cast<float>(x * x + x + x + 1.0);
    }
    return 0.0f;
}

inline float sanitize(float x) noexcept {
    if (!std::isfinite(x) || std::abs(x) < 1.0e-18f) return 0.0f;
    return x;
}

// Fast deterministic PRNG (for LFO S&H only - no heap allocations, real-time safe)
struct Rng {
    uint32_t state = 0x5A17C931u;
    void seed(uint32_t s) noexcept { state = s ? s : 0x5A17C931u; }
    uint32_t nextU32() noexcept {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
    float nextFloat01() noexcept {
        return static_cast<float>(nextU32() & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    }
    float nextFloatBipolar() noexcept {
        return nextFloat01() * 2.0f - 1.0f;
    }
};

// Cytomic State-Variable Filter (clean, stable under fast modulation)
struct SVF {
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;
    float g = 0.0f;
    float k = 1.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;

    void reset() noexcept { ic1eq = ic2eq = 0.0f; }

    void setCoefficients(float cutoffHz, float q, double sampleRate) noexcept {
        float sr = static_cast<float>(std::max(8000.0, sampleRate));
        float fc = clampf(cutoffHz, 20.0f, sr * 0.45f);
        float qClamped = clampf(q, 0.5f, 18.0f);
        g = std::tan(static_cast<float>(kPi) * fc / sr);
        k = 1.0f / qClamped;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    struct Outputs { float lp, bp, hp, notch; };

    Outputs process(float v0) noexcept {
        float v3 = v0 - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = sanitize(2.0f * v1 - ic1eq);
        ic2eq = sanitize(2.0f * v2 - ic2eq);
        float lp = v2;
        float bp = v1;
        float hp = v0 - k * v1 - v2;
        float notch = v0 - k * v1;
        return { lp, bp, hp, notch };
    }
};

// One-pole parameter smoother
struct Smoother {
    float current = 0.0f;
    float alpha = 0.05f;
    void setTimeMs(float ms, double sampleRate) noexcept {
        double samples = std::max(1.0, sampleRate * (static_cast<double>(ms) * 0.001));
        alpha = static_cast<float>(1.0 - std::exp(-1.0 / samples));
    }
    void snap(float target) noexcept { current = target; }
    float next(float target) noexcept {
        current += (target - current) * alpha;
        return sanitize(current);
    }
};

enum class EngineType : int {
    SicknessTearout = 0,
    NeuroDualNotch  = 1,
    ClassicHoover   = 2,
    DarkWobble      = 3,
    DirtyAnalogFM   = 4
};

enum class FilterMode : int {
    LP24      = 0,
    BP12      = 1,
    DualNotch = 2,
    Formant   = 3
};

enum class DistMode : int {
    SoftClip    = 0,
    TearoutFold = 1,
    TubeWarmth  = 2,
    Bitcrush    = 3
};

enum class LfoRate : int {
    Bars4     = 0,
    Bars2     = 1,
    Bar1      = 2,
    Half      = 3,
    Quarter   = 4,
    Eighth    = 5,
    EighthT   = 6,
    Sixteenth = 7,
    Thirty2   = 8,
    FreeHz    = 9
};

enum class LfoWave : int {
    Sine   = 0,
    Tri    = 1,
    SawDn  = 2,
    Square = 3,
    SH     = 4
};

enum class SidechainMode : int {
    Off        = 0,
    FourFour   = 1,
    Break2Step = 2
};

enum class TimeSig : int {
    Sig4_4 = 0, // 4 beats per bar, 16 steps (16th notes)
    Sig3_4 = 1, // 3 beats per bar, 12 steps
    Sig6_8 = 2  // 3 beats per bar (compound feel), 12 steps
};

enum class ArpPattern : int {
    Off       = 0,
    Up        = 1,
    Down      = 2,
    UpDown    = 3,
    OctJump   = 4,
    BreakSync = 5
};

enum class ArpRate : int {
    Eighth    = 0,
    EighthT   = 1,
    Sixteenth = 2,
    Thirty2   = 3
};

enum class ScaleType : int {
    Minor       = 0,
    Phrygian    = 1,
    Dorian      = 2,
    HarmonicMin = 3,
    Pentatonic  = 4
};

struct SynthParams {
    // --- ORIGINAL V1 CORE REESE ENGINE (PRESERVED UNTOUCHED) ---
    int engine = 0;            // 0..4
    int subOctave = -1;        // -2..0
    int subWave = 0;           // 0=Sine, 1=Tri, 2=WarmSat
    float subLevel = 0.88f;    // 0..1.5
    float subDrive = 0.16f;    // 0..1
    float xoverHz = 125.0f;    // 70..200

    float reeseLevel = 0.88f;  // 0..1.5
    float detuneCents = 28.0f; // 0..75
    float stereoWidth = 0.90f; // 0..1.4
    float fmAmount = 0.18f;    // 0..1
    float glideMs = 65.0f;     // 0..350
    float pitchDive = 0.0f;    // -24..+24 semitones

    int filterMode = 0;        // 0..3
    float cutoffHz = 1600.0f;  // 60..14000
    float resonance = 0.35f;   // 0..1
    float morph = 0.45f;       // 0..1 (notch spread / vowel A-E-I-O-U)
    float envToFilter = 0.42f; // -1..1

    int distMode = 1;          // 0..3 (default Fold for classic Sickness grit)
    float drive = 0.46f;       // 0..1
    float chorusMix = 0.25f;   // 0..1
    float ottDepth = 0.36f;    // 0..1
    float inflator = 0.36f;    // 0..1

    // --- LFO 1 (Main Filter / Morph Wobble) ---
    int lfo1Rate = 5;          // LfoRate (default 1/8)
    int lfo1Wave = 0;          // LfoWave
    float lfo1FreeHz = 2.5f;   // 0.1..20 Hz
    float lfo1ToFilter = 0.28f;// 0..1
    float lfo1ToMorph = 0.15f; // 0..1

    // --- LFO 2 (Pitch / Gate / Stereo Pan Motion) ---
    int lfo2Rate = 2;          // LfoRate (default 1 Bar)
    int lfo2Wave = 1;          // Tri
    float lfo2FreeHz = 1.0f;   // 0.1..20 Hz
    float lfo2ToPitch = 0.0f;  // 0..1
    float lfo2ToGate = 0.0f;   // 0..1
    float lfo2ToPan = 0.0f;    // 0..1

    // --- SIDECHAIN & ADSR & MASTER ---
    int sidechainMode = 2;     // 0=Off, 1=4/4, 2=Break 2-Step
    float sidechainDepth = 0.55f; // 0..1

    float attackMs = 4.0f;     // 1..250
    float decayMs = 240.0f;    // 20..2000
    float sustain = 0.80f;     // 0..1
    float releaseMs = 140.0f;  // 15..2000

    float masterGainDb = -3.0f;// -24..+6
    bool limiterOn = true;

    // --- XY PAD & REAL-TIME MIDI ---
    float xyX = 0.5f;          // 0..1 -> offsets cutoff & morph
    float xyY = 0.5f;          // 0..1 -> offsets drive, FM bite, detune
    float pitchBendSemis = 0.0f;
    float modWheel01 = 0.0f;

    // --- COMPAS / ARPEGGIATOR / STUTTER-GATE / PERFORMANCE FX ---
    int timeSig = 0;           // TimeSig: 0=4/4, 1=3/4, 2=6/8
    float internalBpm = 134.0f;// Used when host is stopped or previewing
    int rootMidi = 41;         // F2 (used for Hold Note & Arp base when no MIDI held)
    int scaleType = 0;         // ScaleType
    bool holdDrone = false;    // Hands-free drone to jam with XY/Pads/Arp/Gate

    int arpPattern = 0;        // ArpPattern
    int arpRate = 2;           // ArpRate (default 1/16)

    bool gateEnabled = false;
    float gateSmoothMs = 6.0f; // 1..40 ms anti-click smoothing
    float gateMix = 1.0f;      // 0..1

    // Momentary Performance Pads (automatable in FL Studio)
    bool fxStutter8 = false;
    bool fxStutter16 = false;
    bool fxStutter32 = false;
    bool fxTapeStop = false;
    bool fxHpfRise = false;
    bool fxHalfSpeed = false;
};

class ReeseEngine {
public:
    static constexpr int kMaxVoices = 7;
    static constexpr int kMaxChorusSamples = 4096;
    static constexpr int kFxBufferSamples = 192000; // 2.0 sec stereo @ 96 kHz, >4 sec @ 44.1 kHz
    static constexpr int kMaxGateSteps = 16;

    ReeseEngine() {
        loadDefaultGatePattern();
        reset(44100.0);
    }

    void loadDefaultGatePattern() noexcept {
        // Classic punchy breakbeat stutter-gate groove
        const bool def[16] = {
            true, true, false, true,
            true, false, true, true,
            false, true, true, false,
            true, true, false, true
        };
        for (std::size_t i = 0; i < kMaxGateSteps; ++i)
            gateSteps[i] = def[i];
    }

    void setGateStep(int idx, bool active) noexcept {
        if (idx >= 0 && idx < kMaxGateSteps)
            gateSteps[static_cast<std::size_t>(idx)] = active;
    }

    bool getGateStep(int idx) const noexcept {
        if (idx >= 0 && idx < kMaxGateSteps)
            return gateSteps[static_cast<std::size_t>(idx)];
        return false;
    }

    static int stepsPerBar(int timeSig) noexcept {
        switch (static_cast<TimeSig>(std::clamp(timeSig, 0, 2))) {
            case TimeSig::Sig3_4: return 12;
            case TimeSig::Sig6_8: return 12;
            case TimeSig::Sig4_4:
            default:              return 16;
        }
    }

    static double beatsPerBar(int timeSig) noexcept {
        switch (static_cast<TimeSig>(std::clamp(timeSig, 0, 2))) {
            case TimeSig::Sig3_4: return 3.0;
            case TimeSig::Sig6_8: return 3.0; // 6 eighth-notes = 3 quarter beats
            case TimeSig::Sig4_4:
            default:              return 4.0;
        }
    }

    static int degreeToSemitones(int degree, ScaleType scale) noexcept {
        static constexpr int minor[7]       = { 0, 2, 3, 5, 7, 8, 10 };
        static constexpr int phrygian[7]    = { 0, 1, 3, 5, 7, 8, 10 };
        static constexpr int dorian[7]      = { 0, 2, 3, 5, 7, 9, 10 };
        static constexpr int harmonicMin[7] = { 0, 2, 3, 5, 7, 8, 11 };
        static constexpr int pent[5]        = { 0, 3, 5, 7, 10 };

        const int* table = minor;
        int len = 7;
        switch (scale) {
            case ScaleType::Phrygian:    table = phrygian; len = 7; break;
            case ScaleType::Dorian:      table = dorian; len = 7; break;
            case ScaleType::HarmonicMin: table = harmonicMin; len = 7; break;
            case ScaleType::Pentatonic:  table = pent; len = 5; break;
            case ScaleType::Minor:
            default:                     table = minor; len = 7; break;
        }
        int oct = 0;
        int idx = degree;
        while (idx < 0) { idx += len; oct -= 1; }
        while (idx >= len) { idx -= len; oct += 1; }
        return oct * 12 + table[static_cast<std::size_t>(idx)];
    }

    void reset(double newSampleRate) noexcept {
        sampleRate = std::max(8000.0, newSampleRate);
        subPhase = 0.0;
        fmModPhase = 0.0;
        lfo1Phase = 0.0;
        lfo2Phase = 0.0;
        lfo1Sh = 0.0f;
        lfo2Sh = 0.0f;
        envValue = 0.0f;
        envStage = EnvStage::Idle;
        pitchEnvValue = 0.0f;
        activeNoteCount = 0;
        heldNotes.fill(-1);
        droneWasActive = false;
        currentMidi = 41.0f;
        targetMidi = 41.0f;
        lastVelocity = 0.90f;
        bcCounter = 0;
        bcHoldL = bcHoldR = 0.0f;
        chorusWrite = 0;
        chorusBufL.fill(0.0f);
        chorusBufR.fill(0.0f);
        chorusPhase = 0.0;

        // Transport / Arp / Gate / FX state
        freeBeats = 0.0;
        lastArpStep = -1;
        arpCurrentOffset = 0;
        gateStepDisplay = -1;
        gateSm.setTimeMs(6.0f, sampleRate);
        gateSm.snap(1.0f);

        fxBufL.fill(0.0f);
        fxBufR.fill(0.0f);
        fxWritePos = 0;
        stutterActive = false;
        stutterStartPos = 0;
        stutterReadOffset = 0.0;
        stutterLenSamples = 1;
        tapeActive = false;
        tapeSpeed = 1.0f;
        tapeReadPos = 0.0;
        halfActive = false;
        halfStartPos = 0;
        halfReadOffset = 0.0;
        hpfRiseEnv = 0.0f;
        perfHpfL1.reset(); perfHpfL2.reset();
        perfHpfR1.reset(); perfHpfR2.reset();

        const double initPhases[kMaxVoices] = { 0.0, 0.142, 0.285, 0.428, 0.571, 0.714, 0.857 };
        for (std::size_t i = 0; i < kMaxVoices; ++i) {
            voicePhase[i] = initPhases[i];
            driftPhase[i] = initPhases[i] * 0.73;
        }

        // Core Filters
        subLp1.reset(); subLp2.reset();
        reeseHpL.reset(); reeseHpR.reset();
        mainLpL1.reset(); mainLpL2.reset();
        mainLpR1.reset(); mainLpR2.reset();
        notchL1.reset(); notchL2.reset();
        notchR1.reset(); notchR2.reset();
        for (std::size_t b = 0; b < 3; ++b) {
            formantL[b].reset();
            formantR[b].reset();
        }
        ottLowL.reset(); ottLowR.reset();
        ottHighL.reset(); ottHighR.reset();
        monoMakeLp.reset();
        dcPrevXL = dcPrevYL = dcPrevXR = dcPrevYR = 0.0f;

        // Smoothers
        smCutoff.setTimeMs(12.0f, sampleRate); smCutoff.snap(1600.0f);
        smDrive.setTimeMs(10.0f, sampleRate);  smDrive.snap(0.46f);
        smSubLvl.setTimeMs(8.0f, sampleRate);  smSubLvl.snap(0.88f);
        smReeseLvl.setTimeMs(8.0f, sampleRate); smReeseLvl.snap(0.88f);
        smDetune.setTimeMs(15.0f, sampleRate); smDetune.snap(28.0f);
        smMorph.setTimeMs(12.0f, sampleRate);  smMorph.snap(0.45f);
        smWidth.setTimeMs(12.0f, sampleRate);  smWidth.snap(0.90f);
        smMaster.setTimeMs(10.0f, sampleRate); smMaster.snap(dbToGain(-3.0f));
        smSidechain.setTimeMs(6.0f, sampleRate); smSidechain.snap(1.0f);
    }

    // MIDI Event handlers (Mono + Legato + Slide stack - EXACT v1 feel)
    void noteOn(int midiNote, float velocity, bool forceSlide = false) noexcept {
        midiNote = std::clamp(midiNote, 12, 108);
        bool hadNote = (activeNoteCount > 0);
        removeHeldNote(midiNote);
        if (activeNoteCount < static_cast<int>(heldNotes.size())) {
            heldNotes[static_cast<std::size_t>(activeNoteCount++)] = midiNote;
        } else {
            for (std::size_t i = 1; i < heldNotes.size(); ++i)
                heldNotes[i - 1] = heldNotes[i];
            heldNotes.back() = midiNote;
        }

        targetMidi = static_cast<float>(midiNote);
        lastVelocity = clampf(velocity, 0.05f, 1.0f);

        if (!hadNote && !forceSlide) {
            currentMidi = targetMidi;
            subPhase = 0.0; // Phase-lock mono sub for tight punch
            fmModPhase = 0.0;
            envStage = EnvStage::Attack;
            pitchEnvValue = 1.0f;
            if (params.lfo1Rate != static_cast<int>(LfoRate::FreeHz))
                lfo1Phase = 0.0;
            if (params.lfo2Rate != static_cast<int>(LfoRate::FreeHz))
                lfo2Phase = 0.0;
        } else if (forceSlide) {
            if (envStage == EnvStage::Idle || envStage == EnvStage::Release)
                envStage = EnvStage::Attack;
        } else {
            envStage = (envValue < 0.1f) ? EnvStage::Attack : EnvStage::Sustain;
        }
    }

    void noteOff(int midiNote) noexcept {
        removeHeldNote(midiNote);
        if (activeNoteCount > 0) {
            targetMidi = static_cast<float>(heldNotes[static_cast<std::size_t>(activeNoteCount - 1)]);
        } else {
            envStage = EnvStage::Release;
        }
    }

    void allNotesOff() noexcept {
        activeNoteCount = 0;
        heldNotes.fill(-1);
        droneWasActive = false;
        envStage = EnvStage::Release;
    }

    void renderBlock(float* outL, float* outR, int numSamples,
                     bool hostPlaying, double hostBpm, double hostPpqPos) noexcept {
        if (!outL || !outR || numSamples <= 0) return;

        double bpm = (hostBpm > 20.0 && hostBpm < 300.0)
            ? hostBpm
            : static_cast<double>(clampf(params.internalBpm, 60.0f, 220.0f));
        double beatsPerSample = bpm / (60.0 * sampleRate);
        double barBeats = beatsPerBar(params.timeSig);
        int numGateSteps = stepsPerBar(params.timeSig);

        // Dual LFO increments synced to BPM & compás
        double lfo1Inc = computeLfoHz(params.lfo1Rate, params.lfo1FreeHz, bpm, barBeats) / sampleRate;
        double lfo2Inc = computeLfoHz(params.lfo2Rate, params.lfo2FreeHz, bpm, barBeats) / sampleRate;

        // Envelope rates (exact v1 math)
        float attStep = 1.0f / static_cast<float>(std::max(1.0, sampleRate * static_cast<double>(clampf(params.attackMs, 1.0f, 500.0f)) * 0.001));
        float decCoeff = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * static_cast<double>(clampf(params.decayMs, 10.0f, 3000.0f)) * 0.001)));
        float relCoeff = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * static_cast<double>(clampf(params.releaseMs, 10.0f, 3000.0f)) * 0.001)));
        float glideCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * static_cast<double>(std::max(0.5f, params.glideMs)) * 0.001)));
        float pitchEnvCoeff = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * 0.075)));

        // Gate smoothing
        gateSm.setTimeMs(clampf(params.gateSmoothMs, 1.0f, 40.0f), sampleRate);

        // Engine-specific character offsets (EXACT v1 recipes!)
        float engDetuneMul = 1.0f;
        float engFmBoost = 0.0f;
        float engDriveBoost = 0.0f;
        float engChorusBoost = 0.0f;
        int   engActiveVoices = 5;
        bool  engSquareBlend = false;

        switch (static_cast<EngineType>(std::clamp(params.engine, 0, 4))) {
            case EngineType::SicknessTearout:
                engDetuneMul = 1.05f; engDriveBoost = 0.20f; engFmBoost = 0.12f; engActiveVoices = 5; engSquareBlend = true;
                break;
            case EngineType::NeuroDualNotch:
                engDetuneMul = 1.25f; engDriveBoost = 0.10f; engChorusBoost = 0.15f; engActiveVoices = 7;
                break;
            case EngineType::ClassicHoover:
                engDetuneMul = 1.55f; engChorusBoost = 0.30f; engActiveVoices = 7;
                break;
            case EngineType::DarkWobble:
                engDetuneMul = 0.72f; engDriveBoost = 0.05f; engActiveVoices = 5; engSquareBlend = true;
                break;
            case EngineType::DirtyAnalogFM:
                engDetuneMul = 0.85f; engFmBoost = 0.48f; engDriveBoost = 0.22f; engActiveVoices = 5;
                break;
        }

        // XY Pad macro offsets + Mod Wheel nudge
        float effX = clampf(params.xyX + params.modWheel01 * 0.35f, 0.0f, 1.0f);
        float xyCutMul = std::pow(2.0f, (effX - 0.5f) * 3.8f);
        float xyMorphOffset = (effX - 0.5f) * 0.75f;
        float xyGritOffset = (params.xyY - 0.5f) * 0.65f;
        float xyDetuneMul = 1.0f + (params.xyY - 0.5f) * 0.55f;

        float xover = clampf(params.xoverHz, 65.0f, 220.0f);
        subLp1.setCoefficients(xover, 0.707f, sampleRate);
        subLp2.setCoefficients(xover, 0.707f, sampleRate);
        reeseHpL.setCoefficients(xover * 0.96f, 0.707f, sampleRate);
        reeseHpR.setCoefficients(xover * 0.96f, 0.707f, sampleRate);
        monoMakeLp.setCoefficients(xover, 0.707f, sampleRate);

        ottLowL.setCoefficients(190.0f, 0.707f, sampleRate);
        ottLowR.setCoefficients(190.0f, 0.707f, sampleRate);
        ottHighL.setCoefficients(2600.0f, 0.707f, sampleRate);
        ottHighR.setCoefficients(2600.0f, 0.707f, sampleRate);

        float masterTarget = dbToGain(clampf(params.masterGainDb, -36.0f, 12.0f));
        float targetChorusMix = clampf(params.chorusMix + engChorusBoost, 0.0f, 1.0f);
        float targetFm = clampf(params.fmAmount + engFmBoost + std::max(0.0f, xyGritOffset * 0.6f), 0.0f, 1.2f);
        float targetRes = clampf(params.resonance, 0.0f, 0.98f);
        float qVal = 0.72f + targetRes * 9.5f;

        // Handle Hands-Free Hold Drone toggle cleanly
        if (params.holdDrone && !droneWasActive) {
            droneWasActive = true;
            if (activeNoteCount == 0)
                noteOn(params.rootMidi, 0.92f, false);
        } else if (!params.holdDrone && droneWasActive) {
            droneWasActive = false;
            noteOff(params.rootMidi);
        }

        // Performance Pad states (Stutter priority: 1/32 -> 1/16 -> 1/8)
        double stutterBeats = 0.0;
        if (params.fxStutter32)      stutterBeats = 0.125;
        else if (params.fxStutter16) stutterBeats = 0.25;
        else if (params.fxStutter8)  stutterBeats = 0.50;

        bool wantStutter = (stutterBeats > 0.0);
        if (wantStutter) {
            int newLen = std::clamp(static_cast<int>(std::round((60.0 / bpm) * stutterBeats * sampleRate)),
                                    64, kFxBufferSamples / 4);
            if (!stutterActive || std::abs(newLen - stutterLenSamples) > 8) {
                stutterLenSamples = newLen;
                stutterStartPos = (fxWritePos - stutterLenSamples + kFxBufferSamples) % kFxBufferSamples;
                stutterReadOffset = 0.0;
                stutterActive = true;
            }
        } else {
            stutterActive = false;
        }

        if (params.fxTapeStop && !tapeActive) {
            tapeActive = true;
            tapeSpeed = 1.0f;
            tapeReadPos = static_cast<double>((fxWritePos - 1 + kFxBufferSamples) % kFxBufferSamples);
        } else if (!params.fxTapeStop && tapeActive) {
            tapeActive = false;
            tapeSpeed = 1.0f;
        }

        if (params.fxHalfSpeed && !halfActive) {
            halfActive = true;
            halfStartPos = (fxWritePos - 1 + kFxBufferSamples) % kFxBufferSamples;
            halfReadOffset = 0.0;
        } else if (!params.fxHalfSpeed && halfActive) {
            halfActive = false;
        }

        double tapeSlowRate = 1.0 / std::max(1.0, sampleRate * 0.42); // ~420 ms classic vinyl brake
        double hpfRiseRate  = 1.0 / std::max(1.0, sampleRate * 0.65);

        for (int n = 0; n < numSamples; ++n) {
            double beatPos = hostPlaying ? (hostPpqPos + static_cast<double>(n) * beatsPerSample) : freeBeats;
            if (beatPos < 0.0) beatPos = 0.0;
            if (!hostPlaying) {
                freeBeats += beatsPerSample;
                if (freeBeats >= barBeats * 16.0) freeBeats -= barBeats * 16.0;
            }

            // --- FIXED-PATTERN ARPEGGIATOR (when ON and note held/drone) ---
            float arpSemiOffset = 0.0f;
            if (params.arpPattern != static_cast<int>(ArpPattern::Off) && activeNoteCount > 0) {
                double stepBeats = computeArpStepBeats(params.arpRate);
                int stepIdx = static_cast<int>(std::floor(beatPos / stepBeats));
                if (stepIdx != lastArpStep) {
                    lastArpStep = stepIdx;
                    arpCurrentOffset = computeArpSemitoneOffset(
                        stepIdx,
                        static_cast<ArpPattern>(std::clamp(params.arpPattern, 0, 5)),
                        static_cast<ScaleType>(std::clamp(params.scaleType, 0, 4)));
                    // Gentle re-trigger envelope bump on arp notes for rhythmic groove
                    if (envStage == EnvStage::Sustain || envStage == EnvStage::Decay)
                        envValue = std::max(envValue, 0.92f);
                }
                arpSemiOffset = static_cast<float>(arpCurrentOffset);
            } else {
                lastArpStep = -1;
                arpCurrentOffset = 0;
            }

            // --- ENVELOPE STATE MACHINE (EXACT v1) ---
            switch (envStage) {
                case EnvStage::Attack:
                    envValue += attStep;
                    if (envValue >= 1.0f) { envValue = 1.0f; envStage = EnvStage::Decay; }
                    break;
                case EnvStage::Decay:
                    envValue = params.sustain + (envValue - params.sustain) * decCoeff;
                    if (std::abs(envValue - params.sustain) < 0.001f) { envValue = params.sustain; envStage = EnvStage::Sustain; }
                    break;
                case EnvStage::Sustain:
                    envValue = params.sustain;
                    break;
                case EnvStage::Release:
                    envValue *= relCoeff;
                    if (envValue < 0.0005f) { envValue = 0.0f; envStage = EnvStage::Idle; }
                    break;
                case EnvStage::Idle:
                default:
                    envValue = 0.0f;
                    break;
            }

            pitchEnvValue *= pitchEnvCoeff;
            if (pitchEnvValue < 1.0e-4f) pitchEnvValue = 0.0f;

            // Smooth parameters
            float sCutBase = smCutoff.next(clampf(params.cutoffHz * xyCutMul, 50.0f, 16000.0f));
            float sDrive = smDrive.next(clampf(params.drive + engDriveBoost + xyGritOffset, 0.0f, 1.0f));
            float sSubLvl = smSubLvl.next(clampf(params.subLevel, 0.0f, 1.5f));
            float sReeseLvl = smReeseLvl.next(clampf(params.reeseLevel, 0.0f, 1.5f));
            float sDetune = smDetune.next(clampf(params.detuneCents * engDetuneMul * xyDetuneMul, 0.0f, 120.0f));
            float sMorphBase = smMorph.next(clampf(params.morph + xyMorphOffset, 0.0f, 1.0f));
            float sWidth = smWidth.next(clampf(params.stereoWidth, 0.0f, 1.5f));
            float sMaster = smMaster.next(masterTarget);

            // Pitch Glide (exact v1)
            float desiredMidi = targetMidi + arpSemiOffset;
            if (params.glideMs < 1.0f) currentMidi = desiredMidi;
            else                       currentMidi += (desiredMidi - currentMidi) * glideCoeff;

            // Dual LFO sampling (synced to compás & BPM)
            float lfo1Val = sampleLfo(lfo1Phase, lfo1Inc, static_cast<LfoWave>(std::clamp(params.lfo1Wave, 0, 4)), lfo1Sh, lfo1Rng);
            float lfo2Val = sampleLfo(lfo2Phase, lfo2Inc, static_cast<LfoWave>(std::clamp(params.lfo2Wave, 0, 4)), lfo2Sh, lfo2Rng);
            lastLfo1Vis = lfo1Val;
            lastLfo2Vis = lfo2Val;

            // Combined pitch (exact v1 + LFO2 pitch vibrato/dive)
            float pb = clampf(params.pitchBendSemis, -24.0f, 24.0f);
            float pitchOffset = pb + pitchEnvValue * params.pitchDive + lfo2Val * (params.lfo2ToPitch * 12.0f);
            float baseFreq = midiToHz(clampf(currentMidi + pitchOffset, 12.0f, 112.0f));
            float subFreq = midiToHz(clampf(currentMidi + pb + static_cast<float>(params.subOctave * 12) + pitchEnvValue * params.pitchDive * 0.5f, 18.0f, 260.0f));

            float sigL = 0.0f;
            float sigR = 0.0f;

            if (envValue > 0.0002f) {
                // --- LAYER 1: CLEAN MONO SUB (EXACT v1) ---
                double subDt = static_cast<double>(subFreq) / sampleRate;
                subPhase += subDt;
                if (subPhase >= 1.0) subPhase -= 1.0;

                float rawSub = 0.0f;
                if (params.subWave == 0) {
                    rawSub = std::sin(static_cast<float>(kTwoPi * subPhase));
                } else if (params.subWave == 1) {
                    float tri = static_cast<float>(4.0 * std::abs(subPhase - 0.5) - 1.0);
                    rawSub = tri * 0.85f + std::sin(static_cast<float>(kTwoPi * subPhase)) * 0.25f;
                } else {
                    float s = std::sin(static_cast<float>(kTwoPi * subPhase));
                    rawSub = safeTanh(s * 1.85f);
                }
                if (params.subDrive > 0.001f) {
                    rawSub = safeTanh(rawSub * (1.0f + params.subDrive * 2.2f));
                }
                float subClean = subLp2.process(subLp1.process(rawSub).lp).lp * sSubLvl;

                // --- LAYER 2: WIDE STEREO REESE (EXACT v1) ---
                double fmModDt = static_cast<double>(baseFreq * 2.0f) / sampleRate;
                fmModPhase += fmModDt;
                if (fmModPhase >= 1.0) fmModPhase -= 1.0;
                float fmMod = std::sin(static_cast<float>(kTwoPi * fmModPhase)) * targetFm * 0.14f;

                float rSumL = 0.0f, rSumR = 0.0f;
                static constexpr float spreadOffsets[kMaxVoices] = { 0.0f, -0.35f, 0.35f, -0.72f, 0.72f, -1.0f, 1.0f };
                static constexpr float panPositions[kMaxVoices]  = { 0.0f, -0.60f, 0.60f, -0.88f, 0.88f, -1.0f, 1.0f };
                static constexpr float driftRates[kMaxVoices]    = { 0.21f, 0.37f, 0.29f, 0.43f, 0.51f, 0.17f, 0.33f };

                float invNorm = 1.0f / std::sqrt(static_cast<float>(engActiveVoices));
                for (int v = 0; v < engActiveVoices; ++v) {
                    auto vi = static_cast<std::size_t>(v);
                    driftPhase[vi] += static_cast<double>(driftRates[vi]) / sampleRate;
                    if (driftPhase[vi] >= 1.0) driftPhase[vi] -= 1.0;
                    float driftCents = std::sin(static_cast<float>(kTwoPi * driftPhase[vi])) * (engActiveVoices == 7 ? 5.5f : 2.5f);

                    float cents = spreadOffsets[vi] * sDetune + driftCents;
                    float vFreq = baseFreq * std::pow(2.0f, cents / 1200.0f);
                    double dt = clampd(static_cast<double>(vFreq) / sampleRate, 0.0, 0.45);

                    voicePhase[vi] += dt;
                    if (voicePhase[vi] >= 1.0) voicePhase[vi] -= 1.0;

                    double p = voicePhase[vi] + static_cast<double>(fmMod);
                    p -= std::floor(p);

                    float saw = static_cast<float>(2.0 * p - 1.0) - polyBlep(p, dt);
                    float osc = saw;
                    if (engSquareBlend) {
                        double p2 = p + 0.5;
                        p2 -= std::floor(p2);
                        float sq = (p < 0.5 ? 1.0f : -1.0f) + polyBlep(p, dt) - polyBlep(p2, dt);
                        osc = saw * 0.68f + sq * 0.32f;
                    }

                    float pan = clampf(panPositions[vi] * sWidth, -1.0f, 1.0f);
                    float gL = std::cos((pan + 1.0f) * static_cast<float>(kPi * 0.25));
                    float gR = std::sin((pan + 1.0f) * static_cast<float>(kPi * 0.25));
                    rSumL += osc * gL;
                    rSumR += osc * gR;
                }
                rSumL *= invNorm;
                rSumR *= invNorm;

                // HPF Reese below crossover so Mono Sub stays pure
                rSumL = reeseHpL.process(rSumL).hp;
                rSumR = reeseHpR.process(rSumR).hp;

                // DISTORTION / SHAPER (BEFORE filter = exact v1 fatness!)
                rSumL = applyDistortion(rSumL, sDrive, static_cast<DistMode>(std::clamp(params.distMode, 0, 3)), true);
                rSumR = applyDistortion(rSumR, sDrive, static_cast<DistMode>(std::clamp(params.distMode, 0, 3)), false);

                // DYNAMIC FILTER / DUAL NOTCH / FORMANT (modulated by Env + LFO1!)
                float modOct = envValue * params.envToFilter * 3.0f + lfo1Val * params.lfo1ToFilter * 3.2f;
                float cutMod = clampf(sCutBase * std::pow(2.0f, modOct), 45.0f, static_cast<float>(sampleRate) * 0.44f);
                float morphMod = clampf(sMorphBase + lfo1Val * params.lfo1ToMorph * 0.45f, 0.0f, 1.0f);

                if (n % 4 == 0)
                    updateFilterCoeffs(cutMod, qVal, morphMod);

                rSumL = processFilter(rSumL, true);
                rSumR = processFilter(rSumR, false);

                // STEREO CHORUS / DIMENSION
                processChorus(rSumL, rSumR, targetChorusMix);

                // Optional LFO2 auto-pan on the stereo Reese top only (keeps Sub dead mono!)
                if (params.lfo2ToPan > 0.005f) {
                    float pMod = clampf(lfo2Val * params.lfo2ToPan * 0.85f, -0.95f, 0.95f);
                    rSumL *= std::sqrt(1.0f - pMod);
                    rSumR *= std::sqrt(1.0f + pMod);
                }

                // Combine Sub + Reese with Velocity, Env & optional LFO2 Gate
                float ampEnv = envValue * lastVelocity;
                if (params.lfo2ToGate > 0.001f) {
                    float gate = 0.5f + 0.5f * lfo2Val;
                    ampEnv *= (1.0f - params.lfo2ToGate) + params.lfo2ToGate * gate;
                }

                sigL = (subClean + rSumL * sReeseLvl) * ampEnv;
                sigR = (subClean + rSumR * sReeseLvl) * ampEnv;
            } else {
                float dummyL = 0.0f, dummyR = 0.0f;
                processChorus(dummyL, dummyR, 0.0f);
            }

            // --- BPM-SYNCED INTERNAL SIDECHAIN ---
            float scGain = computeSidechainGain(beatPos, barBeats);
            float scSmooth = smSidechain.next(scGain);
            sigL *= scSmooth;
            sigR *= scSmooth;

            // --- STUTTER / GATE MATRIX (SYNCED TO COMPAS) ---
            float gateTarget = 1.0f;
            if (params.gateEnabled) {
                double barPhase = std::fmod(beatPos, barBeats);
                int gStep = static_cast<int>(std::floor((barPhase / barBeats) * static_cast<double>(numGateSteps))) % numGateSteps;
                gateStepDisplay = gStep;
                float rawG = gateSteps[static_cast<std::size_t>(gStep)] ? 1.0f : 0.0f;
                gateTarget = (1.0f - clampf(params.gateMix, 0.0f, 1.0f)) + clampf(params.gateMix, 0.0f, 1.0f) * rawG;
            } else {
                gateStepDisplay = -1;
            }
            float gSm = gateSm.next(gateTarget);
            sigL *= gSm;
            sigR *= gSm;

            // --- OTT-STYLE 3-BAND PUNCH / GLUE (EXACT v1) ---
            if (params.ottDepth > 0.005f) {
                float lowL = ottLowL.process(sigL).lp;
                float lowR = ottLowR.process(sigR).lp;
                float hiL  = ottHighL.process(sigL).hp;
                float hiR  = ottHighR.process(sigR).hp;
                float midL = sigL - lowL - hiL;
                float midR = sigR - lowR - hiR;

                auto ottCurve = [](float x) noexcept {
                    float ax = std::abs(x);
                    if (ax < 1.0e-5f) return 0.0f;
                    float comp = std::pow(ax, 0.68f) * (x >= 0.0f ? 1.0f : -1.0f) * 0.78f;
                    return safeTanh(comp * 1.15f);
                };
                float oL = ottCurve(lowL) * 0.95f + ottCurve(midL) * 1.05f + ottCurve(hiL) * 1.12f;
                float oR = ottCurve(lowR) * 0.95f + ottCurve(midR) * 1.05f + ottCurve(hiR) * 1.12f;
                float d = clampf(params.ottDepth, 0.0f, 1.0f) * 0.65f;
                sigL = sigL * (1.0f - d) + oL * d;
                sigR = sigR * (1.0f - d) + oR * d;
            }

            // --- INFLATOR (EXACT v1) ---
            if (params.inflator > 0.005f) {
                float amt = clampf(params.inflator, 0.0f, 1.0f);
                auto inflate = [amt](float x) noexcept {
                    float c = clampf(x, -1.5f, 1.5f);
                    float y = c * (1.5f - 0.5f * c * c);
                    float z = safeTanh(c * (1.0f + amt * 1.6f));
                    return c * (1.0f - amt * 0.7f) + (y * 0.55f + z * 0.45f) * (amt * 0.85f);
                };
                sigL = inflate(sigL);
                sigR = inflate(sigR);
            }

            // --- MONO MAKER BELOW CROSSOVER (EXACT v1) ---
            float mid = 0.5f * (sigL + sigR);
            float side = 0.5f * (sigL - sigR);
            float sideHi = side - monoMakeLp.process(side).lp;
            sigL = mid + sideHi;
            sigR = mid - sideHi;

            // --- LIVE PERFORMANCE FX BUFFER (POST-REESE CORE, ZERO COLORATION WHEN OFF!) ---
            fxBufL[static_cast<std::size_t>(fxWritePos)] = sanitize(sigL);
            fxBufR[static_cast<std::size_t>(fxWritePos)] = sanitize(sigR);

            if (tapeActive) {
                tapeSpeed = std::max(0.0f, tapeSpeed - static_cast<float>(tapeSlowRate));
                sigL = readFxBuffer(fxBufL, tapeReadPos) * std::min(1.0f, tapeSpeed * 3.0f + 0.05f);
                sigR = readFxBuffer(fxBufR, tapeReadPos) * std::min(1.0f, tapeSpeed * 3.0f + 0.05f);
                tapeReadPos += static_cast<double>(tapeSpeed);
                if (tapeReadPos >= static_cast<double>(kFxBufferSamples))
                    tapeReadPos -= static_cast<double>(kFxBufferSamples);
            } else if (stutterActive) {
                double rPos = static_cast<double>(stutterStartPos) + stutterReadOffset;
                sigL = readFxBuffer(fxBufL, rPos);
                sigR = readFxBuffer(fxBufR, rPos);
                stutterReadOffset += 1.0;
                if (stutterReadOffset >= static_cast<double>(stutterLenSamples))
                    stutterReadOffset -= static_cast<double>(stutterLenSamples);
            } else if (halfActive) {
                double rPos = static_cast<double>(halfStartPos) + halfReadOffset;
                sigL = readFxBuffer(fxBufL, rPos);
                sigR = readFxBuffer(fxBufR, rPos);
                halfReadOffset += 0.5;
                if (halfReadOffset >= static_cast<double>(kFxBufferSamples / 2))
                    halfReadOffset -= static_cast<double>(kFxBufferSamples / 2);
            }

            fxWritePos = (fxWritePos + 1) % kFxBufferSamples;

            // HPF Riser (tension builder)
            if (params.fxHpfRise) hpfRiseEnv = std::min(1.0f, hpfRiseEnv + static_cast<float>(hpfRiseRate));
            else                  hpfRiseEnv = std::max(0.0f, hpfRiseEnv - static_cast<float>(hpfRiseRate * 6.0));
            if (hpfRiseEnv > 0.002f) {
                float fc = 35.0f * std::pow(180.0f, hpfRiseEnv); // ~35 Hz -> ~6300 Hz sweep
                if (n % 4 == 0) {
                    perfHpfL1.setCoefficients(fc, 1.35f, sampleRate);
                    perfHpfL2.setCoefficients(fc, 0.90f, sampleRate);
                    perfHpfR1.setCoefficients(fc, 1.35f, sampleRate);
                    perfHpfR2.setCoefficients(fc, 0.90f, sampleRate);
                }
                sigL = perfHpfL2.process(perfHpfL1.process(sigL).hp).hp;
                sigR = perfHpfR2.process(perfHpfR1.process(sigR).hp).hp;
            }

            // --- DC BLOCKER ---
            constexpr float dcR = 0.995f;
            float yL = sigL - dcPrevXL + dcR * dcPrevYL;
            dcPrevXL = sanitize(sigL); dcPrevYL = sanitize(yL);
            float yR = sigR - dcPrevXR + dcR * dcPrevYR;
            dcPrevXR = sanitize(sigR); dcPrevYR = sanitize(yR);

            // --- MASTER GAIN & SOFT SAFETY LIMITER ---
            yL *= sMaster;
            yR *= sMaster;
            if (params.limiterOn) {
                constexpr float ceiling = 0.966f; // -0.3 dBFS
                yL = ceiling * safeTanh(yL / ceiling);
                yR = ceiling * safeTanh(yR / ceiling);
            }

            outL[n] = sanitize(yL);
            outR[n] = sanitize(yR);
        }
    }

    int getCurrentGateStep() const noexcept { return gateStepDisplay; }
    float getLfo1Value() const noexcept { return lastLfo1Vis; }
    float getLfo2Value() const noexcept { return lastLfo2Vis; }
    float getLfo1Phase() const noexcept { return static_cast<float>(lfo1Phase); }
    float getLfo2Phase() const noexcept { return static_cast<float>(lfo2Phase); }

    SynthParams params;

private:
    enum class EnvStage { Idle, Attack, Decay, Sustain, Release };

    void removeHeldNote(int midiNote) noexcept {
        for (int i = 0; i < activeNoteCount; ++i) {
            if (heldNotes[static_cast<std::size_t>(i)] == midiNote) {
                for (int j = i + 1; j < activeNoteCount; ++j)
                    heldNotes[static_cast<std::size_t>(j - 1)] = heldNotes[static_cast<std::size_t>(j)];
                heldNotes[static_cast<std::size_t>(--activeNoteCount)] = -1;
                return;
            }
        }
    }

    static double computeLfoHz(int rateIdx, float freeHz, double bpm, double barBeats) noexcept {
        double qHz = bpm / 60.0;
        double barHz = qHz / std::max(1.0, barBeats);
        switch (static_cast<LfoRate>(std::clamp(rateIdx, 0, 9))) {
            case LfoRate::Bars4:     return barHz * 0.25;
            case LfoRate::Bars2:     return barHz * 0.50;
            case LfoRate::Bar1:      return barHz;
            case LfoRate::Half:      return qHz * 0.50;
            case LfoRate::Quarter:   return qHz;
            case LfoRate::Eighth:    return qHz * 2.0;
            case LfoRate::EighthT:   return qHz * 3.0;
            case LfoRate::Sixteenth: return qHz * 4.0;
            case LfoRate::Thirty2:   return qHz * 8.0;
            case LfoRate::FreeHz:
            default:                 return clampd(static_cast<double>(freeHz), 0.1, 24.0);
        }
    }

    static float sampleLfo(double& phase, double inc, LfoWave wave, float& shVal, Rng& rng) noexcept {
        phase += inc;
        bool wrapped = false;
        if (phase >= 1.0) {
            phase -= std::floor(phase);
            wrapped = true;
        }
        float p = static_cast<float>(phase);
        switch (wave) {
            case LfoWave::Sine:   return std::sin(static_cast<float>(kTwoPi) * p);
            case LfoWave::Tri:    return 4.0f * std::abs(p - 0.5f) - 1.0f;
            case LfoWave::SawDn:  return 1.0f - 2.0f * p;
            case LfoWave::Square: return (p < 0.5f) ? 1.0f : -1.0f;
            case LfoWave::SH:
                if (wrapped) shVal = rng.nextFloatBipolar();
                return shVal;
            default:              return 0.0f;
        }
    }

    static double computeArpStepBeats(int arpRateIdx) noexcept {
        switch (static_cast<ArpRate>(std::clamp(arpRateIdx, 0, 3))) {
            case ArpRate::Eighth:    return 0.5;
            case ArpRate::EighthT:   return 1.0 / 3.0;
            case ArpRate::Thirty2:   return 0.125;
            case ArpRate::Sixteenth:
            default:                 return 0.25;
        }
    }

    static int computeArpSemitoneOffset(int stepIdx, ArpPattern pat, ScaleType scale) noexcept {
        static constexpr int patUp[4]      = { 0, 2, 4, 7 };
        static constexpr int patDown[4]    = { 7, 4, 2, 0 };
        static constexpr int patUpDown[6]  = { 0, 2, 4, 7, 4, 2 };
        static constexpr int patOctJump[4] = { 0, 7, 0, 4 };
        static constexpr int patSynco[8]   = { 0, 0, 2, 0, 4, 0, 7, 5 };

        int deg = 0;
        int len = 1;
        switch (pat) {
            case ArpPattern::Up:
                len = 4; deg = patUp[static_cast<std::size_t>(stepIdx % len)]; break;
            case ArpPattern::Down:
                len = 4; deg = patDown[static_cast<std::size_t>(stepIdx % len)]; break;
            case ArpPattern::UpDown:
                len = 6; deg = patUpDown[static_cast<std::size_t>(stepIdx % len)]; break;
            case ArpPattern::OctJump:
                len = 4; deg = patOctJump[static_cast<std::size_t>(stepIdx % len)]; break;
            case ArpPattern::BreakSync:
                len = 8; deg = patSynco[static_cast<std::size_t>(stepIdx % len)]; break;
            case ArpPattern::Off:
            default:
                return 0;
        }
        return degreeToSemitones(deg, scale);
    }

    float computeSidechainGain(double beatPos, double barBeats) const noexcept {
        if (params.sidechainMode == static_cast<int>(SidechainMode::Off) || params.sidechainDepth <= 0.001f)
            return 1.0f;
        double phase = 0.0;
        if (params.sidechainMode == static_cast<int>(SidechainMode::FourFour)) {
            phase = beatPos - std::floor(beatPos);
        } else {
            double barBeat = std::fmod(std::max(0.0, beatPos), barBeats);
            double d1 = barBeat;
            double secondHit = (barBeats >= 3.9) ? 2.5 : 1.5; // Adapt gracefully to 3/4 & 6/8
            double d2 = (barBeat >= secondHit) ? (barBeat - secondHit) : 10.0;
            phase = std::min(d1, d2);
        }
        float duck = (phase < 0.45) ? (1.0f - std::exp(-static_cast<float>(phase) * 14.0f)) : 1.0f;
        return 1.0f - clampf(params.sidechainDepth, 0.0f, 1.0f) * (1.0f - duck);
    }

    float applyDistortion(float x, float drive01, DistMode mode, bool isLeft) noexcept {
        if (drive01 <= 0.001f) return x;
        float pre = 1.0f + drive01 * 7.5f;
        switch (mode) {
            case DistMode::SoftClip:
                return safeTanh(x * pre);
            case DistMode::TearoutFold: {
                float v = x * (1.0f + drive01 * 4.8f);
                return safeTanh(std::sin(v * 1.45f) * 1.35f + v * 0.18f);
            }
            case DistMode::TubeWarmth: {
                float v = x * pre * 0.8f;
                return safeTanh(v + 0.25f * drive01 * (v * v) / (1.0f + std::abs(v)));
            }
            case DistMode::Bitcrush: {
                int holdSamples = 1 + static_cast<int>(drive01 * 18.0f);
                float levels = 256.0f - drive01 * 238.0f;
                if (isLeft) {
                    if (++bcCounter >= holdSamples) {
                        bcCounter = 0;
                        bcHoldL = std::round(clampf(x, -1.5f, 1.5f) * levels) / levels;
                    }
                    return safeTanh(bcHoldL * (1.0f + drive01 * 2.5f));
                } else {
                    if (bcCounter == 0) {
                        bcHoldR = std::round(clampf(x, -1.5f, 1.5f) * levels) / levels;
                    }
                    return safeTanh(bcHoldR * (1.0f + drive01 * 2.5f));
                }
            }
            default:
                return safeTanh(x * pre);
        }
    }

    void updateFilterCoeffs(float cutHz, float q, float morph01) noexcept {
        mainLpL1.setCoefficients(cutHz, q * 0.72f, sampleRate);
        mainLpL2.setCoefficients(cutHz, q * 0.88f, sampleRate);
        mainLpR1.setCoefficients(cutHz, q * 0.72f, sampleRate);
        mainLpR2.setCoefficients(cutHz, q * 0.88f, sampleRate);

        float spread = 0.25f + morph01 * 1.55f;
        float n1 = clampf(cutHz / std::pow(2.0f, spread * 0.5f), 70.0f, static_cast<float>(sampleRate) * 0.43f);
        float n2 = clampf(cutHz * std::pow(2.0f, spread * 0.5f), 110.0f, static_cast<float>(sampleRate) * 0.43f);
        float nq = clampf(1.8f + q * 0.85f, 1.8f, 12.0f);
        notchL1.setCoefficients(n1, nq, sampleRate);
        notchL2.setCoefficients(n2, nq, sampleRate);
        notchR1.setCoefficients(n1 * 1.03f, nq, sampleRate);
        notchR2.setCoefficients(n2 * 0.97f, nq, sampleRate);

        static constexpr float f1[5] = { 730.0f, 530.0f, 300.0f, 450.0f, 320.0f };
        static constexpr float f2[5] = { 1090.0f, 1840.0f, 2290.0f, 800.0f, 650.0f };
        static constexpr float f3[5] = { 2440.0f, 2480.0f, 3010.0f, 2830.0f, 2200.0f };
        float pos = clampf(morph01, 0.0f, 1.0f) * 4.0f;
        int idx = std::min(3, static_cast<int>(pos));
        auto ui = static_cast<std::size_t>(idx);
        float frac = pos - static_cast<float>(idx);
        float shift = std::pow(cutHz / 1200.0f, 0.35f);
        float ff[3] = {
            (f1[ui] + (f1[ui + 1] - f1[ui]) * frac) * shift,
            (f2[ui] + (f2[ui + 1] - f2[ui]) * frac) * shift,
            (f3[ui] + (f3[ui + 1] - f3[ui]) * frac) * shift
        };
        float fq = clampf(3.5f + q * 0.9f, 3.5f, 14.0f);
        for (std::size_t b = 0; b < 3; ++b) {
            formantL[b].setCoefficients(ff[b], fq, sampleRate);
            formantR[b].setCoefficients(ff[b] * (b == 1 ? 1.02f : 0.99f), fq, sampleRate);
        }
    }

    float processFilter(float x, bool isLeft) noexcept {
        switch (static_cast<FilterMode>(std::clamp(params.filterMode, 0, 3))) {
            case FilterMode::LP24:
                return isLeft ? mainLpL2.process(mainLpL1.process(x).lp).lp
                              : mainLpR2.process(mainLpR1.process(x).lp).lp;
            case FilterMode::BP12:
                return (isLeft ? mainLpL1.process(x).bp : mainLpR1.process(x).bp) * 1.65f;
            case FilterMode::DualNotch: {
                if (isLeft) {
                    float n = notchL2.process(notchL1.process(x).notch).notch;
                    return mainLpL1.process(n).lp;
                } else {
                    float n = notchR2.process(notchR1.process(x).notch).notch;
                    return mainLpR1.process(n).lp;
                }
            }
            case FilterMode::Formant: {
                if (isLeft) {
                    float v = formantL[0].process(x).bp * 1.35f
                            + formantL[1].process(x).bp * 1.05f
                            + formantL[2].process(x).bp * 0.65f;
                    return safeTanh(v * 0.85f + x * 0.25f);
                } else {
                    float v = formantR[0].process(x).bp * 1.35f
                            + formantR[1].process(x).bp * 1.05f
                            + formantR[2].process(x).bp * 0.65f;
                    return safeTanh(v * 0.85f + x * 0.25f);
                }
            }
            default:
                return x;
        }
    }

    void processChorus(float& l, float& r, float mix) noexcept {
        chorusBufL[static_cast<std::size_t>(chorusWrite)] = sanitize(l);
        chorusBufR[static_cast<std::size_t>(chorusWrite)] = sanitize(r);

        chorusPhase += 0.65 / sampleRate;
        if (chorusPhase >= 1.0) chorusPhase -= 1.0;

        float modL = std::sin(static_cast<float>(kTwoPi * chorusPhase));
        float modR = std::cos(static_cast<float>(kTwoPi * chorusPhase));
        float delayBase = static_cast<float>(sampleRate * 0.011);
        float delayDepth = static_cast<float>(sampleRate * 0.0038);

        auto readDelay = [&](const std::array<float, kMaxChorusSamples>& buf, float delaySamples) noexcept {
            float d = clampf(delaySamples, 1.0f, static_cast<float>(kMaxChorusSamples - 4));
            float pos = static_cast<float>(chorusWrite) - d;
            while (pos < 0.0f) pos += static_cast<float>(kMaxChorusSamples);
            int i0 = static_cast<int>(pos) % kMaxChorusSamples;
            int i1 = (i0 + 1) % kMaxChorusSamples;
            float frac = pos - std::floor(pos);
            return buf[static_cast<std::size_t>(i0)] + (buf[static_cast<std::size_t>(i1)] - buf[static_cast<std::size_t>(i0)]) * frac;
        };

        if (mix > 0.005f) {
            float wetL = readDelay(chorusBufL, delayBase + modL * delayDepth);
            float wetR = readDelay(chorusBufR, delayBase + modR * delayDepth);
            float m = clampf(mix, 0.0f, 1.0f) * 0.55f;
            l = l * (1.0f - m * 0.4f) + wetL * m;
            r = r * (1.0f - m * 0.4f) + wetR * m;
        }
        chorusWrite = (chorusWrite + 1) % kMaxChorusSamples;
    }

    static float readFxBuffer(const std::array<float, kFxBufferSamples>& buf, double pos) noexcept {
        double p = std::fmod(pos, static_cast<double>(kFxBufferSamples));
        if (p < 0.0) p += static_cast<double>(kFxBufferSamples);
        int i0 = static_cast<int>(p);
        int i1 = (i0 + 1) % kFxBufferSamples;
        float frac = static_cast<float>(p - static_cast<double>(i0));
        return buf[static_cast<std::size_t>(i0)] + (buf[static_cast<std::size_t>(i1)] - buf[static_cast<std::size_t>(i0)]) * frac;
    }

    double sampleRate = 44100.0;
    double subPhase = 0.0;
    double fmModPhase = 0.0;
    double lfo1Phase = 0.0;
    double lfo2Phase = 0.0;
    float lfo1Sh = 0.0f;
    float lfo2Sh = 0.0f;
    float lastLfo1Vis = 0.0f;
    float lastLfo2Vis = 0.0f;
    Rng lfo1Rng;
    Rng lfo2Rng;

    std::array<double, kMaxVoices> voicePhase {};
    std::array<double, kMaxVoices> driftPhase {};

    std::array<int, 16> heldNotes {};
    int activeNoteCount = 0;
    bool droneWasActive = false;
    float currentMidi = 41.0f;
    float targetMidi = 41.0f;
    float lastVelocity = 0.90f;

    EnvStage envStage = EnvStage::Idle;
    float envValue = 0.0f;
    float pitchEnvValue = 0.0f;

    int bcCounter = 0;
    float bcHoldL = 0.0f, bcHoldR = 0.0f;

    std::array<float, kMaxChorusSamples> chorusBufL {};
    std::array<float, kMaxChorusSamples> chorusBufR {};
    int chorusWrite = 0;
    double chorusPhase = 0.0;

    // Transport / Arp / Gate
    double freeBeats = 0.0;
    int lastArpStep = -1;
    int arpCurrentOffset = 0;
    std::array<bool, kMaxGateSteps> gateSteps {};
    int gateStepDisplay = -1;
    Smoother gateSm;

    // Live FX Buffer (heap-free fixed storage inside processor instance)
    std::array<float, kFxBufferSamples> fxBufL {};
    std::array<float, kFxBufferSamples> fxBufR {};
    int fxWritePos = 0;
    bool stutterActive = false;
    int stutterStartPos = 0;
    double stutterReadOffset = 0.0;
    int stutterLenSamples = 1;
    bool tapeActive = false;
    float tapeSpeed = 1.0f;
    double tapeReadPos = 0.0;
    bool halfActive = false;
    int halfStartPos = 0;
    double halfReadOffset = 0.0;
    float hpfRiseEnv = 0.0f;
    SVF perfHpfL1, perfHpfL2, perfHpfR1, perfHpfR2;

    // Core Filters
    SVF subLp1, subLp2;
    SVF reeseHpL, reeseHpR;
    SVF mainLpL1, mainLpL2, mainLpR1, mainLpR2;
    SVF notchL1, notchL2, notchR1, notchR2;
    SVF formantL[3], formantR[3];
    SVF ottLowL, ottLowR, ottHighL, ottHighR;
    SVF monoMakeLp;

    float dcPrevXL = 0.0f, dcPrevYL = 0.0f, dcPrevXR = 0.0f, dcPrevYR = 0.0f;

    Smoother smCutoff, smDrive, smSubLvl, smReeseLvl, smDetune, smMorph, smWidth, smMaster, smSidechain;
};

} // namespace reeselab
