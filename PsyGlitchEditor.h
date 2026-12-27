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

// snap della timeline
static const char* const kSnapNames[] = { "1 Bar", "1/2", "1/4", "1/8", "1/16", "1/32", "Off" };
static const double      kSnapBeats[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 0.0 };

// Timeline in stile arrangiamento: una riga per effetto, blocchi in posizione assoluta di progetto,
// righe di automazione espandibili sotto ogni effetto.
class Timeline : public juce::Component
{
public:
    explicit Timeline (PsyGlitchProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverLane = -1; hoverBlock = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    int totalHeight();
    double beatToX (double b) const;
    double xToBeat (float x) const;
    double viewBeats() const;
    void zoomAround (float x, double factor);

    std::function<void (int)> onSelectLane;
    std::function<void()> onLayoutChanged, onViewChanged;
    int selectedLane = 0;
    static constexpr int headerW = 200, laneH = 32, autoH = 50;

private:
    struct Row { int type = 0; int lane = 0; int autoIdx = -1; int y = 0, h = 0; }; // type 0 = effetto, 1 = automazione
    void buildRows();
    const Row* rowAt (int y) const;
    double snapBeats() const;
    double snapRound (double b) const;
    double snapFloor (double b) const;
    int blockAt (int lane, float x, int& edge) const; // edge: -1 sinistra, 1 destra, 0 corpo
    int pointAt (const Row& r, juce::Point<float> pos) const;
    float valueToY (const Row& r, float v) const { return (float) r.y + 8.0f + (1.0f - v) * (float) (r.h - 16); }
    float yToValue (const Row& r, float y) const { return juce::jlimit (0.0f, 1.0f, 1.0f - (y - (float) r.y - 8.0f) / (float) (r.h - 16)); }
    void showAddAutoMenu (int lane);

    PsyGlitchProcessor& proc;
    std::vector<Row> rows;
    enum Drag { None, Create, Move, ResizeL, ResizeR, DragPoint };
    Drag drag = None;
    int dragLane = -1, dragBlock = -1, dragAuto = -1, dragPt = -1;
    double dragOffset = 0, dragAnchor = 0;
    int hoverLane = -1, hoverBlock = -1, hoverEdge = 0;
};

class Ruler : public juce::Component
{
public:
    Ruler (PsyGlitchProcessor& p, Timeline& t) : proc (p), tl (t) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { lastX = e.position.x; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { tl.zoomAround (e.position.x, w.deltaY > 0 ? 1.15 : 1.0 / 1.15); }
private:
    PsyGlitchProcessor& proc;
    Timeline& tl;
    float lastX = 0;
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

class PsyGlitchEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ScrollBar::Listener
{
public:
    explicit PsyGlitchEditor (PsyGlitchProcessor&);
    ~PsyGlitchEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;
    void selectLane (int lane);
    void layoutTimeline();
    void updateScrollBar();
    double editRangeStart() const;

    PsyGlitchProcessor& proc;
    pgui::Look look;
    pgui::Visual visual;
    pgui::Timeline timeline;
    pgui::Ruler ruler;
    juce::Viewport viewport;
    juce::ScrollBar hbar { false };
    pgui::Mascots mascots;
    pgui::Panel globalPanel { "GLOBAL", pgui::col::gold };
    std::vector<std::unique_ptr<pgui::Panel>> fxPanels;
    juce::ComboBox snapBox;
    juce::TextButton followBtn { "FOLLOW" }, zoomOut { "-" }, zoomIn { "+" };
    juce::TextButton randomBtn { "RANDOM 4 BAR" }, layerBtn { "+LAYER" }, clearBtn { "CLEAR 4 BAR" };
    juce::TextButton scopeBtn { "SCOPE" }, waveBtn { "WAVE" };
    double lastPpq = -1.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyGlitchEditor)
};
