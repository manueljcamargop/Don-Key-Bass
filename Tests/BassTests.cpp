#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "midi/MidiPatternLibrary.h"
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    using namespace dkb;

    struct Metrics
    {
        float rms = 0.0f;
        float peak = 0.0f;
        float highRatio = 0.0f; // Energía relativa > 800 Hz (proxy de brillo / centroide)
        bool  allFinite = true;
    };

    std::vector<float> renderNoteMono (EngineParams ep, int midiNote, float velocity,
                                       double sampleRate, double seconds)
    {
        BassEngine engine;
        engine.prepare (sampleRate, 512);
        engine.noteOn (midiNote, velocity, ep);

        const int totalSamples = static_cast<int> (sampleRate * seconds);
        std::vector<float> out (static_cast<size_t> (totalSamples), 0.0f);

        juce::AudioBuffer<float> block (2, 512);
        int written = 0;
        while (written < totalSamples)
        {
            const int n = std::min (512, totalSamples - written);
            block.clear();
            engine.renderBlock (block, 0, n, ep);
            const float* l = block.getReadPointer (0);
            const float* r = block.getReadPointer (1);
            for (int i = 0; i < n; ++i)
                out[static_cast<size_t> (written + i)] = 0.5f * (l[i] + r[i]);
            written += n;
        }
        return out;
    }

    Metrics analyzeSignal (const std::vector<float>& sig, double sampleRate)
    {
        Metrics m;
        double sumSq = 0.0;
        double highSq = 0.0;

        // Filtro pasa-altos a ~250 Hz (armónicos medios/agudos del bajo eléctrico)
        const float alpha = std::exp (-6.2831853f * 250.0f / static_cast<float> (sampleRate));
        float lp = 0.0f;

        for (float x : sig)
        {
            if (! std::isfinite (x))
                m.allFinite = false;
            m.peak = std::max (m.peak, std::abs (x));
            sumSq += static_cast<double> (x) * static_cast<double> (x);

            lp = (1.0f - alpha) * x + alpha * lp;
            const float hp = x - lp;
            highSq += static_cast<double> (hp) * static_cast<double> (hp);
        }

        m.rms = static_cast<float> (std::sqrt (sumSq / std::max<size_t> (1, sig.size())));
        m.highRatio = (sumSq > 1.0e-10) ? static_cast<float> (std::sqrt (highSq / sumSq)) : 0.0f;
        return m;
    }

    /** Estima la frecuencia fundamental vía autocorrelación normalizada en ventana estable. */
    double estimateFundamentalHz (const std::vector<float>& sig, double sampleRate, double expectedHz)
    {
        const int start = static_cast<int> (sampleRate * 0.12);
        const int winLen = static_cast<int> (sampleRate * 0.25);
        if (start + winLen >= static_cast<int> (sig.size()))
            return 0.0;

        const double expectedLag = sampleRate / expectedHz;
        const int minLag = std::max (20, static_cast<int> (std::floor (expectedLag * 0.85)));
        const int maxLag = std::min (winLen / 2, static_cast<int> (std::ceil (expectedLag * 1.15)));

        auto corr = [&] (int lag) -> double
        {
            double s = 0.0;
            for (int i = 0; i < winLen - maxLag; ++i)
                s += static_cast<double> (sig[static_cast<size_t> (start + i)])
                   * static_cast<double> (sig[static_cast<size_t> (start + i + lag)]);
            return s;
        };

        int bestLag = minLag;
        double bestVal = -1.0e30;
        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            const double c = corr (lag);
            if (c > bestVal)
            {
                bestVal = c;
                bestLag = lag;
            }
        }

        // Interpolación parabólica para precisión sub-muestra
        const double cPrev = corr (std::max (minLag, bestLag - 1));
        const double cNext = corr (std::min (maxLag, bestLag + 1));
        const double denom = (cPrev - 2.0 * bestVal + cNext);
        double frac = 0.0;
        if (std::abs (denom) > 1.0e-12)
            frac = 0.5 * (cPrev - cNext) / denom;

        return sampleRate / (static_cast<double> (bestLag) + frac);
    }

    int failures = 0;

    void check (bool cond, const std::string& msg)
    {
        if (cond)
        {
            std::cout << "  [PASS] " << msg << "\n";
        }
        else
        {
            std::cerr << "  [FAIL] " << msg << "\n";
            ++failures;
        }
    }
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    // Utilidad opcional: exportar los 12 patrones .mid a un directorio
    if (argc >= 3 && std::string (argv[1]) == "--export-midi")
    {
        juce::File dir (argv[2]);
        dir.createDirectory();
        const auto& pats = getBassPatterns();
        for (int i = 0; i < static_cast<int> (pats.size()); ++i)
        {
            const auto& p = pats[static_cast<size_t> (i)];
            juce::String fname = juce::String::formatted ("%02d_", i + 1)
                               + juce::String (p.name).replaceCharacters (" /\\:*?\"<>|", "----------")
                               + ".mid";
            const bool ok = exportPatternToMidiFile (i, 0, p.defaultBpm, dir.getChildFile (fname));
            if (! ok)
            {
                std::cerr << "Error exporting " << fname << "\n";
                return 1;
            }
        }
        std::cout << "Exported " << pats.size() << " MIDI files to " << dir.getFullPathName() << "\n";
        return 0;
    }

    // Utilidad opcional: capturar screenshot PNG de la UI real del plugin
    if (argc >= 3 && std::string (argv[1]) == "--render-ui")
    {
        DonKeyBassAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        // Simular una nota activa para ver el traste/cuerda iluminados en la captura
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer mb;
        mb.addEvent (juce::MidiMessage::noteOn (1, 28, 0.90f), 0); // E1
        proc.processBlock (buf, mb);

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1080, 710);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        juce::File outFile (argv[2]);
        if (outFile.existsAsFile()) outFile.deleteFile();
        juce::FileOutputStream stream (outFile);
        juce::PNGImageFormat png;
        if (! png.writeImageToStream (img, stream))
        {
            std::cerr << "Failed to write UI PNG\n";
            return 1;
        }
        std::cout << "Rendered UI snapshot to " << outFile.getFullPathName() << "\n";
        return 0;
    }

    std::cout << "=== Don-Key Bass (5-String Electric Bass VST3) Test Suite ===\n";

    // 1. Prueba de afinación exacta (B0, E1, A1, D2, G2, E2, G3)
    std::cout << "\n[1] Tuning Accuracy (B0 - G3 @ 48 kHz)\n";
    {
        EngineParams clean;
        clean.ampMode = AmpMode::DirectDI;
        clean.drive   = 0.0f;
        clean.comp    = 0.0f;
        clean.tone    = 0.85f;
        clean.pu1PosMm = 155.0f;
        clean.pu1Vol   = 1.0f;
        clean.pu2Vol   = 0.0f;

        const std::array<int, 7> notes { 23, 28, 33, 38, 43, 40, 55 };
        for (int midi : notes)
        {
            const double expectedHz = 440.0 * std::pow (2.0, (midi - 69) / 12.0);
            auto sig = renderNoteMono (clean, midi, 0.85f, 48000.0, 0.6);
            const double measuredHz = estimateFundamentalHz (sig, 48000.0, expectedHz);
            const double centsErr = std::abs (1200.0 * std::log2 (measuredHz / expectedHz));
            const auto m = analyzeSignal (sig, 48000.0);
            check (m.allFinite && m.rms > 0.01f && centsErr < 8.0,
                   "MIDI " + std::to_string (midi) + " expected=" + std::to_string (expectedHz)
                   + "Hz measured=" + std::to_string (measuredHz)
                   + "Hz err=" + std::to_string (centsErr) + " cents");
        }
    }

    // 2. Prueba física de posición del dedo/púa (Pluck Position: Bridge vs Neck)
    std::cout << "\n[2] Pluck Position Physics (Bridge 48mm vs Neck 235mm)\n";
    {
        EngineParams ep;
        ep.ampMode = AmpMode::DirectDI;
        ep.drive = 0.0f;
        ep.comp = 0.0f;
        ep.tone = 0.95f;
        ep.pu1PosMm = 140.0f;
        ep.pu1Vol = 1.0f;
        ep.pu2Vol = 0.0f;

        ep.pluckPosMm = 48.0f;
        const auto mBridge = analyzeSignal (renderNoteMono (ep, 28, 0.85f, 48000.0, 0.5), 48000.0);

        ep.pluckPosMm = 235.0f;
        const auto mNeck = analyzeSignal (renderNoteMono (ep, 28, 0.85f, 48000.0, 0.5), 48000.0);

        check (mBridge.allFinite && mNeck.allFinite && mBridge.highRatio > mNeck.highRatio * 1.15f,
               "Plucking near bridge is brighter (highRatio bridge=" + std::to_string (mBridge.highRatio)
               + " vs neck=" + std::to_string (mNeck.highRatio) + ")");
    }

    // 3. Prueba física de movimiento de pickups (Pickup Pos: Bridge 50mm vs Neck 210mm)
    std::cout << "\n[3] Movable Pickup Physics (50mm Bridge vs 210mm Neck)\n";
    {
        EngineParams ep;
        ep.ampMode = AmpMode::DirectDI;
        ep.drive = 0.0f;
        ep.comp = 0.0f;
        ep.tone = 0.95f;
        ep.pluckPosMm = 125.0f;
        ep.pu1Vol = 1.0f;
        ep.pu2Vol = 0.0f;

        ep.pu1PosMm = 50.0f;
        const auto mPuBridge = analyzeSignal (renderNoteMono (ep, 33, 0.85f, 48000.0, 0.5), 48000.0);

        ep.pu1PosMm = 210.0f;
        const auto mPuNeck = analyzeSignal (renderNoteMono (ep, 33, 0.85f, 48000.0, 0.5), 48000.0);

        check (mPuBridge.allFinite && mPuNeck.allFinite && mPuBridge.highRatio > mPuNeck.highRatio * 1.15f,
               "Bridge pickup is brighter than Neck pickup (bridge=" + std::to_string (mPuBridge.highRatio)
               + " vs neck=" + std::to_string (mPuNeck.highRatio) + ")");
    }

    // 4. Prueba Finger vs Pick
    std::cout << "\n[4] Play Style Physics (Finger vs Pick)\n";
    {
        EngineParams ep;
        ep.ampMode = AmpMode::DirectDI;
        ep.drive = 0.0f;
        ep.comp = 0.0f;
        ep.tone = 0.95f;
        ep.attackHardness = 0.70f;

        ep.playStyle = PlayStyle::Finger;
        const auto mFinger = analyzeSignal (renderNoteMono (ep, 28, 0.85f, 48000.0, 0.35), 48000.0);

        ep.playStyle = PlayStyle::Pick;
        const auto mPick = analyzeSignal (renderNoteMono (ep, 28, 0.85f, 48000.0, 0.35), 48000.0);

        check (mFinger.allFinite && mPick.allFinite && mPick.highRatio > mFinger.highRatio * 1.20f,
               "Pick attack is brighter than Finger (pick=" + std::to_string (mPick.highRatio)
               + " vs finger=" + std::to_string (mFinger.highRatio) + ")");
    }

    // 5. Prueba de los 12 Presets de Género + Estabilidad en PluginProcessor
    std::cout << "\n[5] All 12 Genre Presets & Processor Stability\n";
    {
        DonKeyBassAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (2, 512);

        for (int p = 0; p < proc.getNumPrograms(); ++p)
        {
            proc.applyFactoryPreset (p, false);
            bool finite = true;
            float peak = 0.0f;
            for (int blk = 0; blk < 20; ++blk)
            {
                juce::MidiBuffer mb;
                if (blk == 0)
                    mb.addEvent (juce::MidiMessage::noteOn (1, 23 + (p % 5) * 5, 0.88f), 0);
                if (blk == 12)
                    mb.addEvent (juce::MidiMessage::noteOff (1, 23 + (p % 5) * 5), 0);

                proc.processBlock (buf, mb);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float* d = buf.getReadPointer (ch);
                    for (int i = 0; i < 512; ++i)
                    {
                        if (! std::isfinite (d[i])) finite = false;
                        peak = std::max (peak, std::abs (d[i]));
                    }
                }
            }
            check (finite && peak > 0.02f && peak <= 1.05f,
                   "Preset " + std::to_string (p) + " (" + proc.getProgramName (p).toStdString()
                   + ") peak=" + std::to_string (peak));
        }
    }

    // 6. Prueba de los 12 Patrones MIDI por género (reproducción + exportación .mid)
    std::cout << "\n[6] All 12 Genre MIDI Patterns (Playback + SMF .mid Export)\n";
    {
        const auto& pats = getBassPatterns();
        check (pats.size() == 12, "12 genre patterns available");

        auto tmpDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("donkey_bass_midi_test");
        tmpDir.createDirectory();

        for (int i = 0; i < static_cast<int> (pats.size()); ++i)
        {
            // Verificar generación SMF .mid y lectura de vuelta
            auto f = tmpDir.getChildFile ("pat_" + juce::String (i) + ".mid");
            const bool exported = exportPatternToMidiFile (i, 0, pats[static_cast<size_t> (i)].defaultBpm, f);
            juce::MidiFile readBack;
            juce::FileInputStream in (f);
            const bool parsed = exported && in.openedOk() && readBack.readFrom (in) && readBack.getNumTracks() == 1;
            const int numEvents = parsed ? readBack.getTrack (0)->getNumEvents() : 0;

            // Verificar MidiPatternPlayer
            MidiPatternPlayer player;
            player.prepare (48000.0);
            player.setPatternIndex (i);
            player.setPlaying (true);
            int noteOns = 0;
            for (int blk = 0; blk < 380; ++blk)
            {
                juce::MidiBuffer mb;
                player.processBlock (mb, 512, 120.0, true);
                for (const auto meta : mb)
                    if (meta.getMessage().isNoteOn())
                        ++noteOns;
            }

            check (parsed && numEvents > 10 && noteOns >= 4,
                   "Pattern " + std::to_string (i) + " (" + pats[static_cast<size_t> (i)].name
                   + ") smfEvents=" + std::to_string (numEvents) + " playedNoteOns=" + std::to_string (noteOns));
        }
        tmpDir.deleteRecursively();
    }

    // 7. Prueba de guardado y restauración de estado (APVTS + Preset + Patrón)
    std::cout << "\n[7] State Save & Restore\n";
    {
        DonKeyBassAudioProcessor p1;
        p1.prepareToPlay (48000.0, 512);
        if (auto* paramPu1 = p1.getAPVTS().getParameter (param::pu1Pos))
            paramPu1->setValueNotifyingHost (paramPu1->convertTo0to1 (188.5f));
        if (auto* paramPluck = p1.getAPVTS().getParameter (param::pluckPos))
            paramPluck->setValueNotifyingHost (paramPluck->convertTo0to1 (77.0f));
        p1.setPatternIndex (5);

        juce::MemoryBlock state;
        p1.getStateInformation (state);

        DonKeyBassAudioProcessor p2;
        p2.prepareToPlay (48000.0, 512);
        p2.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

        const auto ep2 = p2.readEngineParams();
        check (std::abs (ep2.pu1PosMm - 188.5f) < 1.0f
               && std::abs (ep2.pluckPosMm - 77.0f) < 1.0f
               && p2.getPatternIndex() == 5,
               "State restored exact pickup pos, pluck pos, and MIDI pattern");
    }

    std::cout << "\n=== Result: " << (failures == 0 ? "ALL PASSED" : std::to_string (failures) + " FAILED") << " ===\n";
    return failures == 0 ? 0 : 1;
}
