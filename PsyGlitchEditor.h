#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PsyGlitchProcessor.h"

namespace pgui
{
// Palette "Kykeon" (provvisoria: da allineare alla copertina dell'album)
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
}
juce::Colour laneColour (int fx);
juce::Font uiFont (float h, bool bold = true);
void drawSprite (juce::Graphics& g, const char* const* rows, int numRows, float x, float y, float px, bool blink = false);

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

class Panel : public juce::Component
{
public:
    Panel (const juce::String& t, juce::Colour a) : title (t), accent (a) {}
    template <class T, class... Args>
    T* add (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        addAndMakeVisible (raw);
        items.push_back (std::move (c));
        return raw;
    }
    void addGap() { gaps.push_back ((int) items.size()); }
    void paint (juce::Graphics&) override;
    void resized() override;
    int maxCellWidth = 88;
    juce::String subtitle;
private:
    juce::String title;
    juce::Colour accent;
    std::vector<std::unique_ptr<juce::Component>> items;
    std::vector<int> gaps;
    std::vector<juce::Rectangle<int>> separators;
};

class SeqGrid : public juce::Component, private juce::Timer
{
public:
    explicit SeqGrid (PsyGlitchProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { paintMode = 0; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverLane = hoverStep = -1; }
    std::function<void (int)> onSelectLane;
    int selectedLane = 0;
private:
    void timerCallback() override { repaint(); }
    bool cellAt (juce::Point<int> pos, int& lane, int& step) const;
    juce::Rectangle<float> gridArea() const;
    PsyGlitchProcessor& proc;
    int paintMode = 0; // 1 = disegna, -1 = cancella
    int hoverLane = -1, hoverStep = -1, dragLane = 0;
    static constexpr int labelW = 136, headerH = 20;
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

// box con la ragazza chibi, i maialini e il fumetto con gli effetti attivi
class Mascots : public juce::Component, private juce::Timer
{
public:
    explicit Mascots (PsyGlitchProcessor& p) : proc (p) { startTimerHz (24); }
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { ++frame; repaint(); }
    PsyGlitchProcessor& proc;
    int frame = 0;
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
    pgui::Mascots mascots;
    pgui::Panel globalPanel { "GLOBAL", pgui::col::gold };
    std::vector<std::unique_ptr<pgui::Panel>> fxPanels;
    juce::TextButton patBtn[4] { juce::TextButton ("A"), juce::TextButton ("B"), juce::TextButton ("C"), juce::TextButton ("D") };
    juce::TextButton randomBtn { "RANDOM" }, layerBtn { "+LAYER" }, clearBtn { "CLEAR" }, copyBtn { "COPY" }, pasteBtn { "PASTE" };
    juce::TextButton scopeBtn { "SCOPE" }, waveBtn { "WAVE" };
    uint32_t clipboard[pg::kMaxSteps] {};
    bool hasClipboard = false;
    int beatFrame = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyGlitchEditor)
};
