#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

// ===========================================================================
// Look and feel
// ===========================================================================
C64LookAndFeel::C64LookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, C64::blue);
    setColour (Label::textColourId, C64::lightBlue.brighter (0.6f));
    setColour (Slider::textBoxTextColourId, C64::white);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, C64::blue.darker (0.4f));
    setColour (Slider::trackColourId, C64::cyan);
    setColour (Slider::backgroundColourId, C64::blue.darker (0.5f));
    setColour (Slider::thumbColourId, C64::white);
    setColour (ComboBox::backgroundColourId, C64::blue.darker (0.4f));
    setColour (ComboBox::textColourId, C64::white);
    setColour (ComboBox::outlineColourId, C64::lightBlue);
    setColour (ComboBox::arrowColourId, C64::cyan);
    setColour (PopupMenu::backgroundColourId, C64::blue.darker (0.3f));
    setColour (PopupMenu::textColourId, C64::white);
    setColour (PopupMenu::highlightedBackgroundColourId, C64::lightBlue);
    setColour (PopupMenu::highlightedTextColourId, C64::white);
    setColour (TextButton::buttonColourId, C64::lightBlue);
    setColour (TextButton::textColourOffId, C64::white);
    setColour (TooltipWindow::backgroundColourId, C64::black);
    setColour (TooltipWindow::textColourId, C64::green);
    setColour (TooltipWindow::outlineColourId, C64::lightBlue);
}

Font C64LookAndFeel::mono (float size, bool bold)
{
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), size, bold ? Font::bold : Font::plain));
}

Font C64LookAndFeel::getLabelFont (Label&)                 { return mono (13.0f); }
Font C64LookAndFeel::getComboBoxFont (ComboBox&)           { return mono (13.0f); }
Font C64LookAndFeel::getPopupMenuFont()                    { return mono (14.0f); }
Font C64LookAndFeel::getTextButtonFont (TextButton&, int)  { return mono (14.0f); }

void C64LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, Slider& s)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    // Track
    Path track;
    track.addCentredArc (centre.x, centre.y, radius - 2, radius - 2, 0, startAngle, endAngle, true);
    g.setColour (C64::blue.darker (0.6f).withAlpha (alpha));
    g.strokePath (track, PathStrokeType (4.0f));

    Path value;
    value.addCentredArc (centre.x, centre.y, radius - 2, radius - 2, 0, startAngle, angle, true);
    g.setColour (C64::cyan.withAlpha (alpha));
    g.strokePath (value, PathStrokeType (4.0f));

    // Body
    const float body = radius - 7;
    g.setColour (C64::lightBlue.withAlpha (alpha));
    g.fillEllipse (centre.x - body, centre.y - body, body * 2, body * 2);

    // Pointer
    Path p;
    p.addRectangle (-1.5f, -body, 3.0f, body * 0.6f);
    g.setColour (C64::white.withAlpha (alpha));
    g.fillPath (p, AffineTransform::rotation (angle).translated (centre));
}

void C64LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const float alpha = b.isEnabled() ? 1.0f : 0.4f;

    g.setColour ((on ? C64::cyan : C64::blue.darker (0.4f)).withAlpha (alpha));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour ((highlighted ? C64::white : C64::lightBlue).withAlpha (alpha));
    g.drawRoundedRectangle (r, 3.0f, 1.5f);

    g.setColour ((on ? C64::blue : C64::white).withAlpha (alpha));
    g.setFont (mono (13.0f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), Justification::centred, 1);
}

// ===========================================================================
// Editor
// ===========================================================================
SIDForgeEditor::SIDForgeEditor (SIDForgeProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    // ---- Header: presets + global settings
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { selectPreset (presetBox.getSelectedId() - 1); };
    presetBox.setTooltip ("Factory sounds. Pick one as a starting point, then tweak.");
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { selectPreset ((proc.getCurrentProgram() - 1 + proc.getNumPrograms()) % proc.getNumPrograms()); };
    nextButton.onClick = [this] { selectPreset ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    saveButton.onClick = [this] { savePatch(); };
    loadButton.onClick = [this] { loadPatch(); };
    saveButton.setTooltip ("Save this sound as a .sidpatch file");
    loadButton.setTooltip ("Load a .sidpatch file");
    for (auto* b : { &prevButton, &nextButton, &saveButton, &loadButton })
        addAndMakeVisible (b);

    choice (PID::chip, "CHIP", Choices::chip, "6581: the original, gritty filter. 8580: cleaner, brighter later model.");
    choice (PID::voiceMode, "MODE", Choices::voiceMode, "Mono: one note at a time with glide (classic C64 leads/bass). Poly: chords.");
    choice (PID::polyphony, "POLYPHONY", Choices::polyphony, "Each SID chip has 3 voices. More notes = more emulated chips.");
    choice (PID::tickRate, "TICK RATE", Choices::tickRate, "How often arps, wave tables and vibrato update. 50 Hz = authentic PAL C64 speed.");

    // ---- Oscillator
    toggle (PID::waveTri, "TRI", "Triangle: soft, flute-like");
    toggle (PID::waveSaw, "SAW", "Sawtooth: bright, buzzy");
    toggle (PID::wavePulse, "PULSE", "Pulse: hollow/square, the classic C64 sound");
    toggle (PID::waveNoise, "NOISE", "Noise: drums, hats, effects (always plays on its own)");
    knob (PID::pulseWidth, "WIDTH", "Pulse width. 50% = square wave");
    knob (PID::transpose, "TRANSP", "Transpose in semitones");
    knob (PID::fine, "FINE", "Fine tune in cents");
    knob (PID::glide, "GLIDE", "Portamento between overlapping notes (Mono mode)");

    // ---- Envelope
    knob (PID::attack, "ATTACK", "SID attack setting 0-15");
    knob (PID::decay, "DECAY", "SID decay setting 0-15");
    knob (PID::sustain, "SUSTAIN", "SID sustain level 0-15");
    knob (PID::release, "RELEASE", "SID release setting 0-15");

    // ---- Filter
    toggle (PID::filterOn, "FILTER ON", "Send the voices through the SID's analog filter");
    choice (PID::filterMode, {}, Choices::filterMode, "Filter type");
    knob (PID::cutoff, "CUTOFF", "Filter cutoff (11-bit SID value)");
    knob (PID::resonance, "RESO", "Filter resonance 0-15");
    knob (PID::fltEnvAmt, "SWEEP", "Filter sweep on each new note: + opens then closes, - closes then opens");
    knob (PID::fltEnvTime, "SWP TIME", "How long the filter sweep takes");
    knob (PID::fltLfoDepth, "LFO AMT", "Slow filter wobble amount");
    knob (PID::fltLfoSpeed, "LFO SPD", "Filter wobble speed");

    // ---- Modulation
    knob (PID::pwmDepth, "PWM AMT", "Pulse width modulation: the moving, chorused C64 lead sound");
    knob (PID::pwmSpeed, "PWM SPD", "Pulse width modulation speed");
    knob (PID::vibDepth, "VIB AMT", "Vibrato depth in cents (the mod wheel adds more)");
    knob (PID::vibSpeed, "VIB SPD", "Vibrato speed");
    knob (PID::vibDelay, "VIB DLY", "Time before vibrato kicks in");

    // ---- Arpeggio
    choice (PID::arpChord, "CHORD", Choices::arpChord,
            "Classic C64 chord arpeggio: one key plays a fast-cycling chord. 'Held keys' cycles the keys you hold (Mono mode).");
    knob (PID::arpSpeed, "SPEED", "Ticks per arp step (1 = fastest)");

    // ---- Output
    knob (PID::sidVolume, "SID VOL", "The SID's master volume register 0-15");
    knob (PID::outGain, "GAIN", "Output gain");
    knob (PID::bendRange, "BEND", "Pitch bend range in semitones");
    toggle (PID::hardRestart, "HARD RESTART",
            "Fades the old note out ~8 ms before retriggering so fast notes never get stuck silent (the SID 'ADSR bug'). Turn off for zero latency.");

    // ---- Wave table
    knob (PID::wtLength, "STEPS", "Wave table length. Off = use the oscillator waveform buttons above.");
    knob (PID::wtSpeed, "SPEED", "Ticks per wave table step");
    toggle (PID::wtLoop, "LOOP", "Loop the wave table instead of holding the last step");
    for (int i = 0; i < PID::wtSteps; ++i)
    {
        choice (PID::wtWave (i), {}, Choices::wtWave, "Waveform for step " + String (i + 1));
        auto& k = knob (PID::wtPitch (i), {}, "Pitch offset for step " + String (i + 1) + " in semitones",
                        Slider::LinearVertical);
        k.slider.setColour (Slider::trackColourId, C64::yellow);
    }
    wtHint.setText ("Each note steps through these waveforms + pitches, one per tick. Great for drums and zaps.",
                    dontSendNotification);
    wtHint.setJustificationType (Justification::topLeft);
    wtHint.setFont (C64LookAndFeel::mono (12.0f, false));
    addAndMakeVisible (wtHint);

    // ---- Keyboard
    keyboard.setAvailableRange (12, 108);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (18.0f);
    keyboard.setColour (MidiKeyboardComponent::keyDownOverlayColourId, C64::cyan);
    keyboard.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, C64::lightBlue.withAlpha (0.5f));
    addAndMakeVisible (keyboard);

    setSize (1120, 790);
    startTimerHz (15);
    timerCallback();
}

SIDForgeEditor::~SIDForgeEditor()
{
    setLookAndFeel (nullptr);
}

SIDForgeEditor::Knob& SIDForgeEditor::knob (const String& id, const String& text, const String& tip,
                                            Slider::SliderStyle style)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (style);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 62, 18);
    k->slider.setTooltip (tip);
    k->attachment = std::make_unique<APVTS::SliderAttachment> (proc.state, id, k->slider);
    addAndMakeVisible (k->slider);

    if (text.isNotEmpty())
    {
        k->label.setText (text, dontSendNotification);
        k->label.setJustificationType (Justification::centred);
        addAndMakeVisible (k->label);
    }
    auto& ref = *k;
    knobs[id] = std::move (k);
    return ref;
}

SIDForgeEditor::Toggle& SIDForgeEditor::toggle (const String& id, const String& text, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (text);
    t->button.setTooltip (tip);
    t->attachment = std::make_unique<APVTS::ButtonAttachment> (proc.state, id, t->button);
    addAndMakeVisible (t->button);
    auto& ref = *t;
    toggles[id] = std::move (t);
    return ref;
}

SIDForgeEditor::Choice& SIDForgeEditor::choice (const String& id, const String& text,
                                                const StringArray& items, const String& tip)
{
    auto c = std::make_unique<Choice>();
    c->box.addItemList (items, 1);
    c->box.setTooltip (tip);
    c->attachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.state, id, c->box);
    addAndMakeVisible (c->box);
    if (text.isNotEmpty())
    {
        c->label.setText (text, dontSendNotification);
        c->label.attachToComponent (&c->box, false);
        c->label.setFont (C64LookAndFeel::mono (12.0f));
    }
    auto& ref = *c;
    choices[id] = std::move (c);
    return ref;
}

// ---------------------------------------------------------------------------
void SIDForgeEditor::selectPreset (int index)
{
    if (! isPositiveAndBelow (index, proc.getNumPrograms()))
        return;
    proc.setCurrentProgram (index);
    presetBox.setSelectedId (index + 1, dontSendNotification);
}

File SIDForgeEditor::patchFolder() const
{
    auto dir = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("SIDForge Patches");
    dir.createDirectory();
    return dir;
}

void SIDForgeEditor::savePatch()
{
    chooser = std::make_unique<FileChooser> ("Save SID patch", patchFolder().getChildFile ("My Sound.sidpatch"), "*.sidpatch");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == File()) return;
                              if (! proc.savePatch (f.withFileExtension ("sidpatch")))
                                  AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "SIDForge", "Could not save the patch.");
                          });
}

void SIDForgeEditor::loadPatch()
{
    chooser = std::make_unique<FileChooser> ("Load SID patch", patchFolder(), "*.sidpatch");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == File()) return;
                              if (! proc.loadPatch (f))
                                  AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "SIDForge", "That file is not a SIDForge patch.");
                          });
}

void SIDForgeEditor::timerCallback()
{
    auto value = [this] (const char* id) { return (int) std::lround (proc.state.getRawParameterValue (id)->load()); };

    const bool poly = value (PID::voiceMode) == 1;
    choices[PID::polyphony]->box.setEnabled (poly);
    knobs[PID::glide]->slider.setEnabled (! poly);

    const int wtLen = value (PID::wtLength);
    for (auto* id : { PID::waveTri, PID::waveSaw, PID::wavePulse, PID::waveNoise })
        toggles[id]->button.setAlpha (wtLen > 0 ? 0.35f : 1.0f);

    for (int i = 0; i < PID::wtSteps; ++i)
    {
        const float a = i < wtLen ? 1.0f : 0.35f;
        choices[PID::wtWave (i)]->box.setAlpha (a);
        knobs[PID::wtPitch (i)]->slider.setAlpha (a);
    }

    if (wtLen != lastWtLen)
    {
        lastWtLen = wtLen;
        repaint();
    }

    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------
Rectangle<int> SIDForgeEditor::section (Rectangle<int> area, const String& title)
{
    sections.push_back ({ area, title });
    return area.reduced (8).withTrimmedTop (18);
}

void SIDForgeEditor::placeKnobs (Rectangle<int> area, std::initializer_list<const char*> ids)
{
    const int w = area.getWidth() / (int) ids.size();
    for (auto* id : ids)
    {
        auto cell = area.removeFromLeft (w);
        auto& k = *knobs[id];
        k.label.setBounds (cell.removeFromTop (16));
        k.slider.setTextBoxStyle (Slider::TextBoxBelow, false, jmin (84, cell.getWidth() - 6), 18);
        k.slider.setBounds (cell.reduced (2, 0));
    }
}

void SIDForgeEditor::resized()
{
    sections.clear();
    auto area = getLocalBounds().reduced (10);

    // ---- Header
    auto header = area.removeFromTop (56);
    header.removeFromLeft (190);                         // title painted here
    auto presetRow = header.removeFromLeft (420).withTrimmedTop (22).withHeight (28);
    prevButton.setBounds (presetRow.removeFromLeft (28));
    presetRow.removeFromLeft (4);
    presetBox.setBounds (presetRow.removeFromLeft (220));
    presetRow.removeFromLeft (4);
    nextButton.setBounds (presetRow.removeFromLeft (28));
    presetRow.removeFromLeft (8);
    saveButton.setBounds (presetRow.removeFromLeft (60));
    presetRow.removeFromLeft (4);
    loadButton.setBounds (presetRow.removeFromLeft (60));

    header.removeFromLeft (10);
    auto globals = header.withTrimmedTop (22).withHeight (28);
    const int gw = globals.getWidth() / 4;
    for (auto* id : { PID::chip, PID::voiceMode, PID::polyphony, PID::tickRate })
        choices[id]->box.setBounds (globals.removeFromLeft (gw).reduced (3, 0));

    area.removeFromTop (6);

    // ---- Keyboard
    keyboard.setBounds (area.removeFromBottom (72));
    area.removeFromBottom (8);

    // ---- Row 1: oscillator / envelope / filter
    auto row1 = area.removeFromTop (210);
    {
        auto osc = section (row1.removeFromLeft (350), "OSCILLATOR");
        auto waves = osc.removeFromTop (28);
        const int ww = waves.getWidth() / 4;
        for (auto* id : { PID::waveTri, PID::waveSaw, PID::wavePulse, PID::waveNoise })
            toggles[id]->button.setBounds (waves.removeFromLeft (ww).reduced (3, 0));
        osc.removeFromTop (6);
        placeKnobs (osc, { PID::pulseWidth, PID::transpose, PID::fine, PID::glide });
    }
    row1.removeFromLeft (8);
    {
        auto env = section (row1.removeFromLeft (350), "ENVELOPE");
        env.removeFromTop (34);
        placeKnobs (env, { PID::attack, PID::decay, PID::sustain, PID::release });
    }
    row1.removeFromLeft (8);
    {
        auto flt = section (row1, "FILTER");
        auto top = flt.removeFromTop (28);
        toggles[PID::filterOn]->button.setBounds (top.removeFromLeft (110));
        top.removeFromLeft (8);
        choices[PID::filterMode]->box.setBounds (top.removeFromLeft (150));
        flt.removeFromTop (6);
        placeKnobs (flt, { PID::cutoff, PID::resonance, PID::fltEnvAmt,
                           PID::fltEnvTime, PID::fltLfoDepth, PID::fltLfoSpeed });
    }

    area.removeFromTop (8);

    // ---- Row 2: modulation / arpeggio / output
    auto row2 = area.removeFromTop (150);
    placeKnobs (section (row2.removeFromLeft (470), "MODULATION"),
                { PID::pwmDepth, PID::pwmSpeed, PID::vibDepth, PID::vibSpeed, PID::vibDelay });
    row2.removeFromLeft (8);
    {
        auto arp = section (row2.removeFromLeft (260), "ARPEGGIO");
        auto left = arp.removeFromLeft (150);
        choices[PID::arpChord]->box.setBounds (left.withTrimmedTop (36).withHeight (28));
        placeKnobs (arp, { PID::arpSpeed });
    }
    row2.removeFromLeft (8);
    {
        auto out = section (row2, "OUTPUT");
        toggles[PID::hardRestart]->button.setBounds (out.removeFromBottom (26).withSizeKeepingCentre (150, 24));
        placeKnobs (out, { PID::sidVolume, PID::outGain, PID::bendRange });
    }

    area.removeFromTop (8);

    // ---- Row 3: wave table
    {
        auto wt = section (area, "WAVE TABLE  (drums, zaps, evolving sounds)");
        auto left = wt.removeFromLeft (220);
        auto knobRow = left.removeFromTop (100);
        placeKnobs (knobRow, { PID::wtLength, PID::wtSpeed });
        toggles[PID::wtLoop]->button.setBounds (left.removeFromTop (26).withSizeKeepingCentre (100, 24));
        left.removeFromTop (4);
        wtHint.setBounds (left);

        wt.removeFromLeft (10);
        const int sw = wt.getWidth() / PID::wtSteps;
        for (int i = 0; i < PID::wtSteps; ++i)
        {
            auto col = wt.removeFromLeft (sw).reduced (4, 0);
            col.removeFromTop (16);                    // step number painted
            choices[PID::wtWave (i)]->box.setBounds (col.removeFromTop (24));
            col.removeFromTop (4);
            knobs[PID::wtPitch (i)]->slider.setBounds (col);
        }
    }
}

void SIDForgeEditor::paint (Graphics& g)
{
    g.fillAll (C64::blue);

    // Title
    auto title = getLocalBounds().reduced (10).removeFromTop (56).removeFromLeft (190);
    g.setColour (C64::white);
    g.setFont (C64LookAndFeel::mono (28.0f));
    g.drawText ("SIDFORGE", title.removeFromTop (34), Justification::centredLeft);
    g.setColour (C64::cyan);
    g.setFont (C64LookAndFeel::mono (11.0f, false));
    g.drawText ("C64 SID INSTRUMENT", title, Justification::topLeft);

    // Sections
    for (const auto& s : sections)
    {
        auto r = s.bounds.toFloat();
        g.setColour (C64::blue.darker (0.25f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (C64::lightBlue);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.5f);
        g.setColour (C64::white);
        g.setFont (C64LookAndFeel::mono (13.0f));
        g.drawText (s.title, s.bounds.reduced (10, 6).removeFromTop (14), Justification::topLeft);
    }

    // Wave table step numbers
    g.setFont (C64LookAndFeel::mono (13.0f));
    const int wtLen = (int) std::lround (proc.state.getRawParameterValue (PID::wtLength)->load());
    for (int i = 0; i < PID::wtSteps; ++i)
    {
        auto box = choices.at (PID::wtWave (i))->box.getBounds();
        g.setColour (i < wtLen ? C64::yellow : C64::lightBlue);
        g.drawText ("STEP " + String (i + 1), box.withY (box.getY() - 18).withHeight (16), Justification::centred);
    }
}
