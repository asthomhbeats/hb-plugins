// Base comun de los tres plugins: parametros, estado, pantalla e instancia.
// Cada plugin solo describe sus controles (Spec) y su proceso de audio.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <functional>
#include <memory>
#include <vector>

#if HB_HAS_LOGO_FONT
 #include <BinaryData.h>
#endif

namespace hb
{

struct Knob
{
    const char* id;
    const char* name;
    float lo, hi, centre, def;
    const char* unit;
};

struct Menu   { const char* id; const char* name; juce::StringArray items; int def; };
struct Toggle { const char* id; const char* name; bool def; };

// Bloque de la pantalla: titulo y perillas en el orden en que se ven
struct Section { const char* title; std::vector<const char*> knobs; };

struct Spec
{
    const char* title;
    juce::uint32 background, accent;
    std::vector<Knob> knobs;
    std::vector<Menu> menus;
    std::vector<Toggle> toggles;
    std::vector<Section> sections;
    const char* switches; // titulo del bloque de menus y botones
    double tailSeconds;
};

// Efecto: prepare y process corren fuera y dentro del hilo de audio
struct Effect
{
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate) = 0;
    virtual void reset() = 0;
    // values: perillas ya suavizadas; choices: menus y luego botones
    virtual void process (float& left, float& right, const float* values, const int* choices, double bpm) = 0;
};

const Spec& spec();
std::unique_ptr<Effect> makeEffect();

// Seco y mojado completos a la mitad; en 1 solo mojado (para envios)
inline void blend (float& dry, float wet, float mix)
{
    dry = dry * juce::jmin (1.0f, 2.0f - 2.0f * mix) + wet * juce::jmin (1.0f, 2.0f * mix);
}

class Processor final : public juce::AudioProcessor
{
public:
    Processor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "state", layout()), effect (makeEffect())
    {
        for (const auto& k : spec().knobs)     knobValues.push_back (apvts.getRawParameterValue (k.id));
        for (const auto& m : spec().menus)     choiceValues.push_back (apvts.getRawParameterValue (m.id));
        for (const auto& t : spec().toggles)   choiceValues.push_back (apvts.getRawParameterValue (t.id));
        smooth.resize (knobValues.size());
        values.resize (knobValues.size());
        choices.resize (choiceValues.size());
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout out;
        for (const auto& k : spec().knobs)
        {
            juce::NormalisableRange<float> range (k.lo, k.hi);
            range.setSkewForCentre (k.centre);
            const juce::String unit (k.unit);
            auto text = [unit] (float v, int)
            {
                const float a = std::abs (v);
                return juce::String (v, a >= 100.0f ? 0 : a >= 10.0f ? 1 : 2) + (unit.isEmpty() ? "" : " " + unit);
            };
            out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { k.id, 1 }, k.name, range, k.def,
                        juce::AudioParameterFloatAttributes().withStringFromValueFunction (text)));
        }
        for (const auto& m : spec().menus)
            out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { m.id, 1 }, m.name, m.items, m.def));
        for (const auto& t : spec().toggles)
            out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { t.id, 1 }, t.name, t.def));
        return out;
    }

    void prepareToPlay (double sampleRate, int) override
    {
        effect->prepare (sampleRate);
        for (size_t i = 0; i < smooth.size(); ++i)
        {
            smooth[i].reset (sampleRate, 0.03);
            smooth[i].setCurrentAndTargetValue (knobValues[i]->load());
        }
    }

    void releaseResources() override {}
    void reset() override { effect->reset(); }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
        return (out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono()))
               || (out == juce::AudioChannelSet::mono() && in == out);
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        double bpm = 120.0;
        if (auto* head = getPlayHead())
            if (auto position = head->getPosition())
                bpm = juce::jlimit (20.0, 400.0, position->getBpm().orFallback (120.0));

        for (size_t i = 0; i < smooth.size(); ++i)
            smooth[i].setTargetValue (knobValues[i]->load());
        for (size_t i = 0; i < choices.size(); ++i)
            choices[i] = juce::roundToInt (choiceValues[i]->load());

        const int channels = getTotalNumOutputChannels();
        auto* left = buffer.getWritePointer (0);
        auto* right = channels > 1 ? buffer.getWritePointer (1) : nullptr;
        const bool monoIn = getTotalNumInputChannels() < 2;

        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            for (size_t i = 0; i < smooth.size(); ++i)
                values[i] = smooth[i].getNextValue();
            float l = left[n];
            float r = right != nullptr && ! monoIn ? right[n] : l;
            effect->process (l, r, values.data(), choices.data(), bpm);
            left[n] = right != nullptr ? l : 0.5f * (l + r);
            if (right != nullptr)
                right[n] = r;
        }
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return spec().title; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return spec().tailSeconds; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& data) override
    {
        if (auto xml = apvts.copyState().createXml())
            copyXmlToBinary (*xml, data);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (apvts.state.getType()))
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState apvts;

private:
    std::unique_ptr<Effect> effect;
    std::vector<std::atomic<float>*> knobValues, choiceValues;
    std::vector<juce::SmoothedValue<float>> smooth;
    std::vector<float> values;
    std::vector<int> choices;
};

} // namespace hb
