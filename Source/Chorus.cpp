// HB Vintage Chorus: dos lineas al estilo Juno-60, con los botones I y II
#include "Plugin.h"
#include "dsp/Chorus.h"

namespace hb
{
const Spec& spec()
{
    static const Spec s { "HB Vintage Chorus", 0xffb4581c, 0xff7a3608,
        { { "amount", "Chorus", 0.0f, 1.0f, 0.5f, 0.7f, "" },
          { "output", "Output", -18.0f, 12.0f, -3.0f, 0.0f, "dB" } },
        {},
        { { "one", "I", true }, { "two", "II", false } },
        { { "CHORUS", { "amount" } }, { "OUTPUT", { "output" } } }, "JUNO", 0.05 };
    return s;
}

struct ChorusEffect final : Effect
{
    void prepare (double sr) override
    {
        chorus.prepare (sr);
        level.reset (sr, 0.05);
    }
    void reset() override { chorus.reset(); }

    void process (float& l, float& r, const float* v, const int* c, double) override
    {
        const bool one = c[0] != 0, two = c[1] != 0;
        if (one || two)
            mode = one && two ? 2 : two ? 1 : 0;    // los dos a la vez = I+II, como en el Juno
        level.setTargetValue (one || two ? v[0] : 0.0f);
        chorus.process (l, r, mode, level.getNextValue());
        const float gain = juce::Decibels::decibelsToGain (v[1]);
        l *= gain;
        r *= gain;
    }

    Chorus chorus;
    juce::SmoothedValue<float> level;
    int mode = 0;
};

std::unique_ptr<Effect> makeEffect() { return std::make_unique<ChorusEffect>(); }
} // namespace hb
