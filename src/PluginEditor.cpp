/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace lg_ui; using namespace lgp; using juce::Colour;

/* the layout is that of tools/design/front.py: its points from BOARD down */
namespace {
const Colour MINT(0xff8cffd2), INK(0xffd2ffec), GOLD(0xffdcbc7c), PRINT(0xff94552e);      /* one light for everything that shines: the sign's */
constexpr int YK = 854, rowK[14] = { FRET, NOISE, VIB, HUMAN, SWING, COMP, DRIVE, GAIN, BASS, MID, TREBLE, CHORUS, DELAY, HALL };
int col(int i) { return 74 + 104 * i; }
const juce::Rectangle<int> DISPLAY(1076, 626, 386, 38), PREV(1076, 626, 38, 38), NEXT(1424, 626, 38, 38), SAVE(1370, 626, 54, 38), NAME(1114, 626, 256, 38);
struct Group { const char *name; int from, to; }; constexpr Group GROUPS[] = { { "HAND", 0, 2 }, { "GROOVE", 3, 4 }, { "PEDALS", 5, 6 }, { "AMP", 7, 10 }, { "SPACE", 11, 13 } };
const juce::StringArray OCT { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
juce::String keyName(int n) { return OCT[n % 12] + juce::String(n / 12 - 2); }
void glowText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, juce::Colour c, float a = 1) { for (int i = 0; i < 8; i++) { const float q = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(MINT.withAlpha(0.06f * a)); g.drawText(t, r.translated(2.2f * std::cos(q), 2.2f * std::sin(q)), juce::Justification::centred, false); } g.setColour(c.withMultipliedAlpha(a)); g.drawText(t, r, juce::Justification::centred, false); }
}

Control::Control(Panel &p, int pr, float size) : param(pr), k(size), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 37.0f * k; }
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float v = drawn = pr->getValue(), c = (float)getWidth() * 0.5f, pi = juce::MathConstants<float>::pi, span = juce::degreesToRadians(290.0f);
    /* the figures on the skirt, one for each tenth of the way: they turn with the knob */
    g.setFont(panel.font(10.6f, 0));
    const bool middle = param == BASS || param == MID || param == TREBLE; const int most = param == FRET ? 6 : middle ? 10 : 9;
    for (int n = 0; n <= most; n++) {
        const float a = (v - (float)n / (float)most) * span, r = 30.7f * k; juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::rotation(a, c, c).translated(0, 0));
        const bool here = std::abs(a) < 0.17f; g.setColour(PRINT.darker(here ? 0.45f : 0.12f).withAlpha(here ? 1.0f : 0.86f)); g.drawText(juce::String(param == FRET ? n * 2 : middle ? std::abs(n - 5) : n + 1), juce::Rectangle<float>(c - 9, c - r - 5.5f * k, 18, 11 * k), juce::Justification::centred, false);
    }
    { juce::Path m; const float y = c - 37.4f * k; m.addTriangle(c - 3.6f * k, y - 5.6f * k, c + 3.6f * k, y - 5.6f * k, c, y - 0.3f); g.setColour(k > .9f ? MINT : Colour(0xffb9852f)); g.fillPath(m); }      /* the mark it is read at */
    if (k > .9f) {      /* the light in the groove, as far as it is turned */
        const float from = middle ? 0.0f : -span / 2, to = -span / 2 + v * span, r = 43.5f; if (std::abs(to - from) > 0.01f) { juce::Path a; const float lo = juce::jmin(from, to), hi = juce::jmax(from, to), gap = .17f; if (lo < -gap - .03f) a.addCentredArc(c, c, r, r, 0, lo, juce::jmin(hi, -gap), true); if (hi > gap + .03f) a.addCentredArc(c, c, r, r, 0, juce::jmax(lo, gap), hi, true);      /* open where the mark is */ for (auto w : { std::pair<float, float> { 9.5f, .07f }, { 6.5f, .13f }, { 3.6f, .75f }, { 1.5f, .9f } }) { g.setColour((w.first < 2 ? INK : MINT).withAlpha(w.second)); g.strokePath(a, juce::PathStrokeType(w.first, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    } else { g.setFont(panel.font(10.2f, 0)); g.setColour(PRINT.darker(0.25f)); g.drawText(DEF[param].name, juce::Rectangle<float>(c - 20, c - 6, 40, 12), juce::Justification::centred, false); }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(MINT); g.drawEllipse(c - 39 * k, c - 39 * k, 78 * k, 78 * k, 2.5f); }
    juce::ignoreUnused(pi);
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f)), to = p->convertTo0to1(p->convertFrom0to1(v));
    if (std::abs(to - p->getValue()) > 1e-6f) p->setValueNotifyingHost(to);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * (param == FRET ? 1.0f / 12 : 0.02f)); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Pad::Pad(Panel &p, Kind kd, int w) : kind(kd), which(w), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(kd == PLAY ? shownAs(ART, (float)w) : kd == HAND ? "PATTERN" : "PATTERN " + juce::String(w + 1)); }
int Pad::param() const { return kind == PLAY ? ART : kind == HAND ? PATTERN : S1 + which; }
juce::String Pad::name() const { if (kind == PLAY) { static const char *n[] = { "OPEN", "MUTE", "HARMONIC", "TREMOLO", "DEAD" }; return n[which]; } return kind == HAND ? juce::String("PATTERN") : shownAs(S1 + which, panel.proc.value(S1 + which)); }
bool Pad::on() const { auto &b = *panel.proc.band; const bool hand = panel.proc.value(PATTERN) > .5f || (panel.proc.lowKeys & (15 << (lg::K_PAT - lg::K_OPEN))); return kind == PLAY ? b.lampArt == which : kind == HAND ? hand : hand && b.lampSlot == which; }
void Pad::tick(float dt) { const float to = on() ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 18); if (std::abs(glow - to) < 0.01f) glow = to; const auto n = name(); if (std::abs(glow - shown) > 0.004f || n != seen || panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex())) { seen = n; repaint(); } }
void Pad::paint(juce::Graphics &g)
{
    shown = glow; const float k = juce::jmax(0.0f, glow); const auto all = getLocalBounds().toFloat(), cap = all.reduced(11);
    if (const auto &lit = panel.look().lit; k > 0 && lit.isValid()) {      /* the same picture with its light on */
        for (int i = 9; i > 0; i--) { g.setColour(MINT.withAlpha(0.020f * k)); g.fillRoundedRectangle(cap.expanded((float)i * 1.1f), 6 + (float)i); }
        juce::Graphics::ScopedSaveState keep(g); juce::Path r; r.addRoundedRectangle(cap.expanded(3.4f), 8); g.reduceClipRegion(r); g.setOpacity(k); const float u = (float)Panel::W / (float)lit.getWidth(); g.drawImageTransformed(lit, juce::AffineTransform::scale(u).translated(-(float)getX(), (float)(Panel::BOARD - getY())));
    }
    const Colour ink = Colour(0xff2b2a22).interpolatedWith(Colour(0xff03261a), k); const float tall = kind == SLOT ? 15.5f : 16.0f; auto f = panel.font(tall, .03f); const auto t = name(); const auto room = cap.withTrimmedRight(kind == SLOT ? 16.0f : 0.0f).reduced(4, 0); if (const float w = juce::GlyphArrangement::getStringWidth(f, t); w > room.getWidth()) f = f.withHorizontalScale(juce::jmax(.78f, room.getWidth() / w)); g.setFont(f);
    const auto upper = kind == SLOT ? room.withTrimmedBottom(13) : room.withTrimmedBottom(kind == HAND ? 0.0f : 16.0f).translated(0, kind == HAND ? 0.0f : 3.0f); g.setColour(juce::Colours::white.withAlpha(0.20f + 0.15f * k)); g.drawText(t, upper.translated(0, 0.9f), juce::Justification::centred, false); g.setColour(ink); g.drawText(t, upper, juce::Justification::centred, false);
    if (kind != HAND) { g.setFont(panel.font(11.5f, .05f)); g.setColour(ink); g.drawText(keyName(kind == PLAY ? lg::K_OPEN + which : lg::K_PAT + which), kind == SLOT ? room.withTrimmedTop(22) : room.withTrimmedTop(29).translated(0, -3), juce::Justification::centred, false); }
    if (kind == SLOT) { juce::Path a; const float x = cap.getRight() - 12, y = cap.getCentreY(); a.addTriangle(x - 4.5f, y - 2.6f, x + 4.5f, y - 2.6f, x, y + 3.4f); g.setColour(ink.withAlpha(0.8f)); g.fillPath(a); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex())) { g.setColour(MINT); g.drawRoundedRectangle(cap.expanded(4), 8, 2.5f); }
}
void Pad::choose()
{
    if (kind == PLAY) { panel.proc.ask(which); panel.set(ART, (float)which); panel.say(shownAs(ART, (float)which)); }
    else if (kind == HAND) { const bool to = panel.proc.value(PATTERN) < .5f; panel.set(PATTERN, to ? 1.0f : 0.0f); panel.say(to ? "HOLD A CHORD" : "PATTERN   OFF"); }
    else { panel.proc.askSlot(which); panel.set(SLOT, (float)which); if (panel.proc.value(PATTERN) < .5f) panel.set(PATTERN, 1); panel.say(name()); }
}
void Pad::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param())); return; }
    if (kind == SLOT && e.x > getWidth() - 34) panel.list(*this, S1 + which); else choose();
}
void Pad::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { if (kind == SLOT) panel.turn(this, S1 + which, -swtd::wheelSteps(this, w)); }

Lamp::Lamp(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Lamp::tick(float dt) { const float to = panel.proc.value(param) > .5f ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 14); if (std::abs(glow - to) < 0.01f) glow = to; if (std::abs(glow - shown) > 0.004f || panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Lamp::paint(juce::Graphics &g)
{
    shown = glow; const float k = juce::jmax(0.0f, glow), y = (float)getHeight() * 0.5f, x = 20; auto disc = [&](float r, juce::ColourGradient q) { g.setGradientFill(q); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); };
    if (k > 0) { juce::ColourGradient halo(MINT.withAlpha(0.42f * k), x, y, MINT.withAlpha(0.0f), x + 19, y, true); halo.addColour(0.38, MINT.withAlpha(0.28f * k)); halo.addColour(0.65, MINT.withAlpha(0.08f * k)); disc(19, halo); }
    g.setGradientFill(juce::ColourGradient(Colour(0xffe8c27a), x - 5, y - 8, Colour(0xff4a3110), x + 6, y + 8, false)); g.fillEllipse(x - 8.6f, y - 8.6f, 17.2f, 17.2f); g.setColour(Colour(0xff050807)); g.fillEllipse(x - 6.8f, y - 6.8f, 13.6f, 13.6f);
    disc(6.0f, juce::ColourGradient(Colour(0xff1f4a3b), x - 2, y - 3, Colour(0xff07130f), x + 6, y + 5, true)); if (k > 0) { juce::ColourGradient in(Colour(0xfff4fffb).withAlpha(k), x, y, Colour(0xff25b37f).withAlpha(0.95f * k), x + 6, y, true); in.addColour(0.5, MINT.withAlpha(k)); disc(6.0f, in); }
    juce::ColourGradient gloss(juce::Colours::white.withAlpha(0.55f), x - 2.2f, y - 3, juce::Colours::transparentWhite, x + 0.6f, y - 0.4f, true); g.setGradientFill(gloss); g.fillEllipse(x - 4.6f, y - 5.2f, 5.2f, 4.2f);
    g.setFont(panel.font(17, .10f)); const auto t = getLocalBounds().toFloat().withTrimmedLeft(36); g.setColour(GOLD.interpolatedWith(INK, k).withAlpha(0.82f + 0.18f * k)); g.drawText(DEF[param].name, t, juce::Justification::centredLeft, false);
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(MINT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1), 6, 2); }
}
void Lamp::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; }
    panel.set(param, panel.proc.value(param) > .5f ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

const char *Low::name(int i) { static const char *n[] = { "SLIDE", "RING", "STOP", "DOWN", "UP", "KNOCK", "SCRATCH" }; return n[juce::jlimit(0, 6, i)]; }
Low::Low(Panel &p) : panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle("THE LOW KEYS"); }
void Low::tick() { const int d = panel.proc.lowKeys >> (lg::K_SLIDE - lg::K_OPEN) & 127; if (d != seen) { seen = d; repaint(); } }
void Low::mouseMove(const juce::MouseEvent &e) { over = at(e.x); }
void Low::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) return; over = held = at(e.x); panel.proc.fromPanel(juce::MidiMessage::noteOn(1, lg::K_SLIDE + held, .85f)); }
void Low::mouseUp(const juce::MouseEvent &) { if (held >= 0) panel.proc.fromPanel(juce::MidiMessage::noteOff(1, lg::K_SLIDE + held)); held = -1; }
void Low::paint(juce::Graphics &g)
{
    const float w = (float)getWidth() / 7; for (int i = 0; i < 7; i++) { const juce::Rectangle<float> r(w * (float)i, 0, w, (float)getHeight()); const bool on = seen >> i & 1; g.setFont(panel.font(14.5f, .03f)); const auto up = r.withTrimmedBottom(15).translated(0, 2), dn = r.withTrimmedTop(20); if (on) glowText(g, name(i), up, INK); else { g.setColour(GOLD.withAlpha(0.9f)); g.drawText(name(i), up, juce::Justification::centred, false); } g.setFont(panel.font(12, .04f)); g.setColour((on ? MINT : GOLD).withAlpha(on ? .9f : .62f)); g.drawText(keyName(lg::K_SLIDE + i), dn, juce::Justification::centred, false); if (i) { g.setColour(GOLD.withAlpha(0.22f)); g.fillRect(r.getX() - .5f, 9.0f, 1.0f, (float)getHeight() - 18); } }
}

Words::Words(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Words::tick() { const float v = panel.proc.value(param); if (v != seen) { seen = v; repaint(); } }
void Words::paint(juce::Graphics &g) { g.setFont(panel.font(15, .05f)); glowText(g, shownAs(param, panel.proc.value(param)), getLocalBounds().toFloat().withTrimmedRight(12), INK); juce::Path a; const float x = (float)getWidth() - 12, y = (float)getHeight() * .5f; a.addTriangle(x - 4, y - 2.4f, x + 4, y - 2.4f, x, y + 3); g.setColour(MINT.withAlpha(.75f)); g.fillPath(a); }
void Words::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } panel.list(*this, param); }
void Words::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { panel.turn(this, param, -swtd::wheelSteps(this, w)); }

Steps::Steps(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
void Steps::tick() { auto &b = *panel.proc.band; const int s = b.lampStep, t = panel.proc.choice(S1 + juce::jlimit(0, 3, b.lampSlot.load())); if (s != step || t != pat) { step = s; pat = t; repaint(); } }
void Steps::paint(juce::Graphics &g)
{
    const auto &p = lg::PATTERNS[juce::jlimit(0, lg::NPAT - 1, pat)]; const float w = (float)getWidth() / lg::STEPS, y = (float)getHeight() * .5f;
    for (int i = 0; i < lg::STEPS; i++) { const char c = p.play[i], f = p.force[i]; const bool rest = c == '.' || c == '|', loud = f >= '8'; const float x = w * ((float)i + .5f), r = rest ? 1.6f : loud ? 4.2f : 3.2f; const bool now = i == step;
        if (now) { juce::ColourGradient h(MINT.withAlpha(.55f), x, y, MINT.withAlpha(0.f), x + 8, y, true); g.setGradientFill(h); g.fillEllipse(x - 8, y - 8, 16, 16); }
        g.setColour(now ? INK : rest ? GOLD.withAlpha(.35f) : MINT.withAlpha(loud ? .62f : .38f)); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); if (i && i % 4 == 0) { g.setColour(GOLD.withAlpha(i == 16 ? .8f : .35f)); g.fillRect(w * (float)i - .5f, y - 5, 1.0f, 10.0f); } }
}

/* ---- the guitar */
Stage::Stage(Panel &p) : panel(p) { setOpaque(true); }
juce::Point<float> Stage::bridge(int s) { static const float y[6] = { 400, 428, 456, 485, 513, 541 }; return at(388 - (y[s] - 400) * .075f, y[s]); }
juce::Point<float> Stage::onString(int s, float f)
{
    static const float y[6] = { 400, 428, 456, 485, 513, 541 }; const float x = 392 + 1797 * std::pow(2.0f, -juce::jmax(0.0f, f) / 12.0f), end = 472 + 24.4f * (float)s; return at(x, y[s] + (end - y[s]) / 916.0f * (x - 384));
}
void Stage::fit(int w, int h)
{
    juce::Image out[7]; const double s = (double)w / W; pics::each(7, [&](int i) { if (i < 2) out[i] = pics::finished(pics::image(pics::sized(i ? "guitar_on_jpg" : "guitar_jpg", w, h))); else { const auto r = selector(); out[i] = pics::finished(pics::clear("sel" + juce::String(i - 2) + "_png", juce::jmax(1, juce::roundToInt(r.getWidth() * s)), juce::jmax(1, juce::roundToInt(r.getHeight() * s)))); } });
    off = out[0]; on = out[1]; for (int i = 0; i < 5; i++) sel[i] = out[i + 2]; repaint();
}
void Stage::pickup(int to) { to = juce::jlimit(0, 4, to); panel.set(PICKUP, (float)to); panel.say(shownAs(PICKUP, (float)to)); }
void Stage::mouseMove(const juce::MouseEvent &e) { setMouseCursor(selector().reduced(14, 8).contains(e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Stage::mouseDown(const juce::MouseEvent &e)
{
    if (!selector().reduced(14, 8).contains(e.getPosition())) return; if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(PICKUP)); return; }
    /* the lever goes where the click is: from the neck (top right) to the bridge (bottom left) */
    const auto a = at(543, 733), b = at(506, 764), q = e.position; const float t = ((q.x - a.x) * (b.x - a.x) + (q.y - a.y) * (b.y - a.y)) / (a - b).getDistanceSquaredFromOrigin(); const int to = juce::jlimit(0, 4, juce::roundToInt(t * 4)), is = panel.proc.choice(PICKUP); pickup(to == is ? (is + 1) % 5 : to);
}
void Stage::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w) { if (selector().contains(e.getPosition())) if (const int s = swtd::wheelSteps(this, w)) pickup(panel.proc.choice(PICKUP) - s); }
void Stage::step(float dt)
{
    due += dt; if (due < 0.031f && !first) return; dt = juce::jmin(due, 0.06f); due = 0; auto &b = *panel.proc.band; float all = 0; const bool was = first; if (first) repaint(); first = false; phase += dt;
    for (int s = 0; s < 6; s++) {
        const float l = std::pow(juce::jlimit(0.0f, 1.0f, b.shown[s].loud.load() * 9.0f), 0.55f); all = juce::jmax(all, l); swing[s] += (l - swing[s]) * juce::jmin(1.0f, dt * (l > swing[s] ? 40.0f : 9.0f)); if (swing[s] < .02f) swing[s] = 0; const float f = b.shown[s].fret.load(); if (f >= 0 && l > .05f) fret[s] = f; else if (swing[s] == 0) fret[s] = -1;
        if (swing[s] > 0 || swingShown[s] > 0 || fret[s] != fretShown[s]) { const auto p = bridge(s), q = onString(s, 2); repaint(juce::Rectangle<float>(p, { (float)W, q.y }).expanded(4, 24).getSmallestIntegerContainer()); }
    }
    /* the sign: it takes a moment to start, then hums along with the playing */
    start = juce::jmin(2.0f, start + dt); float to = 0.62f + 0.38f * all; if (start < 1.1f) { static const float T[] = { .12f, .17f, .34f, .37f, .42f, .60f, .66f, .71f }; bool lit = false; for (float t : T) if (start > t) lit = !lit; to = start > .71f || lit ? to : 0.04f; neon = to; } else neon += (to - neon) * juce::jmin(1.0f, dt * (to > neon ? 14.0f : 3.0f));
    const float q = std::round(neon * 40) / 40; if (std::abs(q - neonShown) > 1e-4f) { neonShown = q; repaint(); } if (const int c = panel.proc.choice(PICKUP); c != selShown) { selShown = c; repaint(selector()); } juce::ignoreUnused(was);
}
void Stage::paint(juce::Graphics &g)
{
    if (!off.isValid()) { g.fillAll(Colour(0xff060708)); return; }
    const float u = (float)W / (float)off.getWidth(); const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(1); g.drawImageTransformed(off, juce::AffineTransform::scale(u)); if (neonShown > 0) { g.setOpacity(juce::jmin(1.0f, neonShown)); g.drawImageTransformed(on, juce::AffineTransform::scale(u)); }
    if (const auto r = selector(); clip.intersects(r)) { g.setOpacity(1); if (const auto &im = sel[juce::jlimit(0, 4, panel.proc.choice(PICKUP))]; im.isValid()) g.drawImage(im, r.toFloat()); }
    for (int s = 0; s < 6; s++) {      /* a sounding string is a blur between the bridge and the finger */
        swingShown[s] = swing[s]; fretShown[s] = fret[s]; if (swing[s] <= 0 || fret[s] < 0) continue; const auto p = bridge(s), q = onString(s, fret[s] < .5f ? 0.0f : fret[s]); const float amp = swing[s] * (4.4f - .42f * (float)s), wob = std::sin(phase * (31 + 7 * (float)s)) * .35f;
        for (int k = -3; k <= 3; k++) { const float o = amp * ((float)k / 3 * .9f + wob * .3f); juce::Path c; c.startNewSubPath(p); const auto m = (p + q) * .5f; c.quadraticTo(m.x, m.y + 2 * o, q.x, q.y); g.setColour(Colour(0xfff2f4ea).withAlpha((std::abs(k) == 3 ? .30f : .13f) * juce::jmin(1.0f, .35f + swing[s]))); g.strokePath(c, juce::PathStrokeType(1.5f - .12f * (float)s)); }
        if (fret[s] >= .5f) { const auto a = onString(s, fret[s]), b = onString(s, juce::jmax(0.0f, fret[s] - 1)); const auto f = a + (b - a) * .42f; if (f.x < (float)W + 20) { const float r = 21, l = juce::jmin(1.0f, swing[s] * 1.5f); juce::ColourGradient h(MINT.withAlpha(.80f * l), f.x, f.y, MINT.withAlpha(0.f), f.x + r, f.y, true); h.addColour(.30, MINT.withAlpha(.52f * l)); h.addColour(.62, MINT.withAlpha(.14f * l)); g.setGradientFill(h); g.fillEllipse(f.x - r, f.y - r, 2 * r, 2 * r); juce::ColourGradient in(juce::Colours::white.withAlpha(.92f * l), f.x, f.y, MINT.withAlpha(0.f), f.x + 7, f.y, true); g.setGradientFill(in); g.fillEllipse(f.x - 7, f.y - 7, 14, 14); } }
    }
    if (clip.getBottom() > H - 16) { g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, 0, (float)H - 16, juce::Colours::black.withAlpha(.85f), 0, (float)H, false)); g.fillRect(0, H - 16, W, 16); }      /* the amp's shadow */
}

Panel::Panel(GuitarProcessor &p) : proc(p), stage(*this), low(*this), steps(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    stage.setBounds(0, 0, W, BOARD); addAndMakeVisible(stage);
    auto knob = [&](int pr, juce::Point<float> c, float k) { auto *q = controls.add(new Control(*this, pr, k)); const int s = juce::roundToInt(104 * k) / 2 * 2; q->setBounds(juce::roundToInt(c.x) - s / 2, juce::roundToInt(c.y) - s / 2, s, s); addAndMakeVisible(q); };
    knob(VOL, Stage::at(473, 627), .8f); knob(TONE, Stage::at(410, 729), .8f); knob(MUTE, Stage::at(327, 812), .8f); for (int i = 0; i < 14; i++) knob(rowK[i], { (float)col(i), (float)YK }, 1);
    auto pad = [&](Pad::Kind kd, int i, int x, int y, int w, int h) { auto *q = pads.add(new Pad(*this, kd, i)); q->setBounds(juce::Rectangle<int>(x - w / 2, y - h / 2, w, h).expanded(11)); addAndMakeVisible(q); };
    for (int i = 0; i < 5; i++) pad(Pad::PLAY, i, 86 + 102 * i, 728, 84, 50);
    pad(Pad::HAND, 0, 628, 728, 84, 50); for (int i = 0; i < 4; i++) pad(Pad::SLOT, i, 768 + 159 * i, 735, 140, 36);
    { int x = 292; for (int pr : { TWICE, SOLO, MPE }) { auto *a = lamps.add(new Lamp(*this, pr)); const int w = pr == TWICE ? 114 : pr == SOLO ? 94 : 84; a->setBounds(x, 624, w, 42); x += w; addAndMakeVisible(a); } }
    low.setBounds(600, 624, 462, 42); addAndMakeVisible(low); steps.setBounds(697, 687, 620, 18); addAndMakeVisible(steps);
    for (int i = 0; i < 2; i++) { auto *q = words.add(new Words(*this, i ? SPEED : SHAPE)); q->setBounds(1344, i ? 732 : 703, 118, 21); addAndMakeVisible(q); }
    help.withManual(kManual, "LUFTGITARRE"); help.setBounds(219, 631, 28, 28); addAndMakeVisible(help); kofi.setBounds(255, 631, 28, 28); addAndMakeVisible(kofi);
    tag = pics::load("swtdr34mztag_png");
    entry.setBounds(NAME.reduced(3, 4)); entry.setFont(font(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", MINT.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff07120e)); entry.setColour(juce::TextEditor::outlineColourId, MINT.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, MINT); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, MINT.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto &q : GROUPS) { const float x = (float)col(q.from) - 52, w = 104.0f * (float)(q.to - q.from + 1); v.push_back({ { x, 780, w, 164 }, juce::Rectangle<float>(x, 782, w, 24).withSizeKeepingCentre(96, 24) }); } return v;
}
void Panel::fit(double s, double near)
{
    auto at = [s](int v) { return juce::jmax(1, juce::roundToInt(v * s)); }; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { stage.fit(at(W), at(BOARD)); make(plain, s); changed = true; } if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near); changed = true; } if (changed) repaint();
}
void Panel::make(Look &l, double s)
{
    const int w = juce::jmax(1, juce::roundToInt(W * s)), h = juce::jmax(1, juce::roundToInt((H - BOARD) * s)); l.px = s; juce::Image o[2]; pics::each(2, [&](int i) { o[i] = pics::finished(pics::image(pics::sized(i ? "front_on_jpg" : "front_jpg", w, h))); }); l.dark = o[0]; l.lit = o[1];
}
void Panel::paint(juce::Graphics &g)
{
    g.fillAll(Colour(0xff060708)); if (const auto &d = look().dark; d.isValid()) g.drawImage(d, juce::Rectangle<float>(0, BOARD, W, H - BOARD));
    if (tag.isValid()) { g.setOpacity(0.92f); g.drawImage(tag, juce::Rectangle<float>(38, 632, 162, 25), juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    /* the print on the plate */
    for (auto &q : GROUPS) { const float a = (float)col(q.from) - 40, b = (float)col(q.to) + 40, m = (a + b) * .5f; g.setFont(font(15, .22f)); const float w = juce::GlyphArrangement::getStringWidth(font(15, .22f), q.name) * .5f + 10; g.setColour(GOLD.withAlpha(.95f)); g.drawText(q.name, juce::Rectangle<float>(m - 90, 783, 182, 20), juce::Justification::centred, false); g.setColour(GOLD.withAlpha(.40f)); g.fillRect(a, 793.0f, m - w - a, 1.0f); g.fillRect(m + w, 793.0f, b - m - w, 1.0f); }
    g.setFont(font(16.5f, .05f)); for (int i = 0; i < 14; i++) { g.setColour(GOLD); g.drawText(DEF[rowK[i]].name, juce::Rectangle<int>(col(i) - 52, 906, 104, 22), juce::Justification::centred, false); }
    const auto r = DISPLAY.toFloat(); const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : !proc.loaded() ? juce::String("LOADING") : soundName();
    { auto f = font(22); if (const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; w > room) f = f.withHeight(juce::jmax(13.0f, 22 * room / w)); g.setFont(f); } glowText(g, t, NAME.toFloat(), INK);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(MINT.withAlpha(0.9f)); g.fillPath(p); }; arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(MINT.withAlpha(0.8f)); g.setFont(font(14)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(48, 22), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 92, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::set(int p, float v) { auto *q = proc.param(p); const float to = q->convertTo0to1(v); if (std::abs(to - q->getValue()) < 1e-6f) return; swtd::gestureTouch(this, q); q->setValueNotifyingHost(to); }
void Panel::turn(juce::Component *who, int p, int n) { if (n == 0) return; juce::ignoreUnused(who); const int hi = (int)DEF[p].hi, v = juce::jlimit(0, hi, proc.choice(p) + n); set(p, (float)v); say(shownAs(p, (float)v)); }
void Panel::list(juce::Component &c, int p)
{
    juce::PopupMenu m; for (int i = 0; i <= (int)DEF[p].hi; i++) m.addItem(i + 1, shownAs(p, (float)i), true, proc.choice(p) == i); juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&c), [me, p](int r) { if (me != nullptr && r > 0) { me->set(p, (float)(r - 1)); me->say(shownAs(p, (float)(r - 1))); } });
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY); if (keep) say(userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED");
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]); else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY); else if (r == ASK) me->askName();
        else if (r == OVER) me->say(userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"); else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto q = e.getPosition(); if (SAVE.contains(q)) { if (entry.isVisible()) done(true); else askName(); } else if (PREV.contains(q)) step(-1); else if (NEXT.contains(q)) step(1); else if (DISPLAY.contains(q)) menu(); else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver(); g.setColour(Colour(0xff080b0a).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(GOLD.withAlpha(over ? 1.0f : 0.85f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Coffee::paint(juce::Graphics &g) { swtd::KofiButton::paint(g); }
void Panel::tick(float dt)
{
    stage.step(dt); for (auto *k : pads) k->tick(dt); for (auto *k : lamps) k->tick(dt); for (auto *k : words) k->tick(); low.tick(); steps.tick();
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (const auto now = proc.loaded() ? soundName() : juce::String("LOADING"); seen != now) { seen = now; repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

GuitarEditor::GuitarEditor(GuitarProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, MINT, MINT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "luftgitarre", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<Pad *>(&c)) f.label = b->kind == Pad::PLAY ? shownAs(ART, (float)b->which) : b->kind == Pad::HAND ? "PATTERN" : "THE FOUR PATTERNS";
        else if (auto *a = dynamic_cast<Lamp *>(&c)) f.label = DEF[a->param].name; else if (auto *w = dynamic_cast<Words *>(&c)) f.label = DEF[w->param].name; else if (auto *l = dynamic_cast<Low *>(&c)) f.label = Low::name(l->over);
        else if (&c == &panel.stage) f.label = Stage::selector().reduced(14, 8).contains(at) ? "PICKUP" : ""; else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("LUFTGITARRE", false);
    if (welcome::pending("LUFTGITARRE")) {
        welcome::Card::Info i; i.plugin = "LUFTGITARRE"; i.title = "Luftgitarre"; i.signature = { "MIDNIGHT TOLL", "GLASS HOTEL", "BURNT SUGAR" }; i.glow = MINT;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<GuitarEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
GuitarEditor::~GuitarEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double GuitarEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void GuitarEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void GuitarEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
