#include "Electronics.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

namespace
{
    constexpr float kTwoPi = 6.28318530717958647692f;
    constexpr float kPi    = 3.14159265358979323846f;

    inline float dbToGain (float db) noexcept
    {
        return std::pow (10.0f, db * 0.05f);
    }
} // namespace

void Electronics::Biquad::setLowPass (double sr, float freq, float q) noexcept
{
    freq = std::clamp (freq, 20.0f, static_cast<float> (sr * 0.45));
    q    = std::max (0.25f, q);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float invA0 = 1.0f / (1.0f + alpha);

    b0 = ((1.0f - cw) * 0.5f) * invA0;
    b1 = (1.0f - cw) * invA0;
    b2 = b0;
    a1 = (-2.0f * cw) * invA0;
    a2 = (1.0f - alpha) * invA0;
}

void Electronics::Biquad::setHighPass (double sr, float freq, float q) noexcept
{
    freq = std::clamp (freq, 5.0f, static_cast<float> (sr * 0.45));
    q    = std::max (0.25f, q);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float invA0 = 1.0f / (1.0f + alpha);

    b0 = ((1.0f + cw) * 0.5f) * invA0;
    b1 = -(1.0f + cw) * invA0;
    b2 = b0;
    a1 = (-2.0f * cw) * invA0;
    a2 = (1.0f - alpha) * invA0;
}

void Electronics::Biquad::setBandPass (double sr, float freq, float q) noexcept
{
    freq = std::clamp (freq, 20.0f, static_cast<float> (sr * 0.45));
    q    = std::max (0.25f, q);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float invA0 = 1.0f / (1.0f + alpha);

    b0 = alpha * invA0;
    b1 = 0.0f;
    b2 = -alpha * invA0;
    a1 = (-2.0f * cw) * invA0;
    a2 = (1.0f - alpha) * invA0;
}

void Electronics::Biquad::setPeak (double sr, float freq, float q, float gainDb) noexcept
{
    freq = std::clamp (freq, 20.0f, static_cast<float> (sr * 0.45));
    q    = std::max (0.25f, q);
    const float A  = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float invA0 = 1.0f / (1.0f + alpha / A);

    b0 = (1.0f + alpha * A) * invA0;
    b1 = (-2.0f * cw) * invA0;
    b2 = (1.0f - alpha * A) * invA0;
    a1 = b1;
    a2 = (1.0f - alpha / A) * invA0;
}

void Electronics::Biquad::setLowShelf (double sr, float freq, float gainDb) noexcept
{
    freq = std::clamp (freq, 20.0f, static_cast<float> (sr * 0.45));
    const float A  = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float sAlpha = sw * 0.5f * std::sqrt ((A + 1.0f / A) * (1.0f / 0.85f - 1.0f) + 2.0f);
    const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * sAlpha;

    const float a0 = (A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha;
    const float invA0 = 1.0f / a0;

    b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha)) * invA0;
    b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) * invA0;
    b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha)) * invA0;
    a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) * invA0;
    a2 = ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha) * invA0;
}

void Electronics::Biquad::setHighShelf (double sr, float freq, float gainDb) noexcept
{
    freq = std::clamp (freq, 20.0f, static_cast<float> (sr * 0.45));
    const float A  = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = kTwoPi * freq / static_cast<float> (sr);
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float sAlpha = sw * 0.5f * std::sqrt ((A + 1.0f / A) * (1.0f / 0.85f - 1.0f) + 2.0f);
    const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * sAlpha;

    const float a0 = (A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha;
    const float invA0 = 1.0f / a0;

    b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha)) * invA0;
    b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) * invA0;
    b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha)) * invA0;
    a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) * invA0;
    a2 = ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha) * invA0;
}

void Electronics::prepare (double sr, int /*maxBlockSize*/)
{
    sampleRate = std::max (22050.0, sr);

    dcBlock.setHighPass (sampleRate, 8.0f, 0.707f);

    // Modos de resonancia de madera de aliso Fender (alder)
    bodyMode1.setBandPass (sampleRate, 94.0f, 3.8f);
    bodyMode2.setBandPass (sampleRate, 198.0f, 4.2f);
    bodyMode3.setBandPass (sampleRate, 385.0f, 4.5f);

    compAttackCoeff  = 1.0f - std::exp (-1.0f / (0.012f * static_cast<float> (sampleRate)));
    compReleaseCoeff = 1.0f - std::exp (-1.0f / (0.115f * static_cast<float> (sampleRate)));

    reverb.setSampleRate (sampleRate);
    juce::Reverb::Parameters rp;
    rp.roomSize   = 0.38f;
    rp.damping    = 0.58f;
    rp.wetLevel   = 0.28f;
    rp.dryLevel   = 0.0f;
    rp.width      = 0.85f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    reverbHpfL.setHighPass (sampleRate, 145.0f, 0.707f);
    reverbHpfR.setHighPass (sampleRate, 145.0f, 0.707f);

    coeffsDirty = true;
    reset();
}

void Electronics::reset()
{
    pu1Rlc.reset();
    pu2Rlc.reset();
    dcBlock.reset();
    bodyMode1.reset();
    bodyMode2.reset();
    bodyMode3.reset();
    toneFilter.reset();
    eqBass.reset();
    eqMid.reset();
    eqTreble.reset();
    cabHpf.reset();
    cabLowPunch.reset();
    cabMidVoice.reset();
    cabLpf.reset();
    reverbHpfL.reset();
    reverbHpfR.reset();
    reverb.reset();

    chorusBufL.fill (0.0f);
    chorusBufR.fill (0.0f);
    chorusWriteIdx = 0;
    chorusPhase    = 0.0f;
    chorusLpState  = 0.0f;
    compEnv        = 0.0f;
}

void Electronics::updateCoefficients (const EngineParams& params)
{
    auto setupPickupRlc = [this] (Biquad& f, PickupType t, float posMm)
    {
        // Posición puente (mm bajos) -> mayor claridad y resonancia brillante;
        // posición mástil (mm altos) -> respuesta más cálida y redonda.
        const float bridgeFactor = 1.0f - std::clamp ((posMm - kMinPickupMm) / (kMaxPickupMm - kMinPickupMm), 0.0f, 1.0f);
        const float posScale = 0.78f + 0.44f * bridgeFactor;
        switch (t)
        {
            case PickupType::JSingleCoil: f.setLowPass (sampleRate, 3450.0f * posScale, 1.55f); break;
            case PickupType::PSplitCoil:  f.setLowPass (sampleRate, 2450.0f * posScale, 1.75f); break;
            case PickupType::Humbucker:   f.setLowPass (sampleRate, 2050.0f * posScale, 1.65f); break;
        }
    };

    if (coeffsDirty || params.pu1Type != lastPu1Type || std::abs (params.pu1PosMm - lastPu1Pos) > 1.0f)
    {
        setupPickupRlc (pu1Rlc, params.pu1Type, params.pu1PosMm);
        lastPu1Type = params.pu1Type;
        lastPu1Pos  = params.pu1PosMm;
    }

    if (coeffsDirty || params.pu2Type != lastPu2Type || std::abs (params.pu2PosMm - lastPu2Pos) > 1.0f)
    {
        setupPickupRlc (pu2Rlc, params.pu2Type, params.pu2PosMm);
        lastPu2Type = params.pu2Type;
        lastPu2Pos  = params.pu2PosMm;
    }

    if (coeffsDirty || std::abs (params.tone - lastTone) > 0.002f)
    {
        // Potenciómetro pasivo Fender (250kΩ + 47nF): barrido exponencial 340 Hz -> 5800 Hz
        const float toneFreq = 340.0f * std::pow (17.0f, std::clamp (params.tone, 0.0f, 1.0f));
        const float toneQ    = 0.85f + 0.45f * (1.0f - params.tone);
        toneFilter.setLowPass (sampleRate, toneFreq, toneQ);
        lastTone = params.tone;
    }

    if (coeffsDirty || params.preampOn != lastPreamp
        || std::abs (params.eqBassDb - lastBassDb) > 0.05f
        || std::abs (params.eqMidDb - lastMidDb) > 0.05f
        || std::abs (params.eqTrebleDb - lastTrebleDb) > 0.05f)
    {
        // En modo Active Deluxe 18V la EQ tiene rango completo y frecuencias más modernas;
        // en modo Passive el EQ actúa como tone stack suave de amplificador (±65% del recorrido).
        const float eqScale = params.preampOn ? 1.0f : 0.65f;
        eqBass.setLowShelf    (sampleRate, params.preampOn ? 55.0f   : 75.0f,   params.eqBassDb * eqScale);
        eqMid.setPeak         (sampleRate, params.preampOn ? 520.0f  : 420.0f,  0.90f, params.eqMidDb * eqScale);
        eqTreble.setHighShelf (sampleRate, params.preampOn ? 3200.0f : 2400.0f, params.eqTrebleDb * eqScale);

        lastPreamp   = params.preampOn;
        lastBassDb   = params.eqBassDb;
        lastMidDb    = params.eqMidDb;
        lastTrebleDb = params.eqTrebleDb;
    }

    if (coeffsDirty || params.ampMode != lastAmpMode)
    {
        if (params.ampMode == AmpMode::Fender4x10)
        {
            cabHpf.setHighPass     (sampleRate, 32.0f, 0.75f);
            cabLowPunch.setPeak    (sampleRate, 92.0f, 1.15f, 2.8f);
            cabMidVoice.setPeak    (sampleRate, 1350.0f, 1.10f, 2.0f);
            cabLpf.setLowPass      (sampleRate, 4300.0f, 0.82f);
        }
        else if (params.ampMode == AmpMode::Vintage1x15)
        {
            cabHpf.setHighPass     (sampleRate, 34.0f, 0.85f);
            cabLowPunch.setPeak    (sampleRate, 72.0f, 1.05f, 3.8f);
            cabMidVoice.setPeak    (sampleRate, 260.0f, 1.00f, 2.2f);
            cabLpf.setLowPass      (sampleRate, 2750.0f, 0.88f);
        }
        else
        {
            // Direct DI: respuesta plana transparente
            cabHpf.setHighPass     (sampleRate, 20.0f, 0.707f);
            cabLowPunch.setPeak    (sampleRate, 100.0f, 1.0f, 0.0f);
            cabMidVoice.setPeak    (sampleRate, 1000.0f, 1.0f, 0.0f);
            cabLpf.setLowPass      (sampleRate, 16000.0f, 0.707f);
        }
        lastAmpMode = params.ampMode;
    }

    coeffsDirty = false;
}

void Electronics::processSample (float pu1In, float pu2In, float acousticIn,
                                 const EngineParams& params,
                                 float& outLeft, float& outRight) noexcept
{
    // Suavizado de volúmenes y pan
    pu1VolSmooth  += 0.005f * (params.pu1Vol - pu1VolSmooth);
    pu2VolSmooth  += 0.005f * (params.pu2Vol - pu2VolSmooth);
    const float targetOutGain = dbToGain (params.outputGainDb);
    outGainSmooth += 0.005f * (targetOutGain - outGainSmooth);
    panSmooth     += 0.005f * (params.pan - panSmooth);

    // 1. Resonancia RLC individual por pastilla
    const float p1 = pu1Rlc.process (pu1In) * pu1VolSmooth;
    const float p2Sign = params.puOutOfPhase ? -1.0f : 1.0f;
    const float p2 = pu2Rlc.process (pu2In) * pu2VolSmooth * p2Sign;

    // Compensación suave cuando ambas pastillas están abiertas al 100%
    const float dualScale = 1.0f / std::max (1.0f, std::sqrt (pu1VolSmooth * pu1VolSmooth + pu2VolSmooth * pu2VolSmooth));
    float sig = (p1 + p2) * dualScale;

    // 2. Resonancia sutil del cuerpo de madera (aliso Fender), sin enmascarar el filtrado espacial de los pickups
    const float puMixLevel = std::min (1.0f, pu1VolSmooth + pu2VolSmooth);
    const float bodyWood = bodyMode1.process (acousticIn) * 0.12f
                         + bodyMode2.process (acousticIn) * 0.09f
                         + bodyMode3.process (acousticIn) * 0.06f;
    sig += bodyWood * 0.14f * puMixLevel;

    // 3. Bloqueo DC ultra-bajo (8 Hz)
    sig = dcBlock.process (sig);

    // 4. Circuito de tono pasivo Fender
    sig = toneFilter.process (sig);

    // 5. Ganancia de entrada + EQ 3 bandas
    sig *= dbToGain (params.inputGainDb);
    sig = eqBass.process (sig);
    sig = eqMid.process (sig);
    sig = eqTreble.process (sig);
    if (params.preampOn)
        sig *= 1.12f; // Extra headroom activo 18V

    // 6. Compresor óptico para bajo (COMP)
    if (params.comp > 0.005f)
    {
        const float level = std::abs (sig);
        const float coeff = (level > compEnv) ? compAttackCoeff : compReleaseCoeff;
        compEnv += coeff * (level - compEnv);

        const float thresh = 0.42f - 0.30f * params.comp;
        const float ratio  = 1.0f + 5.0f * params.comp;
        float gainRed = 1.0f;
        if (compEnv > thresh && compEnv > 1.0e-5f)
        {
            const float over = compEnv / thresh;
            gainRed = std::pow (over, (1.0f / ratio) - 1.0f);
        }
        const float makeup = 1.0f + 0.72f * params.comp;
        sig *= gainRed * makeup;
    }

    // 7. Saturación valvular asimétrica tipo Fender Bassman (DRIVE)
    if (params.drive > 0.005f)
    {
        const float pre = 1.0f + 7.5f * params.drive * params.drive;
        const float driven = sig * pre;
        // Asimetría suave para armónicos pares cálidos + preservación de graves limpios
        const float sat = std::tanh (driven + 0.14f * params.drive) - std::tanh (0.14f * params.drive);
        const float wet = params.drive * 0.85f;
        sig = sig * (1.0f - wet) + (sat / (1.0f + 0.35f * pre)) * 1.45f * wet;
    }

    // 8. Modelado de gabinete (Direct DI / Fender 4x10 / Vintage 1x15)
    sig = cabHpf.process (sig);
    if (params.ampMode != AmpMode::DirectDI)
    {
        sig = cabLowPunch.process (sig);
        sig = cabMidVoice.process (sig);
        sig = cabLpf.process (sig);
    }

    // Estéreo base
    float left  = sig;
    float right = sig;

    // 9. Stereo Bass Chorus (crossover ~120 Hz: graves mono sólidos, medios/agudos estéreo)
    const float xoverAlpha = 1.0f - std::exp (-kTwoPi * 120.0f / static_cast<float> (sampleRate));
    chorusLpState += xoverAlpha * (sig - chorusLpState);
    const float lows  = chorusLpState;
    const float highs = sig - lows;

    chorusBufL[static_cast<size_t> (chorusWriteIdx)] = highs;
    chorusBufR[static_cast<size_t> (chorusWriteIdx)] = highs;

    if (params.fxChorus)
    {
        chorusPhase += kTwoPi * 0.58f / static_cast<float> (sampleRate);
        if (chorusPhase >= kTwoPi)
            chorusPhase -= kTwoPi;

        const float sr = static_cast<float> (sampleRate);
        const float modL = (0.011f + 0.0038f * std::sin (chorusPhase)) * sr;
        const float modR = (0.014f + 0.0038f * std::sin (chorusPhase + 2.094f)) * sr;

        auto readChorus = [this] (const std::array<float, kChorusDelaySize>& buf, float d) noexcept -> float
        {
            const int   i0 = static_cast<int> (d);
            const float f  = d - static_cast<float> (i0);
            const int   cIdx0 = (chorusWriteIdx - i0) & kChorusMask;
            const int   cIdx1 = (chorusWriteIdx - i0 - 1) & kChorusMask;
            return buf[static_cast<size_t> (cIdx0)] * (1.0f - f) + buf[static_cast<size_t> (cIdx1)] * f;
        };

        const float wetL = readChorus (chorusBufL, modL);
        const float wetR = readChorus (chorusBufR, modR);
        left  = lows + highs * 0.72f + wetL * 0.48f;
        right = lows + highs * 0.72f + wetR * 0.48f;
    }
    chorusWriteIdx = (chorusWriteIdx + 1) & kChorusMask;

    // 10. Studio Room Reverb (solo en medios/agudos > 145 Hz para mantener graves limpios)
    if (params.fxReverb)
    {
        float revL = reverbHpfL.process (left);
        float revR = reverbHpfR.process (right);
        reverb.processStereo (&revL, &revR, 1);
        left  += revL * 0.65f;
        right += revR * 0.65f;
    }

    // 11. Pan estéreo (ley de potencia constante) + Master Volume + Limitador suave
    const float panAngle = (panSmooth + 1.0f) * 0.25f * kPi;
    const float panL = std::cos (panAngle) * 1.41421356f;
    const float panR = std::sin (panAngle) * 1.41421356f;

    left  *= panL * outGainSmooth;
    right *= panR * outGainSmooth;

    // Limitador suave de seguridad (protege contra picos > 0 dBFS sin colorear señal normal)
    auto softLimit = [] (float x) noexcept -> float
    {
        if (! std::isfinite (x)) return 0.0f;
        if (std::abs (x) <= 0.88f) return x;
        const float sign = (x >= 0.0f) ? 1.0f : -1.0f;
        const float over = std::abs (x) - 0.88f;
        return sign * (0.88f + 0.11f * std::tanh (over * 4.5f));
    };

    outLeft  = softLimit (left);
    outRight = softLimit (right);
}

} // namespace dkb
