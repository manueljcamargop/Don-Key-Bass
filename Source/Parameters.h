#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace dkb
{

inline constexpr int kNumStrings = 5;

/** Afinación estándar de bajo eléctrico Fender de 5 cuerdas: B0, E1, A1, D2, G2. */
inline constexpr std::array<int, kNumStrings> kOpenStringMidi { 23, 28, 33, 38, 43 };
inline constexpr std::array<const char*, kNumStrings> kStringNames { "B", "E", "A", "D", "G" };

/** Calibre relativo y rigidez física por cuerda (.130, .105, .085, .065, .045). */
inline constexpr std::array<float, kNumStrings> kStringGauge { 1.30f, 1.05f, 0.85f, 0.65f, 0.45f };

inline constexpr int kMaxFrets    = 24;
inline constexpr int kMinMidiNote = 23; // B0 (30.87 Hz)
inline constexpr int kMaxMidiNote = 67; // G4 (392.00 Hz)

/** Límites físicos sobre el cuerpo tipo Fender (en mm desde el puente). */
inline constexpr float kScale34Mm   = 863.6f; // 34" Fender clásico
inline constexpr float kScale35Mm   = 889.0f; // 35" escala extendida (B0 más tenso)
inline constexpr float kMinPluckMm  = 35.0f;
inline constexpr float kMaxPluckMm  = 260.0f;
inline constexpr float kMinPickupMm = 35.0f;
inline constexpr float kMaxPickupMm = 235.0f;

enum class PlayStyle : int
{
    Finger = 0,
    Pick   = 1
};

enum class PickupType : int
{
    JSingleCoil = 0,
    PSplitCoil  = 1,
    Humbucker   = 2
};

enum class AmpMode : int
{
    DirectDI    = 0,
    Fender4x10  = 1,
    Vintage1x15 = 2
};

namespace param
{
    // Fuente y articulación
    inline constexpr const char* playStyle      = "play_style";
    inline constexpr const char* pluckPos       = "pluck_pos";
    inline constexpr const char* attackHardness = "attack_hardness";
    inline constexpr const char* fretBuzz       = "fret_buzz";
    inline constexpr const char* muteDamp       = "mute_damp";
    inline constexpr const char* stringAge      = "string_age";
    inline constexpr const char* scaleLength    = "scale_length";
    inline constexpr const char* velSens        = "vel_sens";
    inline constexpr const char* releaseNoise   = "release_noise";

    // Pickups móviles tipo Fender (Neck = PU1, Bridge = PU2)
    inline constexpr const char* pu1Pos         = "pu1_pos";
    inline constexpr const char* pu1Type        = "pu1_type";
    inline constexpr const char* pu1Vol         = "pu1_vol";
    inline constexpr const char* pu2Pos         = "pu2_pos";
    inline constexpr const char* pu2Type        = "pu2_type";
    inline constexpr const char* pu2Vol         = "pu2_vol";
    inline constexpr const char* puPhase        = "pu_phase";

    // Tono, Preamp, Compresor, Drive, FX y Salida
    inline constexpr const char* inputGain      = "input_gain";
    inline constexpr const char* tone           = "tone";
    inline constexpr const char* preampOn       = "preamp_on";
    inline constexpr const char* eqBass         = "eq_bass";
    inline constexpr const char* eqMid          = "eq_mid";
    inline constexpr const char* eqTreble       = "eq_treble";
    inline constexpr const char* comp           = "comp";
    inline constexpr const char* ampMode        = "amp_mode";
    inline constexpr const char* drive          = "drive";
    inline constexpr const char* fxReverb       = "fx_reverb";
    inline constexpr const char* fxChorus       = "fx_chorus";
    inline constexpr const char* pan            = "pan";
    inline constexpr const char* outputGain     = "output_gain";
} // namespace param

struct EngineParams
{
    PlayStyle  playStyle      = PlayStyle::Finger;
    float      pluckPosMm     = 130.0f;
    float      attackHardness = 0.45f;
    float      fretBuzz       = 0.25f;
    float      muteDamp       = 0.0f;
    float      stringAge      = 0.25f;
    bool       scale35        = false;
    float      velSens        = 0.75f;
    float      releaseNoise   = 0.28f;

    float      pu1PosMm       = 155.0f;
    PickupType pu1Type        = PickupType::JSingleCoil;
    float      pu1Vol         = 0.88f;
    float      pu2PosMm       = 65.0f;
    PickupType pu2Type        = PickupType::JSingleCoil;
    float      pu2Vol         = 0.88f;
    bool       puOutOfPhase   = false;

    float      inputGainDb    = 0.0f;
    float      tone           = 0.78f;
    bool       preampOn       = false;
    float      eqBassDb       = 0.0f;
    float      eqMidDb        = 0.0f;
    float      eqTrebleDb     = 0.0f;
    float      comp           = 0.25f;
    AmpMode    ampMode        = AmpMode::Fender4x10;
    float      drive          = 0.14f;
    bool       fxReverb       = false;
    bool       fxChorus       = false;
    float      pan            = 0.0f;
    float      outputGainDb   = 0.0f;

    float scaleLengthMm() const noexcept { return scale35 ? kScale35Mm : kScale34Mm; }
};

struct FactoryPreset
{
    const char* name;
    const char* genre;
    int         recommendedPatternIndex;
    EngineParams params;
};

inline const std::array<FactoryPreset, 12>& getFactoryPresets()
{
    static const std::array<FactoryPreset, 12> presets {{
        {
            "Jazz - Walking Warm J-Bass", "Jazz", 0,
            {
                PlayStyle::Finger, 162.0f, 0.36f, 0.14f, 0.04f, 0.55f, false, 0.82f, 0.28f,
                158.0f, PickupType::JSingleCoil, 0.95f,
                65.0f,  PickupType::JSingleCoil, 0.55f, false,
                0.5f, 0.62f, false, 1.5f, 0.5f, -1.5f, 0.25f,
                AmpMode::Vintage1x15, 0.12f, true, false, 0.0f, 0.0f
            }
        },
        {
            "Pop - Modern Studio Punch", "Pop", 1,
            {
                PlayStyle::Finger, 130.0f, 0.52f, 0.22f, 0.0f, 0.22f, false, 0.75f, 0.25f,
                155.0f, PickupType::JSingleCoil, 0.90f,
                65.0f,  PickupType::JSingleCoil, 0.85f, false,
                1.0f, 0.82f, true, 2.5f, -1.0f, 2.0f, 0.45f,
                AmpMode::Fender4x10, 0.14f, false, false, 0.0f, 0.0f
            }
        },
        {
            "Rock - Driving Pick P+J", "Rock", 2,
            {
                PlayStyle::Pick, 88.0f, 0.76f, 0.42f, 0.0f, 0.12f, false, 0.70f, 0.24f,
                145.0f, PickupType::PSplitCoil, 0.95f,
                64.0f,  PickupType::JSingleCoil, 0.68f, false,
                2.5f, 0.88f, true, 2.0f, 2.5f, 3.0f, 0.42f,
                AmpMode::Fender4x10, 0.42f, false, false, 0.0f, -1.0f
            }
        },
        {
            "Funk - Jazz Mid-Scoop Groove", "Funk", 3,
            {
                PlayStyle::Finger, 108.0f, 0.72f, 0.48f, 0.0f, 0.10f, false, 0.85f, 0.32f,
                160.0f, PickupType::JSingleCoil, 1.00f,
                58.0f,  PickupType::JSingleCoil, 1.00f, false,
                1.5f, 0.92f, true, 4.0f, -3.5f, 3.5f, 0.52f,
                AmpMode::Fender4x10, 0.15f, false, false, 0.0f, -1.0f
            }
        },
        {
            "Motown / Soul - Vintage P-Flat", "Soul", 4,
            {
                PlayStyle::Finger, 182.0f, 0.28f, 0.08f, 0.15f, 0.90f, false, 0.80f, 0.20f,
                142.0f, PickupType::PSplitCoil, 1.00f,
                65.0f,  PickupType::JSingleCoil, 0.00f, false,
                1.0f, 0.40f, false, 2.0f, 1.0f, -3.0f, 0.50f,
                AmpMode::Vintage1x15, 0.26f, false, false, 0.0f, 0.5f
            }
        },
        {
            "Metal - 5-String Low-B Pick", "Metal", 5,
            {
                PlayStyle::Pick, 74.0f, 0.88f, 0.62f, 0.0f, 0.05f, true, 0.68f, 0.20f,
                146.0f, PickupType::Humbucker, 0.75f,
                58.0f,  PickupType::Humbucker, 1.00f, false,
                3.5f, 0.95f, true, 3.0f, -2.5f, 4.5f, 0.58f,
                AmpMode::Fender4x10, 0.62f, false, false, 0.0f, -2.0f
            }
        },
        {
            "Reggae / Dub - Deep Neck Sub", "Reggae", 6,
            {
                PlayStyle::Finger, 226.0f, 0.20f, 0.04f, 0.30f, 0.92f, false, 0.72f, 0.12f,
                196.0f, PickupType::PSplitCoil, 1.00f,
                68.0f,  PickupType::JSingleCoil, 0.00f, false,
                1.5f, 0.22f, true, 6.0f, -2.5f, -5.0f, 0.45f,
                AmpMode::Vintage1x15, 0.18f, true, false, 0.0f, 0.5f
            }
        },
        {
            "Latin / Salsa - Tumbao Punch", "Latin", 7,
            {
                PlayStyle::Finger, 148.0f, 0.50f, 0.18f, 0.06f, 0.38f, true, 0.80f, 0.25f,
                156.0f, PickupType::JSingleCoil, 0.92f,
                64.0f,  PickupType::JSingleCoil, 0.72f, false,
                1.0f, 0.72f, true, 3.0f, 2.0f, 0.5f, 0.38f,
                AmpMode::Fender4x10, 0.12f, false, false, 0.0f, 0.0f
            }
        },
        {
            "R&B / Neo-Soul - Silk 5-String", "R&B", 8,
            {
                PlayStyle::Finger, 168.0f, 0.35f, 0.12f, 0.05f, 0.65f, true, 0.85f, 0.22f,
                164.0f, PickupType::Humbucker, 0.90f,
                68.0f,  PickupType::JSingleCoil, 0.40f, false,
                0.5f, 0.56f, true, 4.5f, -1.0f, -1.0f, 0.48f,
                AmpMode::Vintage1x15, 0.10f, true, true, 0.0f, 0.0f
            }
        },
        {
            "Blues - Warm Shuffle P-Bass", "Blues", 9,
            {
                PlayStyle::Finger, 145.0f, 0.46f, 0.20f, 0.0f, 0.58f, false, 0.82f, 0.26f,
                144.0f, PickupType::PSplitCoil, 1.00f,
                65.0f,  PickupType::JSingleCoil, 0.25f, false,
                1.5f, 0.58f, false, 1.5f, 1.5f, -1.0f, 0.35f,
                AmpMode::Vintage1x15, 0.30f, true, false, 0.0f, 0.0f
            }
        },
        {
            "Fusion / Jaco - Bridge Growl", "Fusion", 10,
            {
                PlayStyle::Finger, 72.0f, 0.64f, 0.36f, 0.0f, 0.18f, false, 0.88f, 0.32f,
                155.0f, PickupType::JSingleCoil, 0.18f,
                60.0f,  PickupType::JSingleCoil, 1.00f, false,
                1.0f, 0.72f, true, 1.0f, 3.5f, 1.5f, 0.35f,
                AmpMode::Fender4x10, 0.18f, true, true, 0.0f, 0.5f
            }
        },
        {
            "Studio Clean DI - Pure Fender V", "Clean DI", 11,
            {
                PlayStyle::Finger, 132.0f, 0.45f, 0.18f, 0.0f, 0.22f, false, 0.78f, 0.22f,
                155.0f, PickupType::JSingleCoil, 0.88f,
                65.0f,  PickupType::JSingleCoil, 0.88f, false,
                0.0f, 0.82f, false, 0.0f, 0.0f, 0.0f, 0.15f,
                AmpMode::DirectDI, 0.00f, false, false, 0.0f, 1.5f
            }
        }
    }};
    return presets;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto mmAttrs  = juce::AudioParameterFloatAttributes().withLabel ("mm");
    auto dbAttrs  = juce::AudioParameterFloatAttributes().withLabel ("dB");
    auto pctAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });
    auto panAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int)
        {
            if (std::abs (v) < 0.02f) return juce::String ("C");
            const int pct = juce::roundToInt (std::abs (v) * 100.0f);
            return (v < 0.0f ? "L" : "R") + juce::String (pct);
        });

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::playStyle, 1 }, "Play Style",
        juce::StringArray { "Finger", "Pick" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pluckPos, 1 }, "Pluck Position",
        juce::NormalisableRange<float> (kMinPluckMm, kMaxPluckMm, 0.5f), 130.0f, mmAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::attackHardness, 1 }, "Attack Hardness",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.45f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::fretBuzz, 1 }, "Fret Buzz",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::muteDamp, 1 }, "Palm Mute",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::stringAge, 1 }, "Roundwounds / Flatwounds",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::scaleLength, 1 }, "Scale Length",
        juce::StringArray { "34\" Classic", "35\" Extended" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::velSens, 1 }, "Velocity Sensitivity",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.75f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::releaseNoise, 1 }, "Release Noise",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.28f, pctAttrs));

    // Pickups (Neck = PU1, Bridge = PU2)
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pu1Pos, 1 }, "Neck Pickup Position",
        juce::NormalisableRange<float> (kMinPickupMm, kMaxPickupMm, 0.5f), 155.0f, mmAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::pu1Type, 1 }, "Neck Pickup Type",
        juce::StringArray { "J Single-Coil", "P Split-Coil", "Humbucker" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pu1Vol, 1 }, "Neck Pickup Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.88f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pu2Pos, 1 }, "Bridge Pickup Position",
        juce::NormalisableRange<float> (kMinPickupMm, kMaxPickupMm, 0.5f), 65.0f, mmAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::pu2Type, 1 }, "Bridge Pickup Type",
        juce::StringArray { "J Single-Coil", "P Split-Coil", "Humbucker" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pu2Vol, 1 }, "Bridge Pickup Volume",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.88f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::puPhase, 1 }, "Pickup Phase",
        juce::StringArray { "In Phase", "Out of Phase" }, 0));

    // Tono, Preamp, Comp, Amp, Drive, FX, Pan, Volume
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::inputGain, 1 }, "Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::tone, 1 }, "Tone",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.78f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::preampOn, 1 }, "Active Preamp",
        juce::StringArray { "Off", "On" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::eqBass, 1 }, "Bass",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::eqMid, 1 }, "Mid",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::eqTreble, 1 }, "Treble",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::comp, 1 }, "Comp",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::ampMode, 1 }, "Amp / Cabinet",
        juce::StringArray { "Direct DI", "Fender 4x10", "Vintage 1x15" }, 1));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::drive, 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.14f, pctAttrs));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::fxReverb, 1 }, "Reverb",
        juce::StringArray { "Off", "On" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { param::fxChorus, 1 }, "Chorus",
        juce::StringArray { "Off", "On" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::pan, 1 }, "Pan",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f, panAttrs));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { param::outputGain, 1 }, "Volume",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    return { p.begin(), p.end() };
}

} // namespace dkb
