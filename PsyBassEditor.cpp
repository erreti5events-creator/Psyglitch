#include "PsyBassEditor.h"
#include "PsyBassModels.h"

using namespace juce;

namespace pbui
{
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


//============================================================================== pannello
void Panel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (col::panel.brighter (0.06f), r.getX(), r.getY(), col::panel.darker (0.15f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (r.getX() + 12.0f, r.getY() + 9.0f, 4.0f, 14.0f, 2.0f);
    g.setFont (uiFont (13.0f));
    g.drawText (title, (int) r.getX() + 22, (int) r.getY() + 7, 260, 18, Justification::centredLeft);
}

void Panel::resized()
{
    auto inner = getLocalBounds().reduced (10, 6);
    inner.removeFromTop (22);
    if (items.empty()) return;
    float total = 0; for (float w : weights) total += w;
    const float unit = jmin ((float) maxCellWidth, (float) inner.getWidth() / total);
    float x = (float) inner.getX();
    for (size_t i = 0; i < items.size(); ++i)
    {
        const float w = unit * weights[i];
        items[i]->setBounds (Rectangle<int> ((int) x, inner.getY(), (int) w, inner.getHeight()).reduced (2, 0));
        x += w;
    }
}

//============================================================================== basso manga
BassView::BassView (PsyBassProcessor& p) : proc (p) { startTimerHz (24); }

void BassView::resized()
{
    const auto r = getLocalBounds().toFloat();
    bodyBox = Rectangle<float> (r.getX() + r.getWidth() * 0.56f, r.getY() + r.getHeight() * 0.10f, r.getWidth() * 0.36f, r.getHeight() * 0.82f);
    neckY = bodyBox.getY() + bodyBox.getHeight() * 0.5f;
    neckH = r.getHeight() * 0.17f;
    nutX = r.getX() + r.getWidth() * 0.15f;
    bridgeX = bodyBox.getX() + bodyBox.getWidth() * 0.80f;
    scaleLen = bridgeX - nutX;
}

float BassView::pickX() const   { return posToX (0.02f + 0.48f * proc.apvts.getRawParameterValue ("vbPick")->load()); }
float BassView::pickupX() const { return posToX (0.03f + 0.47f * proc.apvts.getRawParameterValue ("vbPickup")->load()); }

static Path bodyPath (Rectangle<float> b)
{
    auto P = [b] (float x, float y) { return Point<float> (b.getX() + x * b.getWidth(), b.getY() + y * b.getHeight()); };
    Path p;
    p.startNewSubPath (P (0.18f, 0.36f));
    p.cubicTo (P (0.10f, 0.30f), P (0.00f, 0.06f), P (0.13f, 0.03f));   // corno superiore
    p.cubicTo (P (0.30f, 0.00f), P (0.42f, 0.12f), P (0.56f, 0.08f));
    p.cubicTo (P (0.82f, 0.02f), P (1.00f, 0.20f), P (1.00f, 0.50f));
    p.cubicTo (P (1.00f, 0.82f), P (0.80f, 0.99f), P (0.55f, 0.94f));
    p.cubicTo (P (0.40f, 0.91f), P (0.28f, 1.00f), P (0.13f, 0.97f));   // corno inferiore
    p.cubicTo (P (0.03f, 0.95f), P (0.07f, 0.74f), P (0.18f, 0.64f));
    p.closeSubPath();
    return p;
}

void BassView::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float u = r.getHeight() / 260.0f;
    const Colour ink = col::ink, paper = col::paper;

    // ---- carta + retino + linee cinetiche (stile manga)
    g.setColour (paper);
    g.fillRoundedRectangle (r, 12.0f);
    {
        Graphics::ScopedSaveState ss (g);
        Path clip; clip.addRoundedRectangle (r, 12.0f);
        g.reduceClipRegion (clip);
        const Point<float> focus (r.getRight() + r.getWidth() * 0.1f, r.getCentreY());
        Random rnd (11);
        for (int i = 0; i < 90; ++i)
        {
            const float a = MathConstants<float>::pi * (0.65f + 0.7f * rnd.nextFloat());
            const float r0 = r.getWidth() * (0.35f + 0.25f * rnd.nextFloat());
            const float r1 = r0 + r.getWidth() * (0.3f + 0.5f * rnd.nextFloat());
            Path line;
            line.startNewSubPath (focus.x + std::cos (a) * r0, focus.y + std::sin (a) * r0);
            line.lineTo (focus.x + std::cos (a) * r1, focus.y + std::sin (a) * r1);
            g.setColour (ink.withAlpha (0.05f + 0.07f * rnd.nextFloat()));
            g.strokePath (line, PathStrokeType (0.6f + 1.6f * rnd.nextFloat()));
        }
        // retino a puntini in basso a sinistra
        for (float y = r.getY() + 6.0f; y < r.getBottom(); y += 7.0f)
            for (float x = r.getX() + 6.0f + (std::fmod (y, 14.0f) < 7.0f ? 0.0f : 3.5f); x < r.getX() + r.getWidth() * 0.5f; x += 7.0f)
            {
                const float d = jlimit (0.0f, 2.6f, 2.6f * (1.0f - (x - r.getX()) / (r.getWidth() * 0.5f)) * ((y - r.getY()) / r.getHeight()));
                if (d > 0.3f) { g.setColour (ink.withAlpha (0.22f)); g.fillEllipse (x - d * 0.5f, y - d * 0.5f, d, d); }
            }
    }

    const float stroke = jmax (2.0f, 3.0f * u);
    // ---- paletta
    {
        Path head;
        const float hx = nutX, hy = neckY;
        head.startNewSubPath (hx, hy - neckH * 0.5f);
        head.lineTo (hx - 22 * u, hy - neckH * 0.62f);
        head.cubicTo (hx - 60 * u, hy - neckH * 1.25f, hx - 110 * u, hy - neckH * 1.05f, hx - 128 * u, hy - neckH * 0.85f);
        head.cubicTo (hx - 140 * u, hy - neckH * 0.55f, hx - 128 * u, hy + neckH * 0.2f, hx - 100 * u, hy + neckH * 0.45f);
        head.lineTo (hx - 20 * u, hy + neckH * 0.55f);
        head.lineTo (hx, hy + neckH * 0.5f);
        head.closeSubPath();
        g.setColour (Colour (0xffe9c27a));
        g.fillPath (head);
        g.setColour (Colour (0xffc99a4f));
        g.fillRect (hx - 118 * u, hy + neckH * 0.05f, 96 * u, neckH * 0.35f);
        g.setColour (ink);
        g.strokePath (head, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));
        // meccaniche
        for (int k = 0; k < 4; ++k)
        {
            const float tx = hx - (34 + k * 24) * u, ty = hy - neckH * (0.98f - k * 0.04f);
            g.setColour (Colour (0xffc9ccd6));
            g.fillEllipse (tx - 6 * u, ty - 6 * u, 12 * u, 12 * u);
            g.setColour (ink);
            g.drawEllipse (tx - 6 * u, ty - 6 * u, 12 * u, 12 * u, stroke * 0.6f);
            g.fillRoundedRectangle (tx - 4 * u, ty - 18 * u, 8 * u, 12 * u, 3 * u);
        }
    }

    // ---- corpo con ombra cel-shading e riflessi
    const Path body = bodyPath (bodyBox);
    {
        g.setColour (ink.withAlpha (0.18f));
        g.fillPath (body, AffineTransform::translation (6 * u, 7 * u));
        g.setGradientFill (ColourGradient (Colour (0xffee5a44), bodyBox.getX(), bodyBox.getY(), Colour (0xffc22f3c), bodyBox.getRight(), bodyBox.getBottom(), false));
        g.fillPath (body);
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (body);
        g.setColour (Colour (0xff8f1f33).withAlpha (0.85f));
        g.fillEllipse (bodyBox.getX() + bodyBox.getWidth() * 0.35f, bodyBox.getY() + bodyBox.getHeight() * 0.55f, bodyBox.getWidth() * 0.9f, bodyBox.getHeight() * 0.8f);
        // retino nell'ombra
        for (float y = bodyBox.getY(); y < bodyBox.getBottom(); y += 6.0f)
            for (float x = bodyBox.getX() + (std::fmod (y, 12.0f) < 6.0f ? 0.0f : 3.0f); x < bodyBox.getRight(); x += 6.0f)
                if (y > bodyBox.getY() + bodyBox.getHeight() * 0.62f) { g.setColour (ink.withAlpha (0.25f)); g.fillEllipse (x, y, 1.8f, 1.8f); }
        // riflessi manga
        g.setColour (Colours::white.withAlpha (0.85f));
        Path hl;
        hl.startNewSubPath (bodyBox.getX() + bodyBox.getWidth() * 0.62f, bodyBox.getY() + bodyBox.getHeight() * 0.14f);
        hl.quadraticTo (bodyBox.getX() + bodyBox.getWidth() * 0.88f, bodyBox.getY() + bodyBox.getHeight() * 0.18f, bodyBox.getX() + bodyBox.getWidth() * 0.93f, bodyBox.getY() + bodyBox.getHeight() * 0.42f);
        g.strokePath (hl, PathStrokeType (5.0f * u, PathStrokeType::curved, PathStrokeType::rounded));
        g.fillEllipse (bodyBox.getX() + bodyBox.getWidth() * 0.52f, bodyBox.getY() + bodyBox.getHeight() * 0.12f, 7 * u, 7 * u);
    }
    // battipenna
    {
        Path guard;
        auto P = [this] (float x, float y) { return Point<float> (bodyBox.getX() + x * bodyBox.getWidth(), bodyBox.getY() + y * bodyBox.getHeight()); };
        guard.startNewSubPath (P (0.20f, 0.30f));
        guard.cubicTo (P (0.40f, 0.18f), P (0.60f, 0.26f), P (0.66f, 0.34f));
        guard.lineTo (P (0.66f, 0.68f));
        guard.cubicTo (P (0.55f, 0.82f), P (0.32f, 0.84f), P (0.20f, 0.70f));
        guard.closeSubPath();
        g.setColour (Colour (0xfff6f1e8));
        g.fillPath (guard);
        g.setColour (ink);
        g.strokePath (guard, PathStrokeType (stroke * 0.7f));
    }
    g.setColour (ink);
    g.strokePath (body, PathStrokeType (stroke, PathStrokeType::curved, PathStrokeType::rounded));

    // ---- manico, tastiera e tasti
    const float neckEnd = bodyBox.getX() + bodyBox.getWidth() * 0.26f;
    {
        auto neck = Rectangle<float> (nutX, neckY - neckH * 0.5f, neckEnd - nutX, neckH);
        g.setColour (Colour (0xff6b4a2f));
        g.fillRect (neck);
        g.setColour (Colour (0xff4f3522));
        g.fillRect (neck.withTrimmedTop (neckH * 0.62f));
        for (int f = 1; f <= 21; ++f)
        {
            const float fx = nutX + scaleLen * (1.0f - std::pow (2.0f, -(float) f / 12.0f));
            if (fx > neckEnd) break;
            g.setColour (Colour (0xffd8d9e0));
            g.fillRect (fx - 1.2f * u, neck.getY(), 2.4f * u, neck.getHeight());
            if (f == 3 || f == 5 || f == 7 || f == 9 || f == 15 || f == 17 || f == 12)
            {
                const float px = nutX + scaleLen * (1.0f - std::pow (2.0f, -((float) f - 0.5f) / 12.0f));
                g.setColour (Colour (0xfff6f1e8));
                if (f == 12)
                {
                    g.fillEllipse (px - 4 * u, neckY - neckH * 0.28f - 4 * u, 8 * u, 8 * u);
                    g.fillEllipse (px - 4 * u, neckY + neckH * 0.28f - 4 * u, 8 * u, 8 * u);
                }
                else g.fillEllipse (px - 4 * u, neckY - 4 * u, 8 * u, 8 * u);
            }
        }
        g.setColour (Colour (0xfff6f1e8));
        g.fillRect (nutX - 3 * u, neck.getY(), 5 * u, neck.getHeight());
        g.setColour (ink);
        g.drawRect (neck, stroke * 0.8f);
    }

    // ---- ponte, manopole, smorzatore
    {
        auto bridge = Rectangle<float> (bridgeX - 6 * u, neckY - neckH * 0.62f, 24 * u, neckH * 1.24f);
        g.setColour (Colour (0xffc9ccd6));
        g.fillRoundedRectangle (bridge, 3 * u);
        g.setColour (ink);
        g.drawRoundedRectangle (bridge, 3 * u, stroke * 0.6f);
        for (int k = 0; k < 2; ++k)
        {
            const float kx = bodyBox.getX() + bodyBox.getWidth() * (0.74f + 0.12f * k), ky = bodyBox.getY() + bodyBox.getHeight() * (0.80f - 0.04f * k);
            g.setColour (Colour (0xff2a2430));
            g.fillEllipse (kx - 9 * u, ky - 9 * u, 18 * u, 18 * u);
            g.setColour (Colour (0xffc9ccd6));
            g.drawEllipse (kx - 9 * u, ky - 9 * u, 18 * u, 18 * u, 2 * u);
        }
        const float damper = proc.apvts.getRawParameterValue ("vbDamper")->load();
        auto felt = Rectangle<float> (bridgeX - 26 * u, neckY - neckH * 0.55f, 16 * u, neckH * 1.1f);
        g.setColour (Colour (0xff3b3346).withAlpha (0.15f + 0.8f * damper));
        g.fillRoundedRectangle (felt, 4 * u);
        g.setColour (ink.withAlpha (0.4f + 0.6f * damper));
        g.drawRoundedRectangle (felt, 4 * u, stroke * 0.5f);
    }

    // ---- pickup (trascinabile)
    const float pux = pickupX();
    {
        auto pu = Rectangle<float> (pux - 13 * u, neckY - neckH * 0.68f, 26 * u, neckH * 1.36f);
        if (hover == 2 || dragging == 2) { g.setColour (col::gold.withAlpha (0.45f)); g.fillRoundedRectangle (pu.expanded (5 * u), 8 * u); }
        g.setColour (Colour (0xff1f1b26));
        g.fillRoundedRectangle (pu, 6 * u);
        g.setColour (Colour (0xffc9ccd6));
        for (int k = 0; k < 4; ++k) g.fillEllipse (pux - 3 * u, neckY - neckH * 0.45f + k * neckH * 0.3f - 3 * u, 6 * u, 6 * u);
        g.setColour (ink);
        g.drawRoundedRectangle (pu, 6 * u, stroke * 0.6f);
    }

    // ---- corde
    for (int s = 0; s < 4; ++s)
    {
        const float yNut = neckY + ((float) s - 1.5f) * neckH * 0.2f;
        const float yBr = neckY + ((float) s - 1.5f) * neckH * 0.27f;
        Path str;
        str.startNewSubPath (nutX - 3 * u, yNut);
        str.lineTo (bridgeX, yBr);
        g.setColour (ink.withAlpha (0.35f));
        g.strokePath (str, PathStrokeType ((3.4f - s * 0.45f) * u + 1.2f), AffineTransform::translation (0, 2 * u));
        g.setColour (Colour (0xffdfe2ea));
        g.strokePath (str, PathStrokeType ((3.4f - s * 0.45f) * u));
    }

    // ---- plettro (trascinabile)
    const float px = pickX();
    {
        const float py = neckY - neckH * 0.15f;
        Path pick;
        pick.startNewSubPath (px - 15 * u, py - 14 * u);
        pick.cubicTo (px - 6 * u, py - 22 * u, px + 6 * u, py - 22 * u, px + 15 * u, py - 14 * u);
        pick.cubicTo (px + 16 * u, py - 2 * u, px + 6 * u, py + 12 * u, px, py + 18 * u);
        pick.cubicTo (px - 6 * u, py + 12 * u, px - 16 * u, py - 2 * u, px - 15 * u, py - 14 * u);
        pick.closeSubPath();
        if (hover == 1 || dragging == 1) { g.setColour (col::gold.withAlpha (0.5f)); g.fillEllipse (px - 26 * u, py - 26 * u, 52 * u, 46 * u); }
        g.setColour (ink.withAlpha (0.25f));
        g.fillPath (pick, AffineTransform::translation (3 * u, 4 * u));
        g.setGradientFill (ColourGradient (Colour (0xff9660ea), px, py - 20 * u, Colour (0xff5b2fb0), px, py + 18 * u, false));
        g.fillPath (pick);
        g.setColour (Colours::white.withAlpha (0.8f));
        g.fillEllipse (px - 8 * u, py - 14 * u, 6 * u, 4 * u);
        g.setColour (ink);
        g.strokePath (pick, PathStrokeType (stroke * 0.8f));
    }

    // ---- etichette stile fumetto
    auto tag = [&] (float x, float y, const String& t, Colour c)
    {
        g.setFont (uiFont (12.5f * jmax (0.85f, u)));
        const float w = GlyphArrangement::getStringWidth (g.getCurrentFont(), t) + 14.0f;
        auto box = Rectangle<float> (x - w * 0.5f, y, w, 20.0f);
        g.setColour (Colours::white);
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (ink);
        g.drawRoundedRectangle (box, 6.0f, 2.0f);
        g.setColour (c);
        g.drawText (t, box.toNearestInt(), Justification::centred);
    };
    const float pickV = proc.apvts.getRawParameterValue ("vbPick")->load(), puV = proc.apvts.getRawParameterValue ("vbPickup")->load();
    tag (px, neckY - neckH * 0.15f - 48 * u, "PICK " + String (roundToInt (pickV * 100)) + "%", Colour (0xff5b2fb0));
    tag (pux, neckY + neckH * 0.68f + 8 * u, "PICKUP " + String (roundToInt (puV * 100)) + "%", ink);

    // ---- "DOOON!" (onomatopea da manga)
    {
        const Point<float> c (r.getX() + r.getWidth() * 0.30f, r.getY() + r.getHeight() * 0.80f);
        const float pulse = 1.0f + 0.04f * std::sin ((float) frame * 0.2f);
        Path burst;
        for (int i = 0; i < 24; ++i)
        {
            const float a = MathConstants<float>::twoPi * (float) i / 24.0f;
            const float rr = (i % 2 == 0 ? 46.0f : 30.0f) * u * pulse;
            const Point<float> pt (c.x + std::cos (a) * rr * 1.7f, c.y + std::sin (a) * rr);
            if (i == 0) burst.startNewSubPath (pt); else burst.lineTo (pt);
        }
        burst.closeSubPath();
        g.setColour (Colour (0xfff5e23a));
        g.fillPath (burst);
        g.setColour (ink);
        g.strokePath (burst, PathStrokeType (2.5f * u));
        g.setFont (Font (FontOptions (26.0f * u, Font::bold | Font::italic)));
        g.drawText ("DOOON!", Rectangle<float> (c.x - 70 * u, c.y - 16 * u, 140 * u, 32 * u), Justification::centred);
    }
    // titolo dentro la tavola
    g.setColour (ink);
    g.setFont (Font (FontOptions (13.0f, Font::bold)));
    g.drawText ("trascina il PLETTRO e il PICKUP sul basso", getLocalBounds().reduced (16, 10).removeFromTop (18), Justification::centredLeft);
    g.setColour (ink);
    g.drawRoundedRectangle (r.reduced (1.5f), 12.0f, 3.0f);
}

void BassView::mouseMove (const MouseEvent& e)
{
    const int old = hover;
    const float u = (float) getHeight() / 260.0f;
    hover = 0;
    if (Point<float> (pickX(), neckY - neckH * 0.15f).getDistanceFrom (e.position) < 26 * u) hover = 1;
    else if (std::abs (e.position.x - pickupX()) < 18 * u && std::abs (e.position.y - neckY) < neckH) hover = 2;
    if (hover != old) setMouseCursor (hover ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor);
}

void BassView::setFromX (const char* id, float x, float lo, float span)
{
    if (dragParam == nullptr) return;
    const float frac = (bridgeX - x) / scaleLen;
    dragParam->setValueNotifyingHost (dragParam->convertTo0to1 (jlimit (0.0f, 1.0f, (frac - lo) / span)));
    ignoreUnused (id);
}

void BassView::mouseDown (const MouseEvent& e)
{
    mouseMove (e);
    dragging = hover;
    if (dragging == 0) return;
    dragParam = proc.apvts.getParameter (dragging == 1 ? "vbPick" : "vbPickup");
    if (dragParam) dragParam->beginChangeGesture();
    mouseDrag (e);
}
void BassView::mouseDrag (const MouseEvent& e)
{
    if (dragging == 1) setFromX ("vbPick", e.position.x, 0.02f, 0.48f);
    else if (dragging == 2) setFromX ("vbPickup", e.position.x, 0.03f, 0.47f);
}
void BassView::mouseUp (const MouseEvent&)
{
    if (dragParam) dragParam->endChangeGesture();
    dragParam = nullptr;
    dragging = 0;
}

//============================================================================== inviluppo disegnato
void EnvDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f, 4.0f);
    g.setColour (Colour (0xff09070e));
    g.fillRoundedRectangle (r, 6.0f);
    auto v = [this] (const char* s) { return proc.apvts.getRawParameterValue (pre + s)->load(); };
    const float A = v ("A"), D = v ("D"), S = v ("S"), R = v ("R");
    const float hold = 0.25f * (A + D + R) + 20.0f;
    const float total = A + D + hold + R;
    auto plot = r.reduced (6.0f, 8.0f);
    auto X = [&] (float t) { return plot.getX() + plot.getWidth() * t / total; };
    auto Y = [&] (float lv) { return plot.getBottom() - plot.getHeight() * lv; };
    Path p;
    p.startNewSubPath (X (0), Y (0));
    p.lineTo (X (A), Y (1));
    for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f; p.lineTo (X (A + D * t), Y (S + (1 - S) * std::pow (0.01f, t))); }
    p.lineTo (X (A + D + hold), Y (S));
    for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f; p.lineTo (X (A + D + hold + R * t), Y (S * std::pow (0.01f, t))); }
    Path fill = p; fill.lineTo (X (total), Y (0)); fill.closeSubPath();
    g.setColour (colour.withAlpha (0.18f));
    g.fillPath (fill);
    g.setColour (colour);
    g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (col::dim);
    g.setFont (uiFont (10.0f, false));
    g.drawText (String (roundToInt (A + D)) + " ms", r.reduced (6.0f, 3.0f).toNearestInt(), Justification::topRight);
}

//============================================================================== oscilloscopio
void Scope::timerCallback()
{
    constexpr int size = PsyBassProcessor::kScopeSize, mask = size - 1;
    const int w = proc.scopeWrite.load();
    freq = proc.scopeFreq.load();
    const double sr = proc.currentSampleRate.load();
    const int len = freq > 1.0f ? jlimit (64, 8192, roundToInt (2.0 * sr / freq)) : 2048;
    int start = w - len;
    for (int k = 0; k < len + 16 && k < size - len - 4; ++k)
    {
        const int i = w - len - k;
        if (proc.scopeBuffer[(i - 1 + 2 * size) & mask] <= 0.0f && proc.scopeBuffer[(i + 2 * size) & mask] > 0.0f) { start = i; break; }
    }
    data.resize ((size_t) len);
    float pk = 1e-4f;
    for (int j = 0; j < len; ++j) { data[(size_t) j] = proc.scopeBuffer[(start + j + 2 * size) & mask]; pk = jmax (pk, std::abs (data[(size_t) j])); }
    gain += (jlimit (0.5f, 30.0f, 0.85f / pk) - gain) * 0.3f;
    repaint();
}

void Scope::paint (Graphics& g)
{
    auto rf = getLocalBounds().toFloat();
    g.setColour (Colour (0xff09070e));
    g.fillRoundedRectangle (rf, 10.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (rf.reduced (0.5f), 10.0f, 1.0f);
    auto plot = rf.reduced (12.0f, 10.0f).withTrimmedTop (14.0f);
    g.setColour (col::edge);
    g.fillRect (plot.getX(), plot.getCentreY(), plot.getWidth(), 1.0f);
    g.setColour (col::wheat);
    g.setFont (uiFont (12.0f));
    String info = "OSCILLOSCOPE";
    if (freq > 1.0f) info << "   " << String (freq, 1) << " Hz   " << MidiMessage::getMidiNoteName (roundToInt (69.0f + 12.0f * std::log2 (freq / 440.0f)), true, true, 3);
    g.drawText (info, getLocalBounds().reduced (14, 6).removeFromTop (16), Justification::centredLeft);
    if (data.size() < 2) return;
    Path p;
    for (size_t i = 0; i < data.size(); ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) (data.size() - 1);
        const float y = plot.getCentreY() - jlimit (-1.0f, 1.0f, data[i] * gain) * plot.getHeight() * 0.5f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (col::red.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (5.0f));
    g.setColour (col::gold);
    g.strokePath (p, PathStrokeType (1.6f));
}
} // namespace pbui

//============================================================================== titolo pixel
namespace
{
const char* glyph (char c)
{
    switch (c)
    {
        case 'P': return "11110100011000111110100001000010000";
        case 'S': return "01111100001000001110000010000111110";
        case 'Y': return "10001100010101000100001000010000100";
        case 'B': return "11110100011000111110100011000111110";
        case 'A': return "01110100011000111111100011000110001";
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
            for (int c = 0; c < 5; ++c) if (gl[row * 5 + c] == '1') g.fillRect (x + (ci * 6 + c) * px, y + row * px, px, px);
        }
    }
}
} // namespace

PsyBassEditor::PsyBassEditor (PsyBassProcessor& p)
    : AudioProcessorEditor (&p), proc (p), bass (p), scope (p)
{
    using namespace pbui;
    setLookAndFeel (&look);
    auto& st = proc.apvts;
    addAndMakeVisible (bass);

    stringPanel.add<Knob> (st, "vbDamper", "Damper", col::red);
    stringPanel.add<Knob> (st, "vbWave", "Waveform", col::red);
    stringPanel.add<Knob> (st, "vbLevel", "Volume", col::red);
    stringPanel.add<Knob> (st, "vbOct", "Octave", col::red);
    subPanel.add<ChoiceCell> (st, "subWave", "Wave");
    subPanel.add<ChoiceCell> (st, "subOct", "Octave");
    subPanel.add<Knob> (st, "subLevel", "Level", col::violet);
    subPanel.add<ToggleCell> (st, "subThru", "Thru Filter");
    punchPanel.add<Knob> (st, "pitchAmt", "Pitch", col::pink);
    punchPanel.add<Knob> (st, "pitchTime", "Time", col::pink);
    punchPanel.add<Knob> (st, "click", "Click", col::pink);
    for (auto* P : { &osc1Panel, &osc2Panel })
    {
        const String pre = P == &osc1Panel ? "o1" : "o2";
        P->add<ChoiceCell> (st, pre + "Wave", "Wave");
        P->add<Knob> (st, pre + "Oct", "Octave");
        P->add<Knob> (st, pre + "Semi", "Semi");
        P->add<Knob> (st, pre + "Fine", "Fine");
        P->add<Knob> (st, pre + "Level", "Level");
    }
    filterPanel.add<Knob> (st, "cutoff", "Cutoff", col::teal);
    filterPanel.add<Knob> (st, "reso", "Reso", col::teal);
    filterPanel.add<Knob> (st, "fEnv", "Env Amt", col::teal);
    filterPanel.add<Knob> (st, "fKey", "Key Trk", col::teal);
    filterPanel.add<Knob> (st, "fDrive", "Drive", col::teal);
    fenvPanel.add<EnvDisplay> (proc, "f", col::teal); fenvPanel.setLastWeight (1.8f);
    fenvPanel.add<Knob> (st, "fA", "A", col::teal); fenvPanel.add<Knob> (st, "fD", "D", col::teal);
    fenvPanel.add<Knob> (st, "fS", "S", col::teal); fenvPanel.add<Knob> (st, "fR", "R", col::teal);
    aenvPanel.add<EnvDisplay> (proc, "a", col::wheat); aenvPanel.setLastWeight (1.8f);
    aenvPanel.add<Knob> (st, "aA", "A", col::wheat); aenvPanel.add<Knob> (st, "aD", "D", col::wheat);
    aenvPanel.add<Knob> (st, "aS", "S", col::wheat); aenvPanel.add<Knob> (st, "aR", "R", col::wheat);
    outPanel.add<Knob> (st, "glide", "Glide");
    outPanel.add<ToggleCell> (st, "legato", "Legato");
    outPanel.add<Knob> (st, "velSens", "Velocity");
    outPanel.add<Knob> (st, "drive", "Drive");
    outPanel.add<Knob> (st, "volume", "Volume");
    for (auto* c : { &stringPanel, &subPanel, &punchPanel, &osc1Panel, &osc2Panel, &filterPanel, &fenvPanel, &aenvPanel, &outPanel })
        addAndMakeVisible (c);
    addAndMakeVisible (scope);

    const auto& models = pb::getModels();
    for (size_t i = 0; i < models.size(); ++i) modelBox.addItem (models[i].name, (int) i + 1);
    modelBox.setJustificationType (Justification::centred);
    modelBox.onChange = [this] { if (modelBox.getSelectedId() > 0) selectModel (modelBox.getSelectedId() - 1); };
    addAndMakeVisible (modelBox);
    prevBtn.onClick = [this] { const int n = (int) pb::getModels().size(); selectModel ((proc.getCurrentModel() + n - 1) % n); };
    nextBtn.onClick = [this] { const int n = (int) pb::getModels().size(); selectModel ((proc.getCurrentModel() + 1) % n); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);
    timerCallback();
    startTimerHz (5);
    setSize (1200, 850);
}

PsyBassEditor::~PsyBassEditor() { setLookAndFeel (nullptr); }

void PsyBassEditor::selectModel (int i)
{
    proc.loadModel (i);
    timerCallback();
}

void PsyBassEditor::timerCallback()
{
    if (proc.getCurrentModel() != shownModel)
    {
        shownModel = proc.getCurrentModel();
        modelBox.setSelectedId (shownModel + 1, dontSendNotification);
        modelBox.setTooltip (pb::getModels()[(size_t) jlimit (0, (int) pb::getModels().size() - 1, shownModel)].desc);
    }
}

void PsyBassEditor::paint (Graphics& g)
{
    using namespace pbui;
    g.setGradientFill (ColourGradient (Colour (0xff15101f), 0.0f, 0.0f, col::bg, 0.0f, (float) getHeight(), false));
    g.fillAll();
    drawPixelText (g, "PSYBASS", 20, 14, 4, col::gold, col::red);
    g.setColour (col::dim);
    g.setFont (uiFont (11.0f, false));
    g.drawText ("psytrance bass v0.2  -  string + 2 osc + sub", 20 + 7 * 6 * 4 + 14, 26, 300, 14, Justification::centredLeft);
}

void PsyBassEditor::resized()
{
    auto b = getLocalBounds().reduced (12, 0);
    auto header = b.removeFromTop (56).reduced (0, 14);
    nextBtn.setBounds (header.removeFromRight (30));
    header.removeFromRight (4);
    modelBox.setBounds (header.removeFromRight (240));
    header.removeFromRight (4);
    prevBtn.setBounds (header.removeFromRight (30));

    bass.setBounds (b.removeFromTop (250));
    b.removeFromTop (8);
    auto rowA = b.removeFromTop (118);
    stringPanel.setBounds (rowA.removeFromLeft (rowA.getWidth() * 4 / 11));
    rowA.removeFromLeft (8);
    punchPanel.setBounds (rowA.removeFromRight (rowA.getWidth() * 3 / 7));
    rowA.removeFromRight (8);
    subPanel.setBounds (rowA);
    b.removeFromTop (8);
    auto rowB = b.removeFromTop (118);
    osc1Panel.setBounds (rowB.removeFromLeft (rowB.getWidth() / 2 - 4));
    rowB.removeFromLeft (8);
    osc2Panel.setBounds (rowB);
    b.removeFromTop (8);
    auto rowC = b.removeFromTop (128);
    filterPanel.setBounds (rowC.removeFromLeft (rowC.getWidth() * 5 / 18));
    rowC.removeFromLeft (8);
    fenvPanel.setBounds (rowC.removeFromLeft (rowC.getWidth() / 2 - 4));
    rowC.removeFromLeft (8);
    aenvPanel.setBounds (rowC);
    b.removeFromTop (8);
    auto rowD = b.removeFromTop (124);
    outPanel.setBounds (rowD.removeFromLeft (520));
    rowD.removeFromLeft (8);
    scope.setBounds (rowD);
}
