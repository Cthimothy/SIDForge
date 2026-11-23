#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Built-in factory sounds. Each preset starts from the default value of
// every parameter and overrides only what it lists (real-world values,
// e.g. attack = 3, cutoff = 600, waveTri = 1).
struct FactoryPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState& state, int index);
