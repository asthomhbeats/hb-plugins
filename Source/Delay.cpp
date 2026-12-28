// HB Delay
#include "Plugin.h"
#include "Times.h"
#include "dsp/Delay.h"

namespace hb
{
const Spec& spec()
{
    static const Spec s { "HB Delay", 0xff2f6b4c, 0xff17422c,
        { { "time",     "Time",     20.0f,  2000.0f,  350.0f,  350.0f,  "ms" },
          { "feedback", "Feedback", 0.0f,   0.95f,    0.475f,  0.4f,    ""   },
          { "lowcut",   "Low cut",  20.0f,  2000.0f,  250.0f,  20.0f,   "Hz" },
          { "highcut",  "High cut", 500.0f, 18000.0f, 4000.0f, 6000.0f, "Hz" },
          { "wow",      "Wow",      0.0f,   1.0f,     0.5f,    0.2f,    ""   },
          { "mix",      "Mix",      0.0f,   1.0f,     0.5f,    0.3f,    ""   },
          { "output",   "Output",   -18.0f, 12.0f,    -3.0f,   0.0f,    "dB" } },
        { { "sync",  "Sync",  delayNames(), 0 },
          { "style", "Style", { "Clean", "Tape", "Analog" }, 1 } },
        { { "pingpong", "Ping-pong", true } },
        { { "ECHO",   { "time", "feedback", "mix" } },
          { "TONE",   { "lowcut", "highcut", "wow" } },
          { "OUTPUT", { "output" } } }, "MODE", 12.0 };
    return s;
}

struct DelayEffect final : Effect
{
    void prepare (double sr) override { delay.prepare (sr); }
    void reset() override { delay.reset(); }

    void process (float& l, float& r, const float* v, const int* c, double bpm) override
    {
        DelayParams p;
        const float beats = delayBeats[juce::jlimit (0, 9, c[0])];
        p.timeMs = beats > 0.0f ? static_cast<float> (60000.0 * beats / bpm) : v[0];
        p.feedback = v[1];
        p.lowCutHz = v[2];
        p.toneHz = v[3];
        p.wow = v[4];
        p.style = c[1];
        p.pingPong = c[2] != 0;
        float echoL = 0.0f, echoR = 0.0f;
        delay.process (l, r, p, echoL, echoR);
        blend (l, echoL, v[5]);
        blend (r, echoR, v[5]);
        const float gain = juce::Decibels::decibelsToGain (v[6]);
        l *= gain;
        r *= gain;
    }

    Delay delay;
};

std::unique_ptr<Effect> makeEffect() { return std::make_unique<DelayEffect>(); }
} // namespace hb
