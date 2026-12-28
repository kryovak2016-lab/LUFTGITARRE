#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace lg {

struct SkinTheme
{
    const char* id;
    const char* name;
    juce::Colour neonGlow;
    juce::Colour panelTint;
    juce::Colour guitarTint;
    juce::Colour accent;
};

const std::array<SkinTheme, 6>& allSkins();
int currentSkinIndex();
void setSkinIndex(int i);
void cycleSkin(int direction);
const SkinTheme& currentSkin();

} // namespace lg
