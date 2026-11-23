// Offline smoke test: renders every factory preset to a WAV file and prints
// peak/RMS levels and render speed. Usage: SIDForgeRender <output folder>
#include <juce_audio_formats/juce_audio_formats.h>
#include "../src/PluginProcessor.h"
#include "../src/Presets.h"
#include "../src/Parameters.h"

using namespace juce;

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                 : File::getCurrentWorkingDirectory().getChildFile ("renders");
    outDir.createDirectory();

    constexpr double sr = 48000.0;
    constexpr int block = 512;
    constexpr int totalSamples = (int) (sr * 3.0);

    SIDForgeProcessor proc;
    const auto& presets = getFactoryPresets();
    int failures = 0;

    for (int p = 0; p < (int) presets.size(); ++p)
    {
        proc.setCurrentProgram (p);
        proc.prepareToPlay (sr, block);

        const bool poly = proc.state.getRawParameterValue (PID::voiceMode)->load() > 0.5f;

        // Pattern: 4 short notes (retrigger test), then a held note/chord.
        MidiBuffer events;
        const int notes[] { 48, 55, 60, 48 };
        for (int i = 0; i < 4; ++i)
        {
            const int t = (int) (i * 0.25 * sr);
            events.addEvent (MidiMessage::noteOn (1, notes[i], (uint8) 100), t);
            events.addEvent (MidiMessage::noteOff (1, notes[i]), t + (int) (0.18 * sr));
        }
        const int chordStart = (int) (1.1 * sr), chordEnd = (int) (2.3 * sr);
        for (int n : poly ? std::vector<int> { 60, 64, 67 } : std::vector<int> { 60 })
        {
            events.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), chordStart);
            events.addEvent (MidiMessage::noteOff (1, n), chordEnd);
        }

        AudioBuffer<float> out (2, totalSamples);
        AudioBuffer<float> buf (2, block);
        const auto t0 = Time::getHighResolutionTicks();

        for (int pos = 0; pos < totalSamples; pos += block)
        {
            const int n = std::min (block, totalSamples - pos);
            buf.setSize (2, n, false, false, true);
            buf.clear();
            MidiBuffer midi;
            for (const auto m : events)
                if (m.samplePosition >= pos && m.samplePosition < pos + n)
                    midi.addEvent (m.getMessage(), m.samplePosition - pos);
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, pos, buf, ch, 0, n);
        }

        const double secs = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);
        const float peak = out.getMagnitude (0, 0, totalSamples);
        const float rms  = out.getRMSLevel (0, 0, totalSamples);
        // Each of the first 4 notes should be audible (checks retrigger / hard restart).
        int silentNotes = 0;
        for (int i = 0; i < 4; ++i)
            if (out.getMagnitude (0, (int) (i * 0.25 * sr), (int) (0.18 * sr)) < 0.01f)
                ++silentNotes;

        const bool ok = peak > 0.02f && peak <= 1.0f && silentNotes == 0 && std::isfinite (rms);
        failures += ok ? 0 : 1;

        std::printf ("%-2d %-20s peak %.3f  rms %.3f  silent notes %d  speed %5.1fx realtime  %s\n",
                     p, presets[(size_t) p].name.toRawUTF8(), peak, rms, silentNotes,
                     3.0 / secs, ok ? "OK" : "CHECK");

        auto file = outDir.getChildFile (String (p).paddedLeft ('0', 2) + " " + presets[(size_t) p].name + ".wav");
        file.deleteFile();
        WavAudioFormat wav;
        if (auto stream = std::unique_ptr<OutputStream> (file.createOutputStream()))
            if (auto writer = wav.createWriterFor (stream, AudioFormatWriterOptions{}.withSampleRate (sr)
                                                                                     .withNumChannels (2)
                                                                                     .withBitsPerSample (16)))
                writer->writeFromAudioSampleBuffer (out, 0, totalSamples);
    }

    // Snapshot of the editor UI (preset 0 and the Kick Drum, to show the wave table lit up)
    for (int p : { 0, 8 })
    {
        proc.setCurrentProgram (p);
        std::unique_ptr<AudioProcessorEditor> editor (proc.createEditor());
        editor->setVisible (true);
        if (auto* t = dynamic_cast<Timer*> (editor.get())) t->stopTimer();
        auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        auto file = outDir.getChildFile ("ui_preset" + String (p) + ".png");
        file.deleteFile();
        if (auto os = file.createOutputStream())
            PNGImageFormat().writeImageToStream (img, *os);
    }

    std::printf ("\n%d preset(s) need checking. WAVs in %s\n", failures, outDir.getFullPathName().toRawUTF8());
    return failures == 0 ? 0 : 1;
}
