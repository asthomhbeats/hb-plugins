// Niceverb
#include "Plugin.h"
#include "dsp/Reverb.h"

namespace hb
{
const Spec& spec()
{
    static const Spec s { "Niceverb", 0xffa62f2a, 0xff6e1714,
        { { "decay",    "Decay",    0.2f,    20.0f,    3.0f,    3.0f,     "s"  },
          { "size",     "Size",     0.0f,    1.0f,     0.5f,    0.5f,     ""   },
          { "predelay", "Predelay", 0.0f,    250.0f,   60.0f,   20.0f,    "ms" },
          { "damping",  "Damping",  0.0f,    1.0f,     0.5f,    0.5f,     ""   },
          { "mod",      "Mod",      0.0f,    1.0f,     0.5f,    0.3f,     ""   },
          { "lowcut",   "Low cut",  20.0f,   2000.0f,  250.0f,  20.0f,    "Hz" },
          { "highcut",  "High cut", 1000.0f, 20000.0f, 6000.0f, 20000.0f, "Hz" },
          { "mix",      "Mix",      0.0f,    1.0f,     0.5f,    0.3f,     ""   },
          { "output",   "Output",   -18.0f,  12.0f,    -3.0f,   0.0f,     "dB" } },
        { { "mode",   "Mode",   { "Room", "Plate", "Hall" }, 2 },
          { "colour", "Colour", { "Bright", "Dark", "Vintage" }, 2 } },
        {},
        { { "REVERB", { "mix", "predelay", "decay" } },
          { "SHAPE",  { "size", "damping", "mod" } },
          { "TONE",   { "lowcut", "highcut", "output" } } }, "MODE", 20.0 };
    return s;
}

struct ReverbEffect final : Effect
{
    void prepare (double sr) override { reverb.prepare (sr); }
    void reset() override { reverb.reset(); }

    void process (float& l, float& r, const float* v, const int* c, double) override
    {
        ReverbParams p;
        p.decaySeconds = v[0];
        p.size = v[1];
        p.predelayMs = v[2];
        p.damping = v[3];
        p.modulation = v[4];
        p.lowCutHz = v[5];
        p.highCutHz = v[6];
        p.mode = c[0];
        p.colour = c[1];
        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (l, r, p, wetL, wetR);
        blend (l, wetL, v[7]);
        blend (r, wetR, v[7]);
        const float gain = juce::Decibels::decibelsToGain (v[8]);
        l *= gain;
        r *= gain;
    }

    Reverb reverb;
};

std::unique_ptr<Effect> makeEffect() { return std::make_unique<ReverbEffect>(); }
} // namespace hb
