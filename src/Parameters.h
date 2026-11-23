#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// All plugin parameter IDs live here so the engine, editor and presets agree.
namespace PID
{
    // Global
    inline constexpr auto chip        = "chip";        // 6581 / 8580
    inline constexpr auto voiceMode   = "voiceMode";   // Mono / Poly
    inline constexpr auto polyphony   = "polyphony";   // 3 / 6 / 9 / 12 (1-4 chips)
    inline constexpr auto tickRate    = "tickRate";    // 50 / 60 / 100 / 200 Hz
    inline constexpr auto sidVolume   = "sidVolume";   // 0-15
    inline constexpr auto outGain     = "outGain";     // dB
    inline constexpr auto hardRestart = "hardRestart";
    inline constexpr auto glide       = "glide";       // ms (mono)
    inline constexpr auto bendRange   = "bendRange";   // semitones

    // Oscillator
    inline constexpr auto waveTri     = "waveTri";
    inline constexpr auto waveSaw     = "waveSaw";
    inline constexpr auto wavePulse   = "wavePulse";
    inline constexpr auto waveNoise   = "waveNoise";
    inline constexpr auto transpose   = "transpose";
    inline constexpr auto fine        = "fine";
    inline constexpr auto pulseWidth  = "pulseWidth";  // %

    // Envelope (authentic SID 0-15 values)
    inline constexpr auto attack      = "attack";
    inline constexpr auto decay       = "decay";
    inline constexpr auto sustain     = "sustain";
    inline constexpr auto release     = "release";

    // Modulation
    inline constexpr auto pwmDepth    = "pwmDepth";
    inline constexpr auto pwmSpeed    = "pwmSpeed";
    inline constexpr auto vibDepth    = "vibDepth";
    inline constexpr auto vibSpeed    = "vibSpeed";
    inline constexpr auto vibDelay    = "vibDelay";

    // Filter
    inline constexpr auto filterOn    = "filterOn";
    inline constexpr auto filterMode  = "filterMode";
    inline constexpr auto cutoff      = "cutoff";
    inline constexpr auto resonance   = "resonance";
    inline constexpr auto fltLfoDepth = "fltLfoDepth";
    inline constexpr auto fltLfoSpeed = "fltLfoSpeed";
    inline constexpr auto fltEnvAmt   = "fltEnvAmt";
    inline constexpr auto fltEnvTime  = "fltEnvTime";

    // Arpeggio
    inline constexpr auto arpChord    = "arpChord";
    inline constexpr auto arpSpeed    = "arpSpeed";   // ticks per step

    // Wave table
    inline constexpr auto wtLength    = "wtLength";   // 0 = off
    inline constexpr auto wtLoop      = "wtLoop";
    inline constexpr auto wtSpeed     = "wtSpeed";    // ticks per step
    inline constexpr int  wtSteps     = 8;
    inline juce::String wtWave  (int i) { return "wtWave"  + juce::String (i + 1); }
    inline juce::String wtPitch (int i) { return "wtPitch" + juce::String (i + 1); }
}

namespace Choices
{
    inline const juce::StringArray chip        { "MOS 6581", "MOS 8580" };
    inline const juce::StringArray voiceMode   { "Mono", "Poly" };
    inline const juce::StringArray polyphony   { "3 voices (1 SID)", "6 voices (2 SIDs)", "9 voices (3 SIDs)", "12 voices (4 SIDs)" };
    inline const juce::StringArray tickRate    { "50 Hz (PAL)", "60 Hz (NTSC)", "100 Hz (2x)", "200 Hz (4x)" };
    inline const juce::StringArray filterMode  { "Low pass", "Band pass", "High pass", "Notch (LP+HP)", "LP+BP", "BP+HP", "LP+BP+HP" };
    inline const juce::StringArray arpChord    { "Off", "Octave", "Power (1-5-8)", "Major", "Minor", "Major 7", "Minor 7",
                                                 "Dominant 7", "Sus4", "Diminished", "Augmented", "Held keys (mono)" };
    // Wave-table step waveforms. Value order matches waveBitsForStep().
    inline const juce::StringArray wtWave      { "Triangle", "Saw", "Pulse", "Noise", "Saw+Tri", "Pulse+Tri",
                                                 "Pulse+Saw", "Pulse+Saw+Tri", "Silent" };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Tick rate in Hz for the tickRate choice index.
inline double tickRateHz (int index)
{
    static constexpr double r[] { 50.0, 60.0, 100.0, 200.0 };
    return r[juce::jlimit (0, 3, index)];
}

// Real SID envelope timings (from the datasheet), for display.
inline int attackMs (int v)
{
    static constexpr int t[] { 2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000 };
    return t[juce::jlimit (0, 15, v)];
}
inline int decayReleaseMs (int v) { return attackMs (v) * 3; }
