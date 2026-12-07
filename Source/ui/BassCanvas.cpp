#include "BassCanvas.h"
#include "Theme.h"
#include "DonKeyBassData.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

namespace
{
    constexpr int kShadowPadPx = 22;

    juce::String midiNoteToName (int midi)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int octave = (midi / 12) - 1;
        return juce::String (names[midi % 12]) + juce::String (octave);
    }

    void drawScrew (juce::Graphics& g, float cx, float cy, float r)
    {
        // Avellanado oscuro en la madera
        g.setColour (juce::Colours::black.withAlpha (0.68f));
        g.fillEllipse (cx - r * 1.18f, cy - r * 1.18f, r * 2.36f, r * 2.36f);

        // Sombra desplazada de la cabeza del tornillo
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r + 0.7f, cy - r + 0.9f, r * 2.0f, r * 2.0f);

        // Cabeza metálica cepillada
        juce::ColourGradient grad (juce::Colour (0xff8a8e96), cx - r * 0.45f, cy - r * 0.55f,
                                   juce::Colour (0xff232529), cx + r * 0.65f, cy + r * 0.65f, true);
        grad.addColour (0.45, juce::Colour (0xff52555c));
        g.setGradientFill (grad);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawEllipse (cx - r + 0.4f, cy - r + 0.4f, (r - 0.4f) * 2.0f, (r - 0.4f) * 2.0f, 0.7f);

        // Ranura Phillips realista
        g.setColour (juce::Colour (0xff121316));
        g.drawLine (cx - r * 0.52f, cy - r * 0.30f, cx + r * 0.52f, cy + r * 0.30f, 1.3f);
        g.drawLine (cx - r * 0.28f, cy + r * 0.48f, cx + r * 0.28f, cy - r * 0.48f, 1.1f);
    }

    void drawMiniPickupScrew (juce::Graphics& g, float cx, float cy, float r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.fillEllipse (cx - r * 1.2f, cy - r * 1.2f, r * 2.4f, r * 2.4f);

        juce::ColourGradient sg (juce::Colour (0xffd5d8de), cx - r * 0.4f, cy - r * 0.4f,
                                 juce::Colour (0xff494c54), cx + r * 0.6f, cy + r * 0.6f, true);
        g.setGradientFill (sg);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        g.setColour (juce::Colour (0xff1b1c20));
        g.drawLine (cx - r * 0.55f, cy, cx + r * 0.55f, cy, 0.9f);
        g.drawLine (cx, cy - r * 0.55f, cx, cy + r * 0.55f, 0.9f);
    }
} // namespace

// ============================================================================
// BassHeroCanvas
// ============================================================================

BassHeroCanvas::BassHeroCanvas (DonKeyBassAudioProcessor& proc)
    : processor (proc)
{
    setRepaintsOnMouseActivity (true);

    bassSrcImg = juce::ImageCache::getFromMemory (DonKeyBassData::bass_hero_png,
                                                  DonKeyBassData::bass_hero_pngSize);
    woodSrcImg = juce::ImageCache::getFromMemory (DonKeyBassData::wood_backdrop_jpg,
                                                  DonKeyBassData::wood_backdrop_jpgSize);
}

void BassHeroCanvas::resized()
{
    rebuildScaledAssets();
}

void BassHeroCanvas::rebuildScaledAssets()
{
    if (bassSrcImg.isNull() || getWidth() <= 0 || getHeight() <= 0)
        return;

    const auto m = computeMetrics();
    const auto targetRect = m.bassRect.toNearestInt();
    if (targetRect.getWidth() <= 4 || targetRect.getHeight() <= 4)
        return;

    if (targetRect == cachedBassBounds && cachedBassImg.isValid() && cachedShadowImg.isValid())
        return;

    cachedBassBounds = targetRect;

    // Pre-escalar el bajo a 2x para máxima nitidez Retina / HiDPI
    const int hiW = targetRect.getWidth() * 2;
    const int hiH = targetRect.getHeight() * 2;
    cachedBassImg = juce::Image (juce::Image::ARGB, hiW, hiH, true);
    {
        juce::Graphics bg (cachedBassImg);
        bg.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        bg.drawImage (bassSrcImg, 0, 0, hiW, hiH,
                      0, 0, bassSrcImg.getWidth(), bassSrcImg.getHeight());
    }

    // Generar sombra suave de estudio cacheada alrededor del contorno real del bajo
    const int shW = targetRect.getWidth() + kShadowPadPx * 2;
    const int shH = targetRect.getHeight() + kShadowPadPx * 2;
    juce::Image tmp1x (juce::Image::ARGB, targetRect.getWidth(), targetRect.getHeight(), true);
    {
        juce::Graphics tg (tmp1x);
        tg.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
        tg.drawImage (bassSrcImg, 0, 0, targetRect.getWidth(), targetRect.getHeight(),
                      0, 0, bassSrcImg.getWidth(), bassSrcImg.getHeight());
    }

    cachedShadowImg = juce::Image (juce::Image::ARGB, shW, shH, true);
    {
        juce::Graphics sg (cachedShadowImg);
        juce::DropShadow ds (juce::Colours::black.withAlpha (0.72f), 15, { 4, 8 });
        ds.drawForImage (sg, tmp1x);
    }
}

BassHeroCanvas::LayoutMetrics BassHeroCanvas::computeMetrics() const noexcept
{
    const auto inner = getLocalBounds().toFloat().reduced (6.0f);
    const auto avail = inner.reduced (16.0f, 5.0f);

    const float srcAspect = (bassSrcImg.isValid() && bassSrcImg.getHeight() > 0)
        ? static_cast<float> (bassSrcImg.getWidth()) / static_cast<float> (bassSrcImg.getHeight())
        : (1362.0f / 429.0f);

    float drawH = avail.getHeight();
    float drawW = drawH * srcAspect;
    if (drawW > avail.getWidth())
    {
        drawW = avail.getWidth();
        drawH = drawW / srcAspect;
    }

    const juce::Rectangle<float> bassRect (avail.getCentreX() - drawW * 0.5f,
                                           avail.getCentreY() - drawH * 0.5f,
                                           drawW, drawH);

    LayoutMetrics m;
    m.bassRect  = bassRect;
    // Coordenadas UV calibradas píxel a píxel sobre Resources/Images/bass_hero.png (1362x429)
    m.bridgeX   = bassRect.getX() + 0.07416f * bassRect.getWidth();
    m.nutX      = bassRect.getX() + 0.79772f * bassRect.getWidth();
    m.neckJoinX = bassRect.getX() + 0.29369f * bassRect.getWidth();

    static constexpr std::array<float, kNumStrings> kSaddleUvs { 0.40559f, 0.44872f, 0.49184f, 0.53497f, 0.57809f };
    static constexpr std::array<float, kNumStrings> kNutUvs    { 0.43590f, 0.46037f, 0.48485f, 0.50932f, 0.53380f };
    static constexpr std::array<float, kNumStrings> kPostX     { 0.83480f, 0.87225f, 0.91189f, 0.94861f, 0.85683f };
    static constexpr std::array<float, kNumStrings> kPostY     { 0.41492f, 0.43823f, 0.45921f, 0.47786f, 0.55478f };

    for (int s = 0; s < kNumStrings; ++s)
    {
        const auto idx = static_cast<size_t> (s);
        m.saddleY[idx] = bassRect.getY() + kSaddleUvs[idx] * bassRect.getHeight();
        m.nutY[idx]    = bassRect.getY() + kNutUvs[idx]    * bassRect.getHeight();
        m.postX[idx]   = bassRect.getX() + kPostX[idx]     * bassRect.getWidth();
        m.postY[idx]   = bassRect.getY() + kPostY[idx]     * bassRect.getHeight();
    }

    static constexpr std::array<float, kMaxFrets + 1> kFretUvs {
        0.79772f, 0.75698f, 0.71953f, 0.68502f, 0.65125f, 0.62041f,
        0.59104f, 0.56314f, 0.53671f, 0.51175f, 0.48825f, 0.46623f,
        0.44493f, 0.42584f, 0.40675f, 0.38987f, 0.37225f, 0.35683f,
        0.34214f, 0.32819f, 0.31498f, 0.30250f, 0.29369f, 0.28150f, 0.27000f
    };

    for (int f = 0; f <= kMaxFrets; ++f)
        m.fretXs[static_cast<size_t> (f)] = bassRect.getX() + kFretUvs[static_cast<size_t> (f)] * bassRect.getWidth();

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

float BassHeroCanvas::LayoutMetrics::stringY (int s, float x) const noexcept
{
    const auto idx = static_cast<size_t> (std::clamp (s, 0, kNumStrings - 1));
    if (x <= bridgeX)
        return saddleY[idx];
    if (x <= nutX)
    {
        const float t = (x - bridgeX) / std::max (1.0f, nutX - bridgeX);
        return saddleY[idx] + t * (nutY[idx] - saddleY[idx]);
    }
    const float t = std::clamp ((x - nutX) / std::max (1.0f, postX[idx] - nutX), 0.0f, 1.0f);
    return nutY[idx] + t * (postY[idx] - nutY[idx]);
}

float BassHeroCanvas::LayoutMetrics::fretX (int fret) const noexcept
{
    return fretXs[static_cast<size_t> (std::clamp (fret, 0, kMaxFrets))];
}

int BassHeroCanvas::LayoutMetrics::xToNearestFret (float x) const noexcept
{
    if (x >= nutX - 4.0f || x < fretXs[kMaxFrets])
        return 0;

    for (int f = 1; f <= kMaxFrets; ++f)
    {
        if (x >= fretXs[static_cast<size_t> (f)])
            return f;
    }
    return kMaxFrets;
}

void BassHeroCanvas::drawWoodBackdrop (juce::Graphics& g, juce::Rectangle<float> r) const
{
    // Marco exterior oscuro de madera de estudio
    g.setColour (theme::col::woodFrame);
    g.fillRoundedRectangle (r, 4.0f);

    const auto inner = r.reduced (5.0f);

    g.saveState();
    g.reduceClipRegion (inner.toNearestInt());

    if (woodSrcImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (woodSrcImg, inner, juce::RectanglePlacement::fillDestination);
    }
    else
    {
        juce::ColourGradient woodGrad (theme::col::woodLight, inner.getX(), inner.getY(),
                                       theme::col::woodDark,  inner.getX(), inner.getBottom(), false);
        g.setGradientFill (woodGrad);
        g.fillRect (inner);
    }

    // Viñeta cálida sutil para fundir el tablero con el chasis oscuro del plugin
    juce::ColourGradient vig (juce::Colours::transparentBlack, inner.getCentreX(), inner.getCentreY(),
                              juce::Colours::black.withAlpha (0.45f), inner.getX(), inner.getY(), true);
    g.setGradientFill (vig);
    g.fillRect (inner);
    g.restoreState();

    // Borde biselado interior
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.drawRoundedRectangle (inner, 2.0f, 1.5f);

    // 4 tornillos metálicos realistas en las esquinas
    const float inset = 13.0f;
    drawScrew (g, inner.getX() + inset,     inner.getY() + inset,      4.8f);
    drawScrew (g, inner.getRight() - inset, inner.getY() + inset,      4.8f);
    drawScrew (g, inner.getX() + inset,     inner.getBottom() - inset, 4.8f);
    drawScrew (g, inner.getRight() - inset, inner.getBottom() - inset, 4.8f);
}

void BassHeroCanvas::drawBassPhoto (juce::Graphics& g, const LayoutMetrics& m) const
{
    if (cachedShadowImg.isValid())
    {
        g.drawImageAt (cachedShadowImg,
                       cachedBassBounds.getX() - kShadowPadPx,
                       cachedBassBounds.getY() - kShadowPadPx);
    }

    if (cachedBassImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (cachedBassImg, m.bassRect, juce::RectanglePlacement::stretchToFit);
    }
    else if (bassSrcImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (bassSrcImg, m.bassRect, juce::RectanglePlacement::stretchToFit);
    }
}

void BassHeroCanvas::drawHeadstockDecalAndFretLights (juce::Graphics& g, const LayoutMetrics& m) const
{
    // Decal sutil estilo serigrafía vintage sobre la pala de arce
    const float logoX = m.bassRect.getX() + 0.875f * m.bassRect.getWidth();
    const float logoY = m.bassRect.getY() + 0.512f * m.bassRect.getHeight();
    const float logoW = 0.088f * m.bassRect.getWidth();
    const float fontH = std::max (8.5f, 0.044f * m.bassRect.getHeight());

    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-0.05f, logoX, logoY));
    g.setFont (theme::makeFont (fontH, true));
    g.setColour (juce::Colour (0xff2b1a0b).withAlpha (0.78f));
    g.drawText ("Don-Key V",
                juce::Rectangle<float> (logoX, logoY, logoW, fontH + 4.0f),
                juce::Justification::centredLeft, false);
    g.restoreState();

    // Puntos ámbar luminosos de trastes activos en tiempo real
    const auto& vis = processor.getVisualState();
    for (int s = 0; s < kNumStrings; ++s)
    {
        const float env  = vis.stringEnv[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        const int   fret = vis.stringFret[static_cast<size_t> (s)].load (std::memory_order_relaxed);
        if (env > 0.02f && fret >= 0)
        {
            const float fx = (fret == 0)
                ? (m.nutX - 3.5f)
                : 0.5f * (m.fretX (fret) + m.fretX (fret - 1));
            const float sy = m.stringY (s, fx);
            const float rad = 4.6f + 2.0f * std::min (1.0f, env);
            g.setColour (theme::col::amberGlow.withAlpha (std::min (0.92f, env * 1.4f)));
            g.fillEllipse (fx - rad * 1.75f, sy - rad * 1.75f, rad * 3.5f, rad * 3.5f);
            g.setColour (theme::col::amberBright);
            g.fillEllipse (fx - rad * 0.62f, sy - rad * 0.62f, rad * 1.24f, rad * 1.24f);
        }
    }
}

void BassHeroCanvas::drawPickup (juce::Graphics& g, const LayoutMetrics& m, float posMm, PickupType type,
                                 float vol, float scaleMm, bool activeGlow, const juce::String& tag) const
{
    const float cx = m.mmToX (posMm, scaleMm);
    const float topY = m.stringY (0, cx) - 7.5f;
    const float botY = m.stringY (kNumStrings - 1, cx) + 7.5f;
    const float puH  = botY - topY;
    const float alphaDim = (vol < 0.02f) ? 0.55f : 1.0f;

    auto drawPolePiece = [&] (float px, float py, float r)
    {
        // Anillo oscuro empotrado alrededor del polo magnético
        g.setColour (juce::Colours::black.withAlpha (0.85f * alphaDim));
        g.fillEllipse (px - r - 0.8f, py - r - 0.8f, (r + 0.8f) * 2.0f, (r + 0.8f) * 2.0f);

        // Polo Alnico V metálico cepillado
        juce::ColourGradient poleGrad (juce::Colour (0xfff2f4f8).withAlpha (alphaDim), px - r * 0.45f, py - r * 0.50f,
                                       juce::Colour (0xff5d616a).withAlpha (alphaDim), px + r * 0.65f, py + r * 0.65f, true);
        poleGrad.addColour (0.55, juce::Colour (0xffaeb4be).withAlpha (alphaDim));
        g.setGradientFill (poleGrad);
        g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);

        // Destello especular superior izquierdo
        g.setColour (juce::Colours::white.withAlpha (0.65f * alphaDim));
        g.fillEllipse (px - r * 0.48f, py - r * 0.52f, r * 0.55f, r * 0.45f);
    };

    auto drawBobbinShell = [&] (juce::Rectangle<float> r, float cornerR, bool drawEars)
    {
        // Sombra suave sobre el golpeador/cuerpo
        g.setColour (juce::Colours::black.withAlpha (0.62f * alphaDim));
        g.fillRoundedRectangle (r.translated (2.2f, 3.5f), cornerR + 0.5f);

        if (activeGlow)
        {
            g.setColour (theme::col::amberGlow);
            g.fillRoundedRectangle (r.expanded (3.0f), cornerR + 2.0f);
        }

        // Orejas laterales con tornillos de montaje (estilo Jazz/Precision real)
        if (drawEars)
        {
            const float earW = r.getWidth() * 0.72f;
            const float earH = 5.5f;
            const juce::Rectangle<float> topEar (r.getCentreX() - earW * 0.5f, r.getY() - earH + 2.0f, earW, earH);
            const juce::Rectangle<float> botEar (r.getCentreX() - earW * 0.5f, r.getBottom() - 2.0f, earW, earH);

            g.setColour (juce::Colours::black.withAlpha (0.55f * alphaDim));
            g.fillRoundedRectangle (topEar.translated (1.5f, 2.5f), 2.5f);
            g.fillRoundedRectangle (botEar.translated (1.5f, 2.5f), 2.5f);

            g.setColour (juce::Colour (0xff17171b).withAlpha (alphaDim));
            g.fillRoundedRectangle (topEar, 2.5f);
            g.fillRoundedRectangle (botEar, 2.5f);

            drawMiniPickupScrew (g, topEar.getCentreX(), topEar.getY() + 2.2f, 1.8f);
            drawMiniPickupScrew (g, botEar.getCentreX(), botEar.getBottom() - 2.2f, 1.8f);
        }

        // Carcasa de plástico ebonita mate con bisel 3D realista
        juce::ColourGradient shellGrad (juce::Colour (0xff26272c).withAlpha (alphaDim), r.getX(), r.getY(),
                                        juce::Colour (0xff0e0e11).withAlpha (alphaDim), r.getRight(), r.getBottom(), false);
        shellGrad.addColour (0.28, juce::Colour (0xff19191d).withAlpha (alphaDim));
        g.setGradientFill (shellGrad);
        g.fillRoundedRectangle (r, cornerR);

        // Borde superior iluminado + borde inferior sombreado
        g.setColour ((activeGlow ? theme::col::amberBright : juce::Colour (0xff4e5058)).withAlpha (0.78f * alphaDim));
        g.drawRoundedRectangle (r, cornerR, activeGlow ? 1.4f : 0.9f);
    };

    if (type == PickupType::PSplitCoil)
    {
        // Auténtica Fender Precision Split-Coil escalonada
        const float halfW = 7.6f;
        const float splitY = 0.5f * (m.stringY (2, cx) + m.stringY (3, cx));
        const juce::Rectangle<float> upperCoil (cx + 0.8f, topY, halfW * 1.55f, splitY - topY + 2.5f);
        const juce::Rectangle<float> lowerCoil (cx - halfW * 1.55f - 0.8f, splitY - 2.5f, halfW * 1.55f, botY - splitY + 2.5f);

        drawBobbinShell (upperCoil, 2.8f, true);
        drawBobbinShell (lowerCoil, 2.8f, true);

        for (int s = 0; s < 3; ++s)
        {
            const float px = upperCoil.getCentreX();
            const float sy = m.stringY (s, px);
            drawPolePiece (px, sy - 2.1f, 1.40f);
            drawPolePiece (px, sy + 2.1f, 1.40f);
        }
        for (int s = 3; s < kNumStrings; ++s)
        {
            const float px = lowerCoil.getCentreX();
            const float sy = m.stringY (s, px);
            drawPolePiece (px, sy - 2.1f, 1.40f);
            drawPolePiece (px, sy + 2.1f, 1.40f);
        }
    }
    else if (type == PickupType::Humbucker)
    {
        const juce::Rectangle<float> body (cx - 12.0f, topY - 1.0f, 24.0f, puH + 2.0f);
        drawBobbinShell (body, 3.2f, false);

        // Orejas laterales triangulares estilo MM Humbucker (3 tornillos)
        drawMiniPickupScrew (g, body.getX() + 3.2f, body.getY() + 3.5f, 1.6f);
        drawMiniPickupScrew (g, body.getRight() - 3.2f, body.getY() + 3.5f, 1.6f);
        drawMiniPickupScrew (g, body.getCentreX(), body.getBottom() - 3.2f, 1.6f);

        for (int s = 0; s < kNumStrings; ++s)
        {
            const float sy = m.stringY (s, cx);
            drawPolePiece (cx - 5.0f, sy, 2.05f);
            drawPolePiece (cx + 5.0f, sy, 2.05f);
        }
    }
    else
    {
        // Fender Jazz Bass Single-Coil
        const juce::Rectangle<float> body (cx - 6.8f, topY, 13.6f, puH);
        drawBobbinShell (body, 2.6f, true);

        for (int s = 0; s < kNumStrings; ++s)
        {
            const float sy = m.stringY (s, cx);
            drawPolePiece (cx, sy - 1.9f, 1.35f);
            drawPolePiece (cx, sy + 1.9f, 1.35f);
        }
    }

    // Pill flotante limpia solo al pasar el ratón o arrastrar la pastilla
    if (activeGlow)
    {
        const float pillY = (tag == "NECK") ? (topY - 22.0f) : (botY + 7.0f);
        const juce::Rectangle<float> pill (cx - 44.0f, pillY, 88.0f, 15.0f);
        g.setColour (theme::col::panelInset.withAlpha (0.94f));
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (theme::col::amber);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);
        g.setFont (theme::makeFont (9.0f, true));
        g.setColour (theme::col::amberBright);
        g.drawText (tag + " " + juce::String (juce::roundToInt (posMm)) + "mm",
                    pill, juce::Justification::centred, false);
    }
}

void BassHeroCanvas::drawStrings (juce::Graphics& g, const LayoutMetrics& m, const EngineParams& ep) const
{
    const auto& vis = processor.getVisualState();
    const float bridgeTailX = m.bassRect.getX() + 0.0425f * m.bassRect.getWidth();
    const float ageWarmth = ep.stringAge * 0.18f;

    for (int s = 0; s < kNumStrings; ++s)
    {
        const auto idx = static_cast<size_t> (s);
        const float thick = 2.45f - 0.30f * static_cast<float> (s); // B0 (.130) -> G2 (.045)
        const float env   = vis.stringEnv[idx].load (std::memory_order_relaxed);
        const int   fret  = vis.stringFret[idx].load (std::memory_order_relaxed);

        const float yTail   = m.saddleY[idx];
        const float yBridge = m.saddleY[idx];
        const float yNut    = m.nutY[idx];
        const float yPost   = m.postY[idx];
        const float xPost   = m.postX[idx];

        // 1. Sombra suave proyectada sobre diapasón y pastillas
        g.setColour (juce::Colours::black.withAlpha (0.48f));
        g.drawLine (bridgeTailX, yTail + 1.8f, m.nutX, yNut + 1.8f, thick + 0.3f);
        g.drawLine (m.nutX, yNut + 1.5f, xPost, yPost + 1.5f, thick * 0.85f);

        // 2. Desenfoque realista de vibración entre el puente y el traste activo
        if (env > 0.015f)
        {
            const float stopX = (fret > 0) ? m.fretX (fret) : m.nutX;
            const float vibAmp = std::min (3.6f, env * (4.2f - 0.45f * static_cast<float> (s)));
            const float dy = std::sin (animPhase + static_cast<float> (s) * 1.4f) * vibAmp;
            const float midX = 0.5f * (m.bridgeX + stopX);
            const float midY = m.stringY (s, midX);

            juce::Path vib;
            vib.startNewSubPath (m.bridgeX, yBridge);
            vib.quadraticTo (midX, midY + dy, stopX, m.stringY (s, stopX));
            g.setColour (theme::col::amberBright.withAlpha (std::min (0.55f, env * 0.72f)));
            g.strokePath (vib, juce::PathStrokeType (thick + 1.1f));

            juce::Path vibGhost;
            vibGhost.startNewSubPath (m.bridgeX, yBridge);
            vibGhost.quadraticTo (midX, midY - dy * 0.85f, stopX, m.stringY (s, stopX));
            g.setColour (juce::Colour (0xffe8ecf0).withAlpha (std::min (0.38f, env * 0.45f)));
            g.strokePath (vibGhost, juce::PathStrokeType (thick * 0.9f));
        }

        // 3. Tramo de puente -> cejuela -> clavija con núcleo metálico y brillo especular nickel-wound
        const juce::Colour coreCol = juce::Colour (0xff6e737a).interpolatedWith (juce::Colour (0xff786b58), ageWarmth);
        const juce::Colour shinCol = juce::Colour (0xffe7ebf0).interpolatedWith (juce::Colour (0xffd6c7b0), ageWarmth);

        g.setColour (coreCol);
        g.drawLine (bridgeTailX, yTail, m.bridgeX, yBridge, thick);
        g.drawLine (m.bridgeX, yBridge, m.nutX, yNut, thick);
        g.drawLine (m.nutX, yNut, xPost, yPost, thick * 0.88f);

        // Brillo especular superior del entorchado metálico
        const float hiOff = -thick * 0.22f;
        g.setColour (shinCol.withAlpha (0.88f));
        g.drawLine (bridgeTailX, yTail + hiOff, m.bridgeX, yBridge + hiOff, std::max (0.65f, thick * 0.44f));
        g.drawLine (m.bridgeX, yBridge + hiOff, m.nutX, yNut + hiOff, std::max (0.65f, thick * 0.44f));
        g.drawLine (m.nutX, yNut + hiOff, xPost, yPost + hiOff, std::max (0.55f, thick * 0.38f));

        // Anillo de enrollado en el poste de afinación
        g.setColour (coreCol.darker (0.25f));
        g.drawEllipse (xPost - 3.6f, yPost - 3.6f, 7.2f, 7.2f, 1.3f);
    }
}

void BassHeroCanvas::drawPluckCursor (juce::Graphics& g, const LayoutMetrics& m, float posMm,
                                      PlayStyle style, float scaleMm, bool activeGlow) const
{
    const float cx   = m.mmToX (posMm, scaleMm);
    const float topY = m.stringY (0, cx) - 12.0f;
    const float botY = m.stringY (kNumStrings - 1, cx) + 12.0f;

    // Halo vertical translúcido sobre las 5 cuerdas
    const float bandW = (style == PlayStyle::Pick) ? 9.0f : 16.0f;
    g.setColour (theme::col::amber.withAlpha (activeGlow ? 0.30f : 0.14f));
    g.fillRoundedRectangle (cx - bandW * 0.5f, topY, bandW, botY - topY, 4.0f);

    // Línea luminosa central
    g.setColour (activeGlow ? theme::col::amberBright : theme::col::amber.withAlpha (0.88f));
    g.drawLine (cx, topY, cx, botY, activeGlow ? 2.2f : 1.5f);

    // Icono superior: Dedo (yemas) o Púa (plectrum)
    const float iconY = topY - 11.0f;
    if (style == PlayStyle::Pick)
    {
        juce::Path pick;
        pick.startNewSubPath (cx - 6.5f, iconY - 4.0f);
        pick.quadraticTo (cx, iconY - 8.0f, cx + 6.5f, iconY - 4.0f);
        pick.quadraticTo (cx + 5.5f, iconY + 4.0f, cx, iconY + 9.5f);
        pick.quadraticTo (cx - 5.5f, iconY + 4.0f, cx - 6.5f, iconY - 4.0f);
        pick.closeSubPath();
        g.setColour (theme::col::amber);
        g.fillPath (pick);
        g.setColour (theme::col::amberBright);
        g.strokePath (pick, juce::PathStrokeType (1.1f));
    }
    else
    {
        g.setColour (theme::col::amber);
        g.fillRoundedRectangle (cx - 6.5f, iconY - 4.0f, 5.5f, 11.0f, 2.8f);
        g.fillRoundedRectangle (cx + 1.0f, iconY - 2.0f, 5.5f, 10.0f, 2.8f);
        g.setColour (theme::col::amberBright);
        g.drawRoundedRectangle (cx - 6.5f, iconY - 4.0f, 5.5f, 11.0f, 2.8f, 1.0f);
        g.drawRoundedRectangle (cx + 1.0f, iconY - 2.0f, 5.5f, 10.0f, 2.8f, 1.0f);
    }

    // Pill flotante con mm al arrastrar o pasar el ratón
    if (activeGlow)
    {
        const juce::String txt = (style == PlayStyle::Pick ? "PICK " : "FINGER ")
                               + juce::String (juce::roundToInt (posMm)) + "mm";
        const juce::Rectangle<float> pill (cx - 42.0f, botY + 3.0f, 84.0f, 15.0f);
        g.setColour (theme::col::panelInset.withAlpha (0.94f));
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

    // 1. Fotografía fotorrealista del Fender Jazz Bass V 3-Tone Sunburst
    drawBassPhoto (g, m);

    // 2. Serigrafía Don-Key V en la pala + LEDs ámbar en trastes activos
    drawHeadstockDecalAndFretLights (g, m);

    // 3. Pastillas fotorrealistas móviles (debajo de las cuerdas)
    drawPickup (g, m, ep.pu1PosMm, ep.pu1Type, ep.pu1Vol, scaleMm,
                dragTarget == DragTarget::Pu1 || hoverTarget == DragTarget::Pu1, "NECK");
    drawPickup (g, m, ep.pu2PosMm, ep.pu2Type, ep.pu2Vol, scaleMm,
                dragTarget == DragTarget::Pu2 || hoverTarget == DragTarget::Pu2, "BRIDGE");

    // 4. 5 Cuerdas entorchadas metálicas del puente a las clavijas
    drawStrings (g, m, ep);

    // 5. Cursor arrastrable de posición del dedo / púa sobre las cuerdas
    drawPluckCursor (g, m, ep.pluckPosMm, ep.playStyle, scaleMm,
                     dragTarget == DragTarget::Pluck || hoverTarget == DragTarget::Pluck);

    // Indicación discreta en esquina inferior derecha del marco de madera
    g.setFont (theme::makeFont (9.5f, false));
    g.setColour (theme::col::textStrong.withAlpha (0.64f));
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

    const float topBound = m.stringY (0, pt.x) - 26.0f;
    const float botBound = m.stringY (kNumStrings - 1, pt.x) + 24.0f;
    if (pt.y < topBound || pt.y > botBound)
        return DragTarget::None;

    if (pt.y <= m.stringY (0, pt.x) - 2.0f && std::abs (pt.x - pluckX) <= 16.0f)
        return DragTarget::Pluck;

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
    else if (e.position.y >= m.stringY (0, e.position.x) - 8.0f
             && e.position.y <= m.stringY (kNumStrings - 1, e.position.x) + 8.0f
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
    else if (e.position.y >= m.stringY (0, e.position.x) - 12.0f
             && e.position.y <= m.stringY (kNumStrings - 1, e.position.x) + 12.0f
             && e.position.x >= m.bridgeX && e.position.x <= m.nutX)
    {
        int closestS = 0;
        float bestDy = 1.0e9f;
        for (int s = 0; s < kNumStrings; ++s)
        {
            const float dy = std::abs (e.position.y - m.stringY (s, e.position.x));
            if (dy < bestDy) { bestDy = dy; closestS = s; }
        }

        const int fret = m.xToNearestFret (e.position.x);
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
