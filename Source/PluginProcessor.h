#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Parameters.h"
#include "dsp/BassEngine.h"
#include "midi/MidiPatternLibrary.h"
#include <array>
#include <atomic>

namespace dkb
{

class DonKeyBassAudioProcessor : public juce::AudioProcessor
{
public:
    DonKeyBassAudioProcessor();
    ~DonKeyBassAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Don-Key Bass"; }

    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex.load (std::memory_order_relaxed); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Acceso para la interfaz y pruebas
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const VisualState& getVisualState() const noexcept      { return visualState; }
    juce::MidiKeyboardState& getKeyboardState() noexcept    { return keyboardState; }

    EngineParams readEngineParams() const noexcept;
    void applyFactoryPreset (int index, bool alsoSelectRecommendedPattern = false);

    // Audición directa desde el bajo o diapasón de la UI (thread-safe)
    void triggerUiStringPluck (int stringIndex, int fret, float velocity = 0.85f);
    void releaseUiStringPluck (int midiNote);

    // Control del reproductor de patrones MIDI por género (thread-safe)
    void setPatternPlaying (bool playing)          { patternPlayReq.store (playing, std::memory_order_relaxed); }
    bool isPatternPlaying() const noexcept         { return patternPlayReq.load (std::memory_order_relaxed); }
    void setPatternIndex (int idx)                 { patternIdxReq.store (idx, std::memory_order_relaxed); }
    int  getPatternIndex() const noexcept          { return patternIdxReq.load (std::memory_order_relaxed); }
    void setPatternTranspose (int semi)            { patternTranspReq.store (semi, std::memory_order_relaxed); }
    int  getPatternTranspose() const noexcept      { return patternTranspReq.load (std::memory_order_relaxed); }
    void setPatternBpm (double bpm)                { patternBpmReq.store (bpm, std::memory_order_relaxed); }
    double getPatternBpm() const noexcept          { return patternBpmReq.load (std::memory_order_relaxed); }
    void setPatternSyncToHost (bool sync)          { patternSyncReq.store (sync, std::memory_order_relaxed); }
    bool isPatternSyncToHost() const noexcept      { return patternSyncReq.load (std::memory_order_relaxed); }

    double getCurrentSampleRate() const noexcept   { return currentSampleRate.load (std::memory_order_relaxed); }

private:
    struct UiPluckEvent
    {
        bool  isNoteOn    = true;
        int   stringIndex = -1;
        int   midiNote    = 28;
        float velocity    = 0.85f;
    };

    juce::AudioProcessorValueTreeState apvts;
    BassEngine engine;
    VisualState visualState;
    juce::MidiKeyboardState keyboardState;
    MidiPatternPlayer patternPlayer;

    // Punteros rápidos a parámetros atómicos
    std::atomic<float>* pPlayStyle      = nullptr;
    std::atomic<float>* pPluckPos       = nullptr;
    std::atomic<float>* pAttackHardness = nullptr;
    std::atomic<float>* pFretBuzz       = nullptr;
    std::atomic<float>* pMuteDamp       = nullptr;
    std::atomic<float>* pStringAge      = nullptr;
    std::atomic<float>* pScaleLength    = nullptr;
    std::atomic<float>* pVelSens        = nullptr;
    std::atomic<float>* pReleaseNoise   = nullptr;

    std::atomic<float>* pPu1Pos         = nullptr;
    std::atomic<float>* pPu1Type        = nullptr;
    std::atomic<float>* pPu1Vol         = nullptr;
    std::atomic<float>* pPu2Pos         = nullptr;
    std::atomic<float>* pPu2Type        = nullptr;
    std::atomic<float>* pPu2Vol         = nullptr;
    std::atomic<float>* pPuPhase        = nullptr;

    std::atomic<float>* pInputGain      = nullptr;
    std::atomic<float>* pTone           = nullptr;
    std::atomic<float>* pPreampOn       = nullptr;
    std::atomic<float>* pEqBass         = nullptr;
    std::atomic<float>* pEqMid          = nullptr;
    std::atomic<float>* pEqTreble       = nullptr;
    std::atomic<float>* pComp           = nullptr;
    std::atomic<float>* pAmpMode        = nullptr;
    std::atomic<float>* pDrive          = nullptr;
    std::atomic<float>* pFxReverb       = nullptr;
    std::atomic<float>* pFxChorus       = nullptr;
    std::atomic<float>* pPan            = nullptr;
    std::atomic<float>* pOutputGain     = nullptr;

    // Cola lock-free para eventos de clic directo en las cuerdas de la UI
    static constexpr int kUiQueueSize = 32;
    juce::AbstractFifo uiFifo { kUiQueueSize };
    std::array<UiPluckEvent, kUiQueueSize> uiQueue {};

    // Controles atómicos del reproductor de patrones
    std::atomic<int>    currentPresetIndex { 0 };
    std::atomic<bool>   patternPlayReq     { false };
    std::atomic<int>    patternIdxReq      { 0 };
    std::atomic<int>    patternTranspReq   { 0 };
    std::atomic<double> patternBpmReq      { 124.0 };
    std::atomic<bool>   patternSyncReq     { false };
    std::atomic<double> currentSampleRate  { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DonKeyBassAudioProcessor)
};

} // namespace dkb
