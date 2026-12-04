#include "BassLookAndFeel.h"
#include "Theme.h"

namespace dkb
{

BassLookAndFeel::BassLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, theme::col::windowBg);
    setColour (juce::Label::textColourId,                 theme::col::text);
    setColour (juce::ComboBox::backgroundColourId,        theme::col::panelInset);
    setColour (juce::ComboBox::textColourId,              theme::col::textStrong);
    setColour (juce::ComboBox::outlineColourId,           theme::col::panelBorder);
    setColour (juce::PopupMenu::backgroundColourId,       theme::col::panelBg);
    setColour (juce::PopupMenu::textColourId,             theme::col::textStrong);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::col::amberDim);
    setColour (juce::PopupMenu::highlightedTextColourId,  theme::col::textStrong);
    setColour (juce::TextButton::buttonColourId,          theme::col::controlBg);
    setColour (juce::TextButton::buttonOnColourId,        theme::col::amberDim);
    setColour (juce::TextButton::textColourOffId,         theme::col::text);
    setColour (juce::TextButton::textColourOnId,          theme::col::amberBright);
}

void BassLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (3.0f);
    const float radius  = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  centre  = bounds.getCentre();
    const float arcRad  = radius - 2.0f;
    const float knobRad = std::max (6.0f, radius - 6.0f);

    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool  isBipolar = static_cast<bool> (slider.getProperties().getWithDefault (bipolarProperty, false));

    // Pista de fondo del arco
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRad, arcRad, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (theme::col::knobTrack);
    g.strokePath (track, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Arco activo ámbar con brillo cálido
    const float startA = isBipolar ? (rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle)) : rotaryStartAngle;
    if (std::abs (angle - startA) > 0.01f)
    {
        juce::Path active;
        active.addCentredArc (centre.x, centre.y, arcRad, arcRad, 0.0f,
                              std::min (startA, angle), std::max (startA, angle), true);

        g.setColour (theme::col::amberGlow);
        g.strokePath (active, juce::PathStrokeType (5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (theme::col::amber);
        g.strokePath (active, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Sombra bajo la perilla
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - knobRad, centre.y - knobRad + 1.5f, knobRad * 2.0f, knobRad * 2.0f);

    // Cuerpo metálico oscuro de la perilla con degradado radial
    juce::ColourGradient capGrad (juce::Colour (0xff3a3a40), centre.x - knobRad * 0.35f, centre.y - knobRad * 0.45f,
                                  juce::Colour (0xff151518), centre.x + knobRad * 0.5f,  centre.y + knobRad * 0.6f, true);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - knobRad, centre.y - knobRad, knobRad * 2.0f, knobRad * 2.0f);

    // Borde sutil metálico
    g.setColour (juce::Colour (0xff4d4d54).withAlpha (0.65f));
    g.drawEllipse (centre.x - knobRad + 0.5f, centre.y - knobRad + 0.5f,
                   (knobRad - 0.5f) * 2.0f, (knobRad - 0.5f) * 2.0f, 1.0f);

    // Indicador radial luminoso
    const float innerR = knobRad * 0.28f;
    const float outerR = knobRad * 0.84f;
    const float sinA   = std::sin (angle);
    const float cosA   = -std::cos (angle);

    g.setColour (theme::col::amberBright);
    g.drawLine (centre.x + sinA * innerR, centre.y + cosA * innerR,
                centre.x + sinA * outerR, centre.y + cosA * outerR, 2.2f);
}

void BassLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float minSliderPos, float maxSliderPos,
                                        juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float trackH = 4.0f;
    const float left   = static_cast<float> (x) + 4.0f;
    const float right  = static_cast<float> (x + width) - 4.0f;
    const float clampedPos = std::clamp (sliderPos, left, right);

    // Ranura oscura
    g.setColour (theme::col::panelInset);
    g.fillRoundedRectangle (left, cy - trackH * 0.5f, right - left, trackH, 2.0f);
    g.setColour (theme::col::panelBorder);
    g.drawRoundedRectangle (left, cy - trackH * 0.5f, right - left, trackH, 2.0f, 0.8f);

    // Relleno activo ámbar
    if (clampedPos > left + 1.0f)
    {
        g.setColour (theme::col::amberGlow);
        g.fillRoundedRectangle (left, cy - trackH * 0.9f, clampedPos - left, trackH * 1.8f, 3.0f);
        g.setColour (theme::col::amber);
        g.fillRoundedRectangle (left, cy - trackH * 0.5f, clampedPos - left, trackH, 2.0f);
    }

    // Pulgar metálico con núcleo luminoso
    const float thumbW = 10.0f;
    const float thumbH = 14.0f;
    juce::Rectangle<float> thumb (clampedPos - thumbW * 0.5f, cy - thumbH * 0.5f, thumbW, thumbH);
    g.setColour (juce::Colour (0xff3a3a40));
    g.fillRoundedRectangle (thumb, 3.0f);
    g.setColour (theme::col::amberBright);
    g.drawRoundedRectangle (thumb, 3.0f, 1.1f);
    g.fillRect (clampedPos - 0.8f, cy - 3.5f, 1.6f, 7.0f);
}

void BassLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                            const juce::Colour&,
                                            bool highlighted, bool down)
{
    const auto r = button.getLocalBounds().toFloat().reduced (0.8f);
    const bool on = button.getToggleState();

    if (on)
    {
        g.setColour (theme::col::amberGlow.withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (1.0f), 4.5f);

        juce::ColourGradient grad (juce::Colour (0xff6e3d14), r.getX(), r.getY(),
                                   juce::Colour (0xff3f220b), r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 4.0f);

        g.setColour (theme::col::amber);
        g.drawRoundedRectangle (r, 4.0f, 1.2f);
    }
    else
    {
        auto bg = down ? theme::col::panelInset : (highlighted ? theme::col::controlHover : theme::col::controlBg);
        g.setColour (bg);
        g.fillRoundedRectangle (r, 4.0f);

        g.setColour (highlighted ? theme::col::amberDim : theme::col::panelBorder);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }
}

void BassLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                      bool highlighted, bool /*down*/)
{
    const bool on = button.getToggleState();
    g.setFont (theme::makeFont (11.5f, on));
    g.setColour (on ? theme::col::amberBright
                    : (highlighted ? theme::col::textStrong : theme::col::text));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (4, 1),
                      juce::Justification::centred, 1);
}

void BassLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                    int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                    juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.8f);
    g.setColour (theme::col::panelInset);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.isMouseOver() ? theme::col::amber : theme::col::panelBorder);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    // Flecha desplegable ámbar
    juce::Path arrow;
    const float ax = static_cast<float> (width) - 13.0f;
    const float ay = static_cast<float> (height) * 0.5f - 2.0f;
    arrow.addTriangle (ax, ay, ax + 7.0f, ay, ax + 3.5f, ay + 4.5f);
    g.setColour (theme::col::amber);
    g.fillPath (arrow);
}

juce::Font BassLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return theme::makeFont (11.5f, false);
}

juce::Font BassLookAndFeel::getPopupMenuFont()
{
    return theme::makeFont (12.0f, false);
}

void BassLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (theme::col::panelBg);
    g.setColour (theme::col::amberDim);
    g.drawRect (0, 0, width, height, 1);
}

void BassLookAndFeel::drawSectionPanel (juce::Graphics& g, juce::Rectangle<float> bounds,
                                        const juce::String& title)
{
    g.setColour (theme::col::panelBg);
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (theme::col::panelBorder);
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    if (title.isNotEmpty())
    {
        g.setFont (theme::makeFont (10.5f, true));
        g.setColour (theme::col::textStrong);
        g.drawText (title.toUpperCase(),
                    bounds.withHeight (18.0f).reduced (8.0f, 2.0f),
                    juce::Justification::centredLeft, false);
    }
}

} // namespace dkb
