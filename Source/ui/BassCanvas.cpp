#include "BassCanvas.h"
#include "Theme.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

namespace
{
    juce::String midiNoteToName (int midi)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int octave = (midi / 12) - 1;
        return juce::String (names[midi % 12]) + juce::String (octave);
    }

    void drawScrew (juce::Graphics& g, float cx, float cy, float r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r + 0.8f, cy - r + 1.0f, r * 2.0f, r * 2.0f);

        juce::ColourGradient grad (juce::Colour (0xff6a6a70), cx - r * 0.5f, cy - r * 0.5f,
                                   juce::Colour (0xff1c1c20), cx + r * 0.6f, cy + r * 0.6f, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour (juce::Colour (0xff121214));
        g.drawLine (cx - r * 0.55f, cy - r * 0.35f, cx + r * 0.55f, cy + r * 0.35f, 1.3f);
    }
} // namespace

// ============================================================================
// BassHeroCanvas
// ============================================================================

BassHeroCanvas::BassHeroCanvas (DonKeyBassAudioProcessor& proc)
    : processor (proc)
{
    setRepaintsOnMouseActivity (true);
}

BassHeroCanvas::LayoutMetrics BassHeroCanvas::computeMetrics() const noexcept
{
    const float w = static_cast<float> (getWidth());
    const float h = static_cast<float> (getHeight());

    LayoutMetrics m;
    m.bridgeX    = w * 0.135f;
    m.nutX       = w * 0.775f;
    m.neckJoinX  = w * 0.365f;
    m.stringTopY = h * 0.355f;
    m.stringBotY = h * 0.645f;
    return m;
}

float BassHeroCanvas::LayoutMetrics::mmToX (float mm, float scaleMm) const noexcept
{
    const float norm = std::clamp (mm / scaleMm, 0.0f, 1.0f);
    return bridgeX + norm * (nutX - bridgeX);
}

float BassHeroCanvas::LayoutMetrics::xToMm (float x, float scaleMm) const noexcept
{
    const float norm = std::clamp ((x - bridgeX) / std::max (1.0f, nutX - bridgeX), 0.0f, 1.0f);
    return norm * scaleMm;
}

float BassHeroCanvas::LayoutMetrics::stringY (int s) const noexcept
{
    // Cuerda 0 (B0 grave) arriba, cuerda 4 (G2 aguda) abajo
    const float t = static_cast<float> (s) / static_cast<float> (kNumStrings - 1);
    return stringTopY + t * (stringBotY - stringTopY);
}

void BassHeroCanvas::drawWoodBackdrop (juce::Graphics& g, juce::Rectangle<float> r) const
{
    // Marco exterior oscuro de madera
    g.setColour (theme::col::woodFrame);
    g.fillRoundedRectangle (r, 4.0f);

    const auto inner = r.reduced (5.0f);

    // Degradado base nogal/madera cálida de estudio
    juce::ColourGradient woodGrad (theme::col::woodLight, inner.getX(), inner.getY(),
                                   theme::col::woodDark,  inner.getX(), inner.getBottom(), false);
    woodGrad.addColour (0.35, theme::col::woodMid);
    woodGrad.addColour (0.72, theme::col::woodLight.darker (0.28f));
    g.setGradientFill (woodGrad);
    g.fillRoundedRectangle (inner, 2.0f);

    // Vetas horizontales sutiles deterministas
    g.saveState();
    g.reduceClipRegion (inner.toNearestInt());
    for (int i = 0; i < 36; ++i)
    {
        const float y = inner.getY() + (static_cast<float> (i) / 36.0f) * inner.getHeight();
        const float wave = std::sin (static_cast<float> (i) * 0.7f) * 2.5f;
        const bool darkLine = (i % 3 == 0);
        g.setColour ((darkLine ? theme::col::woodDark : theme::col::woodLight)
                         .withAlpha (darkLine ? 0.16f : 0.09f));

        juce::Path grain;
        grain.startNewSubPath (inner.getX(), y);
        grain.cubicTo (inner.getX() + inner.getWidth() * 0.33f, y + wave,
                       inner.getX() + inner.getWidth() * 0.66f, y - wave,
                       inner.getRight(), y + wave * 0.5f);
        g.strokePath (grain, juce::PathStrokeType (1.4f + static_cast<float> (i % 3) * 0.6f));
    }

    // Viñeta cálida en bordes
    juce::ColourGradient vig (juce::Colours::transparentBlack, inner.getCentreX(), inner.getCentreY(),
                              juce::Colours::black.withAlpha (0.42f), inner.getX(), inner.getY(), true);
    g.setGradientFill (vig);
    g.fillRect (inner);
    g.restoreState();

    // Borde biselado interior
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (inner, 2.0f, 1.5f);

    // 4 tornillos metálicos en las esquinas (como en el diseño de referencia)
    const float inset = 13.0f;
    drawScrew (g, inner.getX() + inset,     inner.getY() + inset,      4.8f);
    drawScrew (g, inner.getRight() - inset, inner.getY() + inset,      4.8f);
    drawScrew (g, inner.getX() + inset,     inner.getBottom() - inset, 4.8f);
    drawScrew (g, inner.getRight() - inset, inner.getBottom() - inset, 4.8f);
}

void BassHeroCanvas::drawBassBody (juce::Graphics& g, const LayoutMetrics& m) const
{
    const float h   = static_cast<float> (getHeight());
    const float cy  = (m.stringTopY + m.stringBotY) * 0.5f;
    const float bx0 = m.bridgeX - 66.0f;
    const float bx1 = m.neckJoinX + 34.0f;
    const float bw  = bx1 - bx0;
    const float bh  = h * 0.80f;
    const float by0 = cy - bh * 0.50f;

    // Silueta auténtica de Fender Jazz Bass (cintura asimétrica offset + cuerno superior largo)
    juce::Path body;
    body.startNewSubPath (bx0 + bw * 0.04f, cy);
    // Borde superior trasero -> curva superior -> cuerno superior largo
    body.cubicTo (bx0 + bw * 0.02f, by0 + bh * 0.10f,
                  bx0 + bw * 0.24f, by0 - bh * 0.03f,
                  bx0 + bw * 0.48f, by0 + bh * 0.04f);
    body.cubicTo (bx0 + bw * 0.68f, by0 + bh * 0.10f,
                  bx0 + bw * 0.88f, by0 + bh * 0.05f,
                  bx0 + bw * 0.99f, by0 + bh * 0.15f);
    // Punta del cuerno superior -> cutaway superior hacia el mástil
    body.cubicTo (bx0 + bw * 1.03f, by0 + bh * 0.23f,
                  bx0 + bw * 0.86f, by0 + bh * 0.27f,
                  m.neckJoinX,      m.stringTopY - 8.0f);
    // Unión mástil
    body.lineTo (m.neckJoinX, m.stringBotY + 8.0f);
    // Cutaway inferior -> cuerno inferior más corto (offset Jazz Bass)
    body.cubicTo (bx0 + bw * 0.82f, by0 + bh * 0.72f,
                  bx0 + bw * 0.91f, by0 + bh * 0.79f,
                  bx0 + bw * 0.84f, by0 + bh * 0.87f);
    // Cintura offset inferior -> curva trasera inferior
    body.cubicTo (bx0 + bw * 0.70f, by0 + bh * 0.98f,
                  bx0 + bw * 0.42f, by0 + bh * 0.97f,
                  bx0 + bw * 0.20f, by0 + bh * 0.95f);
    body.cubicTo (bx0 + bw * 0.03f, by0 + bh * 0.91f,
                  bx0 + bw * 0.02f, by0 + bh * 0.72f,
                  bx0 + bw * 0.04f, cy);
    body.closeSubPath();

    // Sombra profunda sobre el tablero de madera
    g.saveState();
    g.setColour (juce::Colours::black.withAlpha (0.58f));
    g.fillPath (body, juce::AffineTransform::translation (4.0f, 8.0f));
    g.restoreState();

    // Pintura 3-Tone Sunburst (miel central -> siena -> borde tabaco negro)
    juce::ColourGradient burst (theme::col::burstCenter, bx0 + bw * 0.36f, cy - 6.0f,
                                theme::col::burstEdge,   bx0 + bw * 0.38f, by0 - 4.0f, true);
    burst.addColour (0.42, theme::col::burstCenter.darker (0.12f));
    burst.addColour (0.72, theme::col::burstMid);
    burst.addColour (0.93, theme::col::burstEdge);
    g.setGradientFill (burst);
    g.fillPath (body);

    // Borde oscuro brillante del sunburst
    g.setColour (juce::Colour (0xff0d0604));
    g.strokePath (body, juce::PathStrokeType (2.2f));

    // Reflejo glossy superior del barniz poliuretano
    g.saveState();
    g.reduceClipRegion (body);
    juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.20f), bx0 + bw * 0.25f, by0 + 4.0f,
                                juce::Colours::transparentWhite,        bx0 + bw * 0.25f, cy, false);
    g.setGradientFill (gloss);
    g.fillEllipse (bx0 + bw * 0.08f, by0 + 4.0f, bw * 0.65f, bh * 0.26f);

    // Golpeador (Pickguard) estilo Tortoiseshell rojo-marrón clásico Jazz Bass
    juce::Path pg;
    pg.startNewSubPath (m.bridgeX + 54.0f, m.stringTopY - 20.0f);
    pg.cubicTo (bx0 + bw * 0.64f, by0 + bh * 0.14f,
                bx0 + bw * 0.88f, by0 + bh * 0.12f,
                bx0 + bw * 0.94f, by0 + bh * 0.18f);
    pg.cubicTo (bx0 + bw * 0.85f, by0 + bh * 0.25f,
                m.neckJoinX + 4.0f, m.stringTopY - 8.0f,
                m.neckJoinX + 4.0f, m.stringBotY + 12.0f);
    pg.cubicTo (bx0 + bw * 0.82f, by0 + bh * 0.72f,
                bx0 + bw * 0.78f, by0 + bh * 0.78f,
                bx0 + bw * 0.66f, by0 + bh * 0.76f);
    pg.cubicTo (bx0 + bw * 0.56f, by0 + bh * 0.74f,
                m.bridgeX + 56.0f, m.stringBotY + 24.0f,
                m.bridgeX + 52.0f, m.stringBotY + 10.0f);
    pg.closeSubPath();

    juce::ColourGradient tortGrad (theme::col::tortoiseLight, bx0 + bw * 0.60f, by0 + bh * 0.25f,
                                   theme::col::tortoiseDark,  bx0 + bw * 0.75f, by0 + bh * 0.75f, true);
    g.setGradientFill (tortGrad);
    g.fillPath (pg);

    // Motas orgánicas sutiles de carey (tortoiseshell)
    g.saveState();
    g.reduceClipRegion (pg);
    for (int i = 0; i < 18; ++i)
    {
        const float px = m.bridgeX + 58.0f + static_cast<float> ((i * 29) % 135);
        const float py = by0 + 26.0f + static_cast<float> ((i * 43) % static_cast<int> (bh * 0.65f));
        g.setColour ((i % 2 == 0 ? juce::Colour (0xffb84a1e) : juce::Colour (0xff240805)).withAlpha (0.34f));
        g.fillEllipse (px, py, 12.0f + static_cast<float> (i % 5) * 3.0f, 7.0f + static_cast<float> (i % 4) * 2.0f);
    }
    g.restoreState();

    // Borde crema de 3 capas del pickguard
    g.setColour (juce::Colour (0xffe8e2d5).withAlpha (0.72f));
    g.strokePath (pg, juce::PathStrokeType (1.2f));

    // Placa cromada curva de controles Jazz Bass + 3 perillas cromadas
    juce::Path plate;
    const float plX0 = bx0 + bw * 0.25f;
    const float plY0 = by0 + bh * 0.85f;
    const float plX1 = bx0 + bw * 0.63f;
    const float plY1 = by0 + bh * 0.73f;
    plate.startNewSubPath (plX0, plY0 - 8.0f);
    plate.quadraticTo ((plX0 + plX1) * 0.5f, (plY0 + plY1) * 0.5f - 10.0f, plX1, plY1 - 7.0f);
    plate.quadraticTo (plX1 + 10.0f, plY1 + 2.0f, plX1 + 2.0f, plY1 + 11.0f);
    plate.quadraticTo ((plX0 + plX1) * 0.5f, (plY0 + plY1) * 0.5f + 12.0f, plX0 + 2.0f, plY0 + 10.0f);
    plate.quadraticTo (plX0 - 9.0f, plY0 + 2.0f, plX0, plY0 - 8.0f);
    plate.closeSubPath();

    juce::ColourGradient chromeGrad (theme::col::chromeLight, plX0, plY1 - 8.0f,
                                     theme::col::chromeDark,  plX1, plY0 + 12.0f, false);
    g.setGradientFill (chromeGrad);
    g.fillPath (plate);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (plate, juce::PathStrokeType (1.0f));

    // 3 perillas Fender Jazz Bass sobre la placa cromada + jack
    for (int k = 0; k < 3; ++k)
    {
        const float t = 0.22f + static_cast<float> (k) * 0.27f;
        const float kx = plX0 + (plX1 - plX0) * t;
        const float ky = plY0 + (plY1 - plY0) * t + 1.0f;
        const float kr = (k == 2) ? 6.2f : 7.2f;
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (kx - kr + 1.0f, ky - kr + 1.5f, kr * 2.0f, kr * 2.0f);
        g.setColour (juce::Colour (0xff202024));
        g.fillEllipse (kx - kr, ky - kr, kr * 2.0f, kr * 2.0f);
        g.setColour (theme::col::chromeLight);
        g.drawEllipse (kx - kr + 1.2f, ky - kr + 1.2f, (kr - 1.2f) * 2.0f, (kr - 1.2f) * 2.0f, 1.0f);
        g.drawLine (kx, ky, kx + kr * 0.5f, ky - kr * 0.5f, 1.4f);
    }

    g.restoreState();

    // Puente cromado Fender de 5 silletas
    const juce::Rectangle<float> bridgeRect (m.bridgeX - 30.0f, m.stringTopY - 12.0f, 34.0f, (m.stringBotY - m.stringTopY) + 24.0f);
    juce::ColourGradient bridgeGrad (theme::col::chromeLight, bridgeRect.getX(), bridgeRect.getY(),
                                     theme::col::chromeMid,   bridgeRect.getRight(), bridgeRect.getBottom(), false);
    g.setGradientFill (bridgeGrad);
    g.fillRoundedRectangle (bridgeRect, 3.0f);
    g.setColour (theme::col::chromeDark);
    g.drawRoundedRectangle (bridgeRect, 3.0f, 1.2f);

    for (int s = 0; s < kNumStrings; ++s)
    {
        const float sy = m.stringY (s);
        g.setColour (theme::col::chromeDark);
        g.fillRoundedRectangle (m.bridgeX - 18.0f, sy - 4.0f, 14.0f, 8.0f, 2.0f);
        g.setColour (theme::col::chromeLight);
        g.fillRoundedRectangle (m.bridgeX - 15.0f, sy - 3.0f, 10.0f, 6.0f, 1.8f);
    }
}

void BassHeroCanvas::drawNeckAndHeadstock (juce::Graphics& g, const LayoutMetrics& m, const EngineParams& ep) const
{
    const float scaleMm = ep.scaleLengthMm();
    const float cy      = (m.stringTopY + m.stringBotY) * 0.5f;
    const float halfNeckBody = (m.stringBotY - m.stringTopY) * 0.5f + 8.5f;
    const float halfNeckNut  = (m.stringBotY - m.stringTopY) * 0.5f + 4.0f;

    // Diapasón de palisandro (rosewood) con ligero estrechamiento hacia la cejuela
    juce::Path neck;
    neck.startNewSubPath (m.neckJoinX - 24.0f, cy - halfNeckBody);
    neck.lineTo (m.nutX, cy - halfNeckNut);
    neck.lineTo (m.nutX, cy + halfNeckNut);
    neck.lineTo (m.neckJoinX - 24.0f, cy + halfNeckBody);
    neck.closeSubPath();

    // Sombra bajo el mástil
    g.setColour (juce::Colours::black.withAlpha (0.50f));
    g.fillPath (neck, juce::AffineTransform::translation (0.0f, 6.0f));

    // Palisandro con degradado longitudinal cálido
    juce::ColourGradient roseGrad (theme::col::rosewood.brighter (0.12f), m.neckJoinX, cy - halfNeckBody,
                                   theme::col::rosewood.darker (0.28f),   m.neckJoinX, cy + halfNeckBody, false);
    g.setGradientFill (roseGrad);
    g.fillPath (neck);

    // Borde de arce (maple) visible en los cantos del mástil
    g.setColour (theme::col::maple.withAlpha (0.70f));
    g.drawLine (m.neckJoinX - 24.0f, cy - halfNeckBody, m.nutX, cy - halfNeckNut, 1.8f);
    g.drawLine (m.neckJoinX - 24.0f, cy + halfNeckBody, m.nutX, cy + halfNeckNut, 1.8f);

    // 24 trastes reales en escala logarítmica 2^(-fret/12)
    auto fretX = [&] (int fret) -> float
    {
        const float distFromBridge = scaleMm * std::pow (2.0f, -static_cast<float> (fret) / 12.0f);
        return m.mmToX (distFromBridge, scaleMm);
    };

    const std::array<int, 10> inlayFrets { 3, 5, 7, 9, 12, 15, 17, 19, 21, 24 };
    for (int f = 1; f <= kMaxFrets; ++f)
    {
        const float fx = fretX (f);
        if (fx < m.neckJoinX - 24.0f)
            continue;

        const float t = (fx - (m.neckJoinX - 24.0f)) / std::max (1.0f, m.nutX - (m.neckJoinX - 24.0f));
        const float halfH = halfNeckBody + t * (halfNeckNut - halfNeckBody);

        // Marcadores perlados (dot inlays)
        if (std::find (inlayFrets.begin(), inlayFrets.end(), f) != inlayFrets.end())
        {
            const float prevFx = fretX (f - 1);
            const float midX = 0.5f * (fx + prevFx);
            g.setColour (juce::Colour (0xffe8e2d0).withAlpha (0.82f));
            if (f == 12 || f == 24)
            {
                g.fillEllipse (midX - 3.0f, cy - halfH * 0.45f - 3.0f, 6.0f, 6.0f);
                g.fillEllipse (midX - 3.0f, cy + halfH * 0.45f - 3.0f, 6.0f, 6.0f);
            }
            else
            {
                g.fillEllipse (midX - 3.2f, cy - 3.2f, 6.4f, 6.4f);
            }
        }

        // Alambre de traste plateado
        g.setColour (theme::col::chromeLight.withAlpha (0.72f));
        g.drawLine (fx, cy - halfH + 1.0f, fx, cy + halfH - 1.0f, 1.3f);
    }

    // Cejuela (Nut) color hueso
    g.setColour (juce::Colour (0xfff2ead9));
    g.fillRect (m.nutX - 2.0f, cy - halfNeckNut, 4.5f, halfNeckNut * 2.0f);

    // Pala (Headstock) Fender de arce (maple) 4+1
    const float hx0 = m.nutX + 2.0f;
    const float hw  = static_cast<float> (getWidth()) - hx0 - 26.0f;

    // Clavijas 4 arriba + 1 abajo (detrás de la pala)
    auto drawTuner = [&] (float px, float py, bool top)
    {
        const float dir = top ? -1.0f : 1.0f;
        g.setColour (theme::col::chromeMid);
        g.drawLine (px, py, px, py + dir * 18.0f, 3.5f);
        juce::ColourGradient keyGrad (theme::col::chromeLight, px - 9.0f, py + dir * 22.0f,
                                      theme::col::chromeDark,  px + 9.0f, py + dir * 15.0f, false);
        g.setGradientFill (keyGrad);
        g.fillEllipse (px - 10.0f, py + dir * 20.0f - 6.0f, 20.0f, 12.0f);
        g.setColour (theme::col::chromeDark);
        g.drawEllipse (px - 10.0f, py + dir * 20.0f - 6.0f, 20.0f, 12.0f, 0.9f);
    };

    for (int t = 0; t < 4; ++t)
        drawTuner (hx0 + hw * (0.20f + 0.19f * static_cast<float> (t)), cy - halfNeckNut - 2.0f, true);
    drawTuner (hx0 + hw * 0.42f, cy + halfNeckNut + 4.0f, false);

    juce::Path head;
    head.startNewSubPath (hx0, cy - halfNeckNut);
    head.cubicTo (hx0 + hw * 0.14f, cy - halfNeckNut - 16.0f,
                  hx0 + hw * 0.65f, cy - halfNeckNut - 18.0f,
                  hx0 + hw * 0.92f, cy - halfNeckNut - 2.0f);
    head.cubicTo (hx0 + hw * 1.04f, cy + 4.0f,
                  hx0 + hw * 1.00f, cy + halfNeckNut + 16.0f,
                  hx0 + hw * 0.78f, cy + halfNeckNut + 14.0f);
    head.cubicTo (hx0 + hw * 0.56f, cy + halfNeckNut + 12.0f,
                  hx0 + hw * 0.30f, cy + halfNeckNut + 6.0f,
                  hx0, cy + halfNeckNut);
    head.closeSubPath();

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (head, juce::AffineTransform::translation (2.0f, 5.0f));

    juce::ColourGradient mapleGrad (theme::col::maple.brighter (0.08f), hx0, cy - 26.0f,
                                    theme::col::maple.darker (0.22f),   hx0, cy + 32.0f, false);
    g.setGradientFill (mapleGrad);
    g.fillPath (head);
    g.setColour (juce::Colour (0xff7c5c34));
    g.strokePath (head, juce::PathStrokeType (1.2f));

    // Cuerdas desde la cejuela hasta los 5 postes de afinación en la pala (4 arriba + 1 abajo)
    for (int t = 0; t < 4; ++t)
    {
        const float px = hx0 + hw * (0.20f + 0.19f * static_cast<float> (t));
        const float py = cy - halfNeckNut + 2.0f + static_cast<float> (t) * 2.5f;
        const float sy = m.stringY (t);
        g.setColour (juce::Colour (0xffc8ccd0).withAlpha (0.85f));
        g.drawLine (m.nutX, sy, px, py, 2.2f - 0.30f * static_cast<float> (t));
        g.setColour (theme::col::chromeLight);
        g.fillEllipse (px - 4.0f, py - 4.0f, 8.0f, 8.0f);
        g.setColour (theme::col::chromeDark);
        g.drawEllipse (px - 4.0f, py - 4.0f, 8.0f, 8.0f, 1.0f);
    }
    {
        const float px = hx0 + hw * 0.42f;
        const float py = cy + halfNeckNut - 2.0f;
        const float sy = m.stringY (4);
        g.setColour (juce::Colour (0xffc8ccd0).withAlpha (0.85f));
        g.drawLine (m.nutX, sy, px, py, 1.1f);
        g.setColour (theme::col::chromeLight);
        g.fillEllipse (px - 4.0f, py - 4.0f, 8.0f, 8.0f);
        g.setColour (theme::col::chromeDark);
        g.drawEllipse (px - 4.0f, py - 4.0f, 8.0f, 8.0f, 1.0f);
    }

    // Logo sutil en la pala
    g.setColour (juce::Colour (0xff4e3418).withAlpha (0.72f));
    g.setFont (theme::makeFont (9.0f, true));
    g.drawText ("Don-Key V", juce::Rectangle<float> (hx0 + hw * 0.48f, cy - 4.0f, hw * 0.44f, 14.0f),
                juce::Justification::centredLeft, false);

    // Puntos ámbar luminosos de trastes activos en tiempo real
    const auto& vis = processor.getVisualState();
    for (int s = 0; s < kNumStrings; ++s)
    {
        const float env  = vis.stringEnv[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        const int   fret = vis.stringFret[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        if (env > 0.02f && fret >= 0)
        {
            const float fx = (fret == 0) ? (m.nutX - 4.0f) : 0.5f * (fretX (fret) + fretX (fret - 1));
            const float sy = m.stringY (s);
            const float rad = 5.5f + 2.5f * std::min (1.0f, env);
            g.setColour (theme::col::amberGlow.withAlpha (std::min (0.9f, env * 1.4f)));
            g.fillEllipse (fx - rad * 1.7f, sy - rad * 1.7f, rad * 3.4f, rad * 3.4f);
            g.setColour (theme::col::amberBright);
            g.fillEllipse (fx - rad * 0.65f, sy - rad * 0.65f, rad * 1.3f, rad * 1.3f);
        }
    }
}

void BassHeroCanvas::drawPickup (juce::Graphics& g, const LayoutMetrics& m, float posMm, PickupType type,
                                 float vol, float scaleMm, bool activeGlow, const juce::String& tag) const
{
    const float cx = m.mmToX (posMm, scaleMm);
    const float topY = m.stringTopY - 10.0f;
    const float botY = m.stringBotY + 10.0f;
    const float puH  = botY - topY;
    const float alphaDim = (vol < 0.02f) ? 0.42f : 1.0f;

    auto drawPolePair = [&] (float px, float sy, float r)
    {
        g.setColour (theme::col::chromeLight.withAlpha (0.9f * alphaDim));
        g.fillEllipse (px - r, sy - r * 2.1f, r * 2.0f, r * 2.0f);
        g.fillEllipse (px - r, sy + r * 0.1f, r * 2.0f, r * 2.0f);
    };

    if (type == PickupType::PSplitCoil)
    {
        // Auténtica Fender Precision Split-Coil escalonada (B-E-A hacia mástil, D-G hacia puente)
        const float halfW = 11.0f;
        const float splitY = (m.stringY (2) + m.stringY (3)) * 0.5f;
        const juce::Rectangle<float> upperCoil (cx + 1.0f,  topY, halfW * 1.4f, splitY - topY + 2.0f);
        const juce::Rectangle<float> lowerCoil (cx - halfW * 1.4f - 1.0f, splitY - 2.0f, halfW * 1.4f, botY - splitY + 2.0f);

        if (activeGlow)
        {
            g.setColour (theme::col::amberGlow);
            g.fillRoundedRectangle (upperCoil.expanded (3.0f), 4.0f);
            g.fillRoundedRectangle (lowerCoil.expanded (3.0f), 4.0f);
        }

        g.setColour (juce::Colour (0xff151518).withAlpha (alphaDim));
        g.fillRoundedRectangle (upperCoil, 3.0f);
        g.fillRoundedRectangle (lowerCoil, 3.0f);

        g.setColour ((activeGlow ? theme::col::amberBright : juce::Colour (0xff484850)).withAlpha (alphaDim));
        g.drawRoundedRectangle (upperCoil, 3.0f, activeGlow ? 1.5f : 1.0f);
        g.drawRoundedRectangle (lowerCoil, 3.0f, activeGlow ? 1.5f : 1.0f);

        for (int s = 0; s < 3; ++s)
            drawPolePair (upperCoil.getCentreX(), m.stringY (s), 2.1f);
        for (int s = 3; s < kNumStrings; ++s)
            drawPolePair (lowerCoil.getCentreX(), m.stringY (s), 2.1f);
    }
    else if (type == PickupType::Humbucker)
    {
        const juce::Rectangle<float> body (cx - 15.0f, topY, 30.0f, puH);
        if (activeGlow)
        {
            g.setColour (theme::col::amberGlow);
            g.fillRoundedRectangle (body.expanded (3.5f), 5.0f);
        }

        g.setColour (juce::Colour (0xff141417).withAlpha (alphaDim));
        g.fillRoundedRectangle (body, 3.5f);
        g.setColour ((activeGlow ? theme::col::amberBright : juce::Colour (0xff52525c)).withAlpha (alphaDim));
        g.drawRoundedRectangle (body, 3.5f, activeGlow ? 1.6f : 1.1f);

        for (int s = 0; s < kNumStrings; ++s)
        {
            const float sy = m.stringY (s);
            g.setColour (theme::col::chromeLight.withAlpha (0.92f * alphaDim));
            g.fillEllipse (cx - 9.0f, sy - 3.0f, 6.0f, 6.0f);
            g.fillEllipse (cx + 3.0f, sy - 3.0f, 6.0f, 6.0f);
        }
    }
    else
    {
        // Fender Jazz Bass Single-Coil
        const juce::Rectangle<float> body (cx - 8.5f, topY, 17.0f, puH);
        if (activeGlow)
        {
            g.setColour (theme::col::amberGlow);
            g.fillRoundedRectangle (body.expanded (3.5f), 4.0f);
        }

        g.setColour (juce::Colour (0xff141417).withAlpha (alphaDim));
        g.fillRoundedRectangle (body, 3.0f);
        g.setColour ((activeGlow ? theme::col::amberBright : juce::Colour (0xff484852)).withAlpha (alphaDim));
        g.drawRoundedRectangle (body, 3.0f, activeGlow ? 1.6f : 1.0f);

        for (int s = 0; s < kNumStrings; ++s)
            drawPolePair (cx, m.stringY (s), 1.9f);
    }

    // Pill flotante limpia solo al pasar el ratón o arrastrar la pastilla
    if (activeGlow)
    {
        const float pillY = (tag == "NECK") ? (topY - 20.0f) : (botY + 5.0f);
        const juce::Rectangle<float> pill (cx - 44.0f, pillY, 88.0f, 15.0f);
        g.setColour (theme::col::panelInset.withAlpha (0.92f));
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (theme::col::amber);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);
        g.setFont (theme::makeFont (9.0f, true));
        g.setColour (theme::col::amberBright);
        g.drawText (tag + " " + juce::String (juce::roundToInt (posMm)) + "mm",
                    pill, juce::Justification::centred, false);
    }
}

void BassHeroCanvas::drawPluckCursor (juce::Graphics& g, const LayoutMetrics& m, float posMm,
                                      PlayStyle style, float scaleMm, bool activeGlow) const
{
    const float cx   = m.mmToX (posMm, scaleMm);
    const float topY = m.stringTopY - 14.0f;
    const float botY = m.stringBotY + 14.0f;

    // Halo vertical translúcido sobre las 5 cuerdas
    const float bandW = (style == PlayStyle::Pick) ? 10.0f : 18.0f;
    g.setColour (theme::col::amber.withAlpha (activeGlow ? 0.28f : 0.14f));
    g.fillRoundedRectangle (cx - bandW * 0.5f, topY, bandW, botY - topY, 4.0f);

    // Línea luminosa central
    g.setColour (activeGlow ? theme::col::amberBright : theme::col::amber.withAlpha (0.85f));
    g.drawLine (cx, topY, cx, botY, activeGlow ? 2.2f : 1.6f);

    // Icono superior: Dedo (cápsula) o Púa (triángulo plectrum)
    const float iconY = topY - 12.0f;
    if (style == PlayStyle::Pick)
    {
        juce::Path pick;
        pick.startNewSubPath (cx - 7.0f, iconY - 4.0f);
        pick.quadraticTo (cx, iconY - 8.0f, cx + 7.0f, iconY - 4.0f);
        pick.quadraticTo (cx + 6.0f, iconY + 4.0f, cx, iconY + 10.0f);
        pick.quadraticTo (cx - 6.0f, iconY + 4.0f, cx - 7.0f, iconY - 4.0f);
        pick.closeSubPath();
        g.setColour (theme::col::amber);
        g.fillPath (pick);
        g.setColour (theme::col::amberBright);
        g.strokePath (pick, juce::PathStrokeType (1.2f));
    }
    else
    {
        // Dos yemas estilizadas de dedo
        g.setColour (theme::col::amber);
        g.fillRoundedRectangle (cx - 7.0f, iconY - 4.0f, 6.0f, 12.0f, 3.0f);
        g.fillRoundedRectangle (cx + 1.0f, iconY - 2.0f, 6.0f, 11.0f, 3.0f);
        g.setColour (theme::col::amberBright);
        g.drawRoundedRectangle (cx - 7.0f, iconY - 4.0f, 6.0f, 12.0f, 3.0f, 1.0f);
        g.drawRoundedRectangle (cx + 1.0f, iconY - 2.0f, 6.0f, 11.0f, 3.0f, 1.0f);
    }

    // Pill flotante con mm al arrastrar o pasar el ratón
    if (activeGlow)
    {
        const juce::String txt = (style == PlayStyle::Pick ? "PICK " : "FINGER ")
                               + juce::String (juce::roundToInt (posMm)) + "mm";
        const juce::Rectangle<float> pill (cx - 42.0f, botY + 3.0f, 84.0f, 15.0f);
        g.setColour (theme::col::panelInset.withAlpha (0.92f));
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (theme::col::amber);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);
        g.setFont (theme::makeFont (9.5f, true));
        g.setColour (theme::col::amberBright);
        g.drawText (txt, pill, juce::Justification::centred, false);
    }
}

void BassHeroCanvas::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    drawWoodBackdrop (g, bounds);

    const auto m  = computeMetrics();
    const auto ep = processor.readEngineParams();
    const float scaleMm = ep.scaleLengthMm();

    // 1. Cuerpo del bajo Fender 3-Tone Sunburst
    drawBassBody (g, m);

    // 2. Mástil de palisandro + pala de arce + trastes activos
    drawNeckAndHeadstock (g, m, ep);

    // 3. Pickups móviles (dibujados debajo de las cuerdas!)
    drawPickup (g, m, ep.pu1PosMm, ep.pu1Type, ep.pu1Vol, scaleMm,
                dragTarget == DragTarget::Pu1 || hoverTarget == DragTarget::Pu1, "NECK");
    drawPickup (g, m, ep.pu2PosMm, ep.pu2Type, ep.pu2Vol, scaleMm,
                dragTarget == DragTarget::Pu2 || hoverTarget == DragTarget::Pu2, "BRIDGE");

    // 4. 5 Cuerdas entorchadas metálicas (B0 más gruesa arriba -> G2 más fina abajo)
    const auto& vis = processor.getVisualState();
    for (int s = 0; s < kNumStrings; ++s)
    {
        const float sy    = m.stringY (s);
        const float thick = 2.8f - 0.38f * static_cast<float> (s);
        const float env   = vis.stringEnv[static_cast<size_t> (s)].load (std::memory_order_relaxed);

        // Sombra sutil de la cuerda
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.drawLine (m.bridgeX - 10.0f, sy + 2.0f, m.nutX, sy + 2.0f, thick);

        if (env > 0.015f)
        {
            // Desenfoque de vibración sinusoidal en tiempo real
            const float vibAmp = std::min (4.5f, env * (5.2f - 0.55f * static_cast<float> (s)));
            juce::Path vib;
            vib.startNewSubPath (m.bridgeX - 10.0f, sy);
            const float len = m.nutX - (m.bridgeX - 10.0f);
            const float dy = std::sin (animPhase + static_cast<float> (s) * 1.4f) * vibAmp;
            vib.quadraticTo (m.bridgeX + len * 0.45f, sy + dy, m.nutX, sy);
            g.setColour (theme::col::amberBright.withAlpha (std::min (0.7f, env * 0.85f)));
            g.strokePath (vib, juce::PathStrokeType (thick + 1.2f));
        }

        // Cuerda metálica entorchada
        g.setColour (juce::Colour (0xffd9dce0).darker (0.04f * static_cast<float> (s)));
        g.drawLine (m.bridgeX - 10.0f, sy, m.nutX, sy, thick);
    }

    // 5. Cursor arrastrable de posición del dedo / púa sobre las cuerdas
    drawPluckCursor (g, m, ep.pluckPosMm, ep.playStyle, scaleMm,
                     dragTarget == DragTarget::Pluck || hoverTarget == DragTarget::Pluck);

    // Indicación discreta en esquina inferior derecha del marco de madera
    g.setFont (theme::makeFont (9.5f, false));
    g.setColour (theme::col::textStrong.withAlpha (0.62f));
    g.drawText ("DRAG PICKUPS OR FINGER/PICK  |  CLICK STRINGS TO AUDITION",
                bounds.reduced (26.0f, 8.0f).removeFromBottom (14.0f),
                juce::Justification::centredRight, false);
}

BassHeroCanvas::DragTarget BassHeroCanvas::hitTestHandle (juce::Point<float> pt,
                                                          const LayoutMetrics& m,
                                                          const EngineParams& ep) const noexcept
{
    const float scaleMm = ep.scaleLengthMm();
    const float pluckX  = m.mmToX (ep.pluckPosMm, scaleMm);
    const float pu1X    = m.mmToX (ep.pu1PosMm, scaleMm);
    const float pu2X    = m.mmToX (ep.pu2PosMm, scaleMm);

    const bool inYBand = (pt.y >= m.stringTopY - 28.0f && pt.y <= m.stringBotY + 26.0f);
    if (! inYBand)
        return DragTarget::None;

    // Prioridad: icono superior del dedo/pick primero
    if (pt.y <= m.stringTopY - 2.0f && std::abs (pt.x - pluckX) <= 16.0f)
        return DragTarget::Pluck;

    // Pickups (zona central sobre el cuerpo)
    const float dPu1   = std::abs (pt.x - pu1X);
    const float dPu2   = std::abs (pt.x - pu2X);
    const float dPluck = std::abs (pt.x - pluckX);

    const float minD = std::min ({ dPu1, dPu2, dPluck });
    if (minD <= 17.0f)
    {
        if (dPluck <= dPu1 && dPluck <= dPu2) return DragTarget::Pluck;
        if (dPu1 <= dPu2)                     return DragTarget::Pu1;
        return DragTarget::Pu2;
    }

    return DragTarget::None;
}

void BassHeroCanvas::setParamWithGesture (const char* id, float plainVal, bool isBegin, bool isEnd)
{
    if (auto* p = processor.getAPVTS().getParameter (id))
    {
        if (isBegin) p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
        if (isEnd)   p->endChangeGesture();
    }
}

void BassHeroCanvas::mouseMove (const juce::MouseEvent& e)
{
    const auto m = computeMetrics();
    const auto ep = processor.readEngineParams();
    const auto prev = hoverTarget;
    hoverTarget = hitTestHandle (e.position, m, ep);

    if (hoverTarget != DragTarget::None)
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    else if (e.position.y >= m.stringTopY - 8.0f && e.position.y <= m.stringBotY + 8.0f
             && e.position.x >= m.bridgeX && e.position.x <= m.nutX)
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    else
        setMouseCursor (juce::MouseCursor::NormalCursor);

    if (prev != hoverTarget)
        repaint();
}

void BassHeroCanvas::mouseDown (const juce::MouseEvent& e)
{
    const auto m  = computeMetrics();
    const auto ep = processor.readEngineParams();
    dragTarget = hitTestHandle (e.position, m, ep);

    if (dragTarget == DragTarget::Pu1)
    {
        if (auto* p = processor.getAPVTS().getParameter (param::pu1Pos))
            p->beginChangeGesture();
    }
    else if (dragTarget == DragTarget::Pu2)
    {
        if (auto* p = processor.getAPVTS().getParameter (param::pu2Pos))
            p->beginChangeGesture();
    }
    else if (dragTarget == DragTarget::Pluck)
    {
        if (auto* p = processor.getAPVTS().getParameter (param::pluckPos))
            p->beginChangeGesture();
    }
    else if (e.position.y >= m.stringTopY - 12.0f && e.position.y <= m.stringBotY + 12.0f
             && e.position.x >= m.bridgeX && e.position.x <= m.nutX)
    {
        // Clic directo sobre una cuerda para audicionar!
        int closestS = 0;
        float bestDy = 1.0e9f;
        for (int s = 0; s < kNumStrings; ++s)
        {
            const float dy = std::abs (e.position.y - m.stringY (s));
            if (dy < bestDy) { bestDy = dy; closestS = s; }
        }

        int fret = 0;
        if (e.position.x > m.neckJoinX)
        {
            // Calcular traste aproximado según posición en el mástil
            const float distMm = m.xToMm (e.position.x, ep.scaleLengthMm());
            const float ratio = std::clamp (distMm / ep.scaleLengthMm(), 0.25f, 1.0f);
            fret = std::clamp (static_cast<int> (std::round (-12.0f * std::log2 (ratio))), 0, kMaxFrets);
        }

        auditionMidi = kOpenStringMidi[static_cast<size_t> (closestS)] + fret;
        processor.triggerUiStringPluck (closestS, fret, 0.88f);
    }

    repaint();
}

void BassHeroCanvas::mouseDrag (const juce::MouseEvent& e)
{
    if (dragTarget == DragTarget::None)
        return;

    const auto m  = computeMetrics();
    const auto ep = processor.readEngineParams();
    const float mm = m.xToMm (e.position.x, ep.scaleLengthMm());

    if (dragTarget == DragTarget::Pu1)
        setParamWithGesture (param::pu1Pos, std::clamp (mm, kMinPickupMm, kMaxPickupMm), false, false);
    else if (dragTarget == DragTarget::Pu2)
        setParamWithGesture (param::pu2Pos, std::clamp (mm, kMinPickupMm, kMaxPickupMm), false, false);
    else if (dragTarget == DragTarget::Pluck)
        setParamWithGesture (param::pluckPos, std::clamp (mm, kMinPluckMm, kMaxPluckMm), false, false);

    repaint();
}

void BassHeroCanvas::mouseUp (const juce::MouseEvent&)
{
    if (dragTarget == DragTarget::Pu1)
        if (auto* p = processor.getAPVTS().getParameter (param::pu1Pos)) p->endChangeGesture();
    if (dragTarget == DragTarget::Pu2)
        if (auto* p = processor.getAPVTS().getParameter (param::pu2Pos)) p->endChangeGesture();
    if (dragTarget == DragTarget::Pluck)
        if (auto* p = processor.getAPVTS().getParameter (param::pluckPos)) p->endChangeGesture();

    if (auditionMidi >= 0)
    {
        processor.releaseUiStringPluck (auditionMidi);
        auditionMidi = -1;
    }

    dragTarget = DragTarget::None;
    repaint();
}

void BassHeroCanvas::mouseExit (const juce::MouseEvent&)
{
    hoverTarget = DragTarget::None;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

// ============================================================================
// PickupPosTrack
// ============================================================================

PickupPosTrack::PickupPosTrack (DonKeyBassAudioProcessor& proc)
    : processor (proc)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

float PickupPosTrack::mmToX (float mm) const noexcept
{
    const float pad = 12.0f;
    const float norm = std::clamp ((mm - kMinPickupMm) / (kMaxPickupMm - kMinPickupMm), 0.0f, 1.0f);
    return pad + norm * (static_cast<float> (getWidth()) - 2.0f * pad);
}

float PickupPosTrack::xToMm (float x) const noexcept
{
    const float pad = 12.0f;
    const float norm = std::clamp ((x - pad) / std::max (1.0f, static_cast<float> (getWidth()) - 2.0f * pad), 0.0f, 1.0f);
    return kMinPickupMm + norm * (kMaxPickupMm - kMinPickupMm);
}

void PickupPosTrack::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto ep = processor.readEngineParams();

    // Etiquetas superiores (Bridge <- -> Neck-Mid, alineado con el bajo)
    g.setFont (theme::makeFont (9.5f, false));
    g.setColour (theme::col::textDim);
    g.drawText ("Bridge", r.withHeight (13.0f).reduced (8.0f, 0.0f), juce::Justification::centredLeft, false);
    g.drawText ("Mid",    r.withHeight (13.0f),                     juce::Justification::centred, false);
    g.drawText ("Neck",   r.withHeight (13.0f).reduced (8.0f, 0.0f), juce::Justification::centredRight, false);

    // Ranura segmentada 1..7
    const float trackY = 17.0f;
    const float trackH = 18.0f;
    const juce::Rectangle<float> track (8.0f, trackY, r.getWidth() - 16.0f, trackH);
    g.setColour (theme::col::panelInset);
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (theme::col::panelBorder);
    g.drawRoundedRectangle (track, 3.0f, 1.0f);

    for (int i = 1; i <= 7; ++i)
    {
        const float tx = track.getX() + (static_cast<float> (i - 0.5f) / 7.0f) * track.getWidth();
        if (i < 7)
        {
            const float dx = track.getX() + (static_cast<float> (i) / 7.0f) * track.getWidth();
            g.setColour (theme::col::panelBorder.withAlpha (0.45f));
            g.drawLine (dx, trackY + 2.0f, dx, trackY + trackH - 2.0f, 1.0f);
        }
        g.setFont (theme::makeFont (8.5f, false));
        g.setColour (theme::col::textDim);
        g.drawText (juce::String (i), juce::Rectangle<float> (tx - 8.0f, trackY + trackH + 1.0f, 16.0f, 11.0f),
                    juce::Justification::centred, false);
    }

    // Dibujar marcadores de ambas pastillas (B = Bridge PU2, N = Neck PU1)
    auto drawHandle = [&] (float mm, const char* lbl, bool highlighted)
    {
        const float x = mmToX (mm);
        const juce::Rectangle<float> h (x - 8.5f, trackY + 1.5f, 17.0f, trackH - 3.0f);
        g.setColour (theme::col::amberGlow);
        g.fillRoundedRectangle (h.expanded (2.0f), 4.0f);
        g.setColour (highlighted ? theme::col::amberBright : theme::col::amber);
        g.fillRoundedRectangle (h, 3.0f);
        g.setFont (theme::makeFont (9.0f, true));
        g.setColour (theme::col::windowBg);
        g.drawText (lbl, h, juce::Justification::centred, false);
    };

    drawHandle (ep.pu2PosMm, "B", activePickup == 2);
    drawHandle (ep.pu1PosMm, "N", activePickup == 1);
}

void PickupPosTrack::applyDrag (float x)
{
    const float mm = xToMm (x);
    const char* id = (activePickup == 1) ? param::pu1Pos : param::pu2Pos;
    if (auto* p = processor.getAPVTS().getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (mm));
    repaint();
}

void PickupPosTrack::mouseDown (const juce::MouseEvent& e)
{
    const auto ep = processor.readEngineParams();
    const float d1 = std::abs (e.position.x - mmToX (ep.pu1PosMm));
    const float d2 = std::abs (e.position.x - mmToX (ep.pu2PosMm));
    activePickup = (d1 <= d2) ? 1 : 2;

    const char* id = (activePickup == 1) ? param::pu1Pos : param::pu2Pos;
    if (auto* p = processor.getAPVTS().getParameter (id))
        p->beginChangeGesture();
    applyDrag (e.position.x);
}

void PickupPosTrack::mouseDrag (const juce::MouseEvent& e)
{
    if (activePickup != 0)
        applyDrag (e.position.x);
}

void PickupPosTrack::mouseUp (const juce::MouseEvent&)
{
    if (activePickup != 0)
    {
        const char* id = (activePickup == 1) ? param::pu1Pos : param::pu2Pos;
        if (auto* p = processor.getAPVTS().getParameter (id))
            p->endChangeGesture();
        activePickup = 0;
        repaint();
    }
}

// ============================================================================
// FingerPosTrack
// ============================================================================

FingerPosTrack::FingerPosTrack (DonKeyBassAudioProcessor& proc)
    : processor (proc)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

float FingerPosTrack::mmToX (float mm) const noexcept
{
    const float pad = 12.0f;
    const float norm = std::clamp ((mm - kMinPluckMm) / (kMaxPluckMm - kMinPluckMm), 0.0f, 1.0f);
    return pad + norm * (static_cast<float> (getWidth()) - 2.0f * pad);
}

float FingerPosTrack::xToMm (float x) const noexcept
{
    const float pad = 12.0f;
    const float norm = std::clamp ((x - pad) / std::max (1.0f, static_cast<float> (getWidth()) - 2.0f * pad), 0.0f, 1.0f);
    return kMinPluckMm + norm * (kMaxPluckMm - kMinPluckMm);
}

void FingerPosTrack::paint (juce::Graphics& g)
{
    const auto r  = getLocalBounds().toFloat();
    const auto ep = processor.readEngineParams();

    const juce::Rectangle<float> area (6.0f, 4.0f, r.getWidth() - 12.0f, r.getHeight() - 18.0f);
    g.setColour (theme::col::panelInset);
    g.fillRoundedRectangle (area, 3.0f);
    g.setColour (theme::col::panelBorder);
    g.drawRoundedRectangle (area, 3.0f, 1.0f);

    // 5 líneas horizontales representando las 5 cuerdas
    for (int s = 0; s < kNumStrings; ++s)
    {
        const float y = area.getY() + 6.0f + (static_cast<float> (s) / 4.0f) * (area.getHeight() - 12.0f);
        g.setColour (juce::Colour (0xff54545c));
        g.drawLine (area.getX() + 4.0f, y, area.getRight() - 4.0f, y, 1.6f - 0.18f * static_cast<float> (s));
    }

    // Banda luminosa vertical en la posición del dedo/púa
    const float cx = mmToX (ep.pluckPosMm);
    g.setColour (theme::col::amber.withAlpha (0.20f));
    g.fillRect (cx - 14.0f, area.getY() + 1.0f, 28.0f, area.getHeight() - 2.0f);

    g.setColour (theme::col::amberGlow);
    g.drawLine (cx, area.getY() + 1.0f, cx, area.getBottom() - 1.0f, 5.0f);
    g.setColour (theme::col::amberBright);
    g.drawLine (cx, area.getY() + 1.0f, cx, area.getBottom() - 1.0f, 2.0f);

    // Punto luminoso central
    const float cy = area.getCentreY();
    g.setColour (theme::col::amberGlow);
    g.fillEllipse (cx - 7.5f, cy - 7.5f, 15.0f, 15.0f);
    g.setColour (theme::col::amberBright);
    g.fillEllipse (cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);

    // Marcadores de zona (Bridge A .. Neck/Fret G) + mm
    static const char* zones[7] = { "A", "B", "C", "D", "E", "F", "G" };
    g.setFont (theme::makeFont (8.5f, false));
    for (int i = 0; i < 7; ++i)
    {
        const float zx = area.getX() + 8.0f + (static_cast<float> (i) / 6.0f) * (area.getWidth() - 16.0f);
        g.setColour (std::abs (zx - cx) < 16.0f ? theme::col::amberBright : theme::col::textDim);
        g.drawText (zones[i], juce::Rectangle<float> (zx - 8.0f, area.getBottom() + 1.0f, 16.0f, 12.0f),
                    juce::Justification::centred, false);
    }

    g.setFont (theme::makeFont (9.0f, true));
    g.setColour (theme::col::amberBright);
    g.drawText (juce::String (juce::roundToInt (ep.pluckPosMm)) + " mm",
                area.reduced (6.0f, 2.0f).removeFromTop (12.0f),
                juce::Justification::centredRight, false);
}

void FingerPosTrack::updateFromX (float x)
{
    if (auto* p = processor.getAPVTS().getParameter (param::pluckPos))
        p->setValueNotifyingHost (p->convertTo0to1 (xToMm (x)));
    repaint();
}

void FingerPosTrack::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    if (auto* p = processor.getAPVTS().getParameter (param::pluckPos))
        p->beginChangeGesture();
    updateFromX (e.position.x);
}

void FingerPosTrack::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)
        updateFromX (e.position.x);
}

void FingerPosTrack::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        if (auto* p = processor.getAPVTS().getParameter (param::pluckPos))
            p->endChangeGesture();
        dragging = false;
        repaint();
    }
}

// ============================================================================
// FretboardVisualizer (Panel inferior derecho B-E-A-D-G estilo mockup)
// ============================================================================

FretboardVisualizer::FretboardVisualizer (DonKeyBassAudioProcessor& proc)
    : processor (proc)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void FretboardVisualizer::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();

    // Fondo oscuro con matiz de madera cálida (igual que el panel inferior del diseño base)
    juce::ColourGradient bg (juce::Colour (0xff231b16), r.getX(), r.getY(),
                             juce::Colour (0xff151210), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (theme::col::panelBorder);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    const float labelW = 24.0f;
    const float fretAreaX = r.getX() + labelW;
    const float fretAreaW = r.getWidth() - labelW - 10.0f;
    const float topY = r.getY() + 14.0f;
    const float botY = r.getBottom() - 20.0f;

    // Barras verticales de trastes (0..12)
    constexpr int kVisFrets = 12;
    for (int f = 0; f <= kVisFrets; ++f)
    {
        const float fx = fretAreaX + (static_cast<float> (f) / static_cast<float> (kVisFrets)) * fretAreaW;
        g.setColour (f == 0 ? theme::col::amberDim : juce::Colour (0xff3c3028));
        g.drawLine (fx, topY - 4.0f, fx, botY + 4.0f, f == 0 ? 2.0f : 1.0f);
    }

    const auto& vis = processor.getVisualState();

    // 5 cuerdas horizontales (G2 arriba .. B0 abajo en vista de tablatura, como en el mockup)
    for (int row = 0; row < kNumStrings; ++row)
    {
        const int s = (kNumStrings - 1) - row; // row 0 = G, row 4 = B
        const float y = topY + (static_cast<float> (row) / 4.0f) * (botY - topY);
        const float env  = vis.stringEnv[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        const int   fret = vis.stringFret[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        const int   midi = vis.stringMidi[static_cast<size_t> (s)].load (std::memory_order_relaxed);

        // Etiqueta de cuerda a la izquierda
        g.setFont (theme::makeFont (10.0f, true));
        g.setColour (env > 0.03f ? theme::col::amberBright : theme::col::textDim);
        g.drawText (kStringNames[static_cast<size_t> (s)],
                    juce::Rectangle<float> (r.getX() + 4.0f, y - 7.0f, 16.0f, 14.0f),
                    juce::Justification::centred, false);

        // Línea de cuerda
        g.setColour (env > 0.03f ? theme::col::amber.withAlpha (0.8f) : juce::Colour (0xff6b5949));
        g.drawLine (fretAreaX, y, fretAreaX + fretAreaW, y, 1.1f + 0.35f * static_cast<float> (row));

        // Indicador circular brillante ámbar de la cuerda al aire (reposo) o nota activa
        const int displayFret = (env > 0.02f && fret >= 0) ? std::min (fret, kVisFrets) : (s * 2);
        const float dotX = (env > 0.02f && fret >= 0)
            ? (fret == 0 ? fretAreaX + 8.0f
                         : fretAreaX + ((static_cast<float> (displayFret) - 0.5f) / static_cast<float> (kVisFrets)) * fretAreaW)
            : (fretAreaX + (0.06f + 0.21f * static_cast<float> (s)) * fretAreaW);

        if (env > 0.02f && midi >= 0)
        {
            const float rad = 9.0f;
            g.setColour (theme::col::amberGlow);
            g.fillEllipse (dotX - rad * 1.6f, y - rad * 1.6f, rad * 3.2f, rad * 3.2f);
            g.setColour (theme::col::amber);
            g.fillEllipse (dotX - rad, y - rad, rad * 2.0f, rad * 2.0f);
            g.setColour (theme::col::windowBg);
            g.setFont (theme::makeFont (8.5f, true));
            g.drawText (midiNoteToName (midi),
                        juce::Rectangle<float> (dotX - 12.0f, y - 7.0f, 24.0f, 14.0f),
                        juce::Justification::centred, false);
        }
        else
        {
            // Marcador sutil en reposo (igual al diseño base B - E - A - D - G)
            const float rad = 6.5f;
            g.setColour (theme::col::amberDim.withAlpha (0.45f));
            g.fillEllipse (dotX - rad, y - rad, rad * 2.0f, rad * 2.0f);
            g.setColour (theme::col::amber.withAlpha (0.65f));
            g.drawEllipse (dotX - rad, y - rad, rad * 2.0f, rad * 2.0f, 1.0f);
            g.setFont (theme::makeFont (8.0f, true));
            g.setColour (theme::col::amberBright.withAlpha (0.75f));
            g.drawText (kStringNames[static_cast<size_t> (s)],
                        juce::Rectangle<float> (dotX - 8.0f, y - 6.0f, 16.0f, 12.0f),
                        juce::Justification::centred, false);
        }
    }

    // Nombres de las 5 cuerdas en la base (B E A D G)
    g.setFont (theme::makeFont (9.5f, true));
    g.setColour (theme::col::textDim);
    for (int s = 0; s < kNumStrings; ++s)
    {
        const float x = fretAreaX + (0.06f + 0.21f * static_cast<float> (s)) * fretAreaW;
        g.drawText (kStringNames[static_cast<size_t> (s)],
                    juce::Rectangle<float> (x - 10.0f, botY + 4.0f, 20.0f, 13.0f),
                    juce::Justification::centred, false);
    }
}

void FretboardVisualizer::mouseDown (const juce::MouseEvent& e)
{
    const auto r = getLocalBounds().toFloat();
    const float labelW = 24.0f;
    const float fretAreaX = r.getX() + labelW;
    const float fretAreaW = r.getWidth() - labelW - 10.0f;
    const float topY = r.getY() + 14.0f;
    const float botY = r.getBottom() - 20.0f;

    const float rowNorm = std::clamp ((e.position.y - topY) / std::max (1.0f, botY - topY), 0.0f, 1.0f);
    const int row = std::clamp (static_cast<int> (std::round (rowNorm * 4.0f)), 0, 4);
    const int s   = (kNumStrings - 1) - row;

    const float fretNorm = std::clamp ((e.position.x - fretAreaX) / std::max (1.0f, fretAreaW), 0.0f, 1.0f);
    const int fret = std::clamp (static_cast<int> (std::floor (fretNorm * 12.99f)), 0, 12);

    auditionMidi = kOpenStringMidi[static_cast<size_t> (s)] + fret;
    processor.triggerUiStringPluck (s, fret, 0.88f);
    repaint();
}

void FretboardVisualizer::mouseUp (const juce::MouseEvent&)
{
    if (auditionMidi >= 0)
    {
        processor.releaseUiStringPluck (auditionMidi);
        auditionMidi = -1;
    }
}

} // namespace dkb
