// Loads a built plugin binary (VST3) the way a DAW does, plays notes, reports output level.
// Usage: SIDForgeHostTest <path to .vst3> [sampleRate] [blockSize]
#include <juce_audio_processors/juce_audio_processors.h>

using namespace juce;

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("usage: SIDForgeHostTest <plugin.vst3> [sr] [block]\n"); return 2; }

    const String path = argv[1];
    const double sr   = argc > 2 ? String (argv[2]).getDoubleValue() : 48000.0;
    const int block   = argc > 3 ? String (argv[3]).getIntValue() : 256;

    AudioPluginFormatManager fm;
    addDefaultFormatsToManager (fm);

    OwnedArray<PluginDescription> descs;
    for (auto* f : fm.getFormats())
        if (f->fileMightContainThisPluginType (path))
            f->findAllTypesForFile (descs, path);

    if (descs.isEmpty()) { std::printf ("No plugin found in %s\n", path.toRawUTF8()); return 1; }
    std::printf ("Found: %s (%s), %d in / %d out\n", descs[0]->name.toRawUTF8(), descs[0]->pluginFormatName.toRawUTF8(),
                 descs[0]->numInputChannels, descs[0]->numOutputChannels);

    String err;
    auto plugin = fm.createPluginInstance (*descs[0], sr, block, err);
    if (! plugin) { std::printf ("Load failed: %s\n", err.toRawUTF8()); return 1; }

    std::printf ("Buses: in %d, out %d, total out channels %d\n",
                 plugin->getBusCount (true), plugin->getBusCount (false), plugin->getTotalNumOutputChannels());

    plugin->setPlayConfigDetails (0, 2, sr, block);
    plugin->prepareToPlay (sr, block);

    const int total = (int) (sr * 2.0);
    float peak = 0.0f;
    AudioBuffer<float> buf (jmax (2, plugin->getTotalNumOutputChannels()), block);

    for (int pos = 0; pos < total; pos += block)
    {
        buf.clear();
        MidiBuffer midi;
        if (pos == 0)                               midi.addEvent (MidiMessage::noteOn (1, 60, (uint8) 100), 10);
        if (pos <= sr && sr < pos + block)          midi.addEvent (MidiMessage::noteOff (1, 60), (int) sr - pos);
        plugin->processBlock (buf, midi);
        peak = jmax (peak, buf.getMagnitude (0, block));
    }

    std::printf ("Peak output: %.4f  -> %s\n", peak, peak > 0.01f ? "SOUND" : "SILENT");
    plugin->releaseResources();
    return peak > 0.01f ? 0 : 1;
}
