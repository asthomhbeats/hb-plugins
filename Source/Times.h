// Figuras del delay al tempo
#pragma once

#include <juce_core/juce_core.h>

namespace hb
{
inline juce::StringArray delayNames()  { return { "Free", "1/2", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16", "1/32" }; }
inline constexpr float delayBeats[] = { 0.0f, 2.0f, 1.5f, 1.0f, 2.0f / 3.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.25f, 0.125f };
}
