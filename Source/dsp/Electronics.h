#pragma once

#include "../Parameters.h"
#include <juce_dsp/juce_dsp.h>
#include <array>

namespace dkb
{

/** Cadena analógica y de efectos del bajo eléctrico tipo Fender:
    - Resonancia RLC independiente por pickup (J / P / H) + mezcla y fase
    - Resonancia de madera del cuerpo (aliso/fresno)
    - Circuito de tono pasivo Fender (250kΩ + 0.047µF)
    - Ganancia de entrada + EQ 3 bandas (Passive Amp Stack / Active Deluxe 18V)
    - Compresor óptico para bajo (COMP)
    - Saturación valvular asimétrica (DRIVE)
    - Gabinetes (Direct DI / Fender 4x10 / Vintage 1x15)
    - Stereo Bass Chorus (crossover 120 Hz) + Studio Room Reverb (HPF 140 Hz)
    - Pan estéreo y volumen maestro con limitador suave de seguridad. */
class Electronics
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void updateCoefficients (const EngineParams& params);

    void processSample (float pu1In, float pu2In, float acousticIn,
                        const EngineParams& params,
                        float& outLeft, float& outRight) noexcept;

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }

        void setLowPass (double sr, float freq, float q) noexcept;
        void setHighPass (double sr, float freq, float q) noexcept;
        void setBandPass (double sr, float freq, float q) noexcept;
        void setPeak (double sr, float freq, float q, float gainDb) noexcept;
        void setLowShelf (double sr, float freq, float gainDb) noexcept;
        void setHighShelf (double sr, float freq, float gainDb) noexcept;

        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    double sampleRate = 44100.0;

    // Filtros RLC por pickup
    Biquad pu1Rlc, pu2Rlc;

    // Bloqueo DC ultra-bajo (8 Hz para preservar B0 = 30.87 Hz íntegro)
    Biquad dcBlock;

    // Resonancias modales del cuerpo de madera
    Biquad bodyMode1, bodyMode2, bodyMode3;

    // Tono pasivo Fender
    Biquad toneFilter;

    // EQ 3 bandas
    Biquad eqBass, eqMid, eqTreble;

    // Gabinetes (4x10 y 1x15)
    Biquad cabHpf, cabLowPunch, cabMidVoice, cabLpf;

    // Compresor óptico
    float compEnv = 0.0f;
    float compAttackCoeff = 0.01f;
    float compReleaseCoeff = 0.001f;

    // Stereo Bass Chorus (crossover ~120 Hz + líneas de retardo moduladas)
    static constexpr int kChorusDelaySize = 4096;
    static constexpr int kChorusMask      = kChorusDelaySize - 1;
    std::array<float, kChorusDelaySize> chorusBufL {};
    std::array<float, kChorusDelaySize> chorusBufR {};
    int   chorusWriteIdx = 0;
    float chorusPhase    = 0.0f;
    float chorusLpState  = 0.0f;

    // Studio Room Reverb (JUCE) con filtro pasa-altos de retorno
    juce::Reverb reverb;
    Biquad reverbHpfL, reverbHpfR;

    // Suavizado de controles continuos
    float pu1VolSmooth  = 0.88f;
    float pu2VolSmooth  = 0.88f;
    float outGainSmooth = 1.0f;
    float panSmooth     = 0.0f;

    // Caché para evitar recalcular biquads cada muestra si nada cambió
    PickupType lastPu1Type  = PickupType::JSingleCoil;
    PickupType lastPu2Type  = PickupType::JSingleCoil;
    float      lastPu1Pos   = -1.0f;
    float      lastPu2Pos   = -1.0f;
    AmpMode    lastAmpMode  = AmpMode::Fender4x10;
    float      lastTone     = -1.0f;
    bool       lastPreamp   = false;
    float      lastBassDb   = -99.0f;
    float      lastMidDb    = -99.0f;
    float      lastTrebleDb = -99.0f;
    bool       coeffsDirty  = true;
};

} // namespace dkb
