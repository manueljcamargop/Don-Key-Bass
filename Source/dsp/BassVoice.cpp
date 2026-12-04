#include "BassVoice.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

namespace
{
    constexpr float kTwoPi = 6.28318530717958647692f;
    constexpr float kPi    = 3.14159265358979323846f;

    inline float midiToFreqHz (float midiNote) noexcept
    {
        return 440.0f * std::pow (2.0f, (midiNote - 69.0f) / 12.0f);
    }

    inline float onePolePhaseDelay (float b, float omega) noexcept
    {
        if (omega < 1.0e-5f)
            return b / std::max (1.0e-4f, 1.0f - b);
        const float num = b * std::sin (omega);
        const float den = 1.0f - b * std::cos (omega);
        return std::atan2 (num, den) / omega;
    }

    inline float allpassPhaseDelay (float a, float omega) noexcept
    {
        if (omega < 1.0e-5f)
            return (1.0f - a) / std::max (1.0e-4f, 1.0f + a);
        const float num = a * std::sin (omega);
        const float den = 1.0f + a * std::cos (omega);
        return 1.0f - (2.0f * std::atan2 (num, den)) / omega;
    }
} // namespace

BassVoice::BassVoice (int idx)
    : stringIndex (std::clamp (idx, 0, kNumStrings - 1))
{
    rngState = 0x9E3779B9u ^ static_cast<uint32_t> ((stringIndex + 1) * 7919);
}

void BassVoice::prepare (double sr)
{
    sampleRate = std::max (22050.0, sr);
    puSmoothCoeff = 1.0f - std::exp (-1.0f / (0.015f * static_cast<float> (sampleRate)));
    buzzDecay     = std::exp (-1.0f / (0.140f * static_cast<float> (sampleRate)));
    reset();
}

void BassVoice::reset()
{
    delayLine.fill (0.0f);
    exciteBuf.fill (0.0f);
    writeIdx        = 0;
    exciteLength    = 0;
    excitePos       = 0;
    thiranPrevIn    = 0.0f;
    thiranPrevOut   = 0.0f;
    dispPrevIn      = 0.0f;
    dispPrevOut     = 0.0f;
    lossState       = 0.0f;
    thumpEnv        = 0.0f;
    thumpPhase      = 0.0f;
    releaseBurstEnv = 0.0f;
    releaseLpState  = 0.0f;
    buzzEnv         = 0.0f;
    buzzBp1         = 0.0f;
    buzzBp2         = 0.0f;
    energyEstimate  = 0.0f;
    visualEnvelope  = 0.0f;
    silentSamples   = 0;
    active          = false;
    held            = false;
    currentMidiNote = -1;
}

float BassVoice::nextNoise() noexcept
{
    uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return (static_cast<float> (x & 0x00FFFFFFu) / 8388608.0f) - 1.0f;
}

void BassVoice::triggerNote (int midiNote, float velocity, const EngineParams& params, float pitchBendSemitones)
{
    currentMidiNote = std::clamp (midiNote, kMinMidiNote, kMaxMidiNote);
    currentVelocity = std::clamp (velocity, 0.05f, 1.0f);
    pitchBendSemi   = pitchBendSemitones;

    currentFret = std::clamp (currentMidiNote - kOpenStringMidi[static_cast<size_t> (stringIndex)], 0, kMaxFrets);
    speakingLengthMm = params.scaleLengthMm() * std::pow (2.0f, -static_cast<float> (currentFret) / 12.0f);

    // Si la cuerda ya vibraba, atenuamos suavemente la energía residual como el dedo/púa al tocar la cuerda.
    if (active)
    {
        for (float& s : delayLine)
            s *= 0.16f;
        lossState     *= 0.16f;
        thiranPrevIn  *= 0.16f;
        thiranPrevOut *= 0.16f;
        dispPrevIn    *= 0.16f;
        dispPrevOut   *= 0.16f;
    }
    else
    {
        delayLine.fill (0.0f);
        lossState     = 0.0f;
        thiranPrevIn  = 0.0f;
        thiranPrevOut = 0.0f;
        dispPrevIn    = 0.0f;
        dispPrevOut   = 0.0f;
        writeIdx      = 0;
    }

    active        = true;
    held          = true;
    silentSamples = 0;

    // Inicializar posición suavizada de pickups de inmediato si estaba inactiva
    const float targetPu1 = std::clamp (params.pu1PosMm / speakingLengthMm, 0.03f, 0.85f);
    const float targetPu2 = std::clamp (params.pu2PosMm / speakingLengthMm, 0.03f, 0.85f);
    if (energyEstimate < 1.0e-4f)
    {
        pu1AlphaSmooth = targetPu1;
        pu2AlphaSmooth = targetPu2;
    }

    updateTuningAndFilters (params);
    loopGain  = loopGainTarget;
    loopDampB = loopDampBTarget;

    buildExcitation (currentVelocity, params);

    // Alternar púa abajo/arriba para realismo
    pickDownstroke = ! pickDownstroke;

    // Trasteo (fret buzz / clank) sensible a la velocidad
    const float buzzDrive = std::max (0.0f, (currentVelocity - 0.32f) / 0.68f);
    buzzEnv = params.fretBuzz * buzzDrive * (params.playStyle == PlayStyle::Pick ? 1.15f : 0.95f);

    // Thump corporal sutil del dedo al pulsar
    if (params.playStyle == PlayStyle::Finger)
    {
        thumpEnv   = 0.085f * currentVelocity * (1.15f - 0.55f * params.attackHardness);
        thumpPhase = 0.0f;
        const float thumpHz = 85.0f + 16.0f * static_cast<float> (stringIndex);
        thumpInc   = kTwoPi * thumpHz / static_cast<float> (sampleRate);
    }
    else
    {
        thumpEnv = 0.0f;
    }

    energyEstimate = std::max (energyEstimate, 0.25f * currentVelocity);
    visualEnvelope = std::max (visualEnvelope, 0.35f + 0.65f * currentVelocity);
}

void BassVoice::releaseNote (const EngineParams& params)
{
    if (! active || ! held)
        return;

    held = false;
    updateTuningAndFilters (params);

    // Sutil ruido de dedo/cuerda al mutear con mano izquierda
    if (params.releaseNoise > 0.01f && energyEstimate > 0.008f)
        releaseBurstEnv = params.releaseNoise * std::min (0.14f, energyEstimate * 0.45f);
}

void BassVoice::setPitchBend (float semitones, const EngineParams& params)
{
    if (std::abs (semitones - pitchBendSemi) < 1.0e-4f)
        return;

    pitchBendSemi = semitones;
    if (active)
        updateTuningAndFilters (params);
}

void BassVoice::updateParameters (const EngineParams& params)
{
    if (! active)
        return;

    speakingLengthMm = params.scaleLengthMm() * std::pow (2.0f, -static_cast<float> (currentFret) / 12.0f);
    updateTuningAndFilters (params);
}

void BassVoice::updateTuningAndFilters (const EngineParams& params)
{
    const float sr = static_cast<float> (sampleRate);
    const float noteFloat = static_cast<float> (currentMidiNote) + pitchBendSemi;
    currentFreqHz = std::clamp (midiToFreqHz (noteFloat), 20.0f, 1200.0f);
    periodSamples = sr / currentFreqHz;

    const float gauge = kStringGauge[static_cast<size_t> (stringIndex)];
    const float scaleTensionFactor = params.scale35 ? 0.90f : 1.0f;

    // Rigidez física (inarmonicidad ligera): mayor en B0/E1 y trastes altos
    const float fretFactor = 1.0f + 0.025f * static_cast<float> (currentFret);
    dispCoeff = -std::clamp (0.018f * gauge * scaleTensionFactor * fretFactor, 0.008f, 0.095f);

    // Tiempo de decaimiento T60 realista (B0/E1 más largo, D2/G2 algo más corto)
    const float baseT60 = (7.2f - 0.85f * static_cast<float> (stringIndex))
                        * (1.0f - 0.16f * params.stringAge)
                        * (1.0f - 0.018f * static_cast<float> (currentFret));

    float t60 = std::max (0.6f, baseT60);

    // Palm mute acorta el sustain progresivamente
    if (params.muteDamp > 0.001f)
        t60 *= std::pow (0.08f, params.muteDamp);

    // Al soltar la nota, amortiguación natural con dedo izquierdo (~45-75 ms)
    if (! held)
        t60 = 0.055f + 0.015f * gauge;

    // Ganancia por ciclo para lograr el T60 deseado: g^(f0 * T60) = 0.001
    const float cyclesInT60 = std::max (1.0f, currentFreqHz * t60);
    loopGainTarget = std::clamp (std::pow (0.001f, 1.0f / cyclesInT60), 0.72f, 0.99965f);

    // Amortiguación de agudos dependiente de la frecuencia (Roundwound vs Flatwound + Palm Mute)
    // Escalamos el polo respecto a 44.1 kHz para comportamiento consistente en 48/88.2/96 kHz.
    const float srRatio = 44100.0f / sr;
    float dampCutHz = 3600.0f - 2850.0f * params.stringAge; // Roundwound brillante -> Flatwound cálido
    dampCutHz *= (1.05f - 0.06f * static_cast<float> (stringIndex));
    dampCutHz *= (1.0f - 0.72f * params.muteDamp);
    if (! held)
        dampCutHz = std::min (dampCutHz, 520.0f);

    dampCutHz = std::clamp (dampCutHz, 260.0f, 9000.0f);
    // Coeficiente one-pole b = exp(-2*pi*fc / fs), limitado para estabilidad y claridad
    float b = std::exp (-kTwoPi * dampCutHz / sr);
    // Como el filtro se aplica una vez por ciclo de cuerda (f0), atenuamos b proporcionalmente a f0
    const float perCycleScale = std::clamp (std::sqrt (55.0f / currentFreqHz) * srRatio, 0.18f, 1.35f);
    loopDampBTarget = std::clamp (b * 0.24f * perCycleScale + 0.015f, 0.015f, 0.62f);

    // Cálculo exacto de retardo de fase a la frecuencia fundamental omega0
    const float omega0   = kTwoPi * currentFreqHz / sr;
    const float tauLoss  = onePolePhaseDelay (loopDampBTarget, omega0);
    const float tauDisp  = allpassPhaseDelay (dispCoeff, omega0);

    const float remDelay = std::max (4.0f, periodSamples - tauLoss - tauDisp);
    intDelaySamples = std::clamp (static_cast<int> (std::floor (remDelay - 0.5f)), 2, kMaxDelaySize - 8);
    const float fracDelay = std::clamp (remDelay - static_cast<float> (intDelaySamples), 0.5f, 1.5f);
    thiranCoeff = (1.0f - fracDelay) / (1.0f + fracDelay);
}

void BassVoice::buildExcitation (float velocity, const EngineParams& params)
{
    const float sr = static_cast<float> (sampleRate);
    const bool isPick = (params.playStyle == PlayStyle::Pick);
    const float hard  = params.attackHardness;

    // Posición normalizada del dedo/púa respecto al largo vibrante de la cuerda
    const float alphaPluck = std::clamp (params.pluckPosMm / speakingLengthMm, 0.04f, 0.50f);
    // Gradiente físico de rigidez mecánica: cerca del puente (alpha bajo) la cuerda es más tensa
    // y el pulso de contacto es más corto y brillante; sobre el diapasón (alpha alto) es más blanda y cálida.
    const float bridgeProximity = 1.0f - std::clamp ((params.pluckPosMm - kMinPluckMm) / (kMaxPluckMm - kMinPluckMm), 0.0f, 1.0f);

    // 1. Duración base del pulso de contacto (dedo ancho y carnoso vs púa fina y rápida)
    const float baseMs = (isPick
        ? (2.8f - 1.4f * hard - 0.35f * velocity)
        : (8.2f - 3.0f * hard - 1.1f * velocity))
        * (1.35f - 0.65f * bridgeProximity);

    const int pulseLen = std::clamp (static_cast<int> (baseMs * 0.001f * sr), 20, 950);

    const float combDelaySamples = std::clamp (alphaPluck * periodSamples, 2.0f, static_cast<float> (kMaxExciteSize - pulseLen - 8));

    exciteLength = std::min (kMaxExciteSize - 1, pulseLen + static_cast<int> (std::ceil (combDelaySamples)) + 16);
    excitePos = 0;

    // Buffer temporal de excitación cruda (antes del filtro peine espacial de posición)
    std::array<float, kMaxExciteSize> raw {};

    // Frecuencia de corte del filtro de forma del pulso según estilo, dureza, velocidad y posición puente-mástil
    float shapeCutoffHz = 0.0f;
    if (isPick)
    {
        const float strokeBright = pickDownstroke ? 1.0f : 1.12f;
        shapeCutoffHz = (1800.0f + 3200.0f * hard + 1800.0f * velocity) * strokeBright;
    }
    else
    {
        shapeCutoffHz = 440.0f + 1250.0f * hard + 1050.0f * velocity;
    }
    shapeCutoffHz *= (0.58f + 1.12f * bridgeProximity);
    shapeCutoffHz *= (1.0f - 0.42f * params.stringAge);
    shapeCutoffHz = std::clamp (shapeCutoffHz, 220.0f, 9000.0f);

    const float lpAlpha = 1.0f - std::exp (-kTwoPi * shapeCutoffHz / sr);

    // Filtro pasabanda para el clic de púa (2.0 - 4.2 kHz)
    const float clickFreq = isPick ? (2300.0f + 1600.0f * hard) : (950.0f + 900.0f * hard);
    const float clickW = kTwoPi * clickFreq / sr;
    const float clickR = isPick ? 0.88f : 0.80f;
    float clickY1 = 0.0f, clickY2 = 0.0f;

    float lp1 = 0.0f, lp2 = 0.0f;

    for (int i = 0; i < pulseLen; ++i)
    {
        const float u = static_cast<float> (i) / static_cast<float> (pulseLen);

        // Envolvente de desplazamiento/velocidad asimétrica (liberación más rápida que tracción)
        float env = 0.0f;
        if (isPick)
        {
            // Pulso agudo con liberación rápida de la púa
            const float attack = std::pow (std::sin (kPi * u), 0.75f);
            env = attack * std::exp (-2.6f * u);
        }
        else
        {
            // Pulso redondeado y lleno del dedo (yema)
            const float hann = 0.5f * (1.0f - std::cos (kTwoPi * u));
            env = hann * (1.0f - 0.35f * u);
        }

        // Mezcla de impulso determinista (peso fundamental) + ruido texturizado (armónicos ricos)
        const float noise = nextNoise();
        const float tonalPulse = (isPick ? 0.52f : 0.76f) * env;
        const float noiseTex   = (isPick ? 0.78f : 0.44f) * env * noise;

        // Filtro 2 polos para redondear el cuerpo del pulso
        const float x = tonalPulse + noiseTex;
        lp1 += lpAlpha * (x - lp1);
        lp2 += lpAlpha * (lp1 - lp2);

        // Componente de clic/raspado de púa o uña en los primeros milisegundos
        float clickComp = 0.0f;
        if (isPick || hard > 0.45f)
        {
            const float clickEnv = std::exp (-u * (isPick ? 5.5f : 7.0f));
            const float clickIn = noise * clickEnv;
            const float clickOut = clickIn + 2.0f * clickR * std::cos (clickW) * clickY1 - clickR * clickR * clickY2;
            clickY2 = clickY1;
            clickY1 = clickOut;
            const float clickGain = isPick
                ? (0.11f + 0.16f * hard) * (0.65f + 0.35f * velocity)
                : (0.045f * (hard - 0.45f) * velocity);
            clickComp = clickOut * clickGain;
        }

        const float sample = lp2 + clickComp;
        raw[static_cast<size_t> (i)] = sample;
    }

    // 2. Filtro peine espacial de posición del dedo/púa: H_pluck(z) = 1 - z^(-alpha_p * P)
    //    Produce exactamente |sin(k * pi * alpha_p)| y tiene un cero exacto en DC (sin matar la fundamental B0-G2!).
    const int   cInt  = static_cast<int> (combDelaySamples);
    const float cFrac = combDelaySamples - static_cast<float> (cInt);

    // Compensación suave de energía al pulsar muy cerca del puente
    const float posNormGain = 1.0f / std::clamp (std::sqrt (std::sin (kPi * alphaPluck)), 0.48f, 1.0f);
    // Escalado realista con velocidad y calibre de cuerda
    const float gaugeWeight = 0.85f + 0.18f * kStringGauge[static_cast<size_t> (stringIndex)];
    const float velGain = (0.14f + 0.86f * std::pow (velocity, 1.35f)) * 0.46f * posNormGain * gaugeWeight;

    for (int i = 0; i < exciteLength; ++i)
    {
        const float cur = (i < pulseLen) ? raw[static_cast<size_t> (i)] : 0.0f;

        float delayed = 0.0f;
        const int d0 = i - cInt;
        const int d1 = d0 - 1;
        const float s0 = (d0 >= 0 && d0 < pulseLen) ? raw[static_cast<size_t> (d0)] : 0.0f;
        const float s1 = (d1 >= 0 && d1 < pulseLen) ? raw[static_cast<size_t> (d1)] : 0.0f;
        delayed = s0 * (1.0f - cFrac) + s1 * cFrac;

        exciteBuf[static_cast<size_t> (i)] = (cur - delayed) * velGain;
    }
}

float BassVoice::readDelayLinear (float delaySamples) const noexcept
{
    delaySamples = std::clamp (delaySamples, 0.0f, static_cast<float> (kMaxDelaySize - 4));
    const int   intD = static_cast<int> (delaySamples);
    const float frac = delaySamples - static_cast<float> (intD);
    const int   idx0 = (writeIdx - intD) & kDelayMask;
    const int   idx1 = (writeIdx - intD - 1) & kDelayMask;
    return delayLine[static_cast<size_t> (idx0)] * (1.0f - frac)
         + delayLine[static_cast<size_t> (idx1)] * frac;
}

float BassVoice::readPickupTap (float alphaNorm, float apertureNorm, PickupType type) const noexcept
{
    auto singlePointVelocity = [this] (float a) noexcept -> float
    {
        const float clampedA = std::clamp (a, 0.025f, 0.88f);
        const float tau = clampedA * 0.5f * periodSamples;
        const float fwd = readDelayLinear (tau);
        const float bwd = readDelayLinear (std::max (0.5f, periodSamples - tau));
        return fwd - bwd;
    };

    // Compensación suave de altura de pastilla según distancia al puente
    const float heightComp = 0.82f + 0.52f * (1.0f - std::clamp (alphaNorm, 0.03f, 0.70f));

    if (type == PickupType::Humbucker)
    {
        // Doble bobina separada ~22 mm (±11 mm) sumada en serie -> cuerpo grueso y cancelación de agudos extremos
        const float coilHalfSpacing = std::clamp (11.0f / speakingLengthMm, 0.008f, 0.06f);
        const float c1 = singlePointVelocity (alphaNorm - coilHalfSpacing);
        const float c2 = singlePointVelocity (alphaNorm + coilHalfSpacing);
        return 0.68f * (c1 + c2) * heightComp;
    }

    if (type == PickupType::PSplitCoil)
    {
        // Split-coil Fender Precision: bobina grave (B,E,A) más hacia el mástil (+13 mm),
        // bobina aguda (D,G) más hacia el puente (-13 mm), con apertura magnética más ancha.
        const float splitOffsetMm = (stringIndex <= 2) ? +13.0f : -13.0f;
        const float aCenter = std::clamp (alphaNorm + splitOffsetMm / speakingLengthMm, 0.03f, 0.85f);
        const float v1 = singlePointVelocity (aCenter - apertureNorm * 1.35f);
        const float v2 = singlePointVelocity (aCenter + apertureNorm * 1.35f);
        return 0.60f * (v1 + v2) * heightComp;
    }

    // J Single-Coil: polo estrecho Alnico V con definición clara y pegada Fender Jazz
    const float v1 = singlePointVelocity (alphaNorm - apertureNorm * 0.85f);
    const float v2 = singlePointVelocity (alphaNorm + apertureNorm * 0.85f);
    return 0.52f * (v1 + v2) * heightComp;
}

StringOutput BassVoice::processSample (const EngineParams& params)
{
    StringOutput out;
    if (! active)
        return out;

    // Suavizado de amortiguación (evita clics al activar palm mute o soltar nota)
    loopGain  += 0.004f * (loopGainTarget - loopGain);
    loopDampB += 0.004f * (loopDampBTarget - loopDampB);

    // 1. Lectura del retardo entero principal de la guía de onda
    const float delayed = delayLine[static_cast<size_t> ((writeIdx - intDelaySamples) & kDelayMask)];

    // 2. Filtro paso-todo Thiran (afinación exacta)
    const float thiranOut = thiranCoeff * delayed + thiranPrevIn - thiranCoeff * thiranPrevOut;
    thiranPrevIn  = delayed;
    thiranPrevOut = thiranOut;

    // 3. Filtro paso-todo de rigidez / inarmonicidad
    const float dispOut = dispCoeff * thiranOut + dispPrevIn - dispCoeff * dispPrevOut;
    dispPrevIn  = thiranOut;
    dispPrevOut = dispOut;

    // 4. Filtro de pérdidas dependientes de frecuencia (estrictamente pasivo)
    lossState = (1.0f - loopDampB) * dispOut + loopDampB * lossState;
    const float loopOut = loopGain * lossState;

    // 5. Inyección de la excitación física (dedo / pick con peine de posición)
    float exc = 0.0f;
    if (excitePos < exciteLength)
        exc = exciteBuf[static_cast<size_t> (excitePos++)];

    // Seguridad numérica (sin saturar la dinámica normal)
    float newWave = loopOut + exc;
    if (! std::isfinite (newWave))
        newWave = 0.0f;
    newWave = std::clamp (newWave, -3.5f, 3.5f);

    delayLine[static_cast<size_t> (writeIdx)] = newWave;

    // 6. Lectura continua de ambos pickups móviles (con suavizado sin clics)
    const float targetPu1 = std::clamp (params.pu1PosMm / speakingLengthMm, 0.03f, 0.85f);
    const float targetPu2 = std::clamp (params.pu2PosMm / speakingLengthMm, 0.03f, 0.85f);
    pu1AlphaSmooth += puSmoothCoeff * (targetPu1 - pu1AlphaSmooth);
    pu2AlphaSmooth += puSmoothCoeff * (targetPu2 - pu2AlphaSmooth);

    const float apertureNorm = std::clamp (4.5f / speakingLengthMm, 0.003f, 0.03f);

    float p1 = (params.pu1Vol > 0.0005f) ? readPickupTap (pu1AlphaSmooth, apertureNorm, params.pu1Type) : 0.0f;
    float p2 = (params.pu2Vol > 0.0005f) ? readPickupTap (pu2AlphaSmooth, apertureNorm, params.pu2Type) : 0.0f;

    // 7. Fret buzz / clank metálico proporcional a la excursión inicial de la cuerda
    float buzzSample = 0.0f;
    if (buzzEnv > 0.001f)
    {
        const float waveAbs = std::abs (newWave);
        const float thresh  = 0.14f - 0.08f * std::min (1.0f, buzzEnv);
        float graze = 0.0f;
        if (waveAbs > thresh)
        {
            const float over = waveAbs - thresh;
            graze = over * (0.65f + 0.35f * nextNoise());
        }

        // Resonador pasabanda metálico ~2.3 kHz
        const float w = kTwoPi * 2350.0f / static_cast<float> (sampleRate);
        const float r = 0.84f;
        const float bp = graze + 2.0f * r * std::cos (w) * buzzBp1 - r * r * buzzBp2;
        buzzBp2 = buzzBp1;
        buzzBp1 = bp;
        buzzSample = bp * 0.24f * buzzEnv;
        buzzEnv *= buzzDecay;
    }

    // 8. Thump de dedo (componente mecánico de golpe de yema) + ruido de liberación
    float mech = 0.0f;
    if (thumpEnv > 0.0002f)
    {
        mech += std::sin (thumpPhase) * thumpEnv;
        thumpPhase += thumpInc;
        thumpEnv *= 0.9965f;
    }
    if (releaseBurstEnv > 0.0002f)
    {
        releaseLpState += 0.14f * (nextNoise() - releaseLpState);
        mech += releaseLpState * releaseBurstEnv * 0.55f;
        releaseBurstEnv *= 0.994f;
    }

    const float pu1BridgeWeight = 1.0f - std::clamp ((params.pu1PosMm - kMinPickupMm) / (kMaxPickupMm - kMinPickupMm), 0.0f, 1.0f);
    const float pu2BridgeWeight = 1.0f - std::clamp ((params.pu2PosMm - kMinPickupMm) / (kMaxPickupMm - kMinPickupMm), 0.0f, 1.0f);

    out.pickup1  = (params.pu1Vol > 0.0005f)
                       ? (p1 + buzzSample * (0.35f + 0.65f * pu1BridgeWeight) + mech * (0.45f - 0.25f * pu1BridgeWeight))
                       : 0.0f;
    out.pickup2  = (params.pu2Vol > 0.0005f)
                       ? (p2 + buzzSample * (0.35f + 0.65f * pu2BridgeWeight) + mech * (0.45f - 0.25f * pu2BridgeWeight))
                       : 0.0f;
    out.acoustic = newWave * 0.45f + mech;

    // Avanzar puntero de escritura
    writeIdx = (writeIdx + 1) & kDelayMask;

    // Seguimiento de energía y auto-desactivación limpia en silencio
    const float inst = std::abs (newWave) + std::abs (exc);
    energyEstimate = 0.9992f * energyEstimate + 0.0008f * inst;
    visualEnvelope = std::max (inst * 1.4f, visualEnvelope * 0.9996f);
    visualEnvelope = std::min (1.0f, visualEnvelope);

    if (excitePos >= exciteLength && energyEstimate < 1.0e-5f && thumpEnv < 1.0e-4f && releaseBurstEnv < 1.0e-4f)
    {
        if (++silentSamples > static_cast<int> (0.15 * sampleRate))
        {
            active = false;
            held   = false;
            visualEnvelope = 0.0f;
        }
    }
    else
    {
        silentSamples = 0;
    }

    return out;
}

} // namespace dkb
