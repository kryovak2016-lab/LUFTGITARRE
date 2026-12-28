/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
#include "SkinTheme.h"

namespace lg {

static const std::array<SkinTheme, 6> g_skins = {{
    { "hive",     "HIVE",             juce::Colour(0xffc85a5a), juce::Colour(0x1a966e28), juce::Colour(0x0f966e28), juce::Colour(0xff78dcb4) },
    { "crown",    "VIOLET CROWN",     juce::Colour(0xff8cffeb), juce::Colour(0x1a6e0f1e), juce::Colour(0x0f6e0f1e), juce::Colour(0xffff96be) },
    { "candy",    "CANDY ARCADE",     juce::Colour(0xffff78e6), juce::Colour(0x1a3c145a), juce::Colour(0x0f3c145a), juce::Colour(0xff78ff78) },
    { "wire",     "WIRE COSMOS",      juce::Colour(0xff78beff), juce::Colour(0x1a0a1028), juce::Colour(0x0f0a1028), juce::Colour(0xffb4dcff) },
    { "orca",     "ORCA SMOKE",       juce::Colour(0xffb48cff), juce::Colour(0x1a281e46), juce::Colour(0x0f281e46), juce::Colour(0xffffb48c) },
    { "sunburst", "SUNBURST CLASSIC", juce::Colour(0xffffe6a0), juce::Colour(0x1a462814), juce::Colour(0x0f462814), juce::Colour(0xffffa03c) },
}};

static int g_current = 0;

const std::array<SkinTheme, 6>& allSkins() { return g_skins; }
int currentSkinIndex() { return g_current; }
void setSkinIndex(int i) { const int n = (int)g_skins.size(); g_current = ((i % n) + n) % n; }
void cycleSkin(int dir) { setSkinIndex(g_current + (dir < 0 ? -1 : 1)); }
const SkinTheme& currentSkin() { return g_skins[(size_t)g_current]; }

} // namespace lg
