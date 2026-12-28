/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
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
int  currentSkinIndex();
void setSkinIndex(int i);
void cycleSkin(int dir);
const SkinTheme& currentSkin();

} // namespace lg
