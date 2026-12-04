#include "BassEngine.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

BassEngine::BassEngine()
    : voices { BassVoice (0), BassVoice (1), BassVoice (2), BassVoice (3), BassVoice (4) }
{
    sustainedReleasePending.fill (false);
}

void BassEngine::prepare (double sr, int maxBlockSize)
{
    sampleRate = std::max (22050.0, sr);
    for (auto& v : voices)
        v.prepare (sampleRate);
    electronics.prepare (sampleRate, maxBlockSize);
}

void BassEngine::reset()
{
    for (auto& v : voices)
        v.reset();
    electronics.reset();
    sustainedReleasePending.fill (false);
    sustainDown = false;
    pitchBendSemitones = 0.0f;
    lastFretPosition = 3;
}

void BassEngine::allNotesOff()
{
    for (auto& v : voices)
        v.reset();
    sustainedReleasePending.fill (false);
}

int BassEngine::chooseStringForNote (int midiNote) const noexcept
{
    const int clamped = std::clamp (midiNote, kMinMidiNote, kMaxMidiNote);
    int bestString = 0;
    float bestScore = 1.0e9f;

    for (int s = 0; s < kNumStrings; ++s)
    {
        const int fret = clamped - kOpenStringMidi[static_cast<size_t> (s)];
        if (fret < 0 || fret > kMaxFrets)
            continue;

        // Coste ergonómico: preferir trastes bajos/medios (0..12), cercanía a la mano izquierda
        // y cuerdas libres (no ocupadas actualmente por otra nota mantenida).
        float score = 0.0f;

        if (fret == 0)
            score += 1.2f; // Cuerda al aire muy natural
        else
            score += static_cast<float> (std::abs (fret - lastFretPosition)) * 1.15f;

        // Penalizar trastes muy agudos cuando existe alternativa más cómoda en cuerda superior
        if (fret > 12)
            score += static_cast<float> (fret - 12) * 2.4f;
        else if (fret > 7)
            score += static_cast<float> (fret - 7) * 0.65f;

        // Preferir no cortar una cuerda que está sonando activamente con otra nota distinta
        const auto& v = voices[static_cast<size_t> (s)];
        if (v.isHeld() && v.getMidiNote() != clamped)
            score += 9.0f;
        else if (v.isActive() && v.getMidiNote() != clamped)
            score += 2.0f;

        if (score < bestScore)
        {
            bestScore = score;
            bestString = s;
        }
    }

    return bestString;
}

void BassEngine::noteOn (int midiNote, float velocity, const EngineParams& params, int forcedString)
{
    if (midiNote < kMinMidiNote || midiNote > kMaxMidiNote)
        return;

    int stringIdx = (forcedString >= 0 && forcedString < kNumStrings)
                        ? forcedString
                        : chooseStringForNote (midiNote);

    // Verificar que la cuerda forzada realmente puede tocar esa nota
    const int checkFret = midiNote - kOpenStringMidi[static_cast<size_t> (stringIdx)];
    if (checkFret < 0 || checkFret > kMaxFrets)
        stringIdx = chooseStringForNote (midiNote);

    // Aplicar curva de sensibilidad de velocidad (VELOCITY)
    const float shapedVel = std::clamp ((1.0f - params.velSens) * 0.78f + params.velSens * velocity, 0.08f, 1.0f);

    voices[static_cast<size_t> (stringIdx)].triggerNote (midiNote, shapedVel, params, pitchBendSemitones);
    sustainedReleasePending[static_cast<size_t> (stringIdx)] = false;

    const int fret = voices[static_cast<size_t> (stringIdx)].getFret();
    if (fret > 0)
        lastFretPosition = std::clamp (fret, 1, 15);
}

void BassEngine::noteOff (int midiNote, const EngineParams& params)
{
    for (int s = 0; s < kNumStrings; ++s)
    {
        auto& v = voices[static_cast<size_t> (s)];
        if (v.isHeld() && v.getMidiNote() == midiNote)
        {
            if (sustainDown)
                sustainedReleasePending[static_cast<size_t> (s)] = true;
            else
                v.releaseNote (params);
        }
    }
}

void BassEngine::setSustainPedal (bool down, const EngineParams& params)
{
    if (sustainDown == down)
        return;

    sustainDown = down;
    if (! sustainDown)
    {
        for (int s = 0; s < kNumStrings; ++s)
        {
            if (sustainedReleasePending[static_cast<size_t> (s)])
            {
                voices[static_cast<size_t> (s)].releaseNote (params);
                sustainedReleasePending[static_cast<size_t> (s)] = false;
            }
        }
    }
}

void BassEngine::setPitchBend (float semitones, const EngineParams& params)
{
    pitchBendSemitones = semitones;
    for (auto& v : voices)
        v.setPitchBend (semitones, params);
}

void BassEngine::renderBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                              const EngineParams& params, VisualState* visual)
{
    if (numSamples <= 0)
        return;

    for (auto& v : voices)
        v.updateParameters (params);

    electronics.updateCoefficients (params);

    const int numChannels = buffer.getNumChannels();
    float* outL = (numChannels > 0) ? buffer.getWritePointer (0, startSample) : nullptr;
    float* outR = (numChannels > 1) ? buffer.getWritePointer (1, startSample) : outL;

    float peakL = 0.0f;
    float peakR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float pu1Sum = 0.0f;
        float pu2Sum = 0.0f;
        float acSum  = 0.0f;

        for (auto& v : voices)
        {
            if (v.isActive())
            {
                const StringOutput so = v.processSample (params);
                pu1Sum += so.pickup1;
                pu2Sum += so.pickup2;
                acSum  += so.acoustic;
            }
        }

        float l = 0.0f;
        float r = 0.0f;
        electronics.processSample (pu1Sum, pu2Sum, acSum, params, l, r);

        if (outL != nullptr) outL[i] += l;
        if (outR != nullptr && outR != outL) outR[i] += r;

        peakL = std::max (peakL, std::abs (l));
        peakR = std::max (peakR, std::abs (r));
    }

    if (visual != nullptr)
    {
        int loudestString = -1;
        float loudestEnv = 0.02f;

        for (int s = 0; s < kNumStrings; ++s)
        {
            const auto& v = voices[static_cast<size_t> (s)];
            const float env = v.getEnvelope();
            visual->stringEnv[static_cast<size_t> (s)].store (env, std::memory_order_relaxed);
            visual->stringFret[static_cast<size_t> (s)].store (v.isActive() ? v.getFret() : -1, std::memory_order_relaxed);
            visual->stringMidi[static_cast<size_t> (s)].store (v.isActive() ? v.getMidiNote() : -1, std::memory_order_relaxed);

            if (v.isActive() && env > loudestEnv)
            {
                loudestEnv = env;
                loudestString = s;
            }
        }

        if (loudestString >= 0)
        {
            visual->lastString.store (loudestString, std::memory_order_relaxed);
            visual->lastMidi.store (voices[static_cast<size_t> (loudestString)].getMidiNote(), std::memory_order_relaxed);
        }

        const float prevL = visual->meterLeft.load (std::memory_order_relaxed);
        const float prevR = visual->meterRight.load (std::memory_order_relaxed);
        visual->meterLeft.store  (std::max (peakL, prevL * 0.86f), std::memory_order_relaxed);
        visual->meterRight.store (std::max (peakR, prevR * 0.86f), std::memory_order_relaxed);
    }
}

} // namespace dkb
