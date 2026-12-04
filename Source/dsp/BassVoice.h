#pragma once

#include "../Parameters.h"
#include <array>
#include <cstdint>

namespace dkb
{

/** Salida separada por pickup de una cuerda física para pasar luego por la
    electrónica RLC individual de cada pastilla. */
struct StringOutput
{
    float pickup1 = 0.0f;
    float pickup2 = 0.0f;
    float acoustic = 0.0f;
};

/** Modelo físico de una cuerda individual del bajo eléctrico de 5 cuerdas.
    Implementa una guía de onda digital bidireccional equivalente con:
    - Afinación exacta (< 0.1 cent) mediante filtro paso-todo Thiran
    - Rigidez / inarmonicidad física según calibre de cuerda (B0..G2)
    - Excitación física diferenciada Dedo (Finger) vs Púa (Pick)
    - Posición continua del dedo/púa (filtro peine espacial sin(k*pi*alpha_p))
    - Lectura continua de 2 pickups móviles (J Single-Coil, P Split-Coil con
      desfase real de bobinas B-E-A / D-G, y Humbucker de doble bobina)
    - Trasteo dinámico (fret buzz/clank) y ruido de liberación de dedo. */
class BassVoice
{
public:
    explicit BassVoice (int stringIndex = 0);

    void prepare (double sampleRate);
    void reset();

    void triggerNote (int midiNote, float velocity, const EngineParams& params, float pitchBendSemitones);
    void releaseNote (const EngineParams& params);
    void setPitchBend (float semitones, const EngineParams& params);
    void updateParameters (const EngineParams& params);

    StringOutput processSample (const EngineParams& params);

    bool  isActive() const noexcept       { return active; }
    bool  isHeld() const noexcept         { return held; }
    int   getMidiNote() const noexcept    { return currentMidiNote; }
    int   getFret() const noexcept        { return currentFret; }
    float getEnvelope() const noexcept    { return visualEnvelope; }
    int   getStringIndex() const noexcept { return stringIndex; }

private:
    static constexpr int kMaxDelaySize  = 16384; // Soporta hasta ~12 Hz @ 192 kHz
    static constexpr int kDelayMask     = kMaxDelaySize - 1;
    static constexpr int kMaxExciteSize = 4096;

    void  buildExcitation (float velocity, const EngineParams& params);
    void  updateTuningAndFilters (const EngineParams& params);
    float readDelayLinear (float delaySamples) const noexcept;
    float readPickupTap (float alphaNorm, float apertureNorm, PickupType type) const noexcept;
    float nextNoise() noexcept;

    int    stringIndex = 0;
    double sampleRate  = 44100.0;

    bool   active          = false;
    bool   held            = false;
    int    currentMidiNote = -1;
    int    currentFret     = 0;
    float  currentVelocity = 0.0f;
    float  pitchBendSemi   = 0.0f;
    float  currentFreqHz   = 55.0f;
    float  speakingLengthMm = kScale34Mm;
    bool   pickDownstroke  = true;

    // Guía de onda principal
    std::array<float, kMaxDelaySize> delayLine {};
    int   writeIdx         = 0;
    float periodSamples    = 800.0f;
    int   intDelaySamples  = 797;

    // Filtro paso-todo Thiran (afinación fraccional exacta)
    float thiranCoeff      = 0.0f;
    float thiranPrevIn     = 0.0f;
    float thiranPrevOut    = 0.0f;

    // Filtro paso-todo de rigidez / inarmonicidad
    float dispCoeff        = -0.05f;
    float dispPrevIn       = 0.0f;
    float dispPrevOut      = 0.0f;

    // Filtro de pérdidas dependientes de frecuencia: g * (1 - b) / (1 - b z^-1)
    float loopGain         = 0.998f;
    float loopGainTarget   = 0.998f;
    float loopDampB        = 0.15f;
    float loopDampBTarget  = 0.15f;
    float lossState        = 0.0f;

    // Buffer de excitación (dedo / pick + filtro peine de posición de pulsación)
    std::array<float, kMaxExciteSize> exciteBuf {};
    int   exciteLength     = 0;
    int   excitePos        = 0;

    // Ruido de ataque/liberación (thump de dedo / raspado de púa / soltar cuerda)
    float thumpEnv         = 0.0f;
    float thumpPhase       = 0.0f;
    float thumpInc         = 0.0f;
    float releaseBurstEnv  = 0.0f;
    float releaseLpState   = 0.0f;

    // Fret buzz / clank dinámico
    float buzzEnv          = 0.0f;
    float buzzDecay        = 0.9995f;
    float buzzBp1          = 0.0f;
    float buzzBp2          = 0.0f;

    // Suavizado de posición de pickups para arrastrar en tiempo real sin clics
    float pu1AlphaSmooth   = 0.18f;
    float pu2AlphaSmooth   = 0.08f;
    float puSmoothCoeff    = 0.003f;

    // Envolvente de actividad y visualización
    float energyEstimate   = 0.0f;
    float visualEnvelope   = 0.0f;
    int   silentSamples    = 0;

    // PRNG rápido xorshift32 determinista y sin locks
    uint32_t rngState      = 0x12345678u;
};

} // namespace dkb
