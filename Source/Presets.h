#pragma once
#include "Common.h"

struct Preset
{
    juce::String name;
    std::map<juce::String, float> values;   // parametre id -> gercek deger
};

namespace Presets
{
    constexpr int kNumPresets = 127;
    extern const char* const kCategoryNames[8];
    extern const int kCategoryStart[9];

    // defaults: tum parametrelerin varsayilan degerleri
    std::vector<Preset> makeFactoryBank (const std::map<juce::String, float>& defaults);
}
