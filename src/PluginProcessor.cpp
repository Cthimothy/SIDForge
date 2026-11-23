#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

SIDForgeProcessor::SIDForgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "SIDForge", createParameterLayout())
{
}

bool SIDForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void SIDForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    mono.assign ((size_t) std::max (samplesPerBlock, 64), 0.0f);
    engine.setParams (readParams());
    engine.prepare (sampleRate, samplesPerBlock);
    keyboardState.reset();
}

EngineParams SIDForgeProcessor::readParams() const
{
    auto f = [this] (const String& id) { return state.getRawParameterValue (id)->load(); };
    auto i = [&f] (const String& id) { return (int) std::lround (f (id)); };
    auto b = [&f] (const String& id) { return f (id) >= 0.5f; };

    EngineParams p;
    p.chip        = i (PID::chip);
    p.voiceMode   = i (PID::voiceMode);
    p.polyphony   = i (PID::polyphony);
    p.tickRate    = i (PID::tickRate);
    p.sidVolume   = i (PID::sidVolume);
    p.outGainDb   = f (PID::outGain);
    p.hardRestart = b (PID::hardRestart);
    p.glideMs     = f (PID::glide);
    p.bendRange   = i (PID::bendRange);

    p.tri   = b (PID::waveTri);
    p.saw   = b (PID::waveSaw);
    p.pulse = b (PID::wavePulse);
    p.noise = b (PID::waveNoise);
    p.transpose  = i (PID::transpose);
    p.fineCents  = f (PID::fine);
    p.pulseWidth = f (PID::pulseWidth);

    p.attack  = i (PID::attack);
    p.decay   = i (PID::decay);
    p.sustain = i (PID::sustain);
    p.release = i (PID::release);

    p.pwmDepth   = f (PID::pwmDepth);
    p.pwmSpeed   = f (PID::pwmSpeed);
    p.vibDepth   = f (PID::vibDepth);
    p.vibSpeed   = f (PID::vibSpeed);
    p.vibDelayMs = f (PID::vibDelay);

    p.filterOn     = b (PID::filterOn);
    p.filterMode   = i (PID::filterMode);
    p.cutoff       = i (PID::cutoff);
    p.resonance    = i (PID::resonance);
    p.fltLfoDepth  = f (PID::fltLfoDepth);
    p.fltLfoSpeed  = f (PID::fltLfoSpeed);
    p.fltEnvAmt    = f (PID::fltEnvAmt);
    p.fltEnvTimeMs = f (PID::fltEnvTime);

    p.arpChord = i (PID::arpChord);
    p.arpSpeed = i (PID::arpSpeed);

    p.wtLength = i (PID::wtLength);
    p.wtLoop   = b (PID::wtLoop);
    p.wtSpeed  = i (PID::wtSpeed);
    for (int s = 0; s < PID::wtSteps; ++s)
    {
        p.wtWave[(size_t) s]  = i (PID::wtWave (s));
        p.wtPitch[(size_t) s] = i (PID::wtPitch (s));
    }
    return p;
}

void SIDForgeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    engine.setParams (readParams());

    if ((int) mono.size() < n)
        mono.resize ((size_t) n);   // only if the host exceeds the announced block size

    engine.render (mono.data(), n, midi);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, mono.data(), n);
}

// ---------------------------------------------------------------------------
// Programs = factory presets (Bitwig and most hosts list these)
// ---------------------------------------------------------------------------
int SIDForgeProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

const String SIDForgeProcessor::getProgramName (int index)
{
    const auto& p = getFactoryPresets();
    return isPositiveAndBelow (index, (int) p.size()) ? p[(size_t) index].name : String();
}

void SIDForgeProcessor::setCurrentProgram (int index)
{
    if (! isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    applyFactoryPreset (state, index);
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
void SIDForgeProcessor::getStateInformation (MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("program", currentProgram.load(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void SIDForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            state.replaceState (tree);
        }
}

bool SIDForgeProcessor::savePatch (const File& file)
{
    if (auto xml = state.copyState().createXml())
        return xml->writeTo (file);
    return false;
}

bool SIDForgeProcessor::loadPatch (const File& file)
{
    if (auto xml = XmlDocument::parse (file))
        if (xml->hasTagName (state.state.getType()))
        {
            state.replaceState (ValueTree::fromXml (*xml));
            return true;
        }
    return false;
}

AudioProcessorEditor* SIDForgeProcessor::createEditor() { return new SIDForgeEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SIDForgeProcessor(); }
