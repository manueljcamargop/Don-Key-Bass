#include "MidiPatternLibrary.h"
#include "../Parameters.h"
#include <algorithm>
#include <cmath>

namespace dkb
{

const std::vector<BassPattern>& getBassPatterns()
{
    static const std::vector<BassPattern> patterns = {
        // 0. Jazz — Walking ii-V-I (4 compases en C: Dm7 -> G7 -> Cmaj7 -> A7)
        {
            "Jazz - Walking ii-V-I", "Jazz", 124.0f, 16.0f, 24,
            {
                // Compás 1: Dm7 (D1, F1, A1, Ab1)
                { 0.00f, 0.90f,  2, 0.82f }, { 1.00f, 0.88f,  5, 0.74f },
                { 2.00f, 0.90f,  9, 0.78f }, { 3.00f, 0.85f,  8, 0.72f },
                // Compás 2: G7 (G1, B1, D2, Db2)
                { 4.00f, 0.90f,  7, 0.84f }, { 5.00f, 0.88f, 11, 0.76f },
                { 6.00f, 0.90f, 14, 0.80f }, { 7.00f, 0.85f, 13, 0.70f },
                // Compás 3: Cmaj7 (C2, G1, E1, G1)
                { 8.00f, 0.92f, 12, 0.86f }, { 9.00f, 0.88f,  7, 0.74f },
                { 10.00f, 0.90f, 4, 0.78f }, { 11.00f, 0.85f, 7, 0.72f },
                // Compás 4: A7 -> D (A1, E1, G1, Db1)
                { 12.00f, 0.90f, 9, 0.82f }, { 13.00f, 0.88f, 4, 0.74f },
                { 14.00f, 0.90f, 7, 0.78f }, { 15.00f, 0.85f, 1, 0.76f }
            }
        },
        // 1. Pop — Modern 8th Studio Groove (I - V - vi - IV en E1)
        {
            "Pop - Modern 8th Groove", "Pop", 118.0f, 16.0f, 28,
            {
                // E
                { 0.00f, 0.70f, 0, 0.88f }, { 0.75f, 0.40f, 0, 0.65f },
                { 1.50f, 0.45f, 12, 0.76f }, { 2.00f, 0.70f, 0, 0.84f },
                { 3.00f, 0.45f, 7, 0.72f }, { 3.50f, 0.45f, 11, 0.74f },
                // B (usa la 5ª cuerda B0 = -5!)
                { 4.00f, 0.70f, -5, 0.90f }, { 4.75f, 0.40f, -5, 0.68f },
                { 5.50f, 0.45f, 7, 0.76f }, { 6.00f, 0.70f, -5, 0.84f },
                { 7.00f, 0.45f, 2, 0.72f }, { 7.50f, 0.45f, 4, 0.75f },
                // C#m
                { 8.00f, 0.70f, -3, 0.88f }, { 8.75f, 0.40f, -3, 0.66f },
                { 9.50f, 0.45f, 9, 0.78f }, { 10.00f, 0.70f, -3, 0.82f },
                { 11.00f, 0.45f, 4, 0.74f }, { 11.50f, 0.45f, 7, 0.75f },
                // A
                { 12.00f, 0.70f, 5, 0.88f }, { 12.75f, 0.40f, 5, 0.68f },
                { 13.50f, 0.45f, 17, 0.76f }, { 14.00f, 0.70f, 5, 0.84f },
                { 15.00f, 0.45f, 4, 0.75f }, { 15.50f, 0.42f, 2, 0.78f }
            }
        },
        // 2. Rock — Driving Pick 8ths (4 compases en E1)
        {
            "Rock - Driving Pick 8ths", "Rock", 134.0f, 16.0f, 28,
            {
                // Compás 1: E1 corcheas potentes
                { 0.00f, 0.44f, 0, 0.94f }, { 0.50f, 0.44f, 0, 0.78f },
                { 1.00f, 0.44f, 0, 0.88f }, { 1.50f, 0.44f, 0, 0.76f },
                { 2.00f, 0.44f, 0, 0.92f }, { 2.50f, 0.44f, 0, 0.78f },
                { 3.00f, 0.44f, 3, 0.86f }, { 3.50f, 0.44f, 5, 0.88f },
                // Compás 2: G1 -> A1
                { 4.00f, 0.44f, 3, 0.92f }, { 4.50f, 0.44f, 3, 0.78f },
                { 5.00f, 0.44f, 3, 0.86f }, { 5.50f, 0.44f, 3, 0.76f },
                { 6.00f, 0.44f, 5, 0.92f }, { 6.50f, 0.44f, 5, 0.80f },
                { 7.00f, 0.44f, 7, 0.88f }, { 7.50f, 0.44f, 5, 0.82f },
                // Compás 3: E1 + fill
                { 8.00f, 0.44f, 0, 0.94f }, { 8.50f, 0.44f, 0, 0.78f },
                { 9.00f, 0.44f, 0, 0.88f }, { 9.50f, 0.44f, 0, 0.76f },
                { 10.00f, 0.44f, 12, 0.90f }, { 10.50f, 0.44f, 10, 0.84f },
                { 11.00f, 0.44f, 7, 0.88f }, { 11.50f, 0.44f, 5, 0.82f },
                // Compás 4: D1 -> B0 (5ª cuerda!)
                { 12.00f, 0.44f, -2, 0.94f }, { 12.50f, 0.44f, -2, 0.80f },
                { 13.00f, 0.44f, -2, 0.88f }, { 13.50f, 0.44f, -2, 0.78f },
                { 14.00f, 0.44f, -5, 0.96f }, { 14.50f, 0.44f, -5, 0.82f },
                { 15.00f, 0.44f, -3, 0.88f }, { 15.50f, 0.44f, -2, 0.90f }
            }
        },
        // 3. Funk — Syncopated 16th Pocket (2 compases en E1)
        {
            "Funk - 16th Pocket Groove", "Funk", 108.0f, 8.0f, 28,
            {
                { 0.00f, 0.40f,  0, 0.95f }, { 0.75f, 0.20f,  0, 0.55f },
                { 1.00f, 0.22f, 12, 0.90f }, { 1.50f, 0.22f, 10, 0.80f },
                { 1.75f, 0.22f, 12, 0.88f }, { 2.25f, 0.20f,  0, 0.52f },
                { 2.50f, 0.35f,  7, 0.86f }, { 3.00f, 0.22f, 10, 0.84f },
                { 3.50f, 0.22f,  7, 0.82f }, { 3.75f, 0.22f,  5, 0.80f },

                { 4.00f, 0.40f,  0, 0.96f }, { 4.75f, 0.20f,  0, 0.58f },
                { 5.00f, 0.22f, 12, 0.92f }, { 5.50f, 0.22f,  3, 0.82f },
                { 5.75f, 0.22f,  4, 0.86f }, { 6.25f, 0.22f,  7, 0.84f },
                { 6.75f, 0.22f, 10, 0.88f }, { 7.25f, 0.22f, 12, 0.90f },
                { 7.50f, 0.22f, 10, 0.80f }, { 7.75f, 0.20f,  7, 0.76f }
            }
        },
        // 4. Motown / Soul — Jamerson Fingerstyle (2 compases en C1)
        {
            "Motown - Vintage Soul", "Soul", 104.0f, 8.0f, 24,
            {
                { 0.00f, 0.90f,  0, 0.88f }, { 1.00f, 0.45f,  7, 0.76f },
                { 1.50f, 0.45f,  9, 0.82f }, { 2.00f, 0.70f, 12, 0.85f },
                { 2.75f, 0.40f,  9, 0.74f }, { 3.25f, 0.35f,  7, 0.76f },
                { 3.75f, 0.40f,  4, 0.80f },

                { 4.00f, 0.85f,  5, 0.88f }, { 5.00f, 0.45f,  9, 0.78f },
                { 5.50f, 0.45f, 12, 0.84f }, { 6.00f, 0.70f,  7, 0.86f },
                { 6.75f, 0.40f,  9, 0.76f }, { 7.25f, 0.35f,  7, 0.78f },
                { 7.50f, 0.45f, 11, 0.82f }
            }
        },
        // 5. Metal — 5-String Low-B Gallop (2 compases en B0 = MIDI 23!)
        {
            "Metal - 5-String Low-B Gallop", "Metal", 144.0f, 8.0f, 23,
            {
                // Galope clásico en B0 (5ª cuerda al aire)
                { 0.00f, 0.42f, 0, 0.98f }, { 0.50f, 0.22f, 0, 0.84f }, { 0.75f, 0.22f, 0, 0.86f },
                { 1.00f, 0.42f, 0, 0.94f }, { 1.50f, 0.22f, 0, 0.82f }, { 1.75f, 0.22f, 0, 0.86f },
                { 2.00f, 0.42f, 3, 0.94f }, { 2.50f, 0.42f, 5, 0.92f },
                { 3.00f, 0.42f, 6, 0.95f }, { 3.50f, 0.42f, 5, 0.90f },

                { 4.00f, 0.42f, 0, 0.98f }, { 4.50f, 0.22f, 0, 0.84f }, { 4.75f, 0.22f, 0, 0.86f },
                { 5.00f, 0.42f, 0, 0.94f }, { 5.50f, 0.22f, 0, 0.82f }, { 5.75f, 0.22f, 0, 0.86f },
                { 6.00f, 0.42f, 1, 0.96f }, { 6.50f, 0.42f, 0, 0.88f },
                { 7.00f, 0.42f, 3, 0.94f }, { 7.50f, 0.42f, 1, 0.92f }
            }
        },
        // 6. Reggae / Dub — One-Drop Sub (2 compases en D1 = MIDI 26)
        {
            "Reggae / Dub - One-Drop Sub", "Reggae", 76.0f, 8.0f, 26,
            {
                { 0.00f, 0.70f,  0, 0.90f }, { 1.50f, 0.45f,  0, 0.78f },
                { 2.00f, 0.45f,  7, 0.84f }, { 2.50f, 0.45f, 10, 0.82f },
                { 3.00f, 0.75f,  7, 0.86f },

                { 4.00f, 0.65f,  0, 0.90f }, { 5.25f, 0.35f,  3, 0.76f },
                { 5.75f, 0.35f,  5, 0.80f }, { 6.25f, 0.45f,  7, 0.85f },
                { 7.00f, 0.45f,  5, 0.78f }, { 7.50f, 0.45f,  3, 0.76f }
            }
        },
        // 7. Latin / Salsa — Tumbao Anticipado (2 compases en C1 = MIDI 24)
        {
            "Latin / Salsa - Tumbao", "Latin", 94.0f, 8.0f, 24,
            {
                // Clásico tumbao: silencio en 1 (o anticipado), 2-and (5ª), 4 (raíz anticipada)
                { 0.00f, 0.70f,  0, 0.86f }, { 1.50f, 0.75f,  7, 0.84f },
                { 3.00f, 0.90f,  7, 0.88f }, { 3.50f, 0.85f,  5, 0.90f },
                // Compás 2: F -> G anticipado a C
                { 5.50f, 0.75f, 12, 0.84f }, { 7.00f, 0.65f,  7, 0.86f },
                { 7.50f, 0.45f,  0, 0.92f }
            }
        },
        // 8. R&B / Neo-Soul — Deep 5-String Pocket (2 compases en C#1 = MIDI 25, baja a B0!)
        {
            "R&B / Neo-Soul - 5-String Silk", "R&B", 84.0f, 8.0f, 25,
            {
                { 0.00f, 1.35f,  0, 0.86f }, { 1.50f, 0.40f,  7, 0.72f },
                { 2.00f, 0.70f, 10, 0.78f }, { 2.75f, 0.55f,  7, 0.76f },
                { 3.50f, 0.45f, -2, 0.84f }, // Baja a B0!

                { 4.00f, 1.35f, -2, 0.88f }, { 5.50f, 0.40f,  5, 0.74f },
                { 6.00f, 0.65f,  7, 0.80f }, { 6.75f, 0.35f,  5, 0.72f },
                { 7.25f, 0.35f,  3, 0.76f }, { 7.62f, 0.32f,  2, 0.78f }
            }
        },
        // 9. Blues — Shuffle Walk (4 compases en E1 = MIDI 28)
        {
            "Blues - Classic Shuffle", "Blues", 98.0f, 16.0f, 28,
            {
                // Compás 1: E7
                { 0.00f, 0.62f,  0, 0.88f }, { 0.67f, 0.30f,  0, 0.70f },
                { 1.00f, 0.62f,  4, 0.82f }, { 1.67f, 0.30f,  4, 0.68f },
                { 2.00f, 0.62f,  7, 0.84f }, { 2.67f, 0.30f,  7, 0.70f },
                { 3.00f, 0.62f,  9, 0.82f }, { 3.67f, 0.30f,  7, 0.72f },
                // Compás 2: A7
                { 4.00f, 0.62f,  5, 0.88f }, { 4.67f, 0.30f,  5, 0.70f },
                { 5.00f, 0.62f,  9, 0.82f }, { 5.67f, 0.30f,  9, 0.68f },
                { 6.00f, 0.62f, 12, 0.84f }, { 6.67f, 0.30f, 12, 0.70f },
                { 7.00f, 0.62f, 14, 0.82f }, { 7.67f, 0.30f, 12, 0.72f },
                // Compás 3: E7
                { 8.00f, 0.62f,  0, 0.88f }, { 8.67f, 0.30f,  0, 0.70f },
                { 9.00f, 0.62f,  4, 0.82f }, { 9.67f, 0.30f,  4, 0.68f },
                { 10.00f, 0.62f, 7, 0.84f }, { 10.67f, 0.30f, 7, 0.70f },
                { 11.00f, 0.62f, 9, 0.82f }, { 11.67f, 0.30f, 10, 0.76f },
                // Compás 4: B7 turnaround (usa B0 = -5!)
                { 12.00f, 0.62f, -5, 0.90f }, { 12.67f, 0.30f, -5, 0.72f },
                { 13.00f, 0.62f, -1, 0.84f }, { 13.67f, 0.30f,  0, 0.74f },
                { 14.00f, 0.62f,  2, 0.86f }, { 14.67f, 0.30f,  0, 0.72f },
                { 15.00f, 0.62f, -1, 0.84f }, { 15.67f, 0.30f, -3, 0.76f }
            }
        },
        // 10. Fusion / Jaco — Bridge Pickup 16ths (2 compases en D1 = MIDI 26)
        {
            "Fusion / Jaco - 16th Riff", "Fusion", 116.0f, 8.0f, 26,
            {
                { 0.00f, 0.22f, 12, 0.88f }, { 0.25f, 0.22f, 10, 0.80f },
                { 0.50f, 0.40f,  7, 0.86f }, { 1.00f, 0.22f, 10, 0.82f },
                { 1.25f, 0.22f, 12, 0.88f }, { 1.50f, 0.45f, 14, 0.90f },
                { 2.25f, 0.22f, 12, 0.82f }, { 2.50f, 0.22f, 10, 0.78f },
                { 2.75f, 0.22f,  7, 0.84f }, { 3.00f, 0.45f,  5, 0.86f },
                { 3.50f, 0.45f,  3, 0.84f },

                { 4.00f, 0.45f,  0, 0.92f }, { 4.50f, 0.22f,  7, 0.82f },
                { 4.75f, 0.22f, 10, 0.86f }, { 5.00f, 0.22f, 12, 0.90f },
                { 5.50f, 0.40f, 10, 0.84f }, { 6.00f, 0.22f,  7, 0.82f },
                { 6.25f, 0.22f,  5, 0.80f }, { 6.50f, 0.22f,  3, 0.82f },
                { 6.75f, 0.22f,  5, 0.84f }, { 7.00f, 0.45f,  7, 0.88f },
                { 7.50f, 0.42f, 10, 0.86f }
            }
        },
        // 11. Bossa Nova — Classic Brazilian Pulse (2 compases en C1 = MIDI 24)
        {
            "Bossa Nova - Brazilian Pulse", "Bossa", 122.0f, 8.0f, 24,
            {
                { 0.00f, 1.35f,  0, 0.84f }, { 1.50f, 0.45f,  7, 0.74f },
                { 2.00f, 0.90f,  7, 0.80f }, { 3.00f, 0.90f,  0, 0.76f },

                { 4.00f, 1.35f,  5, 0.84f }, { 5.50f, 0.45f, 12, 0.74f },
                { 6.00f, 0.90f,  7, 0.82f }, { 7.00f, 0.90f,  7, 0.76f }
            }
        }
    };
    return patterns;
}

juce::MidiFile buildMidiFileForPattern (int patternIndex, int transposeSemitones, double bpm)
{
    const auto& patterns = getBassPatterns();
    const int idx = std::clamp (patternIndex, 0, static_cast<int> (patterns.size()) - 1);
    const auto& pat = patterns[static_cast<size_t> (idx)];

    constexpr short kTicksPerQuarter = 480;
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote (kTicksPerQuarter);

    juce::MidiMessageSequence seq;
    const double safeBpm = std::clamp (bpm > 10.0 ? bpm : static_cast<double> (pat.defaultBpm), 40.0, 240.0);
    const int microsPerQuarter = static_cast<int> (std::round (60000000.0 / safeBpm));

    seq.addEvent (juce::MidiMessage::tempoMetaEvent (microsPerQuarter), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, juce::String ("Don-Key Bass - ") + pat.name), 0.0);

    for (const auto& n : pat.notes)
    {
        int note = pat.defaultRootMidi + transposeSemitones + n.semitoneOffset;
        while (note < kMinMidiNote) note += 12;
        while (note > kMaxMidiNote) note -= 12;

        const double startTick = static_cast<double> (n.startBeat) * kTicksPerQuarter;
        const double endTick   = static_cast<double> (n.startBeat + n.durationBeats) * kTicksPerQuarter;

        seq.addEvent (juce::MidiMessage::noteOn (1, note, std::clamp (n.velocity, 0.1f, 1.0f)), startTick);
        seq.addEvent (juce::MidiMessage::noteOff (1, note), endTick);
    }

    seq.updateMatchedPairs();
    seq.sort();
    midiFile.addTrack (seq);
    return midiFile;
}

bool exportPatternToMidiFile (int patternIndex, int transposeSemitones, double bpm, const juce::File& file)
{
    auto midiFile = buildMidiFileForPattern (patternIndex, transposeSemitones, bpm);
    if (file.existsAsFile())
        file.deleteFile();
    juce::FileOutputStream out (file);
    if (! out.openedOk())
        return false;
    return midiFile.writeTo (out);
}

void MidiPatternPlayer::prepare (double sr)
{
    sampleRate = std::max (22050.0, sr);
    reset();
}

void MidiPatternPlayer::reset()
{
    currentBeat = 0.0;
    activeNotes.clear();
    wasPlaying = false;
}

void MidiPatternPlayer::setPlaying (bool shouldPlay)
{
    playing = shouldPlay;
    if (playing && ! wasPlaying)
        currentBeat = 0.0;
}

void MidiPatternPlayer::setPatternIndex (int idx)
{
    const auto& patterns = getBassPatterns();
    const int clamped = std::clamp (idx, 0, static_cast<int> (patterns.size()) - 1);
    if (clamped != patternIndex)
    {
        patternIndex = clamped;
        internalBpm  = patterns[static_cast<size_t> (clamped)].defaultBpm;
        currentBeat  = 0.0;
    }
}

void MidiPatternPlayer::setTransposeSemitones (int semi)
{
    transposeSemi = std::clamp (semi, -12, 12);
}

void MidiPatternPlayer::setInternalBpm (double bpm)
{
    internalBpm = std::clamp (bpm, 40.0, 220.0);
}

void MidiPatternPlayer::flushActiveNotes (juce::MidiBuffer& midiOut, int samplePos)
{
    for (const auto& an : activeNotes)
        if (an.midiNote >= 0)
            midiOut.addEvent (juce::MidiMessage::noteOff (1, an.midiNote), samplePos);
    activeNotes.clear();
}

void MidiPatternPlayer::processBlock (juce::MidiBuffer& midiOut, int numSamples,
                                      double hostBpm, bool hostPlaying)
{
    const bool effectivePlaying = syncToHost ? (playing && hostPlaying) : playing;

    if (! effectivePlaying)
    {
        if (wasPlaying || ! activeNotes.empty())
            flushActiveNotes (midiOut, 0);
        wasPlaying = false;
        return;
    }

    const auto& patterns = getBassPatterns();
    const auto& pat = patterns[static_cast<size_t> (std::clamp (patternIndex, 0, static_cast<int> (patterns.size()) - 1))];
    const double lenBeats = static_cast<double> (pat.lengthBeats);
    const double bpm = (syncToHost && hostBpm > 20.0) ? hostBpm : internalBpm;
    const double beatsPerSample = (bpm / 60.0) / sampleRate;

    const double blockStartBeat = currentBeat;
    const double blockEndBeat   = blockStartBeat + static_cast<double> (numSamples) * beatsPerSample;

    // Helper para comprobar si un beat cae dentro [blockStartBeat, blockEndBeat) considerando wrap
    auto scheduleWindow = [&] (double winStart, double winEnd, double sampleOffsetBase)
    {
        // 1. NoteOffs vencidos
        for (auto it = activeNotes.begin(); it != activeNotes.end(); )
        {
            if (it->endBeat >= winStart && it->endBeat < winEnd)
            {
                const int sPos = std::clamp (static_cast<int> (sampleOffsetBase + (it->endBeat - winStart) / beatsPerSample),
                                             0, std::max (0, numSamples - 1));
                midiOut.addEvent (juce::MidiMessage::noteOff (1, it->midiNote), sPos);
                it = activeNotes.erase (it);
            }
            else
            {
                ++it;
            }
        }

        // 2. NoteOns dentro de la ventana
        for (const auto& n : pat.notes)
        {
            const double nb = static_cast<double> (n.startBeat);
            if (nb >= winStart && nb < winEnd)
            {
                int note = pat.defaultRootMidi + transposeSemi + n.semitoneOffset;
                while (note < kMinMidiNote) note += 12;
                while (note > kMaxMidiNote) note -= 12;

                const int sPos = std::clamp (static_cast<int> (sampleOffsetBase + (nb - winStart) / beatsPerSample),
                                             0, std::max (0, numSamples - 1));
                midiOut.addEvent (juce::MidiMessage::noteOn (1, note, std::clamp (n.velocity, 0.1f, 1.0f)), sPos);

                double endB = nb + static_cast<double> (n.durationBeats);
                if (endB >= lenBeats)
                    endB -= lenBeats;
                activeNotes.push_back ({ note, endB });
            }
        }
    };

    if (blockEndBeat < lenBeats)
    {
        scheduleWindow (blockStartBeat, blockEndBeat, 0.0);
        currentBeat = blockEndBeat;
    }
    else
    {
        const double samplesToWrap = (lenBeats - blockStartBeat) / beatsPerSample;
        scheduleWindow (blockStartBeat, lenBeats, 0.0);
        const double wrappedEnd = std::fmod (blockEndBeat, lenBeats);
        scheduleWindow (0.0, wrappedEnd, samplesToWrap);
        currentBeat = wrappedEnd;
    }

    wasPlaying = true;
}

} // namespace dkb
