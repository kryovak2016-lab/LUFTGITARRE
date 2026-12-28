#include "SkinTheme.h"

namespace lg {

static const std::array<SkinTheme, 6> g_skins = {{
    { "hive", "HIVE", juce::Colour(0xffC85A5A), juce::Colour(0x1A966E28), juce::Colour(0x0F966E28), juce::Colour(0xff78DCB4) },
    { "crown", "VIOLET CROWN", juce::Colour(0xff8CFFEB), juce::Colour(0x1A6E0F1E), juce::Colour(0x0F6E0F1E), juce::Colour(0xffFF96BE) },
    { "candy", "CANDY ARCADE", juce::Colour(0xffFF78E6), juce::Colour(0x1A3C145A), juce::Colour(0x0F3C145A), juce::Colour(0xff78FF78) },
    { "wire", "WIRE COSMOS", juce::Colour(0xff78BEFF), juce::Colour(0x1A0A1028), juce::Colour(0x0F0A1028), juce::Colour(0xffB4DCFF) },
    { "orca", "ORCA SMOKE", juce::Colour(0xffB48CFF), juce::Colour(0x1A281E46), juce::Colour(0x0F281E46), juce::Colour(0xffFFB48C) },
    { "sunburst", "SUNBURST CLASSIC", juce::Colour(0xffFFE6A0), juce::Colour(0x1A462814), juce::Colour(0x0F462814), juce::Colour(0xffFFA03C) },
}};

static int g_current = 0;

const std::array<SkinTheme, 6>& allSkins() { return g_skins; }
int currentSkinIndex() { return g_current; }

void setSkinIndex(int i)
{
    const int n = (int)g_skins.size();
    g_current = ((i % n) + n) % n;
}

void cycleSkin(int direction) { setSkinIndex(g_current + (direction < 0 ? -1 : 1)); }
const SkinTheme& currentSkin() { return g_skins[(size_t)g_current]; }

} // namespace lg
