#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"

namespace dkb
{

/** Panel superior de madera con bajo eléctrico Fender de 5 cuerdas interactivo.
    Permite arrastrar directamente:
    - La posición de la pastilla Neck (PU1)
    - La posición de la pastilla Bridge (PU2)
    - La posición del dedo / púa (Pluck Pos)
    También anima la vibración de las 5 cuerdas y el traste activo, y permite
    hacer clic en cualquier cuerda/traste para audicionar notas directamente. */
class BassHeroCanvas : public juce::Component
{
public:
    explicit BassHeroCanvas (DonKeyBassAudioProcessor& proc);

    void resized() override;
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

    void advanceAnimation() noexcept { animPhase += 0.55f; }

private:
    enum class DragTarget { None, Pu1, Pu2, Pluck };

    struct LayoutMetrics
    {
        juce::Rectangle<float> bassRect;
        float bridgeX   = 110.0f;
        float nutX      = 790.0f;
        float neckJoinX = 375.0f;
        std::array<float, kNumStrings> saddleY {};
        std::array<float, kNumStrings> nutY {};
        std::array<float, kNumStrings> postX {};
        std::array<float, kNumStrings> postY {};
        std::array<float, kMaxFrets + 1> fretXs {};

        float mmToX (float mm, float scaleMm) const noexcept;
        float xToMm (float x, float scaleMm) const noexcept;
        float stringY (int s, float x) const noexcept;
        float fretX (int fret) const noexcept;
        int   xToNearestFret (float x) const noexcept;
    };

    void rebuildScaledAssets();
    LayoutMetrics computeMetrics() const noexcept;
    DragTarget hitTestHandle (juce::Point<float> pt, const LayoutMetrics& m, const EngineParams& ep) const noexcept;
    void setParamWithGesture (const char* id, float plainVal, bool isBegin, bool isEnd);

    void drawWoodBackdrop (juce::Graphics& g, juce::Rectangle<float> r) const;
    void drawBassPhoto (juce::Graphics& g, const LayoutMetrics& m) const;
    void drawHeadstockDecalAndFretLights (juce::Graphics& g, const LayoutMetrics& m) const;
    void drawPickup (juce::Graphics& g, const LayoutMetrics& m, float posMm, PickupType type,
                     float vol, float scaleMm, bool activeGlow, const juce::String& tag) const;
    void drawStrings (juce::Graphics& g, const LayoutMetrics& m, const EngineParams& ep) const;
    void drawPluckCursor (juce::Graphics& g, const LayoutMetrics& m, float posMm,
                          PlayStyle style, float scaleMm, bool activeGlow) const;

    DonKeyBassAudioProcessor& processor;
    juce::Image bassSrcImg;
    juce::Image woodSrcImg;
    juce::Image cachedBassImg;
    juce::Image cachedShadowImg;
    juce::Rectangle<int> cachedBassBounds;

    DragTarget dragTarget  = DragTarget::None;
    DragTarget hoverTarget = DragTarget::None;
    int        auditionMidi = -1;
    float      animPhase    = 0.0f;
};

/** Control interactivo PICKUP POS (Bridge <-> Neck) con dos marcadores arrastrables (PU1 y PU2). */
class PickupPosTrack : public juce::Component
{
public:
    explicit PickupPosTrack (DonKeyBassAudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    float mmToX (float mm) const noexcept;
    float xToMm (float x) const noexcept;
    void  applyDrag (float x);

    DonKeyBassAudioProcessor& processor;
    int activePickup = 0; // 1 = PU1 (Neck), 2 = PU2 (Bridge)
};

/** Control interactivo FINGER / PICK POS sobre las 5 cuerdas (estilo diseño base A..G). */
class FingerPosTrack : public juce::Component
{
public:
    explicit FingerPosTrack (DonKeyBassAudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    float mmToX (float mm) const noexcept;
    float xToMm (float x) const noexcept;
    void  updateFromX (float x);

    DonKeyBassAudioProcessor& processor;
    bool dragging = false;
};

/** Visualizador interactivo inferior de 5 cuerdas (B - E - A - D - G) con LEDs ámbar
    activos y audición directa al hacer clic. */
class FretboardVisualizer : public juce::Component
{
public:
    explicit FretboardVisualizer (DonKeyBassAudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    DonKeyBassAudioProcessor& processor;
    int auditionMidi = -1;
};

} // namespace dkb
