#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
// Colours of the instrument's front panel: matte black, light-grey line art and white lettering.
inline const juce::Colour panel    { 0xff0c0c0d };
inline const juce::Colour line     { 0xffd2d2d2 };
inline const juce::Colour text     { 0xfff0f0f0 };
inline const juce::Colour dim      { 0xff9c9c9c };
}
constexpr float kTwoPiF = 6.2831853f;

class MSLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MSLookAndFeel();
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
};

// Multi-position panel switch (horizontal or vertical) bound to a choice / bool parameter.
class SwitchControl : public juce::Component
{
public:
    SwitchControl (juce::AudioProcessorValueTreeState&, const juce::String& paramId, int numPositions, bool vertical, bool reversed = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { pick (e2i (e), true); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (e2i (e), false); }
    void mouseUp (const juce::MouseEvent&) override { attachment.endGesture(); }
    int positionOf (juce::Point<float>) const;
    int  currentIndex() const { return index; }
private:
    int e2i (const juce::MouseEvent& e) const { return positionOf (e.position); }
    void pick (int idx, bool begin);
    juce::RangedAudioParameter* param;
    juce::ParameterAttachment attachment;
    int n, index = 0; bool vertical, reversed;
};

class MonoShadyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MonoShadyEditor (MonoShadyProcessor&);
    ~MonoShadyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override {}
    static constexpr int kWidth = 1200, kBaseHeight = 530, kDrawerHeight = 214;
    void setDrawer (bool options, bool service);   // used by the screenshot tool too

private:
    struct Box { juce::Rectangle<int> r; juce::Colour c; juce::String title; };
    struct Knob;
    void timerCallback() override;
    void layoutDrawer();
    void refreshPresetMenu();
    void applyPreset (int menuId);
    void stepPreset (int delta);
    void promptSave();

    juce::Slider& addSlider (const juce::String& id, juce::Rectangle<int> r, juce::Slider::SliderStyle = juce::Slider::LinearVertical);
    SwitchControl& addSwitch (const juce::String& id, juce::Rectangle<int> r, int n, bool vertical, bool reversed = false);
    void addCaption (const juce::String& s, juce::Rectangle<int> r, juce::Colour c = ui::text, float size = 10.0f, bool tab = false, juce::Colour tabCol = {});

    struct Caption { juce::String s; juce::Rectangle<int> r; juce::Colour c; float size; bool tab; juce::Colour tabCol; };
    struct Scale { int xRight, y, h; bool full; };
    struct Text { juce::String s; juce::Rectangle<int> r; float size; };
    struct Divider { int x, y, w; juce::String title; };
    struct HLine { int x, y, w; };                    // 0..10 scale, ticks right of xRight
    struct Mark { float cx, cy, r, p; juce::String text; };  // legend around a knob at normalised travel p
    struct Icon { juce::Rectangle<int> r; int type; };    // wave icons

    MonoShadyProcessor& proc;
    MSLookAndFeel lnf;
    std::vector<Box> boxes; std::vector<Caption> captions; std::vector<Scale> scales; std::vector<Icon> icons; std::vector<Mark> marks; std::vector<Text> texts; std::vector<Divider> dividers; std::vector<HLine> lines;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<SwitchControl> switches;
    juce::OwnedArray<juce::Label> drawerLabels;
    juce::OwnedArray<juce::Component> drawerControls;
    juce::OwnedArray<juce::ComboBox> drawerCombos;
    // attachments must be destroyed BEFORE the components they observe: declared last
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtt;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAtt;
    juce::Rectangle<int> ledRect, powerLed, overdriveBand, rocker;
    bool ledOn = false;

    juce::ComboBox presetBox; juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" }, initBtn { "Init" },
                   optionsBtn { "OPTIONS" }, serviceBtn { "SERVICE" }, resetBtn { "Reset to nominal" };
    juce::MidiKeyboardComponent keyboard;
    bool showOptions = false, showService = false;
    juce::Rectangle<int> optionsArea, serviceArea;
    int lastPresetId = 1;
};
