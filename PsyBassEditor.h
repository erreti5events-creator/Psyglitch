#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PsyBassProcessor.h"

namespace pbui
{
namespace col
{
    const juce::Colour bg     { 0xff0f0b16 };
    const juce::Colour panel  { 0xff1b1428 };
    const juce::Colour cell   { 0xff261d36 };
    const juce::Colour edge   { 0xff3d2f55 };
    const juce::Colour gold   { 0xffe8b84a };
    const juce::Colour wheat  { 0xffe6d3a0 };
    const juce::Colour text   { 0xfff4ecdc };
    const juce::Colour dim    { 0xff9d8fb3 };
    const juce::Colour red    { 0xffd2405c };
    const juce::Colour violet { 0xff9660ea };
    const juce::Colour teal   { 0xff3fd6c6 };
    const juce::Colour pink   { 0xfff5a0be };
    // manga
    const juce::Colour paper  { 0xfff3ede2 };
    const juce::Colour ink    { 0xff1a1520 };
}
juce::Font uiFont (float h, bool bold = true);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
};

using APVTS = juce::AudioProcessorValueTreeState;

class Knob : public juce::Component
{
public:
    Knob (APVTS& s, const juce::String& id, const juce::String& name, juce::Colour accent = col::gold);
    void resized() override;
private:
    juce::Slider slider; juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> att;
};
class ChoiceCell : public juce::Component
{
public:
    ChoiceCell (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::ComboBox box; juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};
class ToggleCell : public juce::Component
{
public:
    ToggleCell (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::ToggleButton button; juce::Label label;
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

// pannello con titolo; ogni elemento ha un peso (larghezza relativa)
class Panel : public juce::Component
{
public:
    Panel (const juce::String& t, juce::Colour a) : title (t), accent (a) {}
    template <class T, class... Args> T* add (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get(); addAndMakeVisible (raw); items.push_back (std::move (c)); weights.push_back (1.0f); return raw;
    }
    void setLastWeight (float w) { weights.back() = w; }
    void paint (juce::Graphics&) override;
    void resized() override;
    int maxCellWidth = 92;
private:
    juce::String title; juce::Colour accent;
    std::vector<std::unique_ptr<juce::Component>> items;
    std::vector<float> weights;
};

// il basso disegnato in stile manga: plettro e pickup si trascinano (come nel VB-1)
class BassView : public juce::Component, private juce::Timer
{
public:
    explicit BassView (PsyBassProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    void timerCallback() override { ++frame; repaint(); }
    float posToX (float frac) const { return bridgeX - frac * scaleLen; }
    float pickX() const;
    float pickupX() const;
    void setFromX (const char* id, float x, float lo, float span);
    PsyBassProcessor& proc;
    juce::Rectangle<float> bodyBox;
    float nutX = 0, bridgeX = 0, scaleLen = 1, neckY = 0, neckH = 0;
    int dragging = 0, hover = 0, frame = 0; // 1 = plettro, 2 = pickup
    juce::RangedAudioParameter* dragParam = nullptr;
};

class EnvDisplay : public juce::Component, private juce::Timer
{
public:
    EnvDisplay (PsyBassProcessor& p, juce::String prefix, juce::Colour c) : proc (p), pre (std::move (prefix)), colour (c) { startTimerHz (15); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    PsyBassProcessor& proc; juce::String pre; juce::Colour colour;
};

class Scope : public juce::Component, private juce::Timer
{
public:
    explicit Scope (PsyBassProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    PsyBassProcessor& proc;
    std::vector<float> data;
    float gain = 1.0f, freq = 0.0f;
};
} // namespace pbui

class PsyBassEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsyBassEditor (PsyBassProcessor&);
    ~PsyBassEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void selectModel (int i);
    PsyBassProcessor& proc;
    pbui::Look look;
    pbui::BassView bass;
    pbui::Panel stringPanel { "STRING  (VB-1)", pbui::col::red }, subPanel { "SUB OSC", pbui::col::violet }, punchPanel { "PUNCH", pbui::col::pink };
    pbui::Panel osc1Panel { "OSC 1", pbui::col::gold }, osc2Panel { "OSC 2", pbui::col::gold };
    pbui::Panel filterPanel { "FILTER  24 dB", pbui::col::teal }, fenvPanel { "FILTER ENV", pbui::col::teal }, aenvPanel { "AMP ENV", pbui::col::wheat };
    pbui::Panel outPanel { "OUTPUT", pbui::col::gold };
    pbui::Scope scope;
    juce::ComboBox modelBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    int shownModel = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyBassEditor)
};
