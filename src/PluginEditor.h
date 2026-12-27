/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
/* The guitar lies on its amp, a neon sign over the neck. Its knobs and its pickup switch are the plugin's; strings that sound swing, the frets under
 * the fingers light up, the sign burns brighter. Guitar and amp are rendered 3D models (tools/design); this code moves and lights them. */
#pragma once
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace lg_ui {
class Panel;
class Control : public juce::Component      /* a knob: the picture shows it, its printed figures turn */
{
public:
    Control(Panel &, int param, float size);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; const float k; float drawn = -1;      /* k: its size, 1 on the amp */
private:
    Panel &panel; float start = 0; bool open = false;
};
class Pad : public juce::Component        /* a milky button, lit from behind */
{
public:
    enum Kind { PLAY, HAND, SLOT };
    Pad(Panel &, Kind, int which);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override { return getLocalBounds().reduced(10).contains(x, y); }      /* the button, not its glow */
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    bool on() const; void tick(float dt); juce::String name() const; int param() const;
    const Kind kind; const int which;
private:
    void choose(); Panel &panel; float glow = -1, shown = -1; juce::String seen;
};
class Lamp : public juce::Component       /* DOUBLE, SOLO, MPE: a small jewel in the rail, its name beside it */
{
public:
    Lamp(Panel &, int param);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void tick(float dt);
    const int param;
private:
    Panel &panel; float glow = -1, shown = -1;
};
class Low : public juce::Component        /* the low keys F0 to B0: what they do, lit while they are down; a click plays them */
{
public:
    explicit Low(Panel &); void paint(juce::Graphics &) override; void tick(); void mouseDown(const juce::MouseEvent &) override; void mouseUp(const juce::MouseEvent &) override; void mouseMove(const juce::MouseEvent &) override; int at(int x) const { return juce::jlimit(0, 6, x * 7 / juce::jmax(1, getWidth())); }
    int over = 0; static const char *name(int i);
private:
    Panel &panel; int seen = 0, held = -1;
};
class Words : public juce::Component      /* a small window: click for the list */
{
public:
    Words(Panel &, int param); void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; void tick(); const int param;
private:
    Panel &panel; float seen = -1;
};
class Steps : public juce::Component      /* the pattern's thirty-two sixteenths */
{
public:
    explicit Steps(Panel &); void paint(juce::Graphics &) override; void tick();
private:
    Panel &panel; int step = -2, pat = -1;
};
class Stage : public juce::Component      /* the guitar */
{
public:
    explicit Stage(Panel &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override; void mouseMove(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt); void fit(int w, int h);
    static constexpr int W = 1500, H = 600;
    /* the model's points: 0.8 of them are one of the panel's */
    static juce::Point<float> at(float x, float y) { return { (x - 100) * .8f, (y - 110) * .8f }; }
    static juce::Point<float> onString(int s, float fret); static juce::Point<float> bridge(int s);
    static juce::Rectangle<int> selector() { return { 296, 464, 104, 80 }; }
private:
    void pickup(int to); Panel &panel; juce::Image off, on, sel[5]; float neon = 0, neonShown = -1, start = 0, due = 0, swing[6] {}, swingShown[6] {}, fret[6] { -1, -1, -1, -1, -1, -1 }, fretShown[6] {}; int selShown = -1; juce::Random dice { 3 }; float phase = 0; bool first = true;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Coffee : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960, BOARD = 600;
    explicit Panel(GuitarProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir); void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void set(int p, float v); void turn(juce::Component *who, int p, int steps); void list(juce::Component &, int p);
    void tick(float dt);
    juce::Font font(float h, float kern = .06f) const { return juce::Font(juce::FontOptions(face)).withHeight(h).withExtraKerningFactor(kern); }
    GuitarProcessor &proc; juce::Typeface::Ptr face;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Pad> pads; juce::OwnedArray<Lamp> lamps; juce::OwnedArray<Words> words; Stage stage; Low low; Steps steps;
    Coffee kofi; Help help { "luftgitarre" };
    struct Look { juce::Image dark, lit; double px = 0; };
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
    juce::Image tag;
private:
    static void make(Look &, double s); Look plain, closer; bool zoomed = false;
    void timerCallback() override; void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; float shownValue = 0; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class GuitarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GuitarEditor(GuitarProcessor &);
    ~GuitarEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060708)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    lg_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    GuitarProcessor &proc; bool ready = false; double nearBefore = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarEditor)
};
