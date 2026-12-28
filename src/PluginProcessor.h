     /* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Strokes.h"
#include "guard.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace lgp {
enum Param { ART, PICKUP, VOL, TONE, MUTE, FRET, NOISE, VIB, HUMAN, SWING, COMP, DRIVE, GAIN, BASS, MID, TREBLE, CHORUS, DELAY, HALL, PATTERN, SLOT, S1, S2, S3, S4, SHAPE, SPEED, TWICE, SOLO, MPE, SPREAD, SLIDE, NPARAM };
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE && p != SLIDE; }
inline bool isChoice(int p) { return p <= PICKUP || p >= PATTERN; }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "art", "PLAYING", 0, 4, 0 }, { "pickup", "PICKUP", 0, 4, 2 }, { "vol", "VOLUME", -30, 12, 0 }, { "tone", "TONE", 0, 1, 1 }, { "mute", "MUTE", 0, 1, .5f },
    { "fret", "FRET", 0, 12, 5 }, { "noise", "NOISE", 0, 1, .5f }, { "vib", "VIBRATO", 0, 1, 0 }, { "human", "HUMAN", 0, 1, .5f }, { "swing", "SWING", 0, 1, 0 },
    { "comp", "SQUEEZE", 0, 1, 0 }, { "drive", "DRIVE", 0, 1, 0 }, { "gain", "GAIN", 0, 1, .2f }, { "bass", "BASS", 0, 1, .5f }, { "mid", "MIDDLE", 0, 1, .5f }, { "treble", "TREBLE", 0, 1, .5f },
    { "chorus", "CHORUS", 0, 1, 0 }, { "delay", "DELAY", 0, 1, 0 }, { "hall", "HALL", 0, 1, .2f },
    { "pattern", "PATTERN", 0, 1, 0 }, { "slot", "PATTERN KEY", 0, 3, 0 }, { "slot1", "PATTERN 1", 0, lg::NPAT - 1, 0 }, { "slot2", "PATTERN 2", 0, lg::NPAT - 1, 1 }, { "slot3", "PATTERN 3", 0, lg::NPAT - 1, 3 }, { "slot4", "PATTERN 4", 0, lg::NPAT - 1, 6 },
    { "shape", "ONE KEY", 0, lg::NSHAPE - 1, 0 }, { "speed", "SPEED", 0, 2, 1 }, { "double", "DOUBLE", 0, 1, 0 }, { "solo", "SOLO", 0, 1, 0 }, { "mpe", "MPE", 0, 1, 0 }, { "spread", "SPREAD", 0, 1, 0 }, { "slide", "SLIDE", 0, 1, 0 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "MIDNIGHT TOLL", { { PATTERN, 1 }, { SHAPE, 3 }, { S1, 0 }, { S2, 12 }, { S3, 2 }, { S4, 15 }, { MUTE, .54f }, { COMP, .34f }, { CHORUS, .36f }, { DELAY, .34f }, { HALL, .34f }, { TREBLE, .54f } } },
        { "GLASS HOTEL", { { PICKUP, 0 }, { NOISE, .35f }, { COMP, .42f }, { CHORUS, .62f }, { DELAY, .42f }, { HALL, .62f }, { VIB, .16f }, { S1, 1 }, { S2, 10 }, { S3, 14 }, { S4, 6 }, { TREBLE, .52f } } },
        { "OPEN ROAD", { { COMP, .34f }, { DRIVE, .28f }, { GAIN, .30f }, { BASS, .47f }, { TREBLE, .53f }, { CHORUS, .36f }, { DELAY, .32f }, { HALL, .34f }, { S1, 0 }, { S2, 12 }, { S3, 2 }, { S4, 15 } } },
        // ---- 14 strat skins presets ----
        { "SURF UP", { { PICKUP, 4 }, { TONE, .95f }, { MUTE, .15f }, { FRET, 2 }, { NOISE, .1f }, { VIB, .5f }, { HUMAN, .3f }, { COMP, .35f }, { GAIN, .25f }, { BASS, .4f }, { MID, .35f }, { TREBLE, .75f }, { CHORUS, .15f }, { DELAY, .35f }, { HALL, .6f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 1 }, { ART, 4 } } },
        { "BREKDOWN", { { PICKUP, 0 }, { TONE, .55f }, { MUTE, .45f }, { FRET, 7 }, { NOISE, .3f }, { VIB, .5f }, { HUMAN, .6f }, { COMP, .7f }, { DRIVE, .45f }, { GAIN, .55f }, { BASS, .65f }, { MID, .55f }, { TREBLE, .35f }, { CHORUS, .25f }, { DELAY, .5f }, { HALL, .6f }, { PATTERN, 1 }, { SHAPE, 1 }, { SPEED, 0 }, { ART, 1 } } },
        { "SUNSET JETTER", { { PICKUP, 2 }, { TONE, .7f }, { MUTE, .1f }, { FRET, 5 }, { NOISE, .35f }, { VIB, .6f }, { HUMAN, .6f }, { SWING, .2f }, { COMP, .25f }, { DRIVE, .2f }, { GAIN, .2f }, { BASS, .4f }, { MID, .5f }, { TREBLE, .55f }, { CHORUS, .7f }, { DELAY, .65f }, { HALL, .75f }, { PATTERN, 1 }, { SHAPE, 1 }, { SPEED, 1 }, { TWICE, 1 }, { SPREAD, 1 }, { ART, 4 } } },
        { "TREMBLING", { { PICKUP, 4 }, { TONE, .85f }, { MUTE, .05f }, { FRET, 4 }, { NOISE, .2f }, { VIB, .7f }, { HUMAN, .4f }, { COMP, .3f }, { DRIVE, .1f }, { GAIN, .3f }, { BASS, .35f }, { MID, .45f }, { TREBLE, .6f }, { CHORUS, .2f }, { DELAY, .3f }, { HALL, .45f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 1 }, { ART, 4 } } },
        { "ROCK FROATHING", { { PICKUP, 4 }, { TONE, .6f }, { MUTE, .65f }, { FRET, 8 }, { NOISE, .25f }, { VIB, .4f }, { HUMAN, .35f }, { COMP, .5f }, { DRIVE, .7f }, { GAIN, .85f }, { BASS, .6f }, { MID, .5f }, { TREBLE, .65f }, { CHORUS, .05f }, { DELAY, .1f }, { HALL, .25f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 2 }, { TWICE, 1 }, { ART, 1 } } },
        { "MY ROOM", { { PICKUP, 3 }, { TONE, .75f }, { MUTE, .2f }, { FRET, 5 }, { NOISE, .35f }, { VIB, .3f }, { HUMAN, .55f }, { SWING, .35f }, { COMP, .3f }, { DRIVE, .1f }, { GAIN, .15f }, { BASS, .4f }, { MID, .55f }, { TREBLE, .6f }, { CHORUS, .3f }, { DELAY, .15f }, { HALL, .35f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 1 }, { SPREAD, 1 }, { ART, 0 } } },
        { "ALIVE LIL PEEP", { { PICKUP, 0 }, { TONE, .45f }, { MUTE, .25f }, { FRET, 7 }, { NOISE, .3f }, { VIB, .5f }, { HUMAN, .7f }, { SWING, .1f }, { COMP, .4f }, { DRIVE, .15f }, { GAIN, .3f }, { BASS, .5f }, { MID, .45f }, { TREBLE, .3f }, { CHORUS, .35f }, { DELAY, .55f }, { HALL, .7f }, { PATTERN, 1 }, { SHAPE, 1 }, { SPEED, 0 }, { SOLO, 1 }, { ART, 4 } } },
        { "JIMI HENDRIX IT", { { PICKUP, 1 }, { TONE, .65f }, { MUTE, .3f }, { FRET, 9 }, { NOISE, .4f }, { VIB, .6f }, { HUMAN, .5f }, { SWING, .15f }, { COMP, .45f }, { DRIVE, .95f }, { GAIN, .7f }, { BASS, .5f }, { MID, .6f }, { TREBLE, .55f }, { CHORUS, .2f }, { DELAY, .4f }, { HALL, .5f }, { PATTERN, 0 }, { SHAPE, 0 }, { SPEED, 1 }, { SOLO, 1 } } },
        { "STEVE KNOWS", { { PICKUP, 0 }, { TONE, .7f }, { MUTE, .3f }, { FRET, 6 }, { NOISE, .3f }, { VIB, .7f }, { HUMAN, .6f }, { SWING, .25f }, { COMP, .4f }, { DRIVE, .5f }, { GAIN, .6f }, { BASS, .55f }, { MID, .65f }, { TREBLE, .5f }, { CHORUS, .1f }, { DELAY, .15f }, { HALL, .3f }, { PATTERN, 0 }, { SPEED, 1 } } },
        { "ROCK & 90s ALT", { { PICKUP, 4 }, { TONE, .7f }, { MUTE, .5f }, { FRET, 4 }, { NOISE, .2f }, { VIB, .25f }, { HUMAN, .35f }, { COMP, .3f }, { DRIVE, .25f }, { GAIN, .45f }, { BASS, .35f }, { MID, .6f }, { TREBLE, .65f }, { CHORUS, .1f }, { DELAY, .1f }, { HALL, .25f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 1 }, { TWICE, 1 }, { ART, 1 } } },
        { "SKY BLUES", { { PICKUP, 2 }, { TONE, .65f }, { MUTE, .35f }, { FRET, 6 }, { NOISE, .3f }, { VIB, .65f }, { HUMAN, .55f }, { SWING, .3f }, { COMP, .45f }, { DRIVE, .65f }, { GAIN, .7f }, { BASS, .5f }, { MID, .7f }, { TREBLE, .55f }, { CHORUS, .15f }, { DELAY, .25f }, { HALL, .4f }, { PATTERN, 0 }, { SPEED, 1 } } },
        { "ALICE CAME", { { PICKUP, 4 }, { TONE, .5f }, { MUTE, .7f }, { FRET, 9 }, { NOISE, .3f }, { VIB, .35f }, { HUMAN, .3f }, { COMP, .6f }, { DRIVE, .6f }, { GAIN, .8f }, { BASS, .7f }, { MID, .75f }, { TREBLE, .35f }, { CHORUS, .05f }, { DELAY, .2f }, { HALL, .35f }, { PATTERN, 1 }, { SHAPE, 0 }, { SPEED, 0 }, { TWICE, 1 }, { ART, 1 } } },
        { "PETTY", { { PICKUP, 1 }, { TONE, .7f }, { MUTE, .25f }, { FRET, 5 }, { NOISE, .25f }, { VIB, .3f }, { HUMAN, .45f }, { SWING, .15f }, { COMP, .3f }, { DRIVE, .15f }, { GAIN, .4f }, { BASS, .45f }, { MID, .55f }, { TREBLE, .6f }, { CHORUS, .25f }, { DELAY, .2f }, { HALL, .3f }, { PATTERN, 1 }, { SHAPE, 1 }, { SPEED, 1 }, { TWICE, 1 }, { SPREAD, 1 }, { ART, 0 } } },
        { "GODS PRAYER", { { PICKUP, 4 }, { TONE, .6f }, { MUTE, .4f }, { FRET, 10 }, { NOISE, .35f }, { VIB, .5f }, { HUMAN, .5f }, { SWING, .1f }, { COMP, .4f }, { DRIVE, .5f }, { GAIN, .55f }, { BASS, .45f }, { MID, .55f }, { TREBLE, .5f }, { CHORUS, .3f }, { DELAY, .65f }, { HALL, .8f }, { PATTERN, 0 }, { SHAPE, 0 }, { SPEED, 1 }, { SOLO, 1 } } },
    };
    return p;
}
}
class GuitarProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    GuitarProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LUFTGITARRE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)lgp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? lgp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int choice(int p) const { return juce::roundToInt(value(p)); }
    /* a way of playing or a pattern, clicked: also when a low key has switched away from what the parameter says */
    void ask(int art) { artAsk = art; } void askSlot(int s) { slotAsk = s; }
    void fromPanel(const juce::MidiMessage &m) { const juce::SpinLock::ScopedLockType l(clickLock); clicks.addEvent(m, 0); }      /* a low key, clicked */
    bool loaded() const { return strokes->ready(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    float passed() const { return guard.g; }      /* what the guard lets through, 1: everything */
    std::unique_ptr<lg::Band> band; std::atomic<int> lowKeys { 0 };      /* the low keys that are down, for the picture */
    juce::SharedResourcePointer<Strokes> strokes;
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    std::atomic<int> skinIndex { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void more(); void controls();
    bool made = false; ss::Guard guard; int artWas = -1, slotWas = -1, asleep = 1 << 20; std::atomic<int> artAsk { -1 }, slotAsk { -1 };
    /* the guitarists play at 48 kHz; what the host wants is read from their sound with a 32 point filter */
    std::vector<float> ring[2]; juce::int64 wrote = 0; double readAt = 0, stepBy = 1; std::vector<float> sincs; bool same = true; double ppq0 = 0, read0 = 0; bool rolling = false; double bpm = 120;
    juce::SpinLock clickLock; juce::MidiBuffer clicks, clicked; float vol = 1; juce::RangedAudioParameter *params[lgp::NPARAM] {}; std::atomic<float> *raw[lgp::NPARAM] {};
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarProcessor)
};
