#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <memory>
#include <vector>

namespace reSID { class SID; }

// Snapshot of every parameter the engine needs, refreshed once per block.
struct EngineParams
{
    int    chip = 0, voiceMode = 0, polyphony = 0, tickRate = 0, sidVolume = 15;
    float  outGainDb = 0.0f;
    bool   hardRestart = true;
    float  glideMs = 0.0f;
    int    bendRange = 2;

    bool   tri = false, saw = false, pulse = true, noise = false;
    int    transpose = 0;
    float  fineCents = 0.0f, pulseWidth = 50.0f;

    int    attack = 0, decay = 9, sustain = 10, release = 6;

    float  pwmDepth = 0.0f, pwmSpeed = 1.0f;
    float  vibDepth = 0.0f, vibSpeed = 5.0f, vibDelayMs = 200.0f;

    bool   filterOn = false;
    int    filterMode = 0, cutoff = 1024, resonance = 8;
    float  fltLfoDepth = 0.0f, fltLfoSpeed = 0.5f, fltEnvAmt = 0.0f, fltEnvTimeMs = 300.0f;

    int    arpChord = 0, arpSpeed = 1;

    int    wtLength = 0, wtSpeed = 1;
    bool   wtLoop = false;
    std::array<int, 8> wtWave {}, wtPitch {};
};

// Drives 1-4 emulated SID chips (reSID) as a playable MIDI instrument.
class SidEngine
{
public:
    static constexpr int    maxChips  = 4;
    static constexpr double palClock  = 985248.0;

    SidEngine();
    ~SidEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void setParams (const EngineParams& p);
    void render (float* out, int numSamples, const juce::MidiBuffer& midi);
    void allNotesOff();

private:
    struct Chip
    {
        std::unique_ptr<reSID::SID> sid;
        std::array<int, 32> shadow {};      // last value written per register (-1 = unknown)
        double sweepPos   = 0.0;            // 1 -> 0 filter sweep envelope
        double lfoPhase   = 0.0;
        std::vector<short> buffer;
    };

    struct Voice
    {
        int    note       = -1;     // MIDI note currently assigned (-1 = idle)
        bool   keyDown    = false;  // key physically held
        bool   gate       = false;
        bool   sustained  = false;  // released while sustain pedal down
        uint64_t age      = 0;      // for voice stealing
        double tickCountdown = 0.0; // samples until this voice's next tick
        bool   pendingGate = false; // waiting out a hard restart before gate on
        double gateCountdown = 0.0; // samples left in the hard restart

        int    arpPos = 0, arpTick = 0;
        int    wtPos  = 0, wtTick  = 0;
        int    ticksSinceTrigger = 0;
        double vibPhase = 0.0, pwmPhase = 0.0;

        double glideFrom = 0.0;     // pitch (semitones) glide starts from
        int    glideTicksLeft = 0, glideTicksTotal = 0;
        double currentPitch = 60.0;
    };

    // Register helpers
    void writeReg (int chip, int reg, int value, bool force = false);
    void resetChips();

    // Voice handling
    int  numActiveChips() const;
    int  numActiveVoices() const;
    void noteOn (int note);
    void noteOff (int note);
    void trigger (int voiceIndex, int note, bool legato);
    void releaseVoice (int voiceIndex);
    void openGate (int voiceIndex);
    void tickVoice (int voiceIndex);
    void applyVoice (int voiceIndex);
    void tickChip (int chip);
    void applyFilter (int chip);
    void handleMidi (const juce::MidiMessage& m);

    int  waveBits (const Voice& v) const;
    double voicePitch (Voice& v) const;

    EngineParams params, lastParams;
    bool paramsInitialised = false;

    std::array<Chip, maxChips> chips;
    std::array<Voice, maxChips * 3> voices;
    std::vector<int> heldNotes;      // mono note stack, in press order
    uint64_t ageCounter = 0;

    double sampleRate = 44100.0;
    int    maxBlock = 512;
    double globalTickCountdown = 0.0;
    double pitchBend = 0.0;          // -1..1
    double modWheel = 0.0;           // 0..1
    bool   sustainPedal = false;
};
