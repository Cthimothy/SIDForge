#include "SidEngine.h"
#include "Parameters.h"
#include "sid.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr double twoPi = 6.283185307179586;

    // Arpeggio chord intervals, index-matched to Choices::arpChord.
    const std::vector<std::vector<int>> arpChords
    {
        { 0 },              // Off
        { 0, 12 },          // Octave
        { 0, 7, 12 },       // Power
        { 0, 4, 7 },        // Major
        { 0, 3, 7 },        // Minor
        { 0, 4, 7, 11 },    // Major 7
        { 0, 3, 7, 10 },    // Minor 7
        { 0, 4, 7, 10 },    // Dominant 7
        { 0, 5, 7 },        // Sus4
        { 0, 3, 6 },        // Diminished
        { 0, 4, 8 },        // Augmented
    };
    constexpr int arpHeldKeys = 11;

    // Wave-table step waveform -> SID control register waveform bits.
    constexpr int wtWaveBits[] { 0x10, 0x20, 0x40, 0x80, 0x30, 0x50, 0x60, 0x70, 0x00 };

    // Filter mode choice -> $D418 mode bits.
    constexpr int filterModeBits[] { 0x10, 0x20, 0x40, 0x50, 0x30, 0x60, 0x70 };

    double triangle (double phase)   // phase 0..1 -> -1..1
    {
        const double p = phase - std::floor (phase);
        return p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p;
    }
}

SidEngine::SidEngine()
{
    for (auto& c : chips)
        c.sid = std::make_unique<reSID::SID>();
}

SidEngine::~SidEngine() = default;

void SidEngine::prepare (double sr, int maxBlockSize)
{
    sampleRate = sr;
    maxBlock = std::max (maxBlockSize, 64);

    for (auto& c : chips)
    {
        c.buffer.assign ((size_t) maxBlock, 0);
        c.sid->set_chip_model (params.chip == 1 ? reSID::MOS8580 : reSID::MOS6581);

        // Highest quality first; fall back if the host sample rate is unusual.
        if (! c.sid->set_sampling_parameters (palClock, reSID::SAMPLE_RESAMPLE, sampleRate))
            c.sid->set_sampling_parameters (palClock, reSID::SAMPLE_INTERPOLATE, sampleRate);
    }

    resetChips();
}

void SidEngine::resetChips()
{
    for (auto& c : chips)
    {
        c.sid->reset();
        c.shadow.fill (-1);
        c.sweepPos = 0.0;
        c.lfoPhase = 0.0;
    }

    for (auto& v : voices)
        v = Voice();

    heldNotes.clear();
    globalTickCountdown = 0.0;
    paramsInitialised = false;
}

void SidEngine::setParams (const EngineParams& p)
{
    params = p;

    if (paramsInitialised)
    {
        if (p.chip != lastParams.chip)
            for (auto& c : chips)
                c.sid->set_chip_model (p.chip == 1 ? reSID::MOS8580 : reSID::MOS6581);

        if (p.voiceMode != lastParams.voiceMode || p.polyphony != lastParams.polyphony)
            allNotesOff();
    }
    else
    {
        for (auto& c : chips)
            c.sid->set_chip_model (p.chip == 1 ? reSID::MOS8580 : reSID::MOS6581);
    }

    lastParams = p;
    paramsInitialised = true;
}

int SidEngine::numActiveChips() const  { return params.voiceMode == 0 ? 1 : juce::jlimit (1, maxChips, params.polyphony + 1); }
int SidEngine::numActiveVoices() const { return params.voiceMode == 0 ? 1 : numActiveChips() * 3; }

void SidEngine::writeReg (int chip, int reg, int value, bool force)
{
    auto& c = chips[(size_t) chip];
    if (force || c.shadow[(size_t) reg] != value)
    {
        c.sid->write ((reSID::reg8) reg, (reSID::reg8) value);
        c.shadow[(size_t) reg] = value;
    }
}

void SidEngine::allNotesOff()
{
    for (int i = 0; i < (int) voices.size(); ++i)
    {
        auto& v = voices[(size_t) i];
        v.keyDown = v.sustained = false;
        if (v.gate || v.pendingGate)
            releaseVoice (i);
    }
    heldNotes.clear();
}

// ---------------------------------------------------------------------------
// MIDI
// ---------------------------------------------------------------------------
void SidEngine::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        pitchBend = (m.getPitchWheelValue() - 8192) / 8192.0;
    else if (m.isControllerOfType (1))
        modWheel = m.getControllerValue() / 127.0;
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        for (int i = 0; i < numActiveVoices(); ++i)
            if (voices[(size_t) i].sustained)
            {
                voices[(size_t) i].sustained = false;
                releaseVoice (i);
            }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        allNotesOff();
}

void SidEngine::noteOn (int note)
{
    if (params.voiceMode == 0)   // ---- Mono: last-note priority, legato glide
    {
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
        heldNotes.push_back (note);

        auto& v = voices[0];
        trigger (0, note, v.gate && v.keyDown);
        return;
    }

    // ---- Poly
    const int n = numActiveVoices();
    int chosen = -1;

    for (int i = 0; i < n && chosen < 0; ++i)          // same note already sounding: retrigger it
        if (voices[(size_t) i].note == note && voices[(size_t) i].gate)
            chosen = i;

    if (chosen < 0)                                     // oldest released voice
    {
        uint64_t best = UINT64_MAX;
        for (int i = 0; i < n; ++i)
            if (! voices[(size_t) i].gate && ! voices[(size_t) i].pendingGate && voices[(size_t) i].age < best)
                best = voices[(size_t) i].age, chosen = i;
    }

    if (chosen < 0)                                     // steal the oldest note
    {
        uint64_t best = UINT64_MAX;
        for (int i = 0; i < n; ++i)
            if (voices[(size_t) i].age < best)
                best = voices[(size_t) i].age, chosen = i;
    }

    trigger (chosen, note, false);
}

void SidEngine::noteOff (int note)
{
    if (params.voiceMode == 0)
    {
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
        auto& v = voices[0];

        if (v.note != note || ! v.keyDown)
            return;

        if (! heldNotes.empty())
        {
            trigger (0, heldNotes.back(), true);        // fall back to the previous held key
            return;
        }

        v.keyDown = false;
        if (sustainPedal) v.sustained = true;
        else              releaseVoice (0);
        return;
    }

    for (int i = 0; i < numActiveVoices(); ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.note == note && v.keyDown)
        {
            v.keyDown = false;
            if (sustainPedal) v.sustained = true;
            else              releaseVoice (i);
        }
    }
}

// ---------------------------------------------------------------------------
// Voices
// ---------------------------------------------------------------------------
void SidEngine::trigger (int i, int note, bool legato)
{
    auto& v = voices[(size_t) i];
    const double tickHz = tickRateHz (params.tickRate);
    const int previousNote = v.note;

    v.note = note;
    v.keyDown = true;
    v.sustained = false;
    v.age = ++ageCounter;

    if (legato)
    {
        const int total = (int) std::lround (params.glideMs / 1000.0 * tickHz);
        if (total > 0 && previousNote >= 0)
        {
            v.glideFrom = v.currentPitch;
            v.glideTicksTotal = v.glideTicksLeft = total;
        }
        else
        {
            v.currentPitch = note;
            v.glideTicksLeft = 0;
        }
        applyVoice (i);
        return;
    }

    v.arpPos = v.arpTick = 0;
    v.wtPos = v.wtTick = 0;
    v.ticksSinceTrigger = 0;
    v.vibPhase = 0.0;
    v.glideTicksLeft = 0;
    v.currentPitch = note;
    v.tickCountdown = sampleRate / tickHz;

    const int chip = i / 3;
    chips[(size_t) chip].sweepPos = 1.0;
    applyFilter (chip);

    // Hard restart: if the envelope is still sounding, force it down quickly
    // before re-gating. This dodges the SID's notorious "ADSR bug" where a
    // retriggered note sometimes stays silent.
    bool sounding = v.gate;
    if (! sounding)
    {
        const auto state = chips[(size_t) chip].sid->read_state();
        sounding = state.envelope_counter[i % 3] != 0;
    }

    if (params.hardRestart && sounding)
    {
        const int base = (i % 3) * 7;
        v.gate = false;
        v.pendingGate = true;
        v.gateCountdown = sampleRate * 0.008;
        writeReg (chip, base + 5, 0x00);
        writeReg (chip, base + 6, 0x00);
        applyVoice (i);
    }
    else
    {
        openGate (i);
    }
}

void SidEngine::openGate (int i)
{
    auto& v = voices[(size_t) i];
    v.pendingGate = false;
    v.gate = true;
    v.tickCountdown = sampleRate / tickRateHz (params.tickRate);
    applyVoice (i);     // writes ADSR, then control register with gate bit
}

void SidEngine::releaseVoice (int i)
{
    auto& v = voices[(size_t) i];
    v.gate = false;
    v.pendingGate = false;
    v.keyDown = false;
    applyVoice (i);
}

void SidEngine::tickVoice (int i)
{
    auto& v = voices[(size_t) i];
    const double tickHz = tickRateHz (params.tickRate);

    ++v.ticksSinceTrigger;

    if (v.glideTicksLeft > 0)
    {
        --v.glideTicksLeft;
        const double t = (double) v.glideTicksLeft / (double) v.glideTicksTotal;
        v.currentPitch = v.note + (v.glideFrom - v.note) * t;
    }
    else
    {
        v.currentPitch = v.note;
    }

    if (++v.arpTick >= params.arpSpeed)
    {
        v.arpTick = 0;
        ++v.arpPos;
    }

    if (params.wtLength > 0 && ++v.wtTick >= params.wtSpeed)
    {
        v.wtTick = 0;
        if (v.wtPos < params.wtLength - 1) ++v.wtPos;
        else if (params.wtLoop)            v.wtPos = 0;
    }

    if (v.ticksSinceTrigger * 1000.0 / tickHz >= params.vibDelayMs)
        v.vibPhase += params.vibSpeed / tickHz;

    v.pwmPhase += params.pwmSpeed / tickHz;

    applyVoice (i);
}

int SidEngine::waveBits (const Voice& v) const
{
    if (params.wtLength > 0)
        return wtWaveBits[juce::jlimit (0, 8, params.wtWave[(size_t) juce::jlimit (0, 7, v.wtPos)])];

    // Noise combined with other waveforms locks up the real chip's noise
    // generator, so noise is played on its own.
    if (params.noise)
        return 0x80;

    return (params.tri ? 0x10 : 0) | (params.saw ? 0x20 : 0) | (params.pulse ? 0x40 : 0);
}

double SidEngine::voicePitch (Voice& v) const
{
    double pitch = v.currentPitch + params.transpose + params.fineCents / 100.0
                 + pitchBend * params.bendRange;

    if (params.arpChord == arpHeldKeys)
    {
        if (params.voiceMode == 0 && heldNotes.size() > 1)
        {
            auto sorted = heldNotes;
            std::sort (sorted.begin(), sorted.end());
            pitch += sorted[(size_t) v.arpPos % sorted.size()] - v.note;
        }
    }
    else if (params.arpChord > 0)
    {
        const auto& chord = arpChords[(size_t) juce::jlimit (0, (int) arpChords.size() - 1, params.arpChord)];
        pitch += chord[(size_t) v.arpPos % chord.size()];
    }

    if (params.wtLength > 0)
        pitch += params.wtPitch[(size_t) juce::jlimit (0, 7, v.wtPos)];

    const double vibCents = params.vibDepth + modWheel * 50.0;
    if (vibCents > 0.0 && v.ticksSinceTrigger * 1000.0 / tickRateHz (params.tickRate) >= params.vibDelayMs)
        pitch += vibCents / 100.0 * std::sin (twoPi * v.vibPhase);

    return pitch;
}

void SidEngine::applyVoice (int i)
{
    auto& v = voices[(size_t) i];
    if (v.note < 0)
        return;

    const int chip = i / 3;
    const int base = (i % 3) * 7;

    // Frequency: Fout = Fn * Fclk / 16777216
    const double hz = 440.0 * std::pow (2.0, (voicePitch (v) - 69.0) / 12.0);
    const int freq = juce::jlimit (0, 65535, (int) std::lround (hz * 16777216.0 / palClock));
    writeReg (chip, base + 0, freq & 0xff);
    writeReg (chip, base + 1, freq >> 8);

    // Pulse width with PWM LFO
    const double pwPct = juce::jlimit (1.0, 99.0, params.pulseWidth + params.pwmDepth * triangle (v.pwmPhase));
    const int pw = (int) std::lround (pwPct / 100.0 * 4095.0);
    writeReg (chip, base + 2, pw & 0xff);
    writeReg (chip, base + 3, pw >> 8);

    if (! v.pendingGate)
    {
        writeReg (chip, base + 5, (params.attack << 4) | params.decay);
        writeReg (chip, base + 6, (params.sustain << 4) | params.release);
    }

    writeReg (chip, base + 4, waveBits (v) | (v.gate ? 0x01 : 0x00));
}

// ---------------------------------------------------------------------------
// Filter (per chip, shared by its 3 voices just like the real thing)
// ---------------------------------------------------------------------------
void SidEngine::tickChip (int chip)
{
    auto& c = chips[(size_t) chip];
    const double tickHz = tickRateHz (params.tickRate);

    c.sweepPos = std::max (0.0, c.sweepPos - 1000.0 / (tickHz * std::max (1.0f, params.fltEnvTimeMs)));
    c.lfoPhase += params.fltLfoSpeed / tickHz;
    applyFilter (chip);
}

void SidEngine::applyFilter (int chip)
{
    auto& c = chips[(size_t) chip];
    const double cut = params.cutoff
                     + params.fltLfoDepth * std::sin (twoPi * c.lfoPhase)
                     + params.fltEnvAmt * c.sweepPos;
    const int fc = juce::jlimit (0, 2047, (int) std::lround (cut));

    writeReg (chip, 0x15, fc & 0x07);
    writeReg (chip, 0x16, fc >> 3);
    writeReg (chip, 0x17, (params.resonance << 4) | (params.filterOn ? 0x07 : 0x00));
    writeReg (chip, 0x18, filterModeBits[juce::jlimit (0, 6, params.filterMode)] | juce::jlimit (0, 15, params.sidVolume));
}

// ---------------------------------------------------------------------------
// Audio
// ---------------------------------------------------------------------------
void SidEngine::render (float* out, int numSamples, const juce::MidiBuffer& midi)
{
    const int nChips  = numActiveChips();
    const int nVoices = numActiveVoices();
    const double samplesPerTick = sampleRate / tickRateHz (params.tickRate);
    const float gain = juce::Decibels::decibelsToGain (params.outGainDb) / 32768.0f / std::sqrt ((float) nChips);

    auto it = midi.begin();
    int pos = 0;

    while (pos < numSamples)
    {
        // 1. Fire everything due at this sample position.
        while (it != midi.end() && (*it).samplePosition <= pos)
        {
            handleMidi ((*it).getMessage());
            ++it;
        }

        if (globalTickCountdown <= 0.0)
        {
            globalTickCountdown += samplesPerTick;
            for (int c = 0; c < nChips; ++c)
                tickChip (c);
        }

        for (int i = 0; i < nVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.pendingGate && v.gateCountdown <= 0.0)
                openGate (i);
            else if (v.note >= 0 && ! v.pendingGate && v.tickCountdown <= 0.0)
            {
                v.tickCountdown += samplesPerTick;
                tickVoice (i);
            }
        }

        // 2. Find how far we can render before the next event.
        double next = globalTickCountdown;
        for (int i = 0; i < nVoices; ++i)
        {
            const auto& v = voices[(size_t) i];
            if (v.pendingGate)        next = std::min (next, v.gateCountdown);
            else if (v.note >= 0)     next = std::min (next, v.tickCountdown);
        }

        int seg = std::max (1, (int) std::ceil (next));
        if (it != midi.end())
            seg = std::min (seg, std::max (1, (*it).samplePosition - pos));
        seg = std::min ({ seg, numSamples - pos, maxBlock });

        // 3. Clock the chips.
        std::fill (out + pos, out + pos + seg, 0.0f);
        for (int c = 0; c < nChips; ++c)
        {
            auto& chip = chips[(size_t) c];
            int done = 0;
            while (done < seg)
            {
                reSID::cycle_count dt = (reSID::cycle_count) ((seg - done) * (palClock / sampleRate)) + 64;
                const int got = chip.sid->clock (dt, chip.buffer.data() + done, seg - done);
                if (got <= 0) break;
                done += got;
            }
            for (int k = 0; k < done; ++k)
                out[pos + k] += chip.buffer[(size_t) k] * gain;
        }

        // 4. Advance timers.
        globalTickCountdown -= seg;
        for (int i = 0; i < nVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.pendingGate)    v.gateCountdown -= seg;
            else if (v.note >= 0) v.tickCountdown -= seg;
        }

        pos += seg;
    }

    // Leftover MIDI at the very end of the block.
    for (; it != midi.end(); ++it)
        handleMidi ((*it).getMessage());
}
