#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Commodore 64 palette
namespace C64
{
    const juce::Colour blue      { 0xff352879 };
    const juce::Colour lightBlue { 0xff6c5eb5 };
    const juce::Colour cyan      { 0xff70a4b2 };
    const juce::Colour yellow    { 0xffb8c76f };
    const juce::Colour green     { 0xff9ad284 };
    const juce::Colour orange    { 0xff6f4f25 };
    const juce::Colour lightRed  { 0xff9a6759 };
    const juce::Colour white     { 0xffffffff };
    const juce::Colour black     { 0xff000000 };
    const juce::Colour darkGrey  { 0xff444444 };
}

class C64LookAndFeel : public juce::LookAndFeel_V4
{
public:
    C64LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;

    static juce::Font mono (float size, bool bold = true);
};

class SIDForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SIDForgeEditor (SIDForgeProcessor&);
    ~SIDForgeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };
    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };
    struct Choice
    {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    Knob&   knob   (const juce::String& id, const juce::String& text, const juce::String& tip = {},
                    juce::Slider::SliderStyle style = juce::Slider::RotaryHorizontalVerticalDrag);
    Toggle& toggle (const juce::String& id, const juce::String& text, const juce::String& tip = {});
    Choice& choice (const juce::String& id, const juce::String& text, const juce::StringArray& items,
                    const juce::String& tip = {});

    void timerCallback() override;
    void savePatch();
    void loadPatch();
    void selectPreset (int index);
    juce::File patchFolder() const;

    // Layout helpers
    void placeKnobs (juce::Rectangle<int> area, std::initializer_list<const char*> ids);
    juce::Rectangle<int> section (juce::Rectangle<int> area, const juce::String& title);

    SIDForgeProcessor& proc;
    C64LookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    std::map<juce::String, std::unique_ptr<Knob>>   knobs;
    std::map<juce::String, std::unique_ptr<Toggle>> toggles;
    std::map<juce::String, std::unique_ptr<Choice>> choices;

    juce::ComboBox   presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, loadButton { "LOAD" };
    juce::Label      wtHint;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::MidiKeyboardComponent keyboard;

    struct SectionBox { juce::Rectangle<int> bounds; juce::String title; };
    std::vector<SectionBox> sections;
    int lastWtLen = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SIDForgeEditor)
};
