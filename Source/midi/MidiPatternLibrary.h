#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace dkb
{

struct PatternNote
{
    float startBeat;     // Posición en negras (0.0 .. lengthBeats)
    float durationBeats; // Duración en negras
    int   semitoneOffset;// Desplazamiento desde la nota raíz (base C1 = MIDI 24 o E1 = 28)
    float velocity;      // 0.0 .. 1.0
};

struct BassPattern
{
    const char* name;
    const char* genre;
    float       defaultBpm;
    float       lengthBeats; // 8.0 (2 compases 4/4) o 16.0 (4 compases 4/4)
    int         defaultRootMidi; // Raíz por defecto (ej. E1=28, C1=24, B0=23)
    std::vector<PatternNote> notes;
};

/** Biblioteca de patrones MIDI de bajo eléctrico por género musical. */
const std::vector<BassPattern>& getBassPatterns();

/** Genera un juce::MidiFile estándar (SMF Tipo 0, 480 TPQ) listo para exportar a cualquier DAW. */
juce::MidiFile buildMidiFileForPattern (int patternIndex, int transposeSemitones, double bpm);

/** Exporta un patrón a un archivo .mid en disco. */
bool exportPatternToMidiFile (int patternIndex, int transposeSemitones, double bpm, const juce::File& file);

/** Reproductor de patrones MIDI sample-accurate para audicionar grooves en tiempo real
    dentro del plugin (sincronizable con el tempo del DAW o BPM interno). */
class MidiPatternPlayer
{
public:
    void prepare (double sampleRate);
    void reset();

    void setPlaying (bool shouldPlay);
    bool isPlaying() const noexcept { return playing; }

    void setPatternIndex (int idx);
    int  getPatternIndex() const noexcept { return patternIndex; }

    void setTransposeSemitones (int semi);
    int  getTransposeSemitones() const noexcept { return transposeSemi; }

    void setInternalBpm (double bpm);
    double getInternalBpm() const noexcept { return internalBpm; }

    void setSyncToHost (bool sync) noexcept { syncToHost = sync; }
    bool isSyncToHost() const noexcept      { return syncToHost; }

    /** Genera eventos NoteOn/NoteOff en midiOut para el bloque actual. */
    void processBlock (juce::MidiBuffer& midiOut, int numSamples,
                       double hostBpm, bool hostPlaying);

    double getCurrentBeat() const noexcept { return currentBeat; }

private:
    struct ActiveNote
    {
        int    midiNote = -1;
        double endBeat  = 0.0;
    };

    void flushActiveNotes (juce::MidiBuffer& midiOut, int samplePos);

    double sampleRate    = 44100.0;
    bool   playing       = false;
    bool   wasPlaying    = false;
    bool   syncToHost    = false;
    int    patternIndex  = 0;
    int    transposeSemi = 0;
    double internalBpm   = 115.0;
    double currentBeat   = 0.0;

    std::vector<ActiveNote> activeNotes;
};

} // namespace dkb
