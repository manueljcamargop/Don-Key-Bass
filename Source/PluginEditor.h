#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "ui/BassLookAndFeel.h"
#include "ui/BassCanvas.h"
#include <array>
#include <memory>

namespace dkb
{

class DonKeyBassAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit DonKeyBassAudioProcessorEditor (DonKeyBassAudioProcessor& proc);
    ~DonKeyBassAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider& s, juce::Label& lbl, const juce::String& name, bool bipolar = false);
    void setupLinearSlider (juce::Slider& s);
    void syncPlayStyleButtons();
    void syncPickupTypeButtons();
    void syncScaleButtons();
    void exportCurrentMidiPattern();

    DonKeyBassAudioProcessor& processor;
    BassLookAndFeel lnf;

    // Header: Presets y Reproductor de Patrones MIDI
    juce::ComboBox   presetBox;
    juce::ComboBox   patternBox;
    juce::ComboBox   keyBox;
    juce::Slider     bpmSlider;
    juce::TextButton playPatternBtn { "PLAY" };
    juce::TextButton syncHostBtn    { "SYNC" };
    juce::TextButton exportMidiBtn  { "EXP .MID" };

    // Componentes interactivos centrales
    BassHeroCanvas      bassHero;
    PickupPosTrack      pickupPosTrack;
    FingerPosTrack      fingerPosTrack;
    FretboardVisualizer fretboardVis;
    juce::MidiKeyboardComponent keyboard;

    // Sound Source (Finger / Pick + Attack / Buzz)
    juce::TextButton fingerBtn { "Finger" };
    juce::TextButton pickBtn   { "Pick" };
    juce::Slider     attackKnob, buzzKnob;
    juce::Label      attackLbl, buzzLbl;

    // Pickup Controls (Neck PU1 & Bridge PU2)
    juce::ComboBox   pu1TypeBox, pu2TypeBox;
    juce::Slider     pu1VolSlider, pu2VolSlider;
    juce::TextButton phaseBtn { "Phase" };

    // Finger/Pick sub-controls
    juce::Slider     muteSlider, relNoiseSlider;
    juce::Label      muteLbl, relNoiseLbl;

    // 9 Perillas principales (estilo diseño base)
    juce::Slider gainKnob, toneKnob, bassKnob, midKnob, trebleKnob, compKnob, driveKnob, panKnob, volumeKnob;
    juce::Label  gainLbl,  toneLbl,  bassLbl,  midLbl,  trebleLbl,  compLbl,  driveLbl,  panLbl,  volumeLbl;

    // Fila inferior de módulos (5-String/Amp, Round/Flat, Velocity, FX)
    juce::TextButton scale34Btn   { "34\"" };
    juce::TextButton scale35Btn   { "35\"" };
    juce::TextButton preampBtn    { "Active" };
    juce::ComboBox   ampModeBox;

    juce::Slider     stringAgeSlider;
    juce::Label      stringAgeLeftLbl, stringAgeRightLbl;

    juce::Slider     velSensSlider;
    juce::Label      velSensValLbl;

    juce::TextButton reverbBtn { "Reverb" };
    juce::TextButton chorusBtn { "Chorus" };

    // APVTS Attachments
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAtt> attGain, attTone, attBass, attMid, attTreble, attComp, attDrive, attPan, attVol;
    std::unique_ptr<SliderAtt> attAttack, attBuzz, attMute, attRelNoise, attStringAge, attVelSens, attPu1Vol, attPu2Vol;
    std::unique_ptr<ComboAtt>  attPu1Type, attPu2Type, attAmpMode;
    std::unique_ptr<ButtonAtt> attPreamp, attReverb, attChorus;

    std::unique_ptr<juce::FileChooser> midiFileChooser;

    // Caché de rectángulos de paneles para paint()
    juce::Rectangle<float> headerBounds, deckBounds;
    juce::Rectangle<float> soundSrcPanel, pickupPanel, fingerPosPanel;
    juce::Rectangle<float> knobsPanel, modePanel, stringsPanel, velocityPanel, fxPanel;
    juce::Rectangle<float> footerBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DonKeyBassAudioProcessorEditor)
};

} // namespace dkb
