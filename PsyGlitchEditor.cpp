#include "PsyGlitchEditor.h"

using namespace juce;

namespace pgui
{
//============================================================================== mascotte (pixel art originale)
static const char* const kPig[] = {
    "..KK........KK..",
    ".KPPK......KPPK.",
    ".KPLPKKKKKKPLPK.",
    "..KPPPPPPPPPPK..",
    ".KPPPPPPPPPPPPK.",
    "KPPBBPPPPPPBBPPK",
    "KPPBWPPPPPPBWPPK",
    "KPLPPPDDDDPPPLPK",
    "KPLLPDKDDKDPLLPK",
    "KPPPPPDDDDPPPPPK",
    ".KPPPPKKKKPPPPK.",
    "..KPPPPPPPPPPK..",
    "..KPKKPPPPKKPK..",
    "..KK..KKKK..KK..",
};
static const char* const kGirl[] = {
    "......KKKKKKKK......",
    "....KKHHHHHHHHKK....",
    "...KHHHHHHHHHHHHK...",
    "RRKHHHHHHHHHHHHHHKRR",
    "RRKHHhHHHHHHHHhHHKRR",
    ".KHHhHHHHHHHHHHhHHK.",
    "KHHhHHhhHHHHhhHHhHHK",
    "KHHHhSSSSSSSSSShHHHK",
    "KHHHSSSSSSSSSSSSHHHK",
    "KHHSSKKKSSSSKKKSSHHK",
    "KHHSKWEEKSSKWEEKSHHK",
    "KHHSKEEEKSSKEEEKSHHK",
    "KHHSKEWEKSSKEWEKSHHK",
    "KHHSSKKKSSSSKKKSSHHK",
    "KHHSLLSSSSSSSSLLSHHK",
    "KHHHSSSSSMMSSSSSHHHK",
    "KHHHHSSSSSSSSSSHHHHK",
    "KHHHHKSSSSSSSSKHHHHK",
    "KHHHK.KKSSSSKK.KHHHK",
    "KHHK..KCCSSCCK..KHHK",
    "KHK..KCCCCCCCCK..KHK",
    "KK..KCCCCRRCCCCK..KK",
    ".K.KCCCCCRRCCCCCK.K.",
    "...KKKKKKKKKKKKKK...",
};

static Colour spriteColour (char c)
{
    switch (c)
    {
        case 'K': return Colour (0xff1e1423);
        case 'P': return Colour (0xfff5a0be);
        case 'L': return Colour (0xffffcddc);
        case 'D': return Colour (0xffdc6e96);
        case 'B': return Colour (0xff140a14);
        case 'W': return Colours::white;
        case 'H': return Colour (0xff965fe6);
        case 'h': return Colour (0xff693cb4);
        case 'S': return Colour (0xffffe0c8);
        case 'E': return Colour (0xff3cd2c8);
        case 'M': return Colour (0xffc83250);
        case 'R': return Colour (0xffd2405c);
        case 'C': return Colour (0xffe8b84a);
        default:  return Colours::transparentBlack;
    }
}

void drawSprite (Graphics& g, const char* const* rows, int numRows, float x, float y, float px, bool blink)
{
    for (int r = 0; r < numRows; ++r)
    {
        const char* row = rows[r];
        for (int c = 0; row[c] != 0; ++c)
        {
            char ch = row[c];
            if (blink && (ch == 'E' || ch == 'W')) ch = (r == 11 || r == 12) ? 'K' : 'S';
            if (blink && ch == 'K' && (r == 9 || r == 13) && c > 3 && c < 16) ch = 'S';
            const auto colr = spriteColour (ch);
            if (colr.isTransparent()) continue;
            g.setColour (colr);
            g.fillRect (std::floor (x + (float) c * px), std::floor (y + (float) r * px), std::ceil (px), std::ceil (px));
        }
    }
}

Colour laneColour (int fx)
{
    static const uint32 cols[pg::kNumFx] =
        { 0xffe8b84a, 0xffd2405c, 0xff9660ea, 0xff3fd6c6, 0xffe9803f, 0xff7fd65e,
          0xfff06aa8, 0xff4f8ff0, 0xffc9e350, 0xff4fe3e3, 0xffc65ee8, 0xff5ee8a6, 0xffff8f6b, 0xffe6d3a0 };
    return fx >= 0 && fx < pg::kNumFx ? Colour (cols[fx]) : col::dim;
}

Font uiFont (float h, bool bold) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

//==============================================================================
Look::Look()
{
    setColour (ComboBox::textColourId, col::text);
    setColour (PopupMenu::backgroundColourId, col::panel);
    setColour (PopupMenu::textColourId, col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, col::violet);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Label::textColourId, col::text);
    setColour (TextEditor::backgroundColourId, col::cell);
    setColour (TextEditor::textColourId, col::text);
    setColour (TextEditor::highlightColourId, col::violet.withAlpha (0.5f));
    setColour (CaretComponent::caretColourId, col::gold);
}

void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                             float startAngle, float endAngle, Slider& s)
{
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    auto r = Rectangle<float> (size, size).withCentre (bounds.getCentre());
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float lw = jmax (3.0f, radius * 0.17f);
    const float arcR = radius - lw * 0.5f;

    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (col::cell.brighter (0.15f));
    g.strokePath (track, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded));

    const float ang = startAngle + pos * (endAngle - startAngle);
    float from = startAngle;
    if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0)
        from = startAngle + (float) s.valueToProportionOfLength (0.0) * (endAngle - startAngle);
    if (std::abs (ang - from) > 0.01f)
    {
        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, ang), jmax (from, ang), true);
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (val, PathStrokeType (lw * 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (ColourGradient (accent, r.getX(), r.getBottom(), accent.interpolatedWith (col::pink, 0.45f), r.getRight(), r.getY(), false));
        g.strokePath (val, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float br = arcR - lw * 1.2f;
    g.setGradientFill (ColourGradient (col::cell.brighter (0.45f), c.x - br * 0.4f, c.y - br * 0.6f, col::cell.darker (0.3f), c.x + br * 0.4f, c.y + br, true));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (col::edge.brighter (0.3f));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    Path ptr;
    ptr.addRoundedRectangle (-1.6f, -br + 3.0f, 3.2f, br * 0.55f, 1.6f);
    ptr.applyTransform (AffineTransform::rotation (ang).translated (c.x, c.y));
    g.setColour (col::text);
    g.fillPath (ptr);
}

void Look::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::gold : col::cell);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (highlighted ? col::violet : col::edge);
    if (! on) g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    g.setColour (on ? col::bg : col::dim);
    g.setFont (uiFont (12.0f));
    g.drawText (on ? "ON" : "OFF", r, Justification::centred);
}

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    if (on) g.setGradientFill (ColourGradient (col::gold, r.getX(), r.getY(), col::gold.interpolatedWith (col::red, 0.35f), r.getRight(), r.getBottom(), false));
    else g.setColour (down ? col::violet.withAlpha (0.5f) : (highlighted ? col::cell.brighter (0.25f) : col::cell));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (on ? col::gold.brighter (0.4f) : col::edge);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
}

void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? col::bg : col::text);
    g.setFont (uiFont (13.0f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::cell);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 13.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (col::gold);
    g.fillPath (arrow);
}

Font Look::getComboBoxFont (ComboBox&) { return uiFont (12.0f); }
Font Look::getPopupMenuFont()          { return uiFont (14.0f, false); }
Font Look::getLabelFont (Label&)       { return uiFont (12.0f); }

//==============================================================================
static void styleLabel (Label& l, const String& t)
{
    l.setText (t, dontSendNotification);
    l.setJustificationType (Justification::centred);
    l.setFont (uiFont (11.5f));
    l.setColour (Label::textColourId, col::wheat);
    l.setMinimumHorizontalScale (0.7f);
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
    slider.setColour (Slider::textBoxHighlightColourId, col::violet.withAlpha (0.4f));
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
    box.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth() - 2, 104), 24));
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
static void drawPanelBg (Graphics& g, Rectangle<float> r)
{
    g.setGradientFill (ColourGradient (col::panel.brighter (0.06f), r.getX(), r.getY(), col::panel.darker (0.15f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
}

void Panel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    drawPanelBg (g, r);
    g.setColour (accent);
    g.fillRoundedRectangle (r.getX() + 12.0f, r.getY() + 9.0f, 4.0f, 14.0f, 2.0f);
    g.setFont (uiFont (13.0f));
    g.drawText (title, (int) r.getX() + 22, (int) r.getY() + 7, 220, 18, Justification::centredLeft);
    if (subtitle.isNotEmpty())
    {
        g.setColour (col::dim);
        g.setFont (uiFont (11.0f, false));
        g.drawText (subtitle, getLocalBounds().reduced (14, 7).removeFromTop (18), Justification::centredRight);
    }
    // separatori tra i gruppi (es. effetto | filtro | mixer)
    g.setColour (col::edge);
    for (auto& sep : separators) g.fillRect (sep);
}

void Panel::resized()
{
    separators.clear();
    auto inner = getLocalBounds().reduced (10, 6);
    inner.removeFromTop (22);
    if (items.empty()) return;
    const float gapW = 14.0f;
    const float units = (float) items.size();
    const float cellW = jmin ((float) maxCellWidth, ((float) inner.getWidth() - gapW * (float) gaps.size()) / units);
    float x = (float) inner.getX();
    for (int i = 0; i < (int) items.size(); ++i)
    {
        if (std::find (gaps.begin(), gaps.end(), i) != gaps.end())
        {
            separators.push_back (Rectangle<int> ((int) (x + gapW * 0.5f), inner.getY() + 6, 1, inner.getHeight() - 12));
            x += gapW;
        }
        items[(size_t) i]->setBounds (Rectangle<int> ((int) x, inner.getY(), (int) cellW, inner.getHeight()).reduced (2, 0));
        x += cellW;
    }
}

//============================================================================== timeline
Timeline::Timeline (PsyGlitchProcessor& p) : proc (p) {}

double Timeline::snapBeats() const { return kSnapBeats[jlimit (0, 6, proc.model().snap)]; }
double Timeline::snapRound (double b) const { const double s = snapBeats(); return s > 0 ? std::round (b / s) * s : b; }
double Timeline::snapFloor (double b) const { const double s = snapBeats(); return s > 0 ? std::floor (b / s) * s : b; }
double Timeline::beatToX (double b) const { return (double) headerW + (b - proc.model().viewStart) * proc.model().ppb; }
double Timeline::xToBeat (float x) const { return proc.model().viewStart + ((double) x - headerW) / proc.model().ppb; }
double Timeline::viewBeats() const { return (double) jmax (1, getWidth() - headerW) / proc.model().ppb; }

void Timeline::zoomAround (float x, double factor)
{
    auto& m = proc.model();
    const double anchor = xToBeat (jmax ((float) headerW, x));
    m.ppb = jlimit (4.0, 320.0, m.ppb * factor);
    m.viewStart = jmax (0.0, anchor - ((double) jmax ((float) headerW, x) - headerW) / m.ppb);
    repaint();
    if (onViewChanged) onViewChanged();
}

void Timeline::buildRows()
{
    rows.clear();
    int y = 0;
    const auto& m = proc.model();
    for (int l = 0; l < pg::kNumFx; ++l)
    {
        rows.push_back ({ 0, l, -1, y, laneH });
        y += laneH;
        if (m.expanded[l])
            for (int a = 0; a < (int) m.autos.size(); ++a)
                if (m.autos[(size_t) a].lane == l) { rows.push_back ({ 1, l, a, y, autoH }); y += autoH; }
    }
}

int Timeline::totalHeight()
{
    const ScopedLock sl (proc.modelLock());
    buildRows();
    return rows.empty() ? 100 : rows.back().y + rows.back().h + 4;
}

const Timeline::Row* Timeline::rowAt (int y) const
{
    for (auto& r : rows) if (y >= r.y && y < r.y + r.h) return &r;
    return nullptr;
}

int Timeline::blockAt (int lane, float x, int& edge) const
{
    const auto& v = proc.model().blocks[lane];
    edge = 0;
    for (int i = (int) v.size() - 1; i >= 0; --i)
    {
        const float x0 = (float) beatToX (v[(size_t) i].start), x1 = (float) beatToX (v[(size_t) i].start + v[(size_t) i].len);
        if (x >= x0 - 2.0f && x <= x1 + 2.0f)
        {
            const float ew = jmin (8.0f, (x1 - x0) * 0.3f);
            if (x < x0 + ew) edge = -1; else if (x > x1 - ew) edge = 1;
            return i;
        }
    }
    return -1;
}

int Timeline::pointAt (const Row& r, Point<float> pos) const
{
    const auto& pts = proc.model().autos[(size_t) r.autoIdx].pts;
    for (int i = 0; i < (int) pts.size(); ++i)
        if (Point<float> ((float) beatToX (pts[(size_t) i].beat), valueToY (r, pts[(size_t) i].v)).getDistanceFrom (pos) < 8.0f) return i;
    return -1;
}

void Timeline::paint (Graphics& g)
{
    const ScopedLock sl (proc.modelLock());
    buildRows();
    const auto& m = proc.model();
    const int W = getWidth();
    g.fillAll (Colour (0xff120d1b));

    const double vb = viewBeats();
    const double b0 = m.viewStart, b1 = m.viewStart + vb;
    const uint32_t active = proc.engine.vizActive.load();
    const double ppq = proc.engine.vizPpq.load();

    // ---------- griglia (solo area tempo)
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (headerW, 0, W - headerW, getHeight());
        const double sb = snapBeats();
        const double sub = (sb > 0 && sb * m.ppb >= 7.0) ? sb : (m.ppb >= 7.0 ? 1.0 : 4.0);
        for (double b = std::floor (b0 / sub) * sub; b <= b1 + sub; b += sub)
        {
            const float x = (float) beatToX (b);
            const bool bar = std::fmod (std::abs (b) + 1e-6, 4.0) < 1e-3;
            const bool beat = std::fmod (std::abs (b) + 1e-6, 1.0) < 1e-3;
            g.setColour (bar ? col::edge.brighter (0.25f) : (beat ? col::edge.withAlpha (0.8f) : col::edge.withAlpha (0.35f)));
            g.fillRect (x, 0.0f, bar ? 1.5f : 1.0f, (float) getHeight());
        }
        // barre alternate ogni 4 battute (frase)
        for (double b = std::floor (b0 / 16.0) * 16.0; b <= b1; b += 32.0)
        {
            g.setColour (Colours::white.withAlpha (0.018f));
            g.fillRect ((float) beatToX (b), 0.0f, (float) (16.0 * m.ppb), (float) getHeight());
        }

        for (auto& r : rows)
        {
            const auto lc = laneColour (r.lane);
            if (r.type == 0)
            {
                const auto& v = m.blocks[r.lane];
                for (int i = 0; i < (int) v.size(); ++i)
                {
                    const auto& bl = v[(size_t) i];
                    if (bl.start + bl.len < b0 || bl.start > b1) continue;
                    auto rect = Rectangle<float> ((float) beatToX (bl.start), (float) r.y + 3.0f, (float) (bl.len * m.ppb), (float) r.h - 6.0f);
                    const bool playingNow = ((active >> r.lane) & 1u) && ppq >= bl.start && ppq < bl.start + bl.len;
                    if (playingNow)
                    {
                        g.setColour (lc.withAlpha (0.35f));
                        g.fillRoundedRectangle (rect.expanded (2.5f), 8.0f);
                    }
                    g.setGradientFill (ColourGradient (lc.brighter (0.3f), 0, rect.getY(), lc.darker (0.25f), 0, rect.getBottom(), false));
                    g.fillRoundedRectangle (rect, 6.0f);
                    g.setColour (Colours::white.withAlpha (0.28f));
                    g.fillRoundedRectangle (rect.getX() + 4.0f, rect.getY() + 2.5f, jmax (0.0f, rect.getWidth() - 8.0f), 2.5f, 1.2f);
                    g.setColour (Colours::black.withAlpha (0.35f));
                    g.drawRoundedRectangle (rect, 6.0f, 1.0f);
                    if (rect.getWidth() > 70.0f)
                    {
                        g.setColour (col::bg.withAlpha (0.85f));
                        g.setFont (uiFont (11.5f));
                        g.drawText (pg::kFxNames[r.lane], rect.reduced (8.0f, 0.0f).toNearestInt(), Justification::centredLeft);
                    }
                    if (r.lane == hoverLane && i == hoverBlock)
                    {
                        g.setColour (Colours::white.withAlpha (0.7f));
                        g.drawRoundedRectangle (rect, 6.0f, 1.5f);
                        g.setColour (Colours::white.withAlpha (0.8f));
                        g.fillRoundedRectangle (rect.getX() + 2.0f, rect.getCentreY() - 7.0f, 3.0f, 14.0f, 1.5f);
                        g.fillRoundedRectangle (rect.getRight() - 5.0f, rect.getCentreY() - 7.0f, 3.0f, 14.0f, 1.5f);
                    }
                }
            }
            else
            {
                g.setColour (Colours::black.withAlpha (0.25f));
                g.fillRect (headerW, r.y, W - headerW, r.h);
                for (auto& bl : m.blocks[r.lane])
                {
                    g.setColour (lc.withAlpha (0.08f));
                    g.fillRect ((float) beatToX (bl.start), (float) r.y, (float) (bl.len * m.ppb), (float) r.h);
                }
                const auto& au = m.autos[(size_t) r.autoIdx];
                auto pts = au.pts;
                std::sort (pts.begin(), pts.end(), [] (const auto& a, const auto& b) { return a.beat < b.beat; });
                if (! pts.empty())
                {
                    Path line, fill;
                    const float yFirst = valueToY (r, pts.front().v);
                    line.startNewSubPath ((float) headerW, yFirst);
                    for (auto& pt : pts) line.lineTo ((float) beatToX (pt.beat), valueToY (r, pt.v));
                    line.lineTo ((float) W, valueToY (r, pts.back().v));
                    fill = line;
                    fill.lineTo ((float) W, (float) (r.y + r.h - 4));
                    fill.lineTo ((float) headerW, (float) (r.y + r.h - 4));
                    fill.closeSubPath();
                    g.setColour (lc.withAlpha (0.15f));
                    g.fillPath (fill);
                    g.setColour (lc);
                    g.strokePath (line, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
                    for (auto& pt : pts)
                    {
                        const float x = (float) beatToX (pt.beat), y = valueToY (r, pt.v);
                        g.setColour (col::bg);
                        g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
                        g.setColour (lc);
                        g.drawEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f, 2.0f);
                    }
                }
                else
                {
                    g.setColour (col::dim);
                    g.setFont (uiFont (11.0f, false));
                    g.drawText ("clicca per aggiungere punti", headerW + 12, r.y, 260, r.h, Justification::centredLeft);
                }
            }
        }

        // playhead
        if (ppq >= b0 && ppq <= b1)
        {
            const float x = (float) beatToX (ppq);
            g.setColour (col::text.withAlpha (0.18f));
            g.fillRect (x - 3.0f, 0.0f, 6.0f, (float) getHeight());
            g.setColour (col::text);
            g.fillRect (x - 1.0f, 0.0f, 2.0f, (float) getHeight());
        }
    }

    // ---------- intestazioni delle righe
    for (auto& r : rows)
    {
        const auto lc = laneColour (r.lane);
        g.setColour (r.type == 0 ? col::panel : col::panel.darker (0.25f));
        g.fillRect (0, r.y, headerW, r.h);
        g.setColour (col::edge.withAlpha (0.6f));
        g.fillRect (0, r.y + r.h - 1, W, 1);
        if (r.type == 0)
        {
            const bool isSel = r.lane == selectedLane, isAct = (active >> r.lane) & 1u;
            if (isSel)
            {
                g.setColour (lc.withAlpha (0.14f));
                g.fillRect (0, r.y, headerW, r.h);
                g.setColour (lc);
                g.fillRect (0, r.y, 3, r.h);
            }
            // triangolo espandi
            Path tri;
            const float cx = 14.0f, cy = (float) r.y + (float) r.h * 0.5f;
            if (m.expanded[r.lane]) tri.addTriangle (cx - 5, cy - 3, cx + 5, cy - 3, cx, cy + 4);
            else tri.addTriangle (cx - 3, cy - 5, cx - 3, cy + 5, cx + 4, cy);
            g.setColour (col::wheat);
            g.fillPath (tri);
            if (isAct) { g.setColour (lc.withAlpha (0.4f)); g.fillEllipse (25.0f, cy - 8.0f, 16.0f, 16.0f); }
            g.setColour (lc);
            g.fillEllipse (29.0f, cy - 4.0f, 8.0f, 8.0f);
            g.setColour (isSel || isAct ? col::text : col::wheat);
            g.setFont (uiFont (13.0f));
            g.drawText (pg::kFxNames[r.lane], 44, r.y, 100, r.h, Justification::centredLeft);
            int nA = 0;
            for (auto& a : m.autos) if (a.lane == r.lane) ++nA;
            auto pill = Rectangle<float> ((float) headerW - 54.0f, cy - 9.0f, 46.0f, 18.0f);
            g.setColour (m.expanded[r.lane] ? lc.withAlpha (0.25f) : col::cell);
            g.fillRoundedRectangle (pill, 9.0f);
            g.setColour (m.expanded[r.lane] ? col::text : col::dim);
            g.setFont (uiFont (10.5f));
            g.drawText (m.expanded[r.lane] ? "+ AUTO" : (nA > 0 ? "AUTO " + String (nA) : "AUTO"), pill.toNearestInt(), Justification::centred);
        }
        else
        {
            const auto& au = m.autos[(size_t) r.autoIdx];
            const auto& defs = pg::autoParams (au.lane);
            const String name = au.param >= 0 && au.param < (int) defs.size() ? String (defs[(size_t) au.param].label) : String ("?");
            g.setColour (lc.withAlpha (0.6f));
            g.fillRect (22, r.y + 6, 2, r.h - 12);
            g.setColour (col::text);
            g.setFont (uiFont (12.0f));
            g.drawText (name, 32, r.y, headerW - 64, r.h, Justification::centredLeft);
            g.setColour (col::dim);
            g.setFont (uiFont (16.0f));
            g.drawText (juce::CharPointer_UTF8 ("\xc3\x97"), headerW - 30, r.y, 22, r.h, Justification::centred);
        }
    }
    g.setColour (col::edge);
    g.fillRect (headerW - 1, 0, 1, getHeight());
}

void Timeline::showAddAutoMenu (int lane)
{
    PopupMenu menu;
    const auto& defs = pg::autoParams (lane);
    {
        const ScopedLock sl (proc.modelLock());
        for (int i = 0; i < (int) defs.size(); ++i)
        {
            bool used = false;
            for (auto& a : proc.model().autos) if (a.lane == lane && a.param == i) used = true;
            menu.addItem (i + 1, defs[(size_t) i].label, ! used && (int) proc.model().autos.size() < pg::kMaxAuto);
        }
    }
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, lane] (int res)
    {
        if (res <= 0) return;
        const auto& d = pg::autoParams (lane);
        TimelineModel::Auto a;
        a.lane = lane; a.param = res - 1;
        float v = 0.5f;
        if (auto* prm = proc.apvts.getParameter (d[(size_t) (res - 1)].id)) v = prm->getValue();
        a.pts.push_back ({ std::floor (proc.model().viewStart / 4.0) * 4.0, v }); // parte dal valore attuale
        {
            const ScopedLock sl (proc.modelLock());
            proc.model().autos.push_back (a);
            proc.model().expanded[lane] = true;
        }
        proc.publish();
        if (onLayoutChanged) onLayoutChanged();
        repaint();
    });
}

void Timeline::mouseDown (const MouseEvent& e)
{
    buildRows();
    const Row* rp = rowAt (e.y);
    if (rp == nullptr) return;
    const Row r = *rp;
    auto& m = proc.model();

    if (e.x < headerW)
    {
        if (r.type == 0)
        {
            if (e.x < 24)
            {
                { const ScopedLock sl (proc.modelLock()); m.expanded[r.lane] = ! m.expanded[r.lane]; }
                if (onLayoutChanged) onLayoutChanged();
            }
            else if (e.x > headerW - 56)
            {
                if (! m.expanded[r.lane]) { { const ScopedLock sl (proc.modelLock()); m.expanded[r.lane] = true; } if (onLayoutChanged) onLayoutChanged(); }
                else showAddAutoMenu (r.lane);
            }
            selectedLane = r.lane;
            if (onSelectLane) onSelectLane (r.lane);
        }
        else if (e.x > headerW - 32)
        {
            { const ScopedLock sl (proc.modelLock()); m.autos.erase (m.autos.begin() + r.autoIdx); }
            proc.publish();
            if (onLayoutChanged) onLayoutChanged();
        }
        else { selectedLane = r.lane; if (onSelectLane) onSelectLane (r.lane); }
        repaint();
        return;
    }

    const double beat = jmax (0.0, xToBeat (e.position.x));
    if (r.type == 0)
    {
        if (selectedLane != r.lane) { selectedLane = r.lane; if (onSelectLane) onSelectLane (r.lane); }
        int edge = 0;
        const int bi = blockAt (r.lane, e.position.x, edge);
        const ScopedLock sl (proc.modelLock());
        auto& v = m.blocks[r.lane];
        dragLane = r.lane;
        if (bi >= 0 && (e.mods.isRightButtonDown() || e.mods.isCtrlDown()))
        {
            v.erase (v.begin() + bi);
            drag = None;
        }
        else if (bi >= 0)
        {
            dragBlock = bi;
            drag = edge < 0 ? ResizeL : (edge > 0 ? ResizeR : Move);
            dragOffset = beat - v[(size_t) bi].start;
            dragAnchor = v[(size_t) bi].start + v[(size_t) bi].len;
        }
        else if (! e.mods.isRightButtonDown())
        {
            const double sb = snapBeats() > 0 ? snapBeats() : 0.25;
            const double st = snapBeats() > 0 ? snapFloor (beat) : beat;
            v.push_back ({ st, sb });
            dragBlock = (int) v.size() - 1;
            dragAnchor = st;
            drag = Create;
        }
    }
    else
    {
        const ScopedLock sl (proc.modelLock());
        auto& pts = m.autos[(size_t) r.autoIdx].pts;
        const int pi = pointAt (r, e.position);
        dragAuto = r.autoIdx;
        if (pi >= 0 && (e.mods.isRightButtonDown() || e.mods.isCtrlDown())) { pts.erase (pts.begin() + pi); drag = None; }
        else if (pi >= 0) { dragPt = pi; drag = DragPoint; }
        else if (! e.mods.isRightButtonDown())
        {
            pts.push_back ({ snapRound (beat), yToValue (r, e.position.y) });
            dragPt = (int) pts.size() - 1;
            drag = DragPoint;
        }
        dragLane = r.lane;
    }
    proc.publish();
    repaint();
}

void Timeline::mouseDrag (const MouseEvent& e)
{
    if (drag == None) return;
    auto& m = proc.model();
    const double beat = jmax (0.0, xToBeat (e.position.x));
    const double minLen = snapBeats() > 0 ? snapBeats() : 1.0 / 32.0;
    {
        const ScopedLock sl (proc.modelLock());
        if (drag == DragPoint)
        {
            auto& pts = m.autos[(size_t) dragAuto].pts;
            if (dragPt < 0 || dragPt >= (int) pts.size()) return;
            const Row* rp = nullptr;
            for (auto& r : rows) if (r.type == 1 && r.autoIdx == dragAuto) rp = &r;
            pts[(size_t) dragPt].beat = snapRound (beat);
            if (rp) pts[(size_t) dragPt].v = yToValue (*rp, e.position.y);
        }
        else
        {
            auto& v = m.blocks[dragLane];
            if (dragBlock < 0 || dragBlock >= (int) v.size()) return;
            auto& b = v[(size_t) dragBlock];
            if (drag == Move) b.start = jmax (0.0, snapRound (beat - dragOffset));
            else if (drag == ResizeR || drag == Create)
            {
                const double end = jmax (b.start + minLen, snapBeats() > 0 ? std::ceil ((beat - 1e-9) / snapBeats()) * snapBeats() : beat);
                b.len = end - b.start;
            }
            else if (drag == ResizeL)
            {
                const double st = jlimit (0.0, dragAnchor - minLen, snapRound (beat));
                b.start = st; b.len = dragAnchor - st;
            }
        }
    }
    proc.publish();
    repaint();
}

void Timeline::mouseUp (const MouseEvent&)
{
    if (drag == None) return;
    {
        const ScopedLock sl (proc.modelLock());
        if (drag == DragPoint)
        {
            auto& pts = proc.model().autos[(size_t) dragAuto].pts;
            std::sort (pts.begin(), pts.end(), [] (const auto& a, const auto& b) { return a.beat < b.beat; });
        }
        else proc.normaliseLane (dragLane);
    }
    drag = None;
    proc.publish();
    repaint();
}

void Timeline::mouseDoubleClick (const MouseEvent& e)
{
    buildRows();
    const Row* rp = rowAt (e.y);
    if (rp == nullptr || e.x < headerW) return;
    {
        const ScopedLock sl (proc.modelLock());
        if (rp->type == 0)
        {
            int edge = 0;
            const int bi = blockAt (rp->lane, e.position.x, edge);
            if (bi >= 0) proc.model().blocks[rp->lane].erase (proc.model().blocks[rp->lane].begin() + bi);
        }
        else
        {
            const int pi = pointAt (*rp, e.position);
            auto& pts = proc.model().autos[(size_t) rp->autoIdx].pts;
            if (pi >= 0) pts.erase (pts.begin() + pi);
        }
    }
    drag = None;
    proc.publish();
    repaint();
}

void Timeline::mouseMove (const MouseEvent& e)
{
    buildRows();
    const Row* rp = rowAt (e.y);
    hoverLane = -1; hoverBlock = -1; hoverEdge = 0;
    if (rp != nullptr && rp->type == 0 && e.x >= headerW)
    {
        hoverBlock = blockAt (rp->lane, e.position.x, hoverEdge);
        if (hoverBlock >= 0) hoverLane = rp->lane;
    }
    setMouseCursor (hoverBlock >= 0 ? (hoverEdge != 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::DraggingHandCursor) : MouseCursor::NormalCursor);
    repaint();
}

void Timeline::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        zoomAround (e.position.x, w.deltaY > 0 ? 1.15 : 1.0 / 1.15);
        return;
    }
    if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY))
    {
        const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY;
        proc.model().viewStart = jmax (0.0, proc.model().viewStart - (double) d * viewBeats() * 0.25);
        repaint();
        if (onViewChanged) onViewChanged();
        return;
    }
    Component::mouseWheelMove (e, w); // scroll verticale nel viewport
}

//============================================================================== righello
void Ruler::paint (Graphics& g)
{
    const auto& m = proc.model();
    g.fillAll (col::panel);
    g.setColour (col::edge);
    g.fillRect (0, getHeight() - 1, getWidth(), 1);
    g.setColour (col::dim);
    g.setFont (uiFont (11.0f, false));
    g.drawText ("battuta", 10, 0, Timeline::headerW - 20, getHeight(), Justification::centredLeft);

    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (Timeline::headerW, 0, getWidth() - Timeline::headerW, getHeight());
    const double b0 = m.viewStart, b1 = m.viewStart + tl.viewBeats();
    int barStep = 1;
    while (barStep * 4.0 * m.ppb < 46.0) barStep *= 2;
    for (int bar = (int) std::floor (b0 / 4.0); bar * 4.0 <= b1 + 4.0; ++bar)
    {
        const float x = (float) tl.beatToX (bar * 4.0);
        if (bar % barStep == 0)
        {
            g.setColour (col::wheat);
            g.fillRect (x, 6.0f, 1.0f, (float) getHeight() - 6.0f);
            g.setFont (uiFont (12.0f));
            g.drawText (String (bar + 1), (int) x + 4, 0, 50, getHeight() - 6, Justification::centredLeft);
        }
        if (m.ppb >= 10.0)
            for (int bt = 1; bt < 4; ++bt)
            {
                g.setColour (col::dim.withAlpha (0.6f));
                g.fillRect ((float) tl.beatToX (bar * 4.0 + bt), (float) getHeight() - 7.0f, 1.0f, 6.0f);
            }
    }
    const double ppq = proc.engine.vizPpq.load();
    const float x = (float) tl.beatToX (ppq);
    Path tri;
    tri.addTriangle (x - 6.0f, 0.0f, x + 6.0f, 0.0f, x, 9.0f);
    g.setColour (col::text);
    g.fillPath (tri);
}

void Ruler::mouseDrag (const MouseEvent& e)
{
    auto& m = proc.model();
    m.viewStart = jmax (0.0, m.viewStart - (double) (e.position.x - lastX) / m.ppb);
    lastX = e.position.x;
    tl.repaint(); repaint();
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
    auto rf = getLocalBounds().toFloat();
    g.setColour (Colour (0xff09070e));
    g.fillRoundedRectangle (rf, 10.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 10.0f, 1.0f);

    auto plot = getLocalBounds().reduced (12, 8).withTrimmedTop (18).toFloat();
    const float midY = plot.getCentreY();
    const float half = plot.getHeight() * 0.5f;
    g.setColour (col::edge.withAlpha (0.5f));
    for (int i = 1; i < 16; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / 16.0f;
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
    }
    g.setColour (col::edge);
    g.drawHorizontalLine ((int) midY, plot.getX(), plot.getRight());
    g.setFont (uiFont (12.0f));

    if (mode == 0)
    {
        g.setColour (col::wheat);
        g.drawText ("SCOPE  -  1 beat   gain x" + String (displayGain, 1), getLocalBounds().reduced (14, 4).removeFromTop (20), Justification::centredLeft);
        if (beatData.size() > 1)
        {
            Path path;
            const float n = (float) (beatData.size() - 1);
            for (size_t i = 0; i < beatData.size(); ++i)
            {
                const float x = plot.getX() + plot.getWidth() * (float) i / n;
                const float y = midY - jlimit (-1.0f, 1.0f, beatData[i] * displayGain) * half;
                if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
            }
            g.setColour (col::violet.withAlpha (0.25f));
            g.strokePath (path, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (col::gold);
            g.strokePath (path, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        return;
    }

    auto& e = proc.engine;
    const double ppq = e.vizPpq.load();
    const double barStart = std::floor (ppq / 4.0) * 4.0;
    {
        const ScopedLock sl (proc.modelLock());
        int stripe = 0;
        for (int fx = 0; fx < pg::kNumFx; ++fx)
        {
            bool any = false;
            for (auto& bl : proc.model().blocks[fx])
            {
                const double s0 = std::max (bl.start, barStart), s1 = std::min (bl.start + bl.len, barStart + 4.0);
                if (s1 <= s0) continue;
                any = true;
                const float x0 = plot.getX() + plot.getWidth() * (float) ((s0 - barStart) / 4.0);
                const float x1 = plot.getX() + plot.getWidth() * (float) ((s1 - barStart) / 4.0);
                g.setColour (laneColour (fx).withAlpha (0.10f));
                g.fillRect (x0, plot.getY(), x1 - x0, plot.getHeight());
                g.setColour (laneColour (fx));
                g.fillRect (x0 + 1.0f, plot.getBottom() - 3.0f - (float) stripe * 4.0f, x1 - x0 - 2.0f, 3.0f);
            }
            if (any) ++stripe;
        }
        for (int bt = 1; bt < 4; ++bt)
        {
            g.setColour (col::edge);
            g.fillRect (plot.getX() + plot.getWidth() * (float) bt / 4.0f, plot.getY(), 1.0f, plot.getHeight());
        }
    }

    float peak = 1.0e-4f;
    for (int i = 0; i < pg::kBarBins; ++i) peak = jmax (peak, std::abs (e.barMinOut[i]), std::abs (e.barMaxOut[i]), std::abs (e.barMaxIn[i]));
    const float gain = jlimit (1.0f, 20.0f, 0.9f / peak);
    const int W = (int) plot.getWidth();
    for (int pass = 0; pass < 2; ++pass)
    {
        const float* mn = pass == 0 ? e.barMinIn : e.barMinOut;
        const float* mx = pass == 0 ? e.barMaxIn : e.barMaxOut;
        Path env;
        std::vector<float> lo ((size_t) W), hi ((size_t) W);
        for (int x = 0; x < W; ++x)
        {
            const int b0 = x * pg::kBarBins / W, b1 = jmin (pg::kBarBins, (x + 1) * pg::kBarBins / W + 1);
            float l = 0.0f, h = 0.0f;
            for (int b = b0; b < b1; ++b) { l = jmin (l, mn[b]); h = jmax (h, mx[b]); }
            lo[(size_t) x] = midY - jlimit (-1.0f, 1.0f, l * gain) * half;
            hi[(size_t) x] = midY - jlimit (-1.0f, 1.0f, h * gain) * half;
        }
        env.startNewSubPath (plot.getX(), hi[0]);
        for (int x = 1; x < W; ++x) env.lineTo (plot.getX() + (float) x, hi[(size_t) x]);
        for (int x = W - 1; x >= 0; --x) env.lineTo (plot.getX() + (float) x, lo[(size_t) x]);
        env.closeSubPath();
        if (pass == 0) { g.setColour (col::dim.withAlpha (0.22f)); g.fillPath (env); }
        else
        {
            g.setGradientFill (ColourGradient (col::gold, plot.getX(), plot.getY(), col::pink, plot.getRight(), plot.getBottom(), false));
            g.fillPath (env);
        }
    }
    const float phx = plot.getX() + (float) ((ppq - barStart) / 4.0) * plot.getWidth();
    g.setColour (col::text);
    g.fillRoundedRectangle (phx - 1.0f, plot.getY(), 2.0f, plot.getHeight(), 1.0f);

    g.setColour (col::wheat);
    g.drawText ("WAVEFORM  -  battuta corrente   in (grigio)  out (oro)", getLocalBounds().reduced (14, 4).removeFromTop (20), Justification::centredLeft);
}

//==============================================================================
void Mascots::paint (Graphics& g)
{
    auto rf = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xff2a1a3d), rf.getX(), rf.getY(), Colour (0xff140e1e), rf.getX(), rf.getBottom(), false));
    g.fillRoundedRectangle (rf, 10.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 10.0f, 1.0f);

    // stelline
    Random rnd (7);
    for (int i = 0; i < 26; ++i)
    {
        const float x = rf.getX() + rnd.nextFloat() * rf.getWidth(), y = rf.getY() + rnd.nextFloat() * rf.getHeight() * 0.6f;
        const float tw = 0.5f + 0.5f * std::sin ((float) frame * 0.15f + (float) i);
        g.setColour (col::wheat.withAlpha (0.15f + 0.35f * tw));
        g.fillRect (x, y, 2.0f, 2.0f);
    }

    const double ppq = proc.engine.vizPpq.load();
    const float beatPh = (float) (ppq - std::floor (ppq));
    const float hop = std::abs (std::sin (MathConstants<float>::pi * beatPh));
    const uint32_t active = proc.engine.vizActive.load();

    // ragazza chibi
    const float gpx = 5.0f;
    const float gw = 20.0f * gpx;
    const float gx = rf.getX() + 16.0f, gy = rf.getBottom() - 24.0f * gpx - 14.0f - hop * 5.0f;
    const bool blink = (frame % 70) < 4;
    g.setColour (Colours::black.withAlpha (0.3f));
    g.fillEllipse (gx + 10.0f, rf.getBottom() - 16.0f, gw - 20.0f, 8.0f);
    drawSprite (g, kGirl, 24, gx, gy, gpx, blink);

    // maialini che saltano a tempo (alternati)
    const float ppx = 3.0f;
    for (int k = 0; k < 2; ++k)
    {
        const float ph = k == 0 ? beatPh : std::fmod (beatPh + 0.5f, 1.0f);
        const float h = std::abs (std::sin (MathConstants<float>::pi * ph)) * (active != 0 ? 16.0f : 6.0f);
        const float px = gx + gw + 8.0f + (float) k * 52.0f;
        const float py = rf.getBottom() - 14.0f * ppx - 12.0f - h;
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillEllipse (px + 6.0f, rf.getBottom() - 14.0f, 36.0f, 6.0f);
        drawSprite (g, kPig, 14, px, py, ppx);
    }

    // fumetto con gli effetti attivi
    String msg;
    for (int fx = 0; fx < pg::kNumFx; ++fx)
        if ((active >> fx) & 1u) msg << (msg.isEmpty() ? "" : " + ") << String (pg::kFxNames[fx]).toUpperCase();
    if (msg.isEmpty()) msg = "kykeon...";
    else msg << "!";
    auto bubble = Rectangle<float> (rf.getX() + 12.0f, rf.getY() + 10.0f, rf.getWidth() - 24.0f, 40.0f);
    g.setColour (col::text);
    g.fillRoundedRectangle (bubble, 10.0f);
    Path tail;
    tail.addTriangle (gx + 60.0f, bubble.getBottom() - 1.0f, gx + 78.0f, bubble.getBottom() - 1.0f, gx + 64.0f, bubble.getBottom() + 12.0f);
    g.fillPath (tail);
    g.setColour (col::bg);
    g.setFont (uiFont (12.5f));
    g.drawFittedText (msg, bubble.reduced (10.0f, 3.0f).toNearestInt(), Justification::centred, 2, 0.7f);
}
} // namespace pgui

//============================================================================== titolo pixel 5x7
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
            for (int c = 0; c < 5; ++c)
                if (gl[row * 5 + c] == '1')
                    g.fillRect (x + (ci * 6 + c) * px, y + row * px, px, px);
        }
    }
}
} // namespace

PsyGlitchEditor::PsyGlitchEditor (PsyGlitchProcessor& p)
    : AudioProcessorEditor (&p), proc (p), visual (p), timeline (p), ruler (p, timeline), mascots (p)
{
    using namespace pgui;
    setLookAndFeel (&look);
    auto& st = proc.apvts;

    addAndMakeVisible (visual);
    addAndMakeVisible (ruler);
    viewport.setViewedComponent (&timeline, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (10);
    addAndMakeVisible (viewport);
    hbar.addListener (this);
    hbar.setAutoHide (false);
    hbar.setColour (ScrollBar::thumbColourId, col::violet.withAlpha (0.7f));
    addAndMakeVisible (hbar);
    addAndMakeVisible (mascots);

    timeline.onSelectLane = [this] (int lane) { selectLane (lane); };
    timeline.onLayoutChanged = [this] { layoutTimeline(); };
    timeline.onViewChanged = [this] { ruler.repaint(); updateScrollBar(); };

    globalPanel.maxCellWidth = 90;
    globalPanel.add<Knob> (st, "mix", "Mix", col::gold);
    globalPanel.add<Knob> (st, "outDb", "Output", col::gold);
    globalPanel.add<ToggleCell> (st, "limiter", "Limiter");
    globalPanel.addGap();
    globalPanel.add<ChoiceCell> (st, "liveFx", "Live FX");
    globalPanel.add<Knob> (st, "xfade", "X-Fade", col::gold);
    globalPanel.add<Knob> (st, "density", "Rnd Density", col::gold);
    addAndMakeVisible (globalPanel);

    auto addModMix = [&] (Panel* P, const String& pre, Colour c)
    {
        P->addGap();
        P->add<ChoiceCell> (st, pre + "FType", "Filter");
        P->add<Knob> (st, pre + "FFreq", "Freq", c);
        P->add<Knob> (st, pre + "FQ", "Q", c);
        P->addGap();
        P->add<Knob> (st, pre + "Mix", "Mix", c);
        P->add<Knob> (st, pre + "Pan", "Pan", c);
        P->add<Knob> (st, pre + "Vol", "Volume", c);
    };
    for (int fx = 0; fx < pg::kNumFx; ++fx)
    {
        auto pnl = std::make_unique<Panel> (String (pg::kFxNames[fx]).toUpperCase(), laneColour (fx));
        pnl->subtitle = "valori base: le automazioni nella timeline li sostituiscono";
        const auto c = laneColour (fx);
        auto* P = pnl.get();
        switch (fx)
        {
            case pg::fxRetrig:
                P->add<ChoiceCell> (st, "rtMode", "Timing"); P->add<Knob> (st, "rtInit", "Initial Spd", c); P->add<Knob> (st, "rtFinal", "Final Spd", c);
                P->add<Knob> (st, "rtTrans", "Transition", c); P->add<Knob> (st, "rtDecay", "Decay", c); P->add<Knob> (st, "rtPitch", "Pitch", c);
                addModMix (P, "rt", c); break;
            case pg::fxShuffle:
                P->add<ChoiceCell> (st, "shMode", "Timing"); P->add<Knob> (st, "shMin", "Min Time", c); P->add<Knob> (st, "shMax", "Max Time", c);
                P->add<Knob> (st, "shRange", "Range", c); P->add<Knob> (st, "shShuffle", "Shuffle", c); P->add<Knob> (st, "shRepeat", "Repeat", c);
                P->add<Knob> (st, "shRev", "Reverse", c); addModMix (P, "sh", c); break;
            case pg::fxStretch:
                P->add<ChoiceCell> (st, "stMode", "Mode"); P->add<Knob> (st, "stSpeed", "Speed", c); P->add<Knob> (st, "stGrain", "Grain Size", c);
                P->add<Knob> (st, "stJitter", "Jitter", c); P->add<Knob> (st, "stSmooth", "Smoothing", c); P->add<Knob> (st, "stGmDepth", "GM Depth", c);
                P->add<Knob> (st, "stGmAtk", "GM Attack", c); P->add<Knob> (st, "stGmRel", "GM Release", c); addModMix (P, "st", c); break;
            case pg::fxReverse:   P->add<Knob> (st, "rvSpeed", "Speed", c); break;
            case pg::fxTape:      P->add<ChoiceCell> (st, "tpMode", "Mode"); P->add<Knob> (st, "tpTime", "Time", c); P->add<Knob> (st, "tpCurve", "Curve", c); break;
            case pg::fxLooper:    P->add<ChoiceCell> (st, "lpLen", "Length"); break;
            case pg::fxGater:     P->add<ChoiceCell> (st, "gtDiv", "Rate"); P->add<Knob> (st, "gtWidth", "Width", c); P->add<Knob> (st, "gtSmooth", "Smooth", c); break;
            case pg::fxFilter:    P->add<ChoiceCell> (st, "flType", "Type"); P->add<Knob> (st, "flFrom", "From", c); P->add<Knob> (st, "flTo", "To", c); P->add<Knob> (st, "flReso", "Reso", c); break;
            case pg::fxPitch:     P->add<Knob> (st, "psFrom", "From", c); P->add<Knob> (st, "psTo", "To", c); P->add<Knob> (st, "psMix", "Mix", c); break;
            case pg::fxFreqShift: P->add<Knob> (st, "fsFrom", "From", c); P->add<Knob> (st, "fsTo", "To", c); P->add<Knob> (st, "fsMix", "Mix", c); break;
            case pg::fxComb:      P->add<Knob> (st, "cbFreq", "Freq", c); P->add<Knob> (st, "cbFb", "Feedback", c); P->add<Knob> (st, "cbDamp", "Damp", c); P->add<Knob> (st, "cbMix", "Mix", c); break;
            case pg::fxPhaser:
                P->add<ChoiceCell> (st, "phStages", "Stages"); P->add<Knob> (st, "phSpectrum", "Spectrum", c); P->add<Knob> (st, "phDepth", "Depth", c);
                P->add<Knob> (st, "phFb", "Feedback", c); P->add<Knob> (st, "phMix", "Mix", c); P->add<ChoiceCell> (st, "phBass", "Bass Sanct.");
                P->addGap(); P->add<ChoiceCell> (st, "phRate", "LFO Rate"); P->add<ChoiceCell> (st, "phWave", "Wave");
                P->add<Knob> (st, "phPhase", "Phase", c); P->add<Knob> (st, "phOffset", "St. Offset", c); break;
            case pg::fxFlanger:
                P->add<Knob> (st, "fgDepth", "Depth", c); P->add<Knob> (st, "fgDelay", "Delay", c); P->add<Knob> (st, "fgMix", "Mix", c);
                P->add<Knob> (st, "fgAutomix", "Automix", c); P->add<Knob> (st, "fgFb", "Feedback", c); P->add<Knob> (st, "fgDrive", "Drive", c);
                P->add<ChoiceCell> (st, "fgBass", "Bass Sanct."); P->addGap(); P->add<ChoiceCell> (st, "fgRate", "LFO Rate");
                P->add<ChoiceCell> (st, "fgWave", "Wave"); P->add<Knob> (st, "fgPhase", "Phase", c); P->add<Knob> (st, "fgOffset", "St. Offset", c); break;
            case pg::fxEcho:      P->add<ChoiceCell> (st, "ecDiv", "Time"); P->add<Knob> (st, "ecFb", "Feedback", c); P->add<Knob> (st, "ecTone", "Tone", c); P->add<Knob> (st, "ecMix", "Mix", c); break;
            default: break;
        }
        addChildComponent (P);
        fxPanels.push_back (std::move (pnl));
    }

    for (int i = 0; i < 7; ++i) snapBox.addItem (pgui::kSnapNames[i], i + 1);
    snapBox.setSelectedId (proc.model().snap + 1, dontSendNotification);
    snapBox.onChange = [this] { proc.model().snap = snapBox.getSelectedId() - 1; timeline.repaint(); };
    snapBox.setTooltip ("Griglia di aggancio dei blocchi");
    addAndMakeVisible (snapBox);
    followBtn.setClickingTogglesState (true);
    followBtn.setToggleState (proc.model().follow, dontSendNotification);
    followBtn.onClick = [this] { proc.model().follow = followBtn.getToggleState(); };
    followBtn.setTooltip ("La timeline segue il cursore di Cubase / Ableton");
    zoomOut.onClick = [this] { timeline.zoomAround ((float) Timeline::headerW, 1.0 / 1.4); };
    zoomIn.onClick  = [this] { timeline.zoomAround ((float) Timeline::headerW, 1.4); };
    randomBtn.setTooltip ("Riempie 4 battute (dove sta il cursore o all'inizio della vista) con un break casuale");
    randomBtn.onClick = [this] { proc.randomizeRange (editRangeStart(), 16.0, false); proc.publish(); timeline.repaint(); };
    layerBtn.onClick  = [this] { proc.randomizeRange (editRangeStart(), 16.0, true); proc.publish(); timeline.repaint(); };
    clearBtn.onClick  = [this] { proc.clearRange (editRangeStart(), 16.0); proc.publish(); timeline.repaint(); };
    scopeBtn.onClick = [this] { visual.mode = 0; scopeBtn.setToggleState (true, dontSendNotification); waveBtn.setToggleState (false, dontSendNotification); };
    waveBtn.onClick  = [this] { visual.mode = 1; waveBtn.setToggleState (true, dontSendNotification); scopeBtn.setToggleState (false, dontSendNotification); };
    waveBtn.setToggleState (true, dontSendNotification);
    for (auto* b : { &followBtn, &zoomOut, &zoomIn, &randomBtn, &layerBtn, &clearBtn, &scopeBtn, &waveBtn })
        addAndMakeVisible (b);

    selectLane (pg::fxFilter);
    startTimerHz (30);
    setResizable (true, true);
    setResizeLimits (1100, 760, 2200, 1400);
    setSize (1280, 860);
}

PsyGlitchEditor::~PsyGlitchEditor()
{
    hbar.removeListener (this);
    setLookAndFeel (nullptr);
}

double PsyGlitchEditor::editRangeStart() const
{
    const double ppq = proc.hostPlaying.load() ? proc.engine.vizPpq.load() : proc.model().viewStart;
    return std::floor (std::max (0.0, ppq) / 4.0) * 4.0;
}

void PsyGlitchEditor::selectLane (int lane)
{
    for (int i = 0; i < (int) fxPanels.size(); ++i)
        fxPanels[(size_t) i]->setVisible (i == lane);
    timeline.selectedLane = lane;
    timeline.repaint();
}

void PsyGlitchEditor::layoutTimeline()
{
    timeline.setSize (viewport.getWidth() - viewport.getScrollBarThickness(), jmax (viewport.getHeight(), timeline.totalHeight()));
    timeline.repaint();
}

void PsyGlitchEditor::updateScrollBar()
{
    double end = 64.0;
    {
        const ScopedLock sl (proc.modelLock());
        for (auto& v : proc.model().blocks) for (auto& b : v) end = std::max (end, b.start + b.len);
    }
    const double vb = timeline.viewBeats();
    end = std::max (end + 32.0, proc.model().viewStart + vb + 16.0);
    hbar.setRangeLimits (0.0, end, dontSendNotification);
    hbar.setCurrentRange (proc.model().viewStart, vb, dontSendNotification);
}

void PsyGlitchEditor::scrollBarMoved (ScrollBar*, double newRangeStart)
{
    proc.model().viewStart = jmax (0.0, newRangeStart);
    timeline.repaint();
    ruler.repaint();
}

void PsyGlitchEditor::timerCallback()
{
    // FOLLOW: la vista segue il cursore del DAW quando suona
    const double ppq = proc.engine.vizPpq.load();
    auto& m = proc.model();
    if (m.follow && proc.hostPlaying.load() && ppq != lastPpq)
    {
        const double vb = timeline.viewBeats();
        if (ppq < m.viewStart || ppq > m.viewStart + vb * 0.85)
            m.viewStart = std::max (0.0, std::floor ((ppq - vb * 0.1) / 4.0) * 4.0);
    }
    lastPpq = ppq;
    if (snapBox.getSelectedId() != m.snap + 1) snapBox.setSelectedId (m.snap + 1, dontSendNotification);
    timeline.repaint();
    ruler.repaint();
    updateScrollBar();
    repaint (0, 0, 470, 64);
}

void PsyGlitchEditor::paint (Graphics& g)
{
    using namespace pgui;
    g.setGradientFill (ColourGradient (Colour (0xff15101f), 0.0f, 0.0f, col::bg, 0.0f, (float) getHeight(), false));
    g.fillAll();
    drawPixelText (g, "PSYGLITCH", 20, 16, 4, col::gold, col::red);
    drawPixelText (g, "KYKEON", 20 + 9 * 6 * 4 + 14, 22, 2, col::violet, col::teal);
    g.setColour (col::dim);
    g.setFont (uiFont (11.0f, false));
    g.drawText ("timeline v0.4", 20 + 9 * 6 * 4 + 14, 38, 150, 14, Justification::centredLeft);
    const double ppq = proc.engine.vizPpq.load();
    const float hop = std::abs (std::sin (MathConstants<float>::pi * (float) (ppq - std::floor (ppq))));
    drawSprite (g, pgui::kPig, 14, 400.0f, 22.0f - hop * 8.0f, 2.5f);
    // cornice della timeline
    g.setColour (col::edge);
    g.drawRoundedRectangle (ruler.getBounds().getUnion (hbar.getBounds()).toFloat().expanded (2.0f), 8.0f, 1.0f);
}

void PsyGlitchEditor::resized()
{
    auto b = getLocalBounds().reduced (12, 0);
    auto header = b.removeFromTop (64).reduced (0, 18);
    header.removeFromLeft (450);
    waveBtn.setBounds (header.removeFromRight (64));
    header.removeFromRight (4);
    scopeBtn.setBounds (header.removeFromRight (64));
    header.removeFromRight (16);
    clearBtn.setBounds (header.removeFromRight (104));
    header.removeFromRight (4);
    layerBtn.setBounds (header.removeFromRight (70));
    header.removeFromRight (4);
    randomBtn.setBounds (header.removeFromRight (112));
    header.removeFromRight (16);
    zoomIn.setBounds (header.removeFromRight (30));
    header.removeFromRight (3);
    zoomOut.setBounds (header.removeFromRight (30));
    header.removeFromRight (8);
    followBtn.setBounds (header.removeFromRight (78));
    header.removeFromRight (8);
    snapBox.setBounds (header.removeFromRight (84));

    visual.setBounds (b.removeFromTop (104));
    b.removeFromTop (8);
    auto bottom = b.removeFromBottom (248);
    b.removeFromBottom (8);
    ruler.setBounds (b.removeFromTop (26));
    hbar.setBounds (b.removeFromBottom (14).withTrimmedLeft (pgui::Timeline::headerW));
    viewport.setBounds (b);
    layoutTimeline();
    updateScrollBar();

    bottom.removeFromBottom (8);
    mascots.setBounds (bottom.removeFromRight (236));
    bottom.removeFromRight (8);
    auto fxArea = bottom.removeFromTop (118);
    for (auto& pnl : fxPanels) pnl->setBounds (fxArea);
    bottom.removeFromTop (8);
    globalPanel.setBounds (bottom);
}
