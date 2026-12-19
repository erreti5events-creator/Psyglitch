#include "PsyGlitchEditor.h"

using namespace juce;

namespace pgui
{
Colour laneColour (int fx)
{
    static const uint32 cols[pg::kNumFx] =
        { 0xffe8b84a, 0xffc4344f, 0xff8a55e0, 0xff3ccfc0, 0xffe07a3a, 0xffe05aa0,
          0xff7ccf5a, 0xff4a8ae0, 0xff46e0e0, 0xffc050e0, 0xffc8e04a, 0xffe6d3a0 };
    return fx >= 0 && fx < pg::kNumFx ? Colour (cols[fx]) : col::dim;
}

Font pixFont (float h, bool bold)
{
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), h, bold ? Font::bold : Font::plain));
}

// rettangolo "pixel": angoli smussati di un pixel
static void pixRect (Graphics& g, Rectangle<int> r, int px)
{
    g.fillRect (r.reduced (px, 0));
    g.fillRect (r.reduced (0, px));
}
static void pixFrame (Graphics& g, Rectangle<int> r, int px)
{
    g.fillRect (r.getX() + px, r.getY(), r.getWidth() - 2 * px, px);
    g.fillRect (r.getX() + px, r.getBottom() - px, r.getWidth() - 2 * px, px);
    g.fillRect (r.getX(), r.getY() + px, px, r.getHeight() - 2 * px);
    g.fillRect (r.getRight() - px, r.getY() + px, px, r.getHeight() - 2 * px);
}

//==============================================================================
Look::Look()
{
    setColour (ComboBox::backgroundColourId, col::cell);
    setColour (ComboBox::textColourId, col::text);
    setColour (ComboBox::arrowColourId, col::gold);
    setColour (ComboBox::outlineColourId, col::edge);
    setColour (PopupMenu::backgroundColourId, col::panel);
    setColour (PopupMenu::textColourId, col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, col::red);
    setColour (PopupMenu::highlightedTextColourId, col::text);
    setColour (Label::textColourId, col::text);
    setColour (TextEditor::backgroundColourId, col::cell);
    setColour (TextEditor::textColourId, col::text);
    setColour (TextEditor::highlightColourId, col::red.withAlpha (0.5f));
    setColour (CaretComponent::caretColourId, col::gold);
}

void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                             float startAngle, float endAngle, Slider& s)
{
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    const float size = (float) jmin (w, h) - 6.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float radius = size * 0.5f;
    const int px = jmax (2, roundToInt (radius / 9.0f));

    // anello a pixel
    const int segs = 21;
    float from = 0.0f;
    if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0) from = (float) s.valueToProportionOfLength (0.0);
    for (int i = 0; i < segs; ++i)
    {
        const float t = (float) i / (float) (segs - 1);
        const float ang = startAngle + t * (endAngle - startAngle);
        const int qx = roundToInt ((cx + (radius - (float) px) * std::sin (ang)) / (float) px) * px;
        const int qy = roundToInt ((cy - (radius - (float) px) * std::cos (ang)) / (float) px) * px;
        const bool on = (t >= jmin (from, pos) - 0.001f && t <= jmax (from, pos) + 0.001f) && std::abs (pos - from) > 0.001f;
        g.setColour (on ? accent.interpolatedWith (col::red, t * 0.35f) : col::edge);
        g.fillRect (qx - px, qy - px, px * 2, px * 2);
    }

    // corpo
    const int body = roundToInt (radius * 0.62f / (float) px) * px;
    auto br = Rectangle<int> (roundToInt (cx) - body, roundToInt (cy) - body, body * 2, body * 2);
    g.setColour (col::cell.brighter (0.15f));
    pixRect (g, br, px);
    g.setColour (col::edge.brighter (0.2f));
    pixFrame (g, br, px);

    // indicatore a pixel
    const float ang = startAngle + pos * (endAngle - startAngle);
    g.setColour (col::text);
    for (int k = 1; k <= 3; ++k)
    {
        const float rr = (float) body * (0.2f + 0.25f * (float) k);
        const int qx = roundToInt ((cx + rr * std::sin (ang)) / (float) px) * px;
        const int qy = roundToInt ((cy - rr * std::cos (ang)) / (float) px) * px;
        g.fillRect (qx - px / 2, qy - px / 2, px, px);
    }
}

void Look::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const int px = 2;
    auto r = b.getLocalBounds().reduced (2);
    const bool on = b.getToggleState();
    g.setColour (on ? col::gold : col::cell);
    pixRect (g, r, px);
    g.setColour (highlighted ? col::red : col::edge);
    if (! on) pixFrame (g, r, px);
    g.setColour (on ? col::bg : col::dim);
    g.setFont (pixFont (12.0f));
    g.drawText (on ? "ON" : "OFF", r, Justification::centred);
}

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool)
{
    const int px = 2;
    auto r = b.getLocalBounds().reduced (1);
    const bool on = b.getToggleState();
    g.setColour (on ? col::gold : (highlighted ? col::cell.brighter (0.25f) : col::cell));
    pixRect (g, r, px);
    g.setColour (on ? col::gold.brighter (0.3f) : col::edge);
    pixFrame (g, r, px);
}

void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? col::bg : col::text);
    g.setFont (pixFont (13.0f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<int> (0, 0, w, h);
    g.setColour (col::cell);
    pixRect (g, r, 2);
    g.setColour (col::edge);
    pixFrame (g, r, 2);
    // freccia a pixel
    g.setColour (col::gold);
    const int ax = w - 14, ay = h / 2 - 2;
    g.fillRect (ax, ay, 8, 2);
    g.fillRect (ax + 2, ay + 2, 4, 2);
}

Font Look::getComboBoxFont (ComboBox&) { return pixFont (12.0f); }
Font Look::getPopupMenuFont()          { return pixFont (14.0f); }
Font Look::getLabelFont (Label&)       { return pixFont (12.0f); }

//==============================================================================
static void styleLabel (Label& l, const String& t)
{
    l.setText (t, dontSendNotification);
    l.setJustificationType (Justification::centred);
    l.setFont (pixFont (11.5f));
    l.setColour (Label::textColourId, col::wheat);
    l.setInterceptsMouseClicks (false, false);
}

Knob::Knob (APVTS& s, const String& id, const String& name, Colour accent)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 15);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    slider.setColour (Slider::textBoxTextColourId, col::dim);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxHighlightColourId, col::red.withAlpha (0.4f));
    addAndMakeVisible (slider);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    slider.setBounds (b);
}

ChoiceCell::ChoiceCell (APVTS& s, const String& id, const String& name)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (c->choices, 1);
    box.setJustificationType (Justification::centred);
    addAndMakeVisible (box);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
}

void ChoiceCell::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    box.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth() - 2, 112), 24));
}

ToggleCell::ToggleCell (APVTS& s, const String& id, const String& name)
{
    addAndMakeVisible (button);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::ButtonAttachment> (s, id, button);
}

void ToggleCell::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    button.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth() - 4, 56), 24));
}

//==============================================================================
void Panel::paint (Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (col::panel);
    pixRect (g, r, 3);
    g.setColour (col::edge);
    pixFrame (g, r, 2);
    g.setColour (accent);
    g.fillRect (r.getX() + 10, r.getY() + 9, 6, 6);
    g.setFont (pixFont (13.0f));
    g.drawText (title, r.getX() + 22, r.getY() + 4, r.getWidth() - 30, 16, Justification::centredLeft);
}

void Panel::resized()
{
    auto inner = getLocalBounds().reduced (8, 6);
    inner.removeFromTop (18);
    if (items.empty()) return;
    const int cellW = jmin (maxCellWidth, inner.getWidth() / (int) items.size());
    for (auto& c : items)
        c->setBounds (inner.removeFromLeft (cellW).reduced (2, 0));
}

//==============================================================================
SeqGrid::SeqGrid (PsyGlitchProcessor& p) : proc (p) { startTimerHz (30); }

Rectangle<int> SeqGrid::gridArea() const
{
    return getLocalBounds().reduced (8, 6).withTrimmedLeft (labelW).withTrimmedTop (headerH);
}

bool SeqGrid::cellAt (Point<int> pos, int& lane, int& step) const
{
    const auto ga = gridArea();
    if (! ga.contains (pos)) return false;
    const float cw = (float) ga.getWidth() / (float) pg::kMaxSteps;
    const float ch = (float) ga.getHeight() / (float) pg::kNumFx;
    step = jlimit (0, pg::kMaxSteps - 1, (int) ((float) (pos.x - ga.getX()) / cw));
    lane = jlimit (0, pg::kNumFx - 1, (int) ((float) (pos.y - ga.getY()) / ch));
    return true;
}

void SeqGrid::paint (Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (col::panel);
    pixRect (g, r, 3);
    g.setColour (col::edge);
    pixFrame (g, r, 2);

    const auto ga = gridArea();
    const float cw = (float) ga.getWidth() / (float) pg::kMaxSteps;
    const float ch = (float) ga.getHeight() / (float) pg::kNumFx;
    const int pat = proc.currentPattern();
    const int len = proc.patternLength();
    const int playStep = proc.engine.vizStep.load();
    const int activeFx = proc.engine.vizFx.load();

    // numeri degli step
    g.setFont (pixFont (10.0f));
    for (int s = 0; s < pg::kMaxSteps; ++s)
    {
        const int x = ga.getX() + (int) ((float) s * cw);
        g.setColour (s == playStep ? col::gold : (s % 4 == 0 ? col::wheat : col::dim.withAlpha (0.6f)));
        g.drawText (String (s + 1), x, ga.getY() - headerH, (int) cw, headerH, Justification::centred);
    }

    for (int lane = 0; lane < pg::kNumFx; ++lane)
    {
        const int y = ga.getY() + (int) ((float) lane * ch);
        const auto lc = laneColour (lane);
        // etichetta
        auto lab = Rectangle<int> (ga.getX() - labelW, y, labelW - 6, (int) ch).reduced (0, 1);
        if (lane == selectedLane)
        {
            g.setColour (lc.withAlpha (0.18f));
            pixRect (g, lab, 2);
            g.setColour (lc);
            pixFrame (g, lab, 2);
        }
        g.setColour (lc);
        g.fillRect (lab.getX() + 6, lab.getCentreY() - 3, 6, 6);
        if (lane == activeFx)
        {
            g.setColour (lc.withAlpha (0.5f));
            g.fillRect (lab.getX() + 4, lab.getCentreY() - 5, 10, 10);
        }
        g.setColour (lane == selectedLane ? col::text : col::wheat);
        g.setFont (pixFont (12.0f));
        g.drawText (pg::kFxNames[lane], lab.withTrimmedLeft (18), Justification::centredLeft);

        for (int s = 0; s < pg::kMaxSteps; ++s)
        {
            const int x = ga.getX() + (int) ((float) s * cw);
            auto c = Rectangle<int> (x, y, (int) cw, (int) ch).reduced (1);
            const bool inPat = s < len;
            const bool on = proc.getStep (pat, s) == lane;
            if (on)
            {
                g.setColour (inPat ? lc : lc.withAlpha (0.3f));
                pixRect (g, c, 2);
                g.setColour (Colours::white.withAlpha (inPat ? 0.25f : 0.08f));
                g.fillRect (c.getX() + 3, c.getY() + 2, c.getWidth() - 6, 2);
            }
            else
            {
                const bool beatCol = (s / 4) % 2 == 0;
                g.setColour (inPat ? (beatCol ? col::cell.brighter (0.08f) : col::cell) : col::bg);
                g.fillRect (c);
            }
        }
    }

    // fine pattern e playhead
    if (len < pg::kMaxSteps)
    {
        g.setColour (col::red);
        g.fillRect (ga.getX() + (int) ((float) len * cw) - 1, ga.getY(), 2, ga.getHeight());
    }
    if (playStep >= 0 && playStep < len)
    {
        g.setColour (col::gold);
        pixFrame (g, Rectangle<int> (ga.getX() + (int) ((float) playStep * cw), ga.getY(), (int) cw, ga.getHeight()), 2);
    }
}

void SeqGrid::mouseDown (const MouseEvent& e)
{
    const auto ga = gridArea();
    const auto pos = e.getPosition();
    if (pos.x < ga.getX() && pos.y >= ga.getY())
    {
        const int lane = jlimit (0, pg::kNumFx - 1, (int) ((float) (pos.y - ga.getY()) / ((float) ga.getHeight() / (float) pg::kNumFx)));
        selectedLane = lane;
        if (onSelectLane) onSelectLane (lane);
        repaint();
        return;
    }
    int lane, step;
    if (! cellAt (pos, lane, step)) return;
    const int pat = proc.currentPattern();
    paintValue = proc.getStep (pat, step) == lane ? -1 : lane;
    proc.setStep (pat, step, paintValue);
    if (selectedLane != lane) { selectedLane = lane; if (onSelectLane) onSelectLane (lane); }
    repaint();
}

void SeqGrid::mouseDrag (const MouseEvent& e)
{
    if (paintValue == -2) return;
    int lane, step;
    if (! cellAt (e.getPosition(), lane, step)) return;
    const int pat = proc.currentPattern();
    if (paintValue == -1)
    {
        if (proc.getStep (pat, step) == lane) proc.setStep (pat, step, -1);
    }
    else
    {
        proc.setStep (pat, step, paintValue);
    }
    repaint();
}

//==============================================================================
Visual::Visual (PsyGlitchProcessor& p) : proc (p) { startTimerHz (30); }

void Visual::timerCallback()
{
    if (mode == 0)
    {
        auto& e = proc.engine;
        constexpr int size = pg::Engine::kScopeSize, mask = size - 1;
        const int a = e.prevBeatPos.load(), b = e.lastBeatPos.load();
        int len = (b - a + size) & mask;
        int start = a;
        if (len < 64 || len > size / 2) { len = 4096; start = (e.scopeWrite.load() - len + size) & mask; }
        beatData.resize ((size_t) len);
        float peak = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            beatData[(size_t) i] = e.scope[(size_t) ((start + i) & mask)];
            peak = jmax (peak, std::abs (beatData[(size_t) i]));
        }
        const float target = peak > 1.0e-4f ? jlimit (0.5f, 20.0f, 0.9f / peak) : displayGain;
        displayGain += (target - displayGain) * 0.3f;
    }
    repaint();
}

void Visual::paint (Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (Colour (0xff08060b));
    pixRect (g, r, 3);
    g.setColour (col::edge);
    pixFrame (g, r, 2);

    auto plot = r.reduced (10, 8).withTrimmedTop (16);
    const float midY = (float) plot.getCentreY();
    const float half = (float) plot.getHeight() * 0.5f;

    // griglia a puntini
    g.setColour (col::edge.withAlpha (0.7f));
    for (int x = plot.getX(); x < plot.getRight(); x += 8)
        for (int y = plot.getY(); y < plot.getBottom(); y += 8)
            g.fillRect (x, y, 1, 1);
    g.setColour (col::edge);
    g.fillRect (plot.getX(), (int) midY, plot.getWidth(), 1);

    g.setFont (pixFont (12.0f));
    g.setColour (col::wheat);

    if (mode == 0)
    {
        g.drawText ("SCOPE  1 BEAT   gain x" + String (displayGain, 1), r.reduced (12, 4).removeFromTop (18), Justification::centredLeft);
        if (beatData.size() > 1)
        {
            Path path;
            const float n = (float) (beatData.size() - 1);
            for (size_t i = 0; i < beatData.size(); ++i)
            {
                const float x = (float) plot.getX() + (float) plot.getWidth() * (float) i / n;
                const float y = midY - jlimit (-1.0f, 1.0f, beatData[i] * displayGain) * half;
                if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
            }
            g.setColour (col::red.withAlpha (0.25f));
            g.strokePath (path, PathStrokeType (5.0f));
            g.setColour (col::gold);
            g.strokePath (path, PathStrokeType (1.6f));
        }
        return;
    }

    // ---- waveform di una battuta, con step colorati dal pattern
    auto& e = proc.engine;
    const double ppq = e.vizPpq.load();
    const double stepBeats = pg::kStepDivBeats[jlimit (0, 2, (int) std::lround (proc.apvts.getRawParameterValue ("stepDiv")->load()))];
    const int stepsPerBar = (int) std::round (4.0 / stepBeats);
    const double barStart = std::floor (ppq / 4.0) * 4.0;
    const int64 firstStep = (int64) std::floor (barStart / stepBeats + 1.0e-9);
    const int len = proc.patternLength();
    const int pat = proc.currentPattern();
    for (int k = 0; k < stepsPerBar; ++k)
    {
        const int s = (int) (((firstStep + k) % len + len) % len);
        const int fx = proc.getStep (pat, s);
        const int x0 = plot.getX() + plot.getWidth() * k / stepsPerBar;
        const int x1 = plot.getX() + plot.getWidth() * (k + 1) / stepsPerBar;
        if (fx >= 0)
        {
            g.setColour (laneColour (fx).withAlpha (0.16f));
            g.fillRect (x0, plot.getY(), x1 - x0, plot.getHeight());
            g.setColour (laneColour (fx));
            g.fillRect (x0, plot.getBottom() - 3, x1 - x0 - 1, 3);
        }
        g.setColour (col::edge.withAlpha (k % (stepsPerBar / 4 > 0 ? stepsPerBar / 4 : 1) == 0 ? 1.0f : 0.4f));
        g.fillRect (x0, plot.getY(), 1, plot.getHeight());
    }

    float peak = 1.0e-4f;
    for (int i = 0; i < pg::kBarBins; ++i) peak = jmax (peak, std::abs (e.barMinOut[i]), std::abs (e.barMaxOut[i]), std::abs (e.barMaxIn[i]));
    const float gain = jlimit (1.0f, 20.0f, 0.9f / peak);
    for (int pass = 0; pass < 2; ++pass)
    {
        const float* mn = pass == 0 ? e.barMinIn : e.barMinOut;
        const float* mx = pass == 0 ? e.barMaxIn : e.barMaxOut;
        g.setColour (pass == 0 ? col::dim.withAlpha (0.35f) : col::gold);
        for (int x = 0; x < plot.getWidth(); x += 2)
        {
            const int b0 = x * pg::kBarBins / plot.getWidth();
            const int b1 = jmin (pg::kBarBins, (x + 2) * pg::kBarBins / plot.getWidth() + 1);
            float lo = 0.0f, hi = 0.0f;
            for (int b = b0; b < b1; ++b) { lo = jmin (lo, mn[b]); hi = jmax (hi, mx[b]); }
            const int y0 = (int) (midY - jlimit (-1.0f, 1.0f, hi * gain) * half);
            const int y1 = (int) (midY - jlimit (-1.0f, 1.0f, lo * gain) * half);
            g.fillRect (plot.getX() + x, y0, 2, jmax (1, y1 - y0));
        }
    }
    const double barPos = ppq - barStart;
    const int phx = plot.getX() + (int) (barPos / 4.0 * (double) plot.getWidth());
    g.setColour (col::text);
    g.fillRect (phx, plot.getY(), 2, plot.getHeight());

    g.setColour (col::wheat);
    g.drawText ("WAVEFORM  1 BAR   in (grigio) / out (oro)", r.reduced (12, 4).removeFromTop (18), Justification::centredLeft);
}
} // namespace pgui

//==============================================================================
// titolo in pixel-font 5x7
namespace
{
const char* glyph (char c)
{
    switch (c)
    {
        case 'P': return "11110100011000111110100001000010000";
        case 'S': return "01111100001000001110000010000111110";
        case 'Y': return "10001100010101000100001000010000100";
        case 'G': return "01111100001000010011100011000101111";
        case 'L': return "10000100001000010000100001000011111";
        case 'I': return "11111001000010000100001000010011111";
        case 'T': return "11111001000010000100001000010000100";
        case 'C': return "01111100001000010000100001000001111";
        case 'H': return "10001100011000111111100011000110001";
        case 'K': return "10001100101010011000101001001010001";
        case 'E': return "11111100001000011110100001000011111";
        case 'O': return "01110100011000110001100011000101110";
        case 'N': return "10001110011010110011100011000110001";
        default:  return "00000000000000000000000000000000000";
    }
}

void drawPixelText (Graphics& g, const String& text, int x, int y, int px, Colour top, Colour bottom)
{
    for (int ci = 0; ci < text.length(); ++ci)
    {
        const char* gl = glyph ((char) text[ci]);
        for (int row = 0; row < 7; ++row)
        {
            g.setColour (top.interpolatedWith (bottom, (float) row / 6.0f));
            for (int colI = 0; colI < 5; ++colI)
                if (gl[row * 5 + colI] == '1')
                    g.fillRect (x + (ci * 6 + colI) * px, y + row * px, px, px);
        }
    }
}
} // namespace

PsyGlitchEditor::PsyGlitchEditor (PsyGlitchProcessor& p)
    : AudioProcessorEditor (&p), proc (p), visual (p), grid (p)
{
    using namespace pgui;
    setLookAndFeel (&look);
    auto& st = proc.apvts;

    addAndMakeVisible (visual);
    addAndMakeVisible (grid);

    // pannello globale
    globalPanel.maxCellWidth = 84;
    globalPanel.add<Knob> (st, "mix", "Mix", col::gold);
    globalPanel.add<Knob> (st, "outDb", "Output", col::gold);
    globalPanel.add<ToggleCell> (st, "limiter", "Limiter");
    globalPanel.add<ChoiceCell> (st, "stepDiv", "Step");
    globalPanel.add<Knob> (st, "patLen", "Length", col::gold);
    globalPanel.add<Knob> (st, "chance", "Chance", col::gold);
    globalPanel.add<Knob> (st, "density", "Density", col::gold);
    globalPanel.add<ToggleCell> (st, "tie", "Tie");
    globalPanel.add<ChoiceCell> (st, "liveFx", "Live FX");
    globalPanel.add<Knob> (st, "xfade", "X-Fade", col::gold);
    addAndMakeVisible (globalPanel);

    // pannelli effetto (uno visibile alla volta)
    auto mk = [&] (int fx) { auto pnl = std::make_unique<Panel> (String (pg::kFxNames[fx]).toUpperCase(), laneColour (fx)); return pnl; };
    for (int fx = 0; fx < pg::kNumFx; ++fx)
    {
        auto pnl = mk (fx);
        const auto c = laneColour (fx);
        auto* P = pnl.get();
        switch (fx)
        {
            case pg::fxRetrig:    P->add<ChoiceCell> (st, "rtDiv", "Rate"); P->add<Knob> (st, "rtPitch", "Pitch", c); P->add<Knob> (st, "rtDecay", "Decay", c); break;
            case pg::fxShuffle:   P->add<ChoiceCell> (st, "shDiv", "Slice"); P->add<Knob> (st, "shRange", "Range", c); P->add<Knob> (st, "shRev", "Reverse", c); break;
            case pg::fxStretch:   P->add<Knob> (st, "stAmt", "Amount", c); P->add<ChoiceCell> (st, "stMode", "Mode"); break;
            case pg::fxReverse:   P->add<Knob> (st, "rvSpeed", "Speed", c); break;
            case pg::fxTape:      P->add<ChoiceCell> (st, "tpMode", "Mode"); P->add<Knob> (st, "tpTime", "Time", c); P->add<Knob> (st, "tpCurve", "Curve", c); break;
            case pg::fxGater:     P->add<ChoiceCell> (st, "gtDiv", "Rate"); P->add<Knob> (st, "gtWidth", "Width", c); P->add<Knob> (st, "gtSmooth", "Smooth", c); break;
            case pg::fxLooper:    P->add<ChoiceCell> (st, "lpLen", "Length"); break;
            case pg::fxFilter:    P->add<ChoiceCell> (st, "flType", "Type"); P->add<Knob> (st, "flFrom", "From", c); P->add<Knob> (st, "flTo", "To", c); P->add<Knob> (st, "flReso", "Reso", c); break;
            case pg::fxFreqShift: P->add<Knob> (st, "fsFrom", "From", c); P->add<Knob> (st, "fsTo", "To", c); P->add<Knob> (st, "fsMix", "Mix", c); break;
            case pg::fxComb:      P->add<Knob> (st, "cbFreq", "Freq", c); P->add<Knob> (st, "cbFb", "Feedback", c); P->add<Knob> (st, "cbDamp", "Damp", c); P->add<Knob> (st, "cbMix", "Mix", c); break;
            case pg::fxPitch:     P->add<Knob> (st, "psFrom", "From", c); P->add<Knob> (st, "psTo", "To", c); P->add<Knob> (st, "psMix", "Mix", c); break;
            case pg::fxEcho:      P->add<ChoiceCell> (st, "ecDiv", "Time"); P->add<Knob> (st, "ecFb", "Feedback", c); P->add<Knob> (st, "ecTone", "Tone", c); P->add<Knob> (st, "ecMix", "Mix", c); break;
            default: break;
        }
        addChildComponent (P);
        fxPanels.push_back (std::move (pnl));
    }
    grid.onSelectLane = [this] (int lane) { selectLane (lane); };

    for (int i = 0; i < 4; ++i)
    {
        patBtn[i].setClickingTogglesState (false);
        patBtn[i].onClick = [this, i] { setPattern (i); };
        addAndMakeVisible (patBtn[i]);
    }
    randomBtn.onClick = [this] { proc.randomizePattern (proc.currentPattern()); grid.repaint(); };
    clearBtn.onClick  = [this] { proc.clearPattern (proc.currentPattern()); grid.repaint(); };
    copyBtn.onClick   = [this]
    {
        const int pat = proc.currentPattern();
        for (int s = 0; s < pg::kMaxSteps; ++s) clipboard[s] = proc.getStep (pat, s);
        hasClipboard = true;
    };
    pasteBtn.onClick  = [this]
    {
        if (! hasClipboard) return;
        const int pat = proc.currentPattern();
        for (int s = 0; s < pg::kMaxSteps; ++s) proc.setStep (pat, s, clipboard[s]);
        grid.repaint();
    };
    scopeBtn.onClick = [this] { visual.mode = 0; scopeBtn.setToggleState (true, dontSendNotification); waveBtn.setToggleState (false, dontSendNotification); };
    waveBtn.onClick  = [this] { visual.mode = 1; waveBtn.setToggleState (true, dontSendNotification); scopeBtn.setToggleState (false, dontSendNotification); };
    waveBtn.setToggleState (true, dontSendNotification);
    for (auto* b : { &randomBtn, &clearBtn, &copyBtn, &pasteBtn, &scopeBtn, &waveBtn })
        addAndMakeVisible (b);

    selectLane (0);
    timerCallback();
    startTimerHz (10);
    setSize (1200, 672);
}

PsyGlitchEditor::~PsyGlitchEditor()
{
    setLookAndFeel (nullptr);
}

void PsyGlitchEditor::selectLane (int lane)
{
    for (int i = 0; i < (int) fxPanels.size(); ++i)
        fxPanels[(size_t) i]->setVisible (i == lane);
    grid.selectedLane = lane;
}

void PsyGlitchEditor::setPattern (int pat)
{
    if (auto* prm = proc.apvts.getParameter ("pattern"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) pat));
        prm->endChangeGesture();
    }
    timerCallback();
}

void PsyGlitchEditor::timerCallback()
{
    const int pat = proc.currentPattern();
    for (int i = 0; i < 4; ++i)
        patBtn[i].setToggleState (i == pat, dontSendNotification);
}

void PsyGlitchEditor::paint (Graphics& g)
{
    using namespace pgui;
    g.fillAll (col::bg);
    // trama dithering
    g.setColour (col::panel.withAlpha (0.6f));
    for (int y = 0; y < getHeight(); y += 4)
        for (int x = (y / 4) % 2 * 2; x < getWidth(); x += 4)
            g.fillRect (x, y, 1, 1);

    drawPixelText (g, "PSYGLITCH", 18, 16, 4, col::gold, col::red);
    drawPixelText (g, "KYKEON", 18 + 9 * 6 * 4 + 16, 24, 2, col::violet, col::teal);
    g.setColour (col::dim);
    g.setFont (pixFont (11.0f));
    g.drawText ("break machine v0.1", 18 + 9 * 6 * 4 + 16, 40, 200, 14, Justification::centredLeft);
}

void PsyGlitchEditor::resized()
{
    auto b = getLocalBounds().reduced (12, 0);
    auto header = b.removeFromTop (64).reduced (0, 16);
    header.removeFromLeft (420);
    waveBtn.setBounds (header.removeFromRight (70));
    header.removeFromRight (4);
    scopeBtn.setBounds (header.removeFromRight (70));
    header.removeFromRight (24);
    pasteBtn.setBounds (header.removeFromRight (64));
    header.removeFromRight (4);
    copyBtn.setBounds (header.removeFromRight (60));
    header.removeFromRight (4);
    clearBtn.setBounds (header.removeFromRight (64));
    header.removeFromRight (4);
    randomBtn.setBounds (header.removeFromRight (78));
    header.removeFromRight (24);
    for (int i = 3; i >= 0; --i)
    {
        patBtn[i].setBounds (header.removeFromRight (34));
        header.removeFromRight (3);
    }

    visual.setBounds (b.removeFromTop (150));
    b.removeFromTop (8);
    grid.setBounds (b.removeFromTop (300));
    b.removeFromTop (8);
    auto bottom = b.removeFromTop (128);
    globalPanel.setBounds (bottom.removeFromLeft (850));
    bottom.removeFromLeft (8);
    for (auto& pnl : fxPanels) pnl->setBounds (bottom);
}
