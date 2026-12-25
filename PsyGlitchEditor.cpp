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

//==============================================================================
SeqGrid::SeqGrid (PsyGlitchProcessor& p) : proc (p) { startTimerHz (30); }

Rectangle<float> SeqGrid::gridArea() const
{
    return getLocalBounds().toFloat().reduced (10.0f, 8.0f).withTrimmedLeft ((float) labelW).withTrimmedTop ((float) headerH);
}

bool SeqGrid::cellAt (Point<int> pos, int& lane, int& step) const
{
    const auto ga = gridArea();
    if (! ga.contains (pos.toFloat())) return false;
    step = jlimit (0, pg::kMaxSteps - 1, (int) (((float) pos.x - ga.getX()) / (ga.getWidth() / (float) pg::kMaxSteps)));
    lane = jlimit (0, pg::kNumFx - 1, (int) (((float) pos.y - ga.getY()) / (ga.getHeight() / (float) pg::kNumFx)));
    return true;
}

void SeqGrid::paint (Graphics& g)
{
    drawPanelBg (g, getLocalBounds().toFloat());
    const auto ga = gridArea();
    const float cw = ga.getWidth() / (float) pg::kMaxSteps;
    const float ch = ga.getHeight() / (float) pg::kNumFx;
    const int pat = proc.currentPattern();
    const int len = proc.patternLength();
    const int playStep = proc.engine.vizStep.load();
    const uint32_t active = proc.engine.vizActive.load();

    // colonne di beat e numeri
    g.setFont (uiFont (10.5f));
    for (int s = 0; s < pg::kMaxSteps; ++s)
    {
        const float x = ga.getX() + (float) s * cw;
        if ((s / 4) % 2 == 0 && s < len)
        {
            g.setColour (Colours::white.withAlpha (0.025f));
            g.fillRect (x, ga.getY(), cw, ga.getHeight());
        }
        g.setColour (s == playStep ? col::gold : (s % 4 == 0 ? col::wheat : col::dim.withAlpha (0.55f)));
        g.drawText (String (s + 1), (int) x, (int) (ga.getY() - (float) headerH), (int) cw, headerH, Justification::centred);
    }

    for (int lane = 0; lane < pg::kNumFx; ++lane)
    {
        const float y = ga.getY() + (float) lane * ch;
        const auto lc = laneColour (lane);
        const bool isActive = (active >> lane) & 1u;

        // etichetta
        auto lab = Rectangle<float> (ga.getX() - (float) labelW, y + 1.5f, (float) labelW - 8.0f, ch - 3.0f);
        if (lane == selectedLane)
        {
            g.setColour (lc.withAlpha (0.16f));
            g.fillRoundedRectangle (lab, 6.0f);
            g.setColour (lc.withAlpha (0.8f));
            g.drawRoundedRectangle (lab, 6.0f, 1.2f);
        }
        if (isActive)
        {
            g.setColour (lc.withAlpha (0.35f));
            g.fillEllipse (lab.getX() + 4.0f, lab.getCentreY() - 7.0f, 14.0f, 14.0f);
        }
        g.setColour (lc);
        g.fillEllipse (lab.getX() + 7.0f, lab.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour (lane == selectedLane || isActive ? col::text : col::wheat.withAlpha (0.85f));
        g.setFont (uiFont (12.5f));
        g.drawText (pg::kFxNames[lane], lab.withTrimmedLeft (24.0f).toNearestInt(), Justification::centredLeft);

        // celle vuote
        for (int s = 0; s < pg::kMaxSteps; ++s)
        {
            auto c = Rectangle<float> (ga.getX() + (float) s * cw, y, cw, ch).reduced (1.5f);
            g.setColour (s < len ? col::cell : col::bg.withAlpha (0.6f));
            g.fillRoundedRectangle (c, 4.0f);
        }

        // blocchi: step consecutivi uniti in una barra (come i blocchi legati)
        int s = 0;
        while (s < pg::kMaxSteps)
        {
            if (! proc.getStep (pat, s, lane)) { ++s; continue; }
            int e = s;
            while (e + 1 < pg::kMaxSteps && proc.getStep (pat, e + 1, lane)) ++e;
            auto bar = Rectangle<float> (ga.getX() + (float) s * cw, y, (float) (e - s + 1) * cw, ch).reduced (1.5f, 2.5f);
            const bool inPat = s < len;
            const bool playing = isActive && playStep >= s && playStep <= e;
            const auto base = inPat ? lc : lc.withAlpha (0.3f);
            if (playing)
            {
                g.setColour (lc.withAlpha (0.35f));
                g.fillRoundedRectangle (bar.expanded (2.0f), 7.0f);
            }
            g.setGradientFill (ColourGradient (base.brighter (0.25f), bar.getX(), bar.getY(), base.darker (0.15f), bar.getX(), bar.getBottom(), false));
            g.fillRoundedRectangle (bar, 5.0f);
            g.setColour (Colours::white.withAlpha (inPat ? 0.28f : 0.08f));
            g.fillRoundedRectangle (bar.getX() + 4.0f, bar.getY() + 2.0f, bar.getWidth() - 8.0f, 2.5f, 1.2f);
            // segni degli step dentro il blocco
            g.setColour (Colours::black.withAlpha (0.18f));
            for (int k = s + 1; k <= e; ++k)
                g.fillRect (ga.getX() + (float) k * cw - 0.5f, bar.getY() + 5.0f, 1.0f, bar.getHeight() - 10.0f);
            s = e + 1;
        }

        if (lane == hoverLane && hoverStep >= 0)
        {
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawRoundedRectangle (Rectangle<float> (ga.getX() + (float) hoverStep * cw, y, cw, ch).reduced (1.5f), 4.0f, 1.2f);
        }
    }

    if (len < pg::kMaxSteps)
    {
        g.setColour (col::red.withAlpha (0.8f));
        g.fillRoundedRectangle (ga.getX() + (float) len * cw - 1.5f, ga.getY(), 3.0f, ga.getHeight(), 1.5f);
    }
    if (playStep >= 0 && playStep < len)
    {
        const float x = ga.getX() + (float) playStep * cw;
        g.setColour (col::gold.withAlpha (0.10f));
        g.fillRoundedRectangle (x, ga.getY(), cw, ga.getHeight(), 4.0f);
        g.setColour (col::gold.withAlpha (0.8f));
        g.drawRoundedRectangle (x, ga.getY(), cw, ga.getHeight(), 4.0f, 1.5f);
    }
}

void SeqGrid::mouseMove (const MouseEvent& e)
{
    int lane, step;
    if (cellAt (e.getPosition(), lane, step)) { hoverLane = lane; hoverStep = step; }
    else hoverLane = hoverStep = -1;
}

void SeqGrid::mouseDown (const MouseEvent& e)
{
    const auto ga = gridArea();
    const auto pos = e.getPosition();
    if ((float) pos.x < ga.getX() && (float) pos.y >= ga.getY())
    {
        selectedLane = jlimit (0, pg::kNumFx - 1, (int) (((float) pos.y - ga.getY()) / (ga.getHeight() / (float) pg::kNumFx)));
        if (onSelectLane) onSelectLane (selectedLane);
        return;
    }
    int lane, step;
    if (! cellAt (pos, lane, step)) return;
    const int pat = proc.currentPattern();
    const bool erase = e.mods.isRightButtonDown() || e.mods.isCtrlDown() || proc.getStep (pat, step, lane);
    paintMode = erase ? -1 : 1;
    dragLane = lane;
    proc.setStep (pat, step, lane, paintMode > 0);
    if (selectedLane != lane) { selectedLane = lane; if (onSelectLane) onSelectLane (lane); }
}

void SeqGrid::mouseDrag (const MouseEvent& e)
{
    if (paintMode == 0) return;
    int lane, step;
    if (! cellAt (e.getPosition(), lane, step)) return;
    proc.setStep (proc.currentPattern(), step, dragLane, paintMode > 0); // trascinando resti sulla stessa lane
    hoverLane = dragLane; hoverStep = step;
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
    const double stepBeats = pg::kStepDivBeats[jlimit (0, 2, (int) std::lround (proc.apvts.getRawParameterValue ("stepDiv")->load()))];
    const int stepsPerBar = (int) std::round (4.0 / stepBeats);
    const double barStart = std::floor (ppq / 4.0) * 4.0;
    const int64 firstStep = (int64) std::floor (barStart / stepBeats + 1.0e-9);
    const int len = proc.patternLength();
    const int pat = proc.currentPattern();
    for (int k = 0; k < stepsPerBar; ++k)
    {
        const int s = (int) (((firstStep + k) % len + len) % len);
        const uint32_t m = proc.getMask (pat, s);
        const float x0 = plot.getX() + plot.getWidth() * (float) k / (float) stepsPerBar;
        const float x1 = plot.getX() + plot.getWidth() * (float) (k + 1) / (float) stepsPerBar;
        int stripe = 0;
        for (int fx = 0; fx < pg::kNumFx; ++fx)
            if ((m >> fx) & 1u)
            {
                g.setColour (laneColour (fx).withAlpha (0.10f));
                g.fillRect (x0, plot.getY(), x1 - x0, plot.getHeight());
                g.setColour (laneColour (fx));
                g.fillRect (x0 + 1.0f, plot.getBottom() - 3.0f - (float) stripe * 4.0f, x1 - x0 - 2.0f, 3.0f);
                ++stripe;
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
    g.drawText ("WAVEFORM  -  1 bar   in (grigio)  out (oro)", getLocalBounds().reduced (14, 4).removeFromTop (20), Justification::centredLeft);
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
    : AudioProcessorEditor (&p), proc (p), visual (p), grid (p), mascots (p)
{
    using namespace pgui;
    setLookAndFeel (&look);
    auto& st = proc.apvts;

    addAndMakeVisible (visual);
    addAndMakeVisible (grid);
    addAndMakeVisible (mascots);

    globalPanel.maxCellWidth = 92;
    globalPanel.add<Knob> (st, "mix", "Mix", col::gold);
    globalPanel.add<Knob> (st, "outDb", "Output", col::gold);
    globalPanel.add<ToggleCell> (st, "limiter", "Limiter");
    globalPanel.addGap();
    globalPanel.add<ChoiceCell> (st, "stepDiv", "Step");
    globalPanel.add<Knob> (st, "patLen", "Length", col::gold);
    globalPanel.add<ToggleCell> (st, "tie", "Tie");
    globalPanel.add<Knob> (st, "xfade", "X-Fade", col::gold);
    globalPanel.addGap();
    globalPanel.add<Knob> (st, "chance", "Chance", col::gold);
    globalPanel.add<Knob> (st, "density", "Rnd Density", col::gold);
    globalPanel.add<ChoiceCell> (st, "liveFx", "Live FX");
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
        pnl->subtitle = "catena " + String (fx + 1) + "/" + String (pg::kNumFx) + "  -  gli effetti attivi insieme lavorano in serie, dall'alto in basso";
        const auto c = laneColour (fx);
        auto* P = pnl.get();
        switch (fx)
        {
            case pg::fxRetrig:
                P->add<ChoiceCell> (st, "rtMode", "Timing");
                P->add<Knob> (st, "rtInit", "Initial Spd", c);
                P->add<Knob> (st, "rtFinal", "Final Spd", c);
                P->add<Knob> (st, "rtTrans", "Transition", c);
                P->add<Knob> (st, "rtDecay", "Decay", c);
                P->add<Knob> (st, "rtPitch", "Pitch", c);
                addModMix (P, "rt", c);
                break;
            case pg::fxShuffle:
                P->add<ChoiceCell> (st, "shMode", "Timing");
                P->add<Knob> (st, "shMin", "Min Time", c);
                P->add<Knob> (st, "shMax", "Max Time", c);
                P->add<Knob> (st, "shRange", "Range", c);
                P->add<Knob> (st, "shShuffle", "Shuffle", c);
                P->add<Knob> (st, "shRepeat", "Repeat", c);
                P->add<Knob> (st, "shRev", "Reverse", c);
                addModMix (P, "sh", c);
                break;
            case pg::fxStretch:
                P->add<ChoiceCell> (st, "stMode", "Mode");
                P->add<Knob> (st, "stSpeed", "Speed", c);
                P->add<Knob> (st, "stGrain", "Grain Size", c);
                P->add<Knob> (st, "stJitter", "Jitter", c);
                P->add<Knob> (st, "stSmooth", "Smoothing", c);
                P->add<Knob> (st, "stGmDepth", "GM Depth", c);
                P->add<Knob> (st, "stGmAtk", "GM Attack", c);
                P->add<Knob> (st, "stGmRel", "GM Release", c);
                addModMix (P, "st", c);
                break;
            case pg::fxReverse:   P->add<Knob> (st, "rvSpeed", "Speed", c); break;
            case pg::fxTape:      P->add<ChoiceCell> (st, "tpMode", "Mode"); P->add<Knob> (st, "tpTime", "Time", c); P->add<Knob> (st, "tpCurve", "Curve", c); break;
            case pg::fxLooper:    P->add<ChoiceCell> (st, "lpLen", "Length"); break;
            case pg::fxGater:     P->add<ChoiceCell> (st, "gtDiv", "Rate"); P->add<Knob> (st, "gtWidth", "Width", c); P->add<Knob> (st, "gtSmooth", "Smooth", c); break;
            case pg::fxFilter:    P->add<ChoiceCell> (st, "flType", "Type"); P->add<Knob> (st, "flFrom", "From", c); P->add<Knob> (st, "flTo", "To", c); P->add<Knob> (st, "flReso", "Reso", c); break;
            case pg::fxPitch:     P->add<Knob> (st, "psFrom", "From", c); P->add<Knob> (st, "psTo", "To", c); P->add<Knob> (st, "psMix", "Mix", c); break;
            case pg::fxFreqShift: P->add<Knob> (st, "fsFrom", "From", c); P->add<Knob> (st, "fsTo", "To", c); P->add<Knob> (st, "fsMix", "Mix", c); break;
            case pg::fxComb:      P->add<Knob> (st, "cbFreq", "Freq", c); P->add<Knob> (st, "cbFb", "Feedback", c); P->add<Knob> (st, "cbDamp", "Damp", c); P->add<Knob> (st, "cbMix", "Mix", c); break;
            case pg::fxPhaser:
                P->add<ChoiceCell> (st, "phStages", "Stages");
                P->add<Knob> (st, "phSpectrum", "Spectrum", c);
                P->add<Knob> (st, "phDepth", "Depth", c);
                P->add<Knob> (st, "phFb", "Feedback", c);
                P->add<Knob> (st, "phMix", "Mix", c);
                P->add<ChoiceCell> (st, "phBass", "Bass Sanct.");
                P->addGap();
                P->add<ChoiceCell> (st, "phRate", "LFO Rate");
                P->add<ChoiceCell> (st, "phWave", "Wave");
                P->add<Knob> (st, "phPhase", "Phase", c);
                P->add<Knob> (st, "phOffset", "St. Offset", c);
                break;
            case pg::fxFlanger:
                P->add<Knob> (st, "fgDepth", "Depth", c);
                P->add<Knob> (st, "fgDelay", "Delay", c);
                P->add<Knob> (st, "fgMix", "Mix", c);
                P->add<Knob> (st, "fgAutomix", "Automix", c);
                P->add<Knob> (st, "fgFb", "Feedback", c);
                P->add<Knob> (st, "fgDrive", "Drive", c);
                P->add<ChoiceCell> (st, "fgBass", "Bass Sanct.");
                P->addGap();
                P->add<ChoiceCell> (st, "fgRate", "LFO Rate");
                P->add<ChoiceCell> (st, "fgWave", "Wave");
                P->add<Knob> (st, "fgPhase", "Phase", c);
                P->add<Knob> (st, "fgOffset", "St. Offset", c);
                break;
            case pg::fxEcho:      P->add<ChoiceCell> (st, "ecDiv", "Time"); P->add<Knob> (st, "ecFb", "Feedback", c); P->add<Knob> (st, "ecTone", "Tone", c); P->add<Knob> (st, "ecMix", "Mix", c); break;
            default: break;
        }
        addChildComponent (P);
        fxPanels.push_back (std::move (pnl));
    }
    grid.onSelectLane = [this] (int lane) { selectLane (lane); };

    for (int i = 0; i < 4; ++i)
    {
        patBtn[i].onClick = [this, i] { setPattern (i); };
        addAndMakeVisible (patBtn[i]);
    }
    randomBtn.setTooltip ("Pattern casuale, un effetto alla volta");
    layerBtn.setTooltip ("Aggiunge un altro strato casuale: piu' effetti insieme");
    randomBtn.onClick = [this] { proc.randomizePattern (proc.currentPattern(), false); };
    layerBtn.onClick  = [this] { proc.randomizePattern (proc.currentPattern(), true); };
    clearBtn.onClick  = [this] { proc.clearPattern (proc.currentPattern()); };
    copyBtn.onClick   = [this]
    {
        const int pat = proc.currentPattern();
        for (int s = 0; s < pg::kMaxSteps; ++s) clipboard[s] = proc.getMask (pat, s);
        hasClipboard = true;
    };
    pasteBtn.onClick  = [this]
    {
        if (! hasClipboard) return;
        const int pat = proc.currentPattern();
        for (int s = 0; s < pg::kMaxSteps; ++s) proc.setMask (pat, s, clipboard[s]);
    };
    scopeBtn.onClick = [this] { visual.mode = 0; scopeBtn.setToggleState (true, dontSendNotification); waveBtn.setToggleState (false, dontSendNotification); };
    waveBtn.onClick  = [this] { visual.mode = 1; waveBtn.setToggleState (true, dontSendNotification); scopeBtn.setToggleState (false, dontSendNotification); };
    waveBtn.setToggleState (true, dontSendNotification);
    for (auto* b : { &randomBtn, &layerBtn, &clearBtn, &copyBtn, &pasteBtn, &scopeBtn, &waveBtn })
        addAndMakeVisible (b);

    selectLane (0);
    timerCallback();
    startTimerHz (24);
    setSize (1240, 860);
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
}

void PsyGlitchEditor::timerCallback()
{
    const int pat = proc.currentPattern();
    for (int i = 0; i < 4; ++i)
        if (patBtn[i].getToggleState() != (i == pat))
            patBtn[i].setToggleState (i == pat, dontSendNotification);
    ++beatFrame;
    repaint (0, 0, 470, 70); // maialino del titolo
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
    g.drawText ("break machine v0.3", 20 + 9 * 6 * 4 + 14, 38, 150, 14, Justification::centredLeft);

    // maialino che salta a tempo accanto al titolo
    const double ppq = proc.engine.vizPpq.load();
    const float hop = std::abs (std::sin (MathConstants<float>::pi * (float) (ppq - std::floor (ppq))));
    drawSprite (g, pgui::kPig, 14, 400.0f, 22.0f - hop * 8.0f, 2.5f);
}

void PsyGlitchEditor::resized()
{
    auto b = getLocalBounds().reduced (12, 0);
    auto header = b.removeFromTop (70).reduced (0, 19);
    header.removeFromLeft (470);
    waveBtn.setBounds (header.removeFromRight (70));
    header.removeFromRight (4);
    scopeBtn.setBounds (header.removeFromRight (70));
    header.removeFromRight (20);
    pasteBtn.setBounds (header.removeFromRight (62));
    header.removeFromRight (4);
    copyBtn.setBounds (header.removeFromRight (58));
    header.removeFromRight (4);
    clearBtn.setBounds (header.removeFromRight (62));
    header.removeFromRight (4);
    layerBtn.setBounds (header.removeFromRight (72));
    header.removeFromRight (4);
    randomBtn.setBounds (header.removeFromRight (78));
    header.removeFromRight (20);
    for (int i = 3; i >= 0; --i)
    {
        patBtn[i].setBounds (header.removeFromRight (34));
        header.removeFromRight (4);
    }

    visual.setBounds (b.removeFromTop (128));
    b.removeFromTop (8);
    grid.setBounds (b.removeFromTop (384));
    b.removeFromTop (8);
    auto bottom = b.removeFromTop (250);
    mascots.setBounds (bottom.removeFromRight (236));
    bottom.removeFromRight (8);
    auto fxArea = bottom.removeFromTop (121);
    for (auto& pnl : fxPanels) pnl->setBounds (fxArea);
    bottom.removeFromTop (8);
    globalPanel.setBounds (bottom);
}
