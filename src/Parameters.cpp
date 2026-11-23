#include "Parameters.h"

using namespace juce;
using APF  = AudioParameterFloat;
using API  = AudioParameterInt;
using APB  = AudioParameterBool;
using APC  = AudioParameterChoice;

namespace
{
    ParameterID id (const String& s) { return ParameterID { s, 1 }; }

    AudioParameterFloatAttributes withLabel (const String& unit)
    {
        return AudioParameterFloatAttributes().withLabel (unit);
    }

    std::unique_ptr<API> envParam (const char* pid, const char* name, int def, bool isAttack)
    {
        return std::make_unique<API> (id (pid), name, 0, 15, def,
            AudioParameterIntAttributes().withStringFromValueFunction ([isAttack] (int v, int)
            {
                const int ms = isAttack ? attackMs (v) : decayReleaseMs (v);
                return String (v) + " (" + (ms >= 1000 ? String (ms / 1000.0, 1) + " s" : String (ms) + " ms") + ")";
            }));
    }
}

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- Global
    layout.add (std::make_unique<APC> (id (PID::chip), "Chip Model", Choices::chip, 0));
    layout.add (std::make_unique<APC> (id (PID::voiceMode), "Voice Mode", Choices::voiceMode, 0));
    layout.add (std::make_unique<APC> (id (PID::polyphony), "Polyphony", Choices::polyphony, 0));
    layout.add (std::make_unique<APC> (id (PID::tickRate), "Tick Rate", Choices::tickRate, 0));
    layout.add (std::make_unique<API> (id (PID::sidVolume), "SID Volume", 0, 15, 15));
    layout.add (std::make_unique<APF> (id (PID::outGain), "Output Gain", NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, withLabel ("dB")));
    layout.add (std::make_unique<APB> (id (PID::hardRestart), "Hard Restart", true));
    layout.add (std::make_unique<APF> (id (PID::glide), "Glide", NormalisableRange<float> (0.0f, 2000.0f, 1.0f, 0.4f), 0.0f, withLabel ("ms")));
    layout.add (std::make_unique<API> (id (PID::bendRange), "Bend Range", 0, 24, 2));

    // ---- Oscillator
    layout.add (std::make_unique<APB> (id (PID::waveTri), "Triangle", false));
    layout.add (std::make_unique<APB> (id (PID::waveSaw), "Saw", false));
    layout.add (std::make_unique<APB> (id (PID::wavePulse), "Pulse", true));
    layout.add (std::make_unique<APB> (id (PID::waveNoise), "Noise", false));
    layout.add (std::make_unique<API> (id (PID::transpose), "Transpose", -24, 24, 0));
    layout.add (std::make_unique<APF> (id (PID::fine), "Fine Tune", NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f, withLabel ("ct")));
    layout.add (std::make_unique<APF> (id (PID::pulseWidth), "Pulse Width", NormalisableRange<float> (1.0f, 99.0f, 0.1f), 50.0f, withLabel ("%")));

    // ---- Envelope
    layout.add (envParam (PID::attack,  "Attack",  0, true));
    layout.add (envParam (PID::decay,   "Decay",   9, false));
    layout.add (envParam (PID::sustain, "Sustain", 10, false));
    layout.add (envParam (PID::release, "Release", 6, false));

    // ---- Modulation
    layout.add (std::make_unique<APF> (id (PID::pwmDepth), "PWM Depth", NormalisableRange<float> (0.0f, 49.0f, 0.1f), 0.0f, withLabel ("%")));
    layout.add (std::make_unique<APF> (id (PID::pwmSpeed), "PWM Speed", NormalisableRange<float> (0.05f, 10.0f, 0.01f, 0.5f), 1.0f, withLabel ("Hz")));
    layout.add (std::make_unique<APF> (id (PID::vibDepth), "Vibrato Depth", NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, withLabel ("ct")));
    layout.add (std::make_unique<APF> (id (PID::vibSpeed), "Vibrato Speed", NormalisableRange<float> (0.5f, 12.0f, 0.01f, 0.6f), 5.0f, withLabel ("Hz")));
    layout.add (std::make_unique<APF> (id (PID::vibDelay), "Vibrato Delay", NormalisableRange<float> (0.0f, 2000.0f, 1.0f, 0.5f), 200.0f, withLabel ("ms")));

    // ---- Filter
    layout.add (std::make_unique<APB> (id (PID::filterOn), "Filter On", false));
    layout.add (std::make_unique<APC> (id (PID::filterMode), "Filter Mode", Choices::filterMode, 0));
    layout.add (std::make_unique<API> (id (PID::cutoff), "Cutoff", 0, 2047, 1024));
    layout.add (std::make_unique<API> (id (PID::resonance), "Resonance", 0, 15, 8));
    layout.add (std::make_unique<APF> (id (PID::fltLfoDepth), "Filter LFO Depth", NormalisableRange<float> (0.0f, 1024.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<APF> (id (PID::fltLfoSpeed), "Filter LFO Speed", NormalisableRange<float> (0.05f, 10.0f, 0.01f, 0.5f), 0.5f, withLabel ("Hz")));
    layout.add (std::make_unique<APF> (id (PID::fltEnvAmt), "Filter Sweep", NormalisableRange<float> (-2047.0f, 2047.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<APF> (id (PID::fltEnvTime), "Sweep Time", NormalisableRange<float> (10.0f, 5000.0f, 1.0f, 0.4f), 300.0f, withLabel ("ms")));

    // ---- Arpeggio
    layout.add (std::make_unique<APC> (id (PID::arpChord), "Arp Chord", Choices::arpChord, 0));
    layout.add (std::make_unique<API> (id (PID::arpSpeed), "Arp Speed", 1, 8, 1,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + (v == 1 ? " tick" : " ticks"); })));

    // ---- Wave table
    layout.add (std::make_unique<API> (id (PID::wtLength), "Wave Table Length", 0, PID::wtSteps, 0,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? String ("Off") : String (v) + " steps"; })));
    layout.add (std::make_unique<APB> (id (PID::wtLoop), "Wave Table Loop", false));
    layout.add (std::make_unique<API> (id (PID::wtSpeed), "Wave Table Speed", 1, 8, 1,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + (v == 1 ? " tick" : " ticks"); })));

    for (int i = 0; i < PID::wtSteps; ++i)
    {
        layout.add (std::make_unique<APC> (id (PID::wtWave (i)), "WT Step " + String (i + 1) + " Wave", Choices::wtWave, 2));
        layout.add (std::make_unique<API> (id (PID::wtPitch (i)), "WT Step " + String (i + 1) + " Pitch", -48, 48, 0,
            AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v); })));
    }

    return layout;
}
