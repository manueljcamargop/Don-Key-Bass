#pragma once

#include "../Parameters.h"
#include "BassVoice.h"
#include "Electronics.h"
#include <array>
#include <atomic>

namespace dkb
{

/** Estado visual ligero leído por la interfaz (lock-free, 60 Hz). */
struct VisualState
{
    std::array<std::atomic<float>, kNumStrings> stringEnv {};
    std::array<std::atomic<int>,   kNumStrings> stringFret {};
    std::array<std::atomic<int>,   kNumStrings> stringMidi {};
    std::atomic<float> meterLeft  { 0.0f };
    std::atomic<float> meterRight { 0.0f };
    std::atomic<int>   lastString { -1 };
    std::atomic<int>   lastMidi   { -1 };

    VisualState()
    {
        for (int i = 0; i < kNumStrings; ++i)
        {
            stringEnv[static_cast<size_t> (i)].store (0.0f);
            stringFret[static_cast<size_t> (i)].store (-1);
            stringMidi[static_cast<size_t> (i)].store (-1);
        }
    }
};

/** Motor completo de bajo eléctrico de 5 cuerdas (B0-E1-A1-D2-G2).
    Asigna notas MIDI ergonómicamente a las 5 cuerdas físicas y procesa
    la cadena completa de pastillas y electrónica Fender. */
class BassEngine
{
public:
    BassEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void noteOn (int midiNote, float velocity, const EngineParams& params, int forcedString = -1);
    void noteOff (int midiNote, const EngineParams& params);
    void setSustainPedal (bool down, const EngineParams& params);
    void setPitchBend (float semitones, const EngineParams& params);
    void allNotesOff();

    void renderBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                      const EngineParams& params, VisualState* visual = nullptr);

    int chooseStringForNote (int midiNote) const noexcept;
    const BassVoice& getVoice (int stringIdx) const noexcept { return voices[static_cast<size_t> (stringIdx)]; }

private:
    std::array<BassVoice, kNumStrings> voices;
    Electronics electronics;

    double sampleRate = 44100.0;
    float  pitchBendSemitones = 0.0f;
    bool   sustainDown = false;
    std::array<bool, kNumStrings> sustainedReleasePending {};
    int    lastFretPosition = 3; // Posición ergonómica de la mano izquierda en el mástil
};

} // namespace dkb
