#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PsyGlitchProcessor.h"

namespace pgui
{
// Palette "Kykeon" (provvisoria: da allineare alla copertina dell'album)
namespace col
{
    const juce::Colour bg     { 0xff0e0a12 };
    const juce::Colour panel  { 0xff1a1222 };
    const juce::Colour cell   { 0xff231830 };
    const juce::Colour edge   { 0xff3a2a48 };
    const juce::Colour gold   { 0xffe8b84a };
    const juce::Colour wheat  { 0xffe6d3a0 };
    const juce::Colour text   { 0xfff2e8d0 };
    const juce::Colour dim    { 0xff9a8aa8 };
    const juce::Colour red    { 0xffc4344f };
    const juce::Colour violet { 0xff8a55e0 };
    const juce::Colour teal   { 0xff3ccfc0 };
}
juce::Colour laneColour (int fx);
juce::Font pixFont (float h, bool bold = true);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
};

using APVTS = juce::AudioProcessorValueTreeState;

class Knob : public juce::Component
{
public:
    Knob (APVTS& s, const juce::String& id, const juce::String& name, juce::Colour accent);
    void resized() override;
private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

class ChoiceCell : public juce::Component
{
public:
    ChoiceCell (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

class ToggleCell : public juce::Component
{
public:
    ToggleCell (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::ToggleButton button;
    juce::Label label;
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

// pannello con titolo e una riga di controlli
class Panel : public juce::Component
{
public:
    Panel (const juce::String& title, juce::Colour accent) : title (title), accent (accent) {}
    template <class T, class... Args>
    T* add (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        addAndMakeVisible (raw);
        items.push_back (std::move (c));
        return raw;
    }
    void setTitle (const juce::String& t, juce::Colour a) { title = t; accent = a; repaint(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    int maxCellWidth = 96;
private:
    juce::String title;
    juce::Colour accent;
    std::vector<std::unique_ptr<juce::Component>> items;
};

class SeqGrid : public juce::Component, private juce::Timer
{
public:
    explicit SeqGrid (PsyGlitchProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void (int)> onSelectLane;
    int selectedLane = 0;
private:
    void timerCallback() override { repaint(); }
    bool cellAt (juce::Point<int> pos, int& lane, int& step) const;
    juce::Rectangle<int> gridArea() const;
    PsyGlitchProcessor& proc;
    int paintValue = -2; // -2 = nessun drag
    static constexpr int labelW = 128, headerH = 18;
};

class Visual : public juce::Component, private juce::Timer
{
public:
    explicit Visual (PsyGlitchProcessor& p);
    void paint (juce::Graphics&) override;
    int mode = 1; // 0 = oscilloscopio (1 beat), 1 = waveform (1 bar)
private:
    void timerCallback() override;
    PsyGlitchProcessor& proc;
    std::vector<float> beatData;
    float displayGain = 1.0f;
};
} // namespace pgui

class PsyGlitchEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsyGlitchEditor (PsyGlitchProcessor&);
    ~PsyGlitchEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectLane (int lane);
    void setPattern (int pat);

    PsyGlitchProcessor& proc;
    pgui::Look look;
    pgui::Visual visual;
    pgui::SeqGrid grid;
    pgui::Panel globalPanel { "GLOBAL", pgui::col::gold };
    std::vector<std::unique_ptr<pgui::Panel>> fxPanels;
    juce::TextButton patBtn[4] { juce::TextButton ("A"), juce::TextButton ("B"), juce::TextButton ("C"), juce::TextButton ("D") };
    juce::TextButton randomBtn { "RANDOM" }, clearBtn { "CLEAR" }, copyBtn { "COPY" }, pasteBtn { "PASTE" };
    juce::TextButton scopeBtn { "SCOPE" }, waveBtn { "WAVE" };
    int clipboard[pg::kMaxSteps];
    bool hasClipboard = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyGlitchEditor)
};
