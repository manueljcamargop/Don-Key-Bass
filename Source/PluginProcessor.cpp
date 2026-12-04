#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

namespace dkb
{

DonKeyBassAudioProcessor::DonKeyBassAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DON_KEY_BASS_STATE", createParameterLayout())
{
    pPlayStyle      = apvts.getRawParameterValue (param::playStyle);
    pPluckPos       = apvts.getRawParameterValue (param::pluckPos);
    pAttackHardness = apvts.getRawParameterValue (param::attackHardness);
    pFretBuzz       = apvts.getRawParameterValue (param::fretBuzz);
    pMuteDamp       = apvts.getRawParameterValue (param::muteDamp);
    pStringAge      = apvts.getRawParameterValue (param::stringAge);
    pScaleLength    = apvts.getRawParameterValue (param::scaleLength);
    pVelSens        = apvts.getRawParameterValue (param::velSens);
    pReleaseNoise   = apvts.getRawParameterValue (param::releaseNoise);

    pPu1Pos         = apvts.getRawParameterValue (param::pu1Pos);
    pPu1Type        = apvts.getRawParameterValue (param::pu1Type);
    pPu1Vol         = apvts.getRawParameterValue (param::pu1Vol);
    pPu2Pos         = apvts.getRawParameterValue (param::pu2Pos);
    pPu2Type        = apvts.getRawParameterValue (param::pu2Type);
    pPu2Vol         = apvts.getRawParameterValue (param::pu2Vol);
    pPuPhase        = apvts.getRawParameterValue (param::puPhase);

    pInputGain      = apvts.getRawParameterValue (param::inputGain);
    pTone           = apvts.getRawParameterValue (param::tone);
    pPreampOn       = apvts.getRawParameterValue (param::preampOn);
    pEqBass         = apvts.getRawParameterValue (param::eqBass);
    pEqMid          = apvts.getRawParameterValue (param::eqMid);
    pEqTreble       = apvts.getRawParameterValue (param::eqTreble);
    pComp           = apvts.getRawParameterValue (param::comp);
    pAmpMode        = apvts.getRawParameterValue (param::ampMode);
    pDrive          = apvts.getRawParameterValue (param::drive);
    pFxReverb       = apvts.getRawParameterValue (param::fxReverb);
    pFxChorus       = apvts.getRawParameterValue (param::fxChorus);
    pPan            = apvts.getRawParameterValue (param::pan);
    pOutputGain     = apvts.getRawParameterValue (param::outputGain);

    applyFactoryPreset (1, false); // Arranca en "Pop - Modern Studio Punch" o Jazz equilibrado
    applyFactoryPreset (0, true);
}

void DonKeyBassAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate.store (sampleRate, std::memory_order_relaxed);
    engine.prepare (sampleRate, samplesPerBlock);
    patternPlayer.prepare (sampleRate);
    keyboardState.reset();
}

void DonKeyBassAudioProcessor::releaseResources()
{
    engine.reset();
    patternPlayer.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool DonKeyBassAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& outSet = layouts.getMainOutputChannelSet();
    return outSet == juce::AudioChannelSet::mono()
        || outSet == juce::AudioChannelSet::stereo();
}
#endif

EngineParams DonKeyBassAudioProcessor::readEngineParams() const noexcept
{
    EngineParams ep;
    ep.playStyle      = static_cast<PlayStyle> (juce::roundToInt (pPlayStyle->load (std::memory_order_relaxed)));
    ep.pluckPosMm     = pPluckPos->load (std::memory_order_relaxed);
    ep.attackHardness = pAttackHardness->load (std::memory_order_relaxed);
    ep.fretBuzz       = pFretBuzz->load (std::memory_order_relaxed);
    ep.muteDamp       = pMuteDamp->load (std::memory_order_relaxed);
    ep.stringAge      = pStringAge->load (std::memory_order_relaxed);
    ep.scale35        = juce::roundToInt (pScaleLength->load (std::memory_order_relaxed)) > 0;
    ep.velSens        = pVelSens->load (std::memory_order_relaxed);
    ep.releaseNoise   = pReleaseNoise->load (std::memory_order_relaxed);

    ep.pu1PosMm       = pPu1Pos->load (std::memory_order_relaxed);
    ep.pu1Type        = static_cast<PickupType> (juce::roundToInt (pPu1Type->load (std::memory_order_relaxed)));
    ep.pu1Vol         = pPu1Vol->load (std::memory_order_relaxed);
    ep.pu2PosMm       = pPu2Pos->load (std::memory_order_relaxed);
    ep.pu2Type        = static_cast<PickupType> (juce::roundToInt (pPu2Type->load (std::memory_order_relaxed)));
    ep.pu2Vol         = pPu2Vol->load (std::memory_order_relaxed);
    ep.puOutOfPhase   = juce::roundToInt (pPuPhase->load (std::memory_order_relaxed)) > 0;

    ep.inputGainDb    = pInputGain->load (std::memory_order_relaxed);
    ep.tone           = pTone->load (std::memory_order_relaxed);
    ep.preampOn       = pPreampOn->load (std::memory_order_relaxed) >= 0.5f;
    ep.eqBassDb       = pEqBass->load (std::memory_order_relaxed);
    ep.eqMidDb        = pEqMid->load (std::memory_order_relaxed);
    ep.eqTrebleDb     = pEqTreble->load (std::memory_order_relaxed);
    ep.comp           = pComp->load (std::memory_order_relaxed);
    ep.ampMode        = static_cast<AmpMode> (juce::roundToInt (pAmpMode->load (std::memory_order_relaxed)));
    ep.drive          = pDrive->load (std::memory_order_relaxed);
    ep.fxReverb       = pFxReverb->load (std::memory_order_relaxed) >= 0.5f;
    ep.fxChorus       = pFxChorus->load (std::memory_order_relaxed) >= 0.5f;
    ep.pan            = pPan->load (std::memory_order_relaxed);
    ep.outputGainDb   = pOutputGain->load (std::memory_order_relaxed);
    return ep;
}

void DonKeyBassAudioProcessor::triggerUiStringPluck (int stringIndex, int fret, float velocity)
{
    const int s = std::clamp (stringIndex, 0, kNumStrings - 1);
    const int f = std::clamp (fret, 0, kMaxFrets);
    const int note = std::clamp (kOpenStringMidi[static_cast<size_t> (s)] + f, kMinMidiNote, kMaxMidiNote);

    const auto scope = uiFifo.write (1);
    if (scope.blockSize1 > 0)
        uiQueue[static_cast<size_t> (scope.startIndex1)] = { true, s, note, std::clamp (velocity, 0.1f, 1.0f) };
}

void DonKeyBassAudioProcessor::releaseUiStringPluck (int midiNote)
{
    const auto scope = uiFifo.write (1);
    if (scope.blockSize1 > 0)
        uiQueue[static_cast<size_t> (scope.startIndex1)] = { false, -1, midiNote, 0.0f };
}

void DonKeyBassAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const EngineParams ep = readEngineParams();

    // 1. Mezclar eventos del teclado virtual de la interfaz
    keyboardState.processNextMidiBuffer (midiMessages, 0, numSamples, true);

    // 2. Actualizar y renderizar reproductor de patrones MIDI por género
    patternPlayer.setPatternIndex (patternIdxReq.load (std::memory_order_relaxed));
    patternPlayer.setTransposeSemitones (patternTranspReq.load (std::memory_order_relaxed));
    patternPlayer.setInternalBpm (patternBpmReq.load (std::memory_order_relaxed));
    patternPlayer.setSyncToHost (patternSyncReq.load (std::memory_order_relaxed));
    patternPlayer.setPlaying (patternPlayReq.load (std::memory_order_relaxed));

    double hostBpm = 120.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpmOpt = pos->getBpm())
                hostBpm = *bpmOpt;
            hostPlaying = pos->getIsPlaying();
        }
    }
    patternPlayer.processBlock (midiMessages, numSamples, hostBpm, hostPlaying);

    // 3. Procesar pulsaciones directas sobre el bajo / diapasón de la UI
    {
        const int ready = uiFifo.getNumReady();
        if (ready > 0)
        {
            const auto scope = uiFifo.read (ready);
            auto handleEv = [&] (const UiPluckEvent& ev)
            {
                if (ev.isNoteOn)
                    engine.noteOn (ev.midiNote, ev.velocity, ep, ev.stringIndex);
                else
                    engine.noteOff (ev.midiNote, ep);
            };
            for (int i = 0; i < scope.blockSize1; ++i)
                handleEv (uiQueue[static_cast<size_t> (scope.startIndex1 + i)]);
            for (int i = 0; i < scope.blockSize2; ++i)
                handleEv (uiQueue[static_cast<size_t> (scope.startIndex2 + i)]);
        }
    }

    // 4. Renderizado sample-accurate por segmentos entre eventos MIDI
    int currentSample = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventSample = std::clamp (metadata.samplePosition, currentSample, numSamples);
        if (eventSample > currentSample)
        {
            engine.renderBlock (buffer, currentSample, eventSample - currentSample, ep, &visualState);
            currentSample = eventSample;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), ep);
        }
        else if (msg.isNoteOff())
        {
            engine.noteOff (msg.getNoteNumber(), ep);
        }
        else if (msg.isSustainPedalOn())
        {
            engine.setSustainPedal (true, ep);
        }
        else if (msg.isSustainPedalOff())
        {
            engine.setSustainPedal (false, ep);
        }
        else if (msg.isPitchWheel())
        {
            const float norm = (static_cast<float> (msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            engine.setPitchBend (norm * 2.0f, ep);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine.allNotesOff();
        }
    }

    if (currentSample < numSamples)
        engine.renderBlock (buffer, currentSample, numSamples - currentSample, ep, &visualState);
}

int DonKeyBassAudioProcessor::getNumPrograms()
{
    return static_cast<int> (getFactoryPresets().size());
}

void DonKeyBassAudioProcessor::setCurrentProgram (int index)
{
    applyFactoryPreset (index, false);
}

const juce::String DonKeyBassAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void DonKeyBassAudioProcessor::applyFactoryPreset (int index, bool alsoSelectRecommendedPattern)
{
    const auto& presets = getFactoryPresets();
    const int idx = std::clamp (index, 0, static_cast<int> (presets.size()) - 1);
    const auto& preset = presets[static_cast<size_t> (idx)];
    const auto& ep = preset.params;

    auto setParam = [this] (const char* id, float plainVal)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
    };

    setParam (param::playStyle,      static_cast<float> (static_cast<int> (ep.playStyle)));
    setParam (param::pluckPos,       ep.pluckPosMm);
    setParam (param::attackHardness, ep.attackHardness);
    setParam (param::fretBuzz,       ep.fretBuzz);
    setParam (param::muteDamp,       ep.muteDamp);
    setParam (param::stringAge,      ep.stringAge);
    setParam (param::scaleLength,    ep.scale35 ? 1.0f : 0.0f);
    setParam (param::velSens,        ep.velSens);
    setParam (param::releaseNoise,   ep.releaseNoise);

    setParam (param::pu1Pos,         ep.pu1PosMm);
    setParam (param::pu1Type,        static_cast<float> (static_cast<int> (ep.pu1Type)));
    setParam (param::pu1Vol,         ep.pu1Vol);
    setParam (param::pu2Pos,         ep.pu2PosMm);
    setParam (param::pu2Type,        static_cast<float> (static_cast<int> (ep.pu2Type)));
    setParam (param::pu2Vol,         ep.pu2Vol);
    setParam (param::puPhase,        ep.puOutOfPhase ? 1.0f : 0.0f);

    setParam (param::inputGain,      ep.inputGainDb);
    setParam (param::tone,           ep.tone);
    setParam (param::preampOn,       ep.preampOn ? 1.0f : 0.0f);
    setParam (param::eqBass,         ep.eqBassDb);
    setParam (param::eqMid,          ep.eqMidDb);
    setParam (param::eqTreble,       ep.eqTrebleDb);
    setParam (param::comp,           ep.comp);
    setParam (param::ampMode,        static_cast<float> (static_cast<int> (ep.ampMode)));
    setParam (param::drive,          ep.drive);
    setParam (param::fxReverb,       ep.fxReverb ? 1.0f : 0.0f);
    setParam (param::fxChorus,       ep.fxChorus ? 1.0f : 0.0f);
    setParam (param::pan,            ep.pan);
    setParam (param::outputGain,     ep.outputGainDb);

    currentPresetIndex.store (idx, std::memory_order_relaxed);

    if (alsoSelectRecommendedPattern)
    {
        const auto& pats = getBassPatterns();
        const int pIdx = std::clamp (preset.recommendedPatternIndex, 0, static_cast<int> (pats.size()) - 1);
        patternIdxReq.store (pIdx, std::memory_order_relaxed);
        patternBpmReq.store (pats[static_cast<size_t> (pIdx)].defaultBpm, std::memory_order_relaxed);
    }
}

void DonKeyBassAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex.load (std::memory_order_relaxed), nullptr);
    state.setProperty ("patternIndex", patternIdxReq.load (std::memory_order_relaxed), nullptr);
    state.setProperty ("patternTranspose", patternTranspReq.load (std::memory_order_relaxed), nullptr);
    state.setProperty ("patternBpm", patternBpmReq.load (std::memory_order_relaxed), nullptr);
    state.setProperty ("patternSync", patternSyncReq.load (std::memory_order_relaxed), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DonKeyBassAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (tree);
            currentPresetIndex.store (static_cast<int> (tree.getProperty ("presetIndex", 0)), std::memory_order_relaxed);
            patternIdxReq.store (static_cast<int> (tree.getProperty ("patternIndex", 0)), std::memory_order_relaxed);
            patternTranspReq.store (static_cast<int> (tree.getProperty ("patternTranspose", 0)), std::memory_order_relaxed);
            patternBpmReq.store (static_cast<double> (tree.getProperty ("patternBpm", 124.0)), std::memory_order_relaxed);
            patternSyncReq.store (static_cast<bool> (tree.getProperty ("patternSync", false)), std::memory_order_relaxed);

            // Sincronizar todos los parámetros con el EditController VST3 (evita desfases en bool/choice)
            for (auto* p : getParameters())
                if (p != nullptr)
                    p->sendValueChangedMessageToListeners (p->getValue());
        }
    }
}

juce::AudioProcessorEditor* DonKeyBassAudioProcessor::createEditor()
{
    return new DonKeyBassAudioProcessorEditor (*this);
}

} // namespace dkb

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new dkb::DonKeyBassAudioProcessor();
}
