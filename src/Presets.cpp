#include "Presets.h"
#include "Parameters.h"

using namespace PID;

namespace
{
    // Wave-table step waveform indices (see Choices::wtWave)
    enum { TRI = 0, SAW, PUL, NOI, ST, PT, PS, PST, OFF };

    std::vector<std::pair<juce::String, float>> wt (std::initializer_list<std::pair<int, int>> steps)
    {
        std::vector<std::pair<juce::String, float>> v;
        int i = 0;
        for (auto [wave, pitch] : steps)
        {
            v.push_back ({ wtWave (i), (float) wave });
            v.push_back ({ wtPitch (i), (float) pitch });
            ++i;
        }
        v.push_back ({ wtLength, (float) i });
        return v;
    }

    FactoryPreset make (juce::String name,
                        std::vector<std::pair<juce::String, float>> values,
                        std::vector<std::pair<juce::String, float>> extra = {})
    {
        values.insert (values.end(), extra.begin(), extra.end());
        return { std::move (name), std::move (values) };
    }
}

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        make ("Init (Pulse)", {}),

        make ("Classic PWM Lead", {
            { wavePulse, 1 }, { pulseWidth, 30 }, { pwmDepth, 20 }, { pwmSpeed, 0.7f },
            { attack, 0 }, { decay, 9 }, { sustain, 12 }, { release, 7 },
            { vibDepth, 30 }, { vibSpeed, 5.5f }, { vibDelay, 250 }, { glide, 60 } }),

        make ("Fat Filter Bass", {
            { wavePulse, 1 }, { waveSaw, 0 }, { pulseWidth, 40 }, { transpose, -12 },
            { attack, 0 }, { decay, 8 }, { sustain, 6 }, { release, 4 },
            { filterOn, 1 }, { filterMode, 0 }, { cutoff, 250 }, { resonance, 12 },
            { fltEnvAmt, 900 }, { fltEnvTime, 220 } }),

        make ("Triangle Bass", {
            { waveTri, 1 }, { wavePulse, 0 }, { transpose, -12 },
            { attack, 0 }, { decay, 6 }, { sustain, 10 }, { release, 3 } }),

        make ("Saw Sweep Lead", {
            { waveSaw, 1 }, { wavePulse, 0 },
            { attack, 1 }, { decay, 9 }, { sustain, 11 }, { release, 8 },
            { filterOn, 1 }, { filterMode, 0 }, { cutoff, 500 }, { resonance, 10 },
            { fltLfoDepth, 400 }, { fltLfoSpeed, 0.3f }, { vibDepth, 20 }, { vibDelay, 400 } }),

        make ("Major Chord Arp", {
            { wavePulse, 1 }, { pulseWidth, 25 }, { pwmDepth, 15 }, { pwmSpeed, 0.4f },
            { attack, 0 }, { decay, 9 }, { sustain, 10 }, { release, 6 },
            { arpChord, 3 }, { arpSpeed, 1 } }),

        make ("Minor Chord Arp", {
            { wavePulse, 1 }, { pulseWidth, 25 }, { pwmDepth, 15 }, { pwmSpeed, 0.4f },
            { attack, 0 }, { decay, 9 }, { sustain, 10 }, { release, 6 },
            { arpChord, 4 }, { arpSpeed, 1 } }),

        make ("Octave Arp Bass", {
            { waveSaw, 1 }, { wavePulse, 0 }, { transpose, -12 },
            { attack, 0 }, { decay, 7 }, { sustain, 8 }, { release, 4 },
            { arpChord, 1 }, { arpSpeed, 2 },
            { filterOn, 1 }, { cutoff, 700 }, { resonance, 9 } }),

        make ("Kick Drum",
            { { attack, 0 }, { decay, 8 }, { sustain, 0 }, { release, 8 }, { pulseWidth, 50 }, { wtSpeed, 1 } },
            wt ({ { NOI, 24 }, { PUL, 0 }, { PUL, -5 }, { PUL, -10 }, { TRI, -14 }, { TRI, -17 }, { TRI, -19 }, { TRI, -20 } })),

        make ("Snare Drum",
            { { attack, 0 }, { decay, 9 }, { sustain, 0 }, { release, 9 }, { pulseWidth, 50 }, { wtSpeed, 1 } },
            wt ({ { PUL, 12 }, { NOI, 30 }, { PUL, 2 }, { NOI, 28 }, { NOI, 26 }, { NOI, 25 } })),

        make ("Closed Hi-Hat", {
            { waveNoise, 1 }, { wavePulse, 0 }, { transpose, 24 },
            { attack, 0 }, { decay, 4 }, { sustain, 0 }, { release, 3 },
            { filterOn, 1 }, { filterMode, 2 }, { cutoff, 1500 }, { resonance, 4 } }),

        make ("Soft Poly Pad", {
            { voiceMode, 1 }, { polyphony, 1 },
            { wavePulse, 1 }, { waveTri, 0 }, { pulseWidth, 35 }, { pwmDepth, 25 }, { pwmSpeed, 0.25f },
            { attack, 9 }, { decay, 10 }, { sustain, 11 }, { release, 10 },
            { filterOn, 1 }, { filterMode, 0 }, { cutoff, 700 }, { resonance, 6 },
            { fltLfoDepth, 250 }, { fltLfoSpeed, 0.15f }, { vibDepth, 10 }, { vibDelay, 500 } }),

        make ("Poly Saw Stabs", {
            { voiceMode, 1 }, { polyphony, 1 },
            { waveSaw, 1 }, { wavePulse, 0 },
            { attack, 0 }, { decay, 8 }, { sustain, 4 }, { release, 6 },
            { filterOn, 1 }, { filterMode, 0 }, { cutoff, 600 }, { resonance, 10 },
            { fltEnvAmt, 800 }, { fltEnvTime, 300 } }),

        make ("Chip Bell", {
            { voiceMode, 1 }, { polyphony, 0 },
            { waveTri, 1 }, { wavePulse, 0 }, { transpose, 12 },
            { attack, 0 }, { decay, 10 }, { sustain, 0 }, { release, 10 },
            { vibDepth, 8 }, { vibDelay, 100 } }),

        make ("Laser Zap",
            { { attack, 0 }, { decay, 9 }, { sustain, 0 }, { release, 6 }, { wtSpeed, 1 }, { pulseWidth, 50 } },
            wt ({ { SAW, 24 }, { SAW, 18 }, { SAW, 12 }, { SAW, 6 }, { SAW, 0 }, { SAW, -6 }, { SAW, -12 }, { SAW, -18 } })),

        make ("Noise Sweep FX", {
            { waveNoise, 1 }, { wavePulse, 0 },
            { attack, 8 }, { decay, 10 }, { sustain, 8 }, { release, 11 },
            { filterOn, 1 }, { filterMode, 1 }, { cutoff, 200 }, { resonance, 15 },
            { fltLfoDepth, 900 }, { fltLfoSpeed, 0.2f } }),
    };
    return presets;
}

void applyFactoryPreset (juce::AudioProcessorValueTreeState& state, int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    // Everything back to default first...
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    // ...then the preset's own values.
    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* rp = state.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}
