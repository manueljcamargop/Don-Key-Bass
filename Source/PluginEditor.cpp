#include "PluginEditor.h"
#include "ui/Theme.h"
#include "midi/MidiPatternLibrary.h"

namespace dkb
{

DonKeyBassAudioProcessorEditor::DonKeyBassAudioProcessorEditor (DonKeyBassAudioProcessor& proc)
    : AudioProcessorEditor (&proc),
      processor (proc),
      bassHero (proc),
      pickupPosTrack (proc),
      fingerPosTrack (proc),
      fretboardVis (proc),
      keyboard (proc.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    // ---- Header: Presets por género ----
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.applyFactoryPreset (idx, true);
            const int recPat = processor.getPatternIndex();
            patternBox.setSelectedId (recPat + 1, juce::dontSendNotification);
            bpmSlider.setValue (processor.getPatternBpm(), juce::dontSendNotification);
            syncPlayStyleButtons();
            syncScaleButtons();
            repaint();
        }
    };
    addAndMakeVisible (presetBox);

    // ---- Header: Reproductor de Patrones MIDI por género ----
    const auto& patterns = getBassPatterns();
    for (int i = 0; i < static_cast<int> (patterns.size()); ++i)
        patternBox.addItem (patterns[static_cast<size_t> (i)].name, i + 1);
    patternBox.setSelectedId (processor.getPatternIndex() + 1, juce::dontSendNotification);
    patternBox.onChange = [this]
    {
        const int idx = patternBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.setPatternIndex (idx);
            const auto& pats = getBassPatterns();
            const double defBpm = pats[static_cast<size_t> (idx)].defaultBpm;
            processor.setPatternBpm (defBpm);
            bpmSlider.setValue (defBpm, juce::dontSendNotification);
        }
    };
    addAndMakeVisible (patternBox);

    static const char* keyNames[12] = { "Key 0", "+1", "+2", "+3", "+4", "+5", "+6", "-5", "-4", "-3", "-2", "-1" };
    static const int   keySemi[12]  = { 0, 1, 2, 3, 4, 5, 6, -5, -4, -3, -2, -1 };
    for (int i = 0; i < 12; ++i)
        keyBox.addItem (keyNames[i], i + 1);
    keyBox.setSelectedId (1, juce::dontSendNotification);
    keyBox.onChange = [this]
    {
        const int idx = std::clamp (keyBox.getSelectedId() - 1, 0, 11);
        processor.setPatternTranspose (keySemi[idx]);
    };
    addAndMakeVisible (keyBox);

    bpmSlider.setSliderStyle (juce::Slider::LinearBar);
    bpmSlider.setRange (55.0, 200.0, 1.0);
    bpmSlider.setTextValueSuffix (" BPM");
    bpmSlider.setValue (processor.getPatternBpm(), juce::dontSendNotification);
    bpmSlider.setColour (juce::Slider::trackColourId, theme::col::amberDim.withAlpha (0.55f));
    bpmSlider.setColour (juce::Slider::textBoxTextColourId, theme::col::amberBright);
    bpmSlider.setColour (juce::Slider::textBoxOutlineColourId, theme::col::panelBorder);
    bpmSlider.onValueChange = [this] { processor.setPatternBpm (bpmSlider.getValue()); };
    addAndMakeVisible (bpmSlider);

    playPatternBtn.setClickingTogglesState (true);
    playPatternBtn.setToggleState (processor.isPatternPlaying(), juce::dontSendNotification);
    playPatternBtn.onClick = [this]
    {
        const bool play = playPatternBtn.getToggleState();
        processor.setPatternPlaying (play);
        playPatternBtn.setButtonText (play ? "STOP" : "PLAY");
    };
    addAndMakeVisible (playPatternBtn);

    syncHostBtn.setClickingTogglesState (true);
    syncHostBtn.setToggleState (processor.isPatternSyncToHost(), juce::dontSendNotification);
    syncHostBtn.setTooltip ("Sincronizar el patrón MIDI con el transporte y tempo del DAW");
    syncHostBtn.onClick = [this] { processor.setPatternSyncToHost (syncHostBtn.getToggleState()); };
    addAndMakeVisible (syncHostBtn);

    exportMidiBtn.setTooltip ("Exportar el patrón MIDI actual como archivo .mid estándar");
    exportMidiBtn.onClick = [this] { exportCurrentMidiPattern(); };
    addAndMakeVisible (exportMidiBtn);

    // ---- Componentes visuales principales ----
    addAndMakeVisible (bassHero);
    addAndMakeVisible (pickupPosTrack);
    addAndMakeVisible (fingerPosTrack);
    addAndMakeVisible (fretboardVis);

    // Teclado inferior estilizado (B0..E3)
    keyboard.setAvailableRange (kMinMidiNote, 56); // B0..G#3
    keyboard.setLowestVisibleKey (kMinMidiNote);
    keyboard.setKeyWidth (20.5f);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId,          juce::Colour (0xffe6e3dc));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId,          juce::Colour (0xff19191d));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId,   juce::Colour (0xff2b2b30));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, theme::col::amber.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId,     theme::col::amber);
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId,          theme::col::amberDim);
    addAndMakeVisible (keyboard);

    // ---- Sound Source: Finger / Pick ----
    fingerBtn.setClickingTogglesState (false);
    pickBtn.setClickingTogglesState (false);
    fingerBtn.onClick = [this]
    {
        if (auto* p = processor.getAPVTS().getParameter (param::playStyle))
            p->setValueNotifyingHost (0.0f);
        syncPlayStyleButtons();
    };
    pickBtn.onClick = [this]
    {
        if (auto* p = processor.getAPVTS().getParameter (param::playStyle))
            p->setValueNotifyingHost (1.0f);
        syncPlayStyleButtons();
    };
    addAndMakeVisible (fingerBtn);
    addAndMakeVisible (pickBtn);

    setupKnob (attackKnob, attackLbl, "ATTACK", false);
    setupKnob (buzzKnob,   buzzLbl,   "BUZZ",   false);

    // ---- Pickups (Neck PU1 & Bridge PU2) ----
    pu1TypeBox.addItemList ({ "Neck: J", "Neck: P", "Neck: H" }, 1);
    pu2TypeBox.addItemList ({ "Bridge: J", "Bridge: P", "Bridge: H" }, 1);
    addAndMakeVisible (pu1TypeBox);
    addAndMakeVisible (pu2TypeBox);

    setupLinearSlider (pu1VolSlider);
    setupLinearSlider (pu2VolSlider);
    pu1VolSlider.setTooltip ("Volumen pastilla Neck (PU1)");
    pu2VolSlider.setTooltip ("Volumen pastilla Bridge (PU2)");

    phaseBtn.setClickingTogglesState (true);
    phaseBtn.onClick = [this]
    {
        if (auto* p = processor.getAPVTS().getParameter (param::puPhase))
            p->setValueNotifyingHost (phaseBtn.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (phaseBtn);

    // ---- Finger/Pick Pos extras (Palm Mute & Release Noise) ----
    setupLinearSlider (muteSlider);
    setupLinearSlider (relNoiseSlider);
    muteLbl.setText ("MUTE", juce::dontSendNotification);
    muteLbl.setFont (theme::makeFont (9.0f, true));
    muteLbl.setColour (juce::Label::textColourId, theme::col::textDim);
    addAndMakeVisible (muteLbl);

    relNoiseLbl.setText ("NOISE", juce::dontSendNotification);
    relNoiseLbl.setFont (theme::makeFont (9.0f, true));
    relNoiseLbl.setColour (juce::Label::textColourId, theme::col::textDim);
    addAndMakeVisible (relNoiseLbl);

    // ---- 9 Perillas principales (GAIN, TONE, BASS, MID, TREBLE, COMP, DRIVE, PAN, VOLUME) ----
    setupKnob (gainKnob,   gainLbl,   "GAIN",   true);
    setupKnob (toneKnob,   toneLbl,   "TONE",   false);
    setupKnob (bassKnob,   bassLbl,   "BASS",   true);
    setupKnob (midKnob,    midLbl,    "MID",    true);
    setupKnob (trebleKnob, trebleLbl, "TREBLE", true);
    setupKnob (compKnob,   compLbl,   "COMP",   false);
    setupKnob (driveKnob,  driveLbl,  "DRIVE",  false);
    setupKnob (panKnob,    panLbl,    "PAN",    true);
    setupKnob (volumeKnob, volumeLbl, "VOLUME", true);

    // ---- Módulos fila inferior ----
    scale34Btn.onClick = [this]
    {
        if (auto* p = processor.getAPVTS().getParameter (param::scaleLength))
            p->setValueNotifyingHost (0.0f);
        syncScaleButtons();
    };
    scale35Btn.onClick = [this]
    {
        if (auto* p = processor.getAPVTS().getParameter (param::scaleLength))
            p->setValueNotifyingHost (1.0f);
        syncScaleButtons();
    };
    addAndMakeVisible (scale34Btn);
    addAndMakeVisible (scale35Btn);

    preampBtn.setClickingTogglesState (true);
    preampBtn.setTooltip ("Preamp activo Fender Deluxe 18V");
    addAndMakeVisible (preampBtn);

    ampModeBox.addItemList ({ "Direct DI", "Fender 4x10", "Vintage 1x15" }, 1);
    addAndMakeVisible (ampModeBox);

    setupLinearSlider (stringAgeSlider);
    stringAgeLeftLbl.setText ("Rounds", juce::dontSendNotification);
    stringAgeLeftLbl.setFont (theme::makeFont (9.5f, false));
    stringAgeLeftLbl.setColour (juce::Label::textColourId, theme::col::textDim);
    addAndMakeVisible (stringAgeLeftLbl);

    stringAgeRightLbl.setText ("Flats", juce::dontSendNotification);
    stringAgeRightLbl.setFont (theme::makeFont (9.5f, false));
    stringAgeRightLbl.setColour (juce::Label::textColourId, theme::col::textDim);
    stringAgeRightLbl.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (stringAgeRightLbl);

    setupLinearSlider (velSensSlider);
    velSensValLbl.setText ("Dynamics", juce::dontSendNotification);
    velSensValLbl.setFont (theme::makeFont (9.5f, false));
    velSensValLbl.setColour (juce::Label::textColourId, theme::col::textDim);
    velSensValLbl.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (velSensValLbl);

    reverbBtn.setClickingTogglesState (true);
    chorusBtn.setClickingTogglesState (true);
    addAndMakeVisible (reverbBtn);
    addAndMakeVisible (chorusBtn);

    // ---- Vincular APVTS ----
    auto& apvts = processor.getAPVTS();
    attGain      = std::make_unique<SliderAtt> (apvts, param::inputGain,      gainKnob);
    attTone      = std::make_unique<SliderAtt> (apvts, param::tone,           toneKnob);
    attBass      = std::make_unique<SliderAtt> (apvts, param::eqBass,         bassKnob);
    attMid       = std::make_unique<SliderAtt> (apvts, param::eqMid,          midKnob);
    attTreble    = std::make_unique<SliderAtt> (apvts, param::eqTreble,       trebleKnob);
    attComp      = std::make_unique<SliderAtt> (apvts, param::comp,           compKnob);
    attDrive     = std::make_unique<SliderAtt> (apvts, param::drive,          driveKnob);
    attPan       = std::make_unique<SliderAtt> (apvts, param::pan,            panKnob);
    attVol       = std::make_unique<SliderAtt> (apvts, param::outputGain,     volumeKnob);

    attAttack    = std::make_unique<SliderAtt> (apvts, param::attackHardness, attackKnob);
    attBuzz      = std::make_unique<SliderAtt> (apvts, param::fretBuzz,       buzzKnob);
    attMute      = std::make_unique<SliderAtt> (apvts, param::muteDamp,       muteSlider);
    attRelNoise  = std::make_unique<SliderAtt> (apvts, param::releaseNoise,   relNoiseSlider);
    attStringAge = std::make_unique<SliderAtt> (apvts, param::stringAge,      stringAgeSlider);
    attVelSens   = std::make_unique<SliderAtt> (apvts, param::velSens,        velSensSlider);
    attPu1Vol    = std::make_unique<SliderAtt> (apvts, param::pu1Vol,         pu1VolSlider);
    attPu2Vol    = std::make_unique<SliderAtt> (apvts, param::pu2Vol,         pu2VolSlider);

    attPu1Type   = std::make_unique<ComboAtt>  (apvts, param::pu1Type,        pu1TypeBox);
    attPu2Type   = std::make_unique<ComboAtt>  (apvts, param::pu2Type,        pu2TypeBox);
    attAmpMode   = std::make_unique<ComboAtt>  (apvts, param::ampMode,        ampModeBox);

    attPreamp    = std::make_unique<ButtonAtt> (apvts, param::preampOn,       preampBtn);
    attReverb    = std::make_unique<ButtonAtt> (apvts, param::fxReverb,       reverbBtn);
    attChorus    = std::make_unique<ButtonAtt> (apvts, param::fxChorus,       chorusBtn);

    syncPlayStyleButtons();
    syncPickupTypeButtons();
    syncScaleButtons();

    setResizable (true, true);
    setResizeLimits (960, 650, 1440, 960);
    setSize (1080, 710);

    startTimerHz (30);
}

DonKeyBassAudioProcessorEditor::~DonKeyBassAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DonKeyBassAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& lbl,
                                                const juce::String& name, bool bipolar)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    s.getProperties().set (BassLookAndFeel::bipolarProperty, bipolar);
    addAndMakeVisible (s);

    lbl.setText (name, juce::dontSendNotification);
    lbl.setFont (theme::makeFont (9.5f, true));
    lbl.setColour (juce::Label::textColourId, theme::col::text);
    lbl.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (lbl);
}

void DonKeyBassAudioProcessorEditor::setupLinearSlider (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
}

void DonKeyBassAudioProcessorEditor::syncPlayStyleButtons()
{
    const auto ep = processor.readEngineParams();
    fingerBtn.setToggleState (ep.playStyle == PlayStyle::Finger, juce::dontSendNotification);
    pickBtn.setToggleState   (ep.playStyle == PlayStyle::Pick,   juce::dontSendNotification);
}

void DonKeyBassAudioProcessorEditor::syncPickupTypeButtons()
{
    const auto ep = processor.readEngineParams();
    phaseBtn.setToggleState (ep.puOutOfPhase, juce::dontSendNotification);
}

void DonKeyBassAudioProcessorEditor::syncScaleButtons()
{
    const auto ep = processor.readEngineParams();
    scale34Btn.setToggleState (! ep.scale35, juce::dontSendNotification);
    scale35Btn.setToggleState (ep.scale35,   juce::dontSendNotification);
}

void DonKeyBassAudioProcessorEditor::exportCurrentMidiPattern()
{
    const int patIdx = processor.getPatternIndex();
    const auto& pats = getBassPatterns();
    const auto& pat  = pats[static_cast<size_t> (std::clamp (patIdx, 0, static_cast<int> (pats.size()) - 1))];

    juce::String safeName = juce::String (pat.name).replaceCharacters (" /\\:*?\"<>|", "----------") + ".mid";
    auto defaultDir = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);

    midiFileChooser = std::make_unique<juce::FileChooser> (
        "Exportar Patrón MIDI de Bajo (.mid)", defaultDir.getChildFile (safeName), "*.mid");

    midiFileChooser->launchAsync (
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, patIdx] (const juce::FileChooser& fc)
        {
            const auto target = fc.getResult();
            if (target != juce::File())
                exportPatternToMidiFile (patIdx, processor.getPatternTranspose(), processor.getPatternBpm(), target);
        });
}

void DonKeyBassAudioProcessorEditor::timerCallback()
{
    syncPlayStyleButtons();
    syncPickupTypeButtons();
    syncScaleButtons();

    bassHero.advanceAnimation();
    bassHero.repaint();
    pickupPosTrack.repaint();
    fingerPosTrack.repaint();
    fretboardVis.repaint();
    repaint (footerBounds.toNearestInt());
}

void DonKeyBassAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::col::windowBg);

    // ---- Barra superior (Título + Open Source / Free + etiquetas) ----
    g.setColour (theme::col::headerBg);
    g.fillRect (headerBounds);
    g.setColour (theme::col::divider);
    g.drawLine (headerBounds.getX(), headerBounds.getBottom(), headerBounds.getRight(), headerBounds.getBottom(), 1.5f);

    // Título principal estilo F-BASS 5 VST3 / Don-Key Bass
    g.setFont (theme::makeFont (20.0f, true));
    g.setColour (theme::col::textStrong);
    g.drawText ("DON-KEY BASS", headerBounds.getX() + 14.0f, headerBounds.getY() + 4.0f, 162.0f, 24.0f,
                juce::Justification::centredLeft, false);

    g.setFont (theme::makeFont (9.5f, true));
    g.setColour (theme::col::amber);
    g.drawText ("F-BASS 5 VST3 | PHYSICAL MODEL", headerBounds.getX() + 14.0f, headerBounds.getY() + 27.0f, 180.0f, 14.0f,
                juce::Justification::centredLeft, false);

    // Etiquetas sutiles sobre combos del header
    g.setFont (theme::makeFont (8.5f, true));
    g.setColour (theme::col::textDim);
    g.drawText ("PRESET (GENRE)", presetBox.getX(), headerBounds.getY() + 2.0f, 120.0f, 11.0f,
                juce::Justification::centredLeft, false);
    g.drawText ("MIDI GROOVE PATTERNS", patternBox.getX(), headerBounds.getY() + 2.0f, 160.0f, 11.0f,
                juce::Justification::centredLeft, false);

    // Badges "Open Source" y "Free" a la derecha
    auto drawBadge = [&] (float x, float w, const char* txt)
    {
        const juce::Rectangle<float> b (x, headerBounds.getY() + 13.0f, w, 20.0f);
        g.setColour (theme::col::panelInset);
        g.fillRoundedRectangle (b, 3.5f);
        g.setColour (theme::col::panelBorder);
        g.drawRoundedRectangle (b, 3.5f, 1.0f);
        g.setFont (theme::makeFont (9.5f, false));
        g.setColour (theme::col::text);
        g.drawText (txt, b, juce::Justification::centred, false);
    };
    drawBadge (headerBounds.getRight() - 118.0f, 68.0f, "Open Source");
    drawBadge (headerBounds.getRight() - 45.0f,  35.0f, "Free");

    // ---- Chasis central carbón ----
    g.setColour (theme::col::deckBg);
    g.fillRoundedRectangle (deckBounds, 5.0f);
    g.setColour (theme::col::panelBorder.withAlpha (0.7f));
    g.drawRoundedRectangle (deckBounds, 5.0f, 1.0f);

    BassLookAndFeel::drawSectionPanel (g, soundSrcPanel,  "SOUND SOURCE");
    BassLookAndFeel::drawSectionPanel (g, pickupPanel,    "PICKUP POS & TYPE");
    BassLookAndFeel::drawSectionPanel (g, fingerPosPanel, "FINGER / PICK POS");
    BassLookAndFeel::drawSectionPanel (g, knobsPanel);
    BassLookAndFeel::drawSectionPanel (g, modePanel,      "5-STRING & AMP");
    BassLookAndFeel::drawSectionPanel (g, stringsPanel,   "ROUNDWOUNDS / FLATWOUNDS");
    BassLookAndFeel::drawSectionPanel (g, velocityPanel,  "VELOCITY & SYNC");
    BassLookAndFeel::drawSectionPanel (g, fxPanel,        "FX");

    // ---- Footer de estado + medidor L/R ----
    g.setColour (theme::col::headerBg);
    g.fillRect (footerBounds);
    g.setColour (theme::col::divider);
    g.drawLine (footerBounds.getX(), footerBounds.getY(), footerBounds.getRight(), footerBounds.getY(), 1.0f);

    const double srKhz = processor.getCurrentSampleRate() * 0.001;
    g.setFont (theme::makeFont (9.5f, false));
    g.setColour (theme::col::textDim);
    g.drawText ("MIDI CH: ALL   |   5-STRING B0-G4   |   SR: " + juce::String (srKhz, 1) + " kHz   |   AGPLv3",
                footerBounds.reduced (12.0f, 0.0f).withTrimmedRight (190.0f),
                juce::Justification::centredLeft, false);

    // Medidor estéreo de salida (ámbar/verde)
    const auto& vis = processor.getVisualState();
    const float mL = std::clamp (vis.meterLeft.load (std::memory_order_relaxed), 0.0f, 1.0f);
    const float mR = std::clamp (vis.meterRight.load (std::memory_order_relaxed), 0.0f, 1.0f);
    const float meterW = 150.0f;
    const float meterX = footerBounds.getRight() - meterW - 14.0f;

    g.setFont (theme::makeFont (8.5f, true));
    g.setColour (theme::col::textDim);
    g.drawText ("OUT", meterX - 28.0f, footerBounds.getY(), 24.0f, footerBounds.getHeight(),
                juce::Justification::centredRight, false);

    auto drawBar = [&] (float y, float val)
    {
        g.setColour (theme::col::panelInset);
        g.fillRoundedRectangle (meterX, y, meterW, 5.0f, 2.0f);
        const float fw = meterW * std::sqrt (val);
        if (fw > 1.0f)
        {
            g.setColour (val > 0.92f ? theme::col::meterClip
                                     : (val > 0.65f ? theme::col::meterWarn : theme::col::meterGood));
            g.fillRoundedRectangle (meterX, y, fw, 5.0f, 2.0f);
        }
    };
    drawBar (footerBounds.getY() + 5.0f,  mL);
    drawBar (footerBounds.getY() + 12.0f, mR);
}

void DonKeyBassAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    // 1. Header (48 px)
    auto header = area.removeFromTop (48);
    headerBounds = header.toFloat();
    {
        auto hControls = header.withTrimmedLeft (192).withTrimmedRight (126).reduced (0, 12);
        hControls.translate (0, 3);
        presetBox.setBounds (hControls.removeFromLeft (196).reduced (2, 0));
        hControls.removeFromLeft (8);
        patternBox.setBounds (hControls.removeFromLeft (194).reduced (2, 0));
        keyBox.setBounds (hControls.removeFromLeft (72).reduced (2, 0));
        bpmSlider.setBounds (hControls.removeFromLeft (72).reduced (2, 0));
        playPatternBtn.setBounds (hControls.removeFromLeft (52).reduced (2, 0));
        exportMidiBtn.setBounds (hControls.removeFromLeft (68).reduced (2, 0));
    }

    // 5. Footer (22 px)
    footerBounds = area.removeFromBottom (22).toFloat();

    // 4. Bottom Strip: Keyboard + 5-String Visualizer (106 px)
    auto bottomStrip = area.removeFromBottom (108).reduced (8, 4);
    auto kbArea = bottomStrip.removeFromLeft (static_cast<int> (bottomStrip.getWidth() * 0.45f));
    auto kbBox  = kbArea.reduced (2, 0);
    keyboard.setKeyWidth (static_cast<float> (kbBox.getWidth()) / 20.0f);
    keyboard.setBounds (kbBox);
    bottomStrip.removeFromLeft (6);
    fretboardVis.setBounds (bottomStrip);

    // 2. Top Bass Showcase Hero (47% del espacio restante)
    const int heroH = std::max (210, static_cast<int> (area.getHeight() * 0.47f));
    auto heroArea = area.removeFromTop (heroH).reduced (8, 5);
    bassHero.setBounds (heroArea);

    // 3. Middle Control Deck
    auto deck = area.reduced (8, 3);
    deckBounds = deck.toFloat();
    deck = deck.reduced (6, 6);

    auto leftCol  = deck.removeFromLeft (static_cast<int> (deck.getWidth() * 0.37f));
    deck.removeFromLeft (6);
    auto rightCol = deck;

    // ---- Left Column ----
    auto leftTop = leftCol.removeFromTop (static_cast<int> (leftCol.getHeight() * 0.54f));
    leftCol.removeFromTop (6);
    auto leftBot = leftCol;

    // Sound Source (izq) + Pickup Pos (der)
    auto srcArea = leftTop.removeFromLeft (124);
    leftTop.removeFromLeft (6);
    auto puArea  = leftTop;

    soundSrcPanel = srcArea.toFloat();
    {
        auto in = srcArea.reduced (6, 4);
        in.removeFromTop (16);
        auto btnRow = in.removeFromTop (24);
        fingerBtn.setBounds (btnRow.removeFromLeft (btnRow.getWidth() / 2).reduced (1, 0));
        pickBtn.setBounds   (btnRow.reduced (1, 0));
        in.removeFromTop (6);
        auto kRow = in;
        auto k1 = kRow.removeFromLeft (kRow.getWidth() / 2);
        auto k2 = kRow;
        attackLbl.setBounds (k1.removeFromBottom (13));
        attackKnob.setBounds (k1.reduced (2));
        buzzLbl.setBounds (k2.removeFromBottom (13));
        buzzKnob.setBounds (k2.reduced (2));
    }

    pickupPanel = puArea.toFloat();
    {
        auto in = puArea.reduced (6, 4);
        in.removeFromTop (15);
        pickupPosTrack.setBounds (in.removeFromTop (48));
        in.removeFromTop (3);
        auto row1 = in.removeFromTop (22);
        pu1TypeBox.setBounds (row1.removeFromLeft (86).reduced (1, 0));
        pu1VolSlider.setBounds (row1.reduced (2, 1));
        in.removeFromTop (3);
        auto row2 = in.removeFromTop (22);
        pu2TypeBox.setBounds (row2.removeFromLeft (86).reduced (1, 0));
        phaseBtn.setBounds (row2.removeFromRight (46).reduced (1, 0));
        pu2VolSlider.setBounds (row2.reduced (2, 1));
    }

    fingerPosPanel = leftBot.toFloat();
    {
        auto in = leftBot.reduced (6, 4);
        in.removeFromTop (15);
        auto extraRow = in.removeFromBottom (22);
        fingerPosTrack.setBounds (in);

        auto mArea = extraRow.removeFromLeft (extraRow.getWidth() / 2).reduced (2, 0);
        muteLbl.setBounds (mArea.removeFromLeft (36));
        muteSlider.setBounds (mArea);

        auto nArea = extraRow.reduced (2, 0);
        relNoiseLbl.setBounds (nArea.removeFromLeft (38));
        relNoiseSlider.setBounds (nArea);
    }

    // ---- Right Column: Top Row (9 Amber Knobs) ----
    auto knobsArea = rightCol.removeFromTop (static_cast<int> (rightCol.getHeight() * 0.52f));
    knobsPanel = knobsArea.toFloat();
    {
        auto in = knobsArea.reduced (6, 8);
        std::array<juce::Slider*, 9> knobs { &gainKnob, &toneKnob, &bassKnob, &midKnob, &trebleKnob,
                                             &compKnob, &driveKnob, &panKnob, &volumeKnob };
        std::array<juce::Label*,  9> lbls  { &gainLbl,  &toneLbl,  &bassLbl,  &midLbl,  &trebleLbl,
                                             &compLbl,  &driveLbl, &panLbl,  &volumeLbl };
        const int cellW = in.getWidth() / 9;
        for (int i = 0; i < 9; ++i)
        {
            auto cell = in.removeFromLeft (i == 8 ? in.getWidth() : cellW).reduced (2, 2);
            lbls[static_cast<size_t> (i)]->setBounds (cell.removeFromBottom (16));
            knobs[static_cast<size_t> (i)]->setBounds (cell.reduced (2));
        }
    }

    rightCol.removeFromTop (6);

    // ---- Right Column: Bottom Row (4 cards matching mockup) ----
    auto botRow = rightCol;
    const int totalW = botRow.getWidth();
    auto mBox = botRow.removeFromLeft (static_cast<int> (totalW * 0.28f));
    botRow.removeFromLeft (6);
    auto sBox = botRow.removeFromLeft (static_cast<int> (totalW * 0.27f));
    botRow.removeFromLeft (6);
    auto vBox = botRow.removeFromLeft (static_cast<int> (totalW * 0.22f));
    botRow.removeFromLeft (6);
    auto fBox = botRow;

    modePanel = mBox.toFloat();
    {
        auto in = mBox.reduced (8, 6);
        in.removeFromTop (18);
        auto r1 = in.removeFromTop (24);
        scale34Btn.setBounds (r1.removeFromLeft (44).reduced (1, 0));
        scale35Btn.setBounds (r1.removeFromLeft (44).reduced (1, 0));
        r1.removeFromLeft (4);
        preampBtn.setBounds (r1.reduced (1, 0));
        in.removeFromTop (8);
        ampModeBox.setBounds (in.removeFromTop (24));
    }

    stringsPanel = sBox.toFloat();
    {
        auto in = sBox.reduced (8, 6);
        in.removeFromTop (22);
        stringAgeSlider.setBounds (in.removeFromTop (26));
        auto lblRow = in.removeFromTop (16);
        stringAgeLeftLbl.setBounds  (lblRow.removeFromLeft (lblRow.getWidth() / 2));
        stringAgeRightLbl.setBounds (lblRow);
    }

    velocityPanel = vBox.toFloat();
    {
        auto in = vBox.reduced (8, 6);
        in.removeFromTop (18);
        velSensSlider.setBounds (in.removeFromTop (24));
        velSensValLbl.setBounds (in.removeFromTop (14));
        in.removeFromTop (4);
        syncHostBtn.setBounds (in.removeFromTop (22));
    }

    fxPanel = fBox.toFloat();
    {
        auto in = fBox.reduced (8, 6);
        in.removeFromTop (24);
        auto row = in.removeFromTop (28);
        reverbBtn.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (2, 0));
        chorusBtn.setBounds (row.reduced (2, 0));
    }
}

} // namespace dkb
