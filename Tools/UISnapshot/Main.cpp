// spectrair_ui_snapshot - renders the plugin editor off-screen to a PNG after processing synthetic
// material (harmonic voice-like tone with a resonance, sibilant bursts), so the interface can be
// reviewed without a host.
//
//   spectrair_ui_snapshot <out.png> [width height [page 0..7 [bands|history|browser|safe|song|reference|learn|link ...]]]
//   link: a second instance, Lead of group A, plays a voice-like part next to this one (Background of group A).
//   song: the song profile is learned from the material; reference: a brighter reference is matched (with song);
//   learn: LEARN captures 3 s and proposes its settings.

#include "Plugin/PluginEditor.h"
#include "Plugin/PluginProcessor.h"

#include <cmath>

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf ("usage: spectrair_ui_snapshot <out.png> [width height [page [bands|history|browser|safe|song|reference|learn|link ...]]]\n");
        return 2;
    }
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
    const int width = argc >= 4 ? std::atoi (argv[2]) : spectrair::SpectrairEditor::kWidth;
    const int height = argc >= 4 ? std::atoi (argv[3]) : spectrair::SpectrairEditor::kHeight;
    const int page = argc >= 5 ? std::atoi (argv[4]) : 0;
    juce::StringArray options;
    for (int i = 5; i < argc; ++i)
        options.add (argv[i]);

    juce::ScopedJuceInitialiser_GUI juceInit;
    spectrair::SpectrairProcessor processor;
    auto set = [&processor] (const char* pid, float v) {
        if (auto* p = processor.getValueTreeState().getParameter (pid))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    namespace id = spectrair::params::id;
    set (id::depth, 0.7f);
    set (id::sensitivity, 0.6f);
    set (id::midAir, 0.45f);
    set (id::highAir, 0.5f);
    set (id::density, 0.35f);
    if (options.contains ("bands"))
    {
        using P = spectrair::params::BandParameter;
        auto band = [&set] (int b, float hz, float sens, float width) {
            const auto at = [b] (P p) { return spectrair::params::bandId (b, p); };
            set (at (P::On).toRawUTF8(), 1.0f);
            set (at (P::Hz).toRawUTF8(), hz);
            set (at (P::Sens).toRawUTF8(), sens);
            set (at (P::Width).toRawUTF8(), width);
        };
        band (0, 220.0f, -5.0f, 1.2f);
        band (3, 3200.0f, 6.0f, 0.8f);
        band (5, 9000.0f, 3.0f, 0.6f);
    }
    const double fs = 48000.0;
    const int block = 480;
    processor.setPlayConfigDetails (2, 2, fs, block);
    processor.prepareToPlay (fs, block);

    // Instances that talk: this one makes room for a lead in the same group (both in this process, as in a host).
    std::unique_ptr<spectrair::SpectrairProcessor> lead;
    if (options.contains ("link"))
    {
        set (id::linkGroup, 1.0f);  // A
        set (id::linkRole, 2.0f);   // Background
        set (id::makeRoom, 0.7f);
        lead = std::make_unique<spectrair::SpectrairProcessor>();
        for (auto [pid, v] : { std::pair { id::linkGroup, 1.0f }, std::pair { id::linkRole, 0.0f } }) // A, Lead
            if (auto* p = lead->getValueTreeState().getParameter (pid))
                p->setValueNotifyingHost (p->convertTo0to1 (v));
        lead->setPlayConfigDetails (2, 2, fs, block);
        lead->prepareToPlay (fs, block);
    }
    juce::AudioBuffer<float> leadBuffer (2, block);

    std::unique_ptr<juce::AudioProcessorEditor> editorBase (processor.createEditorAndMakeActive());
    auto* editor = dynamic_cast<spectrair::SpectrairEditor*> (editorBase.get());
    if (editor == nullptr)
        return 1;
    editor->setSize (width, height);
    editor->showPage (page);
    if (options.contains ("history")) editor->showHistory (true);
    if (options.contains ("safe")) spectrair::ui::colours::setColourBlindSafe (true);
    if (options.contains ("bands")) editor->selectBand (3);
    if (options.contains ("browser")) editor->openPresetBrowser();
    if (options.contains ("song") || options.contains ("reference")) processor.startSongLearning();
    if (options.contains ("learn")) processor.startLearn (3.0);

    // About 4 s: a 180 Hz harmonic tone (1/k) through a +10 dB resonance at 3.2 kHz, syllabic
    // envelope, sibilant noise bursts.
    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    juce::Random rng (7);
    double phase = 0.0;
    const double w0 = 2.0 * juce::MathConstants<double>::pi * 3200.0 / fs, alpha = std::sin (w0) / (2.0 * 12.0), A = std::pow (10.0, 10.0 / 40.0);
    const double b0 = 1 + alpha * A, b1 = -2 * std::cos (w0), b2 = 1 - alpha * A, a0 = 1 + alpha / A, a1 = -2 * std::cos (w0), a2 = 1 - alpha / A;
    double z1 = 0.0, z2 = 0.0;
    for (int b = 0; b < 400; ++b)
    {
        for (int i = 0; i < block; ++i)
        {
            const double t = (b * block + i) / fs;
            phase += 2.0 * juce::MathConstants<double>::pi * 180.0 * (1.0 + 0.004 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.0 * t)) / fs;
            double v = 0.0;
            for (int k = 1; k * 180 < 16000; ++k)
                v += std::sin (k * phase) / k;
            v *= 0.12 * (0.55 + 0.45 * std::sin (juce::MathConstants<double>::pi * std::fmod (t, 0.3) / 0.3));
            if (std::fmod (t, 1.1) < 0.09)
                v += 0.08 * (rng.nextFloat() * 2.0f - 1.0f);
            const double y = (b0 * v + z1) / a0;
            z1 = (b1 * v - a1 * y) / a0 + z2;
            z2 = (b2 * v - a2 * y) / a0;
            buffer.setSample (0, i, (float) y);
            buffer.setSample (1, i, (float) y);
        }
        if (lead != nullptr) // a part around 1-4 kHz, syllable by syllable
        {
            for (int i = 0; i < block; ++i)
            {
                const double t = (b * block + i) / fs;
                double v = 0.0;
                for (int k = 4; k * 330 < 4500; ++k)
                    v += std::sin (2.0 * juce::MathConstants<double>::pi * k * 330.0 * t) / k;
                v *= 0.1 * (std::fmod (t, 0.4) < 0.25 ? 1.0 : 0.0);
                leadBuffer.setSample (0, i, (float) v);
                leadBuffer.setSample (1, i, (float) v);
            }
            lead->processBlock (leadBuffer, midi);
        }
        processor.processBlock (buffer, midi);
        if (b % 3 == 0)
            editor->refreshFromProcessor();
    }
    if (options.contains ("song") || options.contains ("reference"))
    {
        processor.stopSongLearning();
        processor.processBlock (buffer, midi);
    }
    processor.waitForJobs();
    if (options.contains ("reference"))
    {
        // The same material, darker in the lows and brighter above 4 kHz.
        auto reference = processor.songProfile().spectrum;
        for (int b = 0; b < spectrair::LongTermSpectrum::kBands; ++b)
        {
            const double hz = spectrair::LongTermSpectrum::hzOf (b);
            reference.db[(std::size_t) b] += (float) (4.0 / (1.0 + std::pow (4000.0 / hz, 2.0)) - 2.5 / (1.0 + std::pow (hz / 250.0, 2.0)));
        }
        processor.setReference (reference, "Bright reference");
    }
    processor.waitForJobs();
    editor->refreshFromProcessor();
    for (int i = 0; i < 12; ++i) // the texts of the pages follow a few times a second
        editor->refreshFromProcessor();

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    if (! stream.openedOk() || ! png.writeImageToStream (image, stream))
        return 1;
    std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), image.getWidth(), image.getHeight());
    editorBase.reset();
    return 0;
}
