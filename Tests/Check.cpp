// Procesa ruido y silencio con todo por defecto y al maximo, prueba el estado
// y guarda una captura de la pantalla.
#include "Plugin.h"

#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    bool ok = true;
    auto run = [&] (const char* name)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        juce::Random random (1);
        float peak = 0.0f, tail = 0.0f;
        p->prepareToPlay (48000.0, 512);
        for (int block = 0; block < 600; ++block)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    buffer.setSample (c, i, block < 100 ? 0.5f * (random.nextFloat() - 0.5f) : 0.0f);
            p->processBlock (buffer, midi);
            const float m = buffer.getMagnitude (0, 512);
            ok = ok && std::isfinite (m) && m < 8.0f;
            peak = juce::jmax (peak, m);
            if (block == 120) tail = m;
        }
        std::printf ("%s %s: pico %.2f, cola %.4f\n", p->getName().toRawUTF8(), name, peak, tail);
        ok = ok && peak > 0.05f;
    };
    run ("por defecto");

    juce::MemoryBlock state;
    p->getStateInformation (state);
    for (auto* parameter : p->getParameters())
        parameter->setValueNotifyingHost (1.0f);
    run ("al maximo");
    p->setStateInformation (state.getData(), (int) state.getSize());
    run ("estado recuperado");

    std::unique_ptr<juce::AudioProcessorEditor> editor (p->createEditorAndMakeActive());
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    if (argc > 1)
    {
        const juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat().writeImageToStream (image, out);
    }
    std::puts (ok ? "OK" : "FALLA");
    return ok ? 0 : 1;
}
