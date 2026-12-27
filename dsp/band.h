/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LUFTGITARRE) */
/* The head of the guitarist: which string and fret for a key, what the low keys switch, bound notes and slides, the strumming hand; and a second guitarist who plays the same on the other side. */
#pragma once
#include "board.h"
#include "patterns.h"
namespace lg {
constexpr int Q = 64;
/* the low keys (C3 = 60): C0 open, C#0 palm mute, D0 flageolet, D#0 tremolo, E0 dead note, F0 slide, F#0 let ring, G0 stop, G#0 slide down, A0 slide up, A#0 knock, B0 strum of dead strings, B-1 the pick along a string, C1-D#1 pattern 1-4 */
enum Low { K_SCRAPE = 23, K_OPEN, K_MUTE, K_HARM, K_TREM, K_DEAD, K_SLIDE, K_RING, K_STOP, K_DOWN, K_UP, K_KNOCK, K_SCRATCH, K_PAT, K_END = K_PAT + 4 };
struct Knobs { int art = OPEN, pickup = MIDDLE, shape = 0, slot[4] = { 0, 1, 3, 6 }, slotNow = 0, speed = 1; bool pattern = false, solo = false, twice = true, mpe = false; float tone = 1, decay = .5f, fret = 5, noise = .5f, vib = 0, human = .5f, swing = 0, comp = 0, drive = 0, gain = .2f, bass = .5f, mid = .5f, treble = .5f, chorus = 0, delay = 0, hall = .2f; };
struct Band {
    Tank *tank = nullptr; Guitarist g[2]; Front front[2]; Amp amp[2]; Behind behind; Rng r; Knobs k; float wheel = 0; double bpm = 120, ppq = 0; bool rolling = false; const float *semis = nullptr; float scaleWas[128] = {};      /* another scale: what each key adds */
    /* what is about to happen, the second guitarist always a little later */
    struct Act { long long t; int who, what, str, art, ch; double note, from; float vel; }; enum { PLUCK, HAMMER, GLIDE, DAMP, HUSH, FINGER, STRIKE }; static constexpr int NA = 256; Act acts[NA]; int na = 0; long long now = 0;
    struct Key { bool down = false, kept = false; int str = -1, ch = 1, art = OPEN; float vel = 0; int order = 0; } key[128]; int order = 0;
    struct New { int note, ch; float vel; }; New fresh[12]; int nf = 0, gather = 0; bool foot = false, slide = false, ring = false; int artNow = OPEN, artBefore = OPEN, lowHeld = -1; bool lowUsed = false; int lastKey = -1; float lastVel = 0; double lastNote = 0;
    struct Trem { bool on = false; int note = 0, str = 0, ch = 1, n = 0; float vel = 0; long long next = 0; } trem[6];
    int patHeld = -1; int stepAt = -1; double beat = 0; bool playing = false; int chord[6] = {}, nchord = 0, oneKey = -1; bool chordNew = false; long long idle = 0; int strFor[6] = {}, patArt = 0;
    Shown shown[6]; std::atomic<int> lampStep { -1 }, lampArt { OPEN }, lampSlot { 0 }; std::atomic<float> knock { 0 }; float thump = 0, thK = .999f; Biq body[2];
    bool any = false; float dbl = 1; long long struck = 0;
    void prepare(Tank *t)
    {
        tank = t; for (int i = 0; i < 2; i++) { g[i].prepare(t, 1234u + 777u * (unsigned)i); front[i].prepare(); amp[i].prepare(i ? 1.05f : .97f); } behind.prepare(); body[0].set(Biq::LOW, 210, 2.2); body[1].set(Biq::BELL, 420, 3, 9); for (auto &b : body) b.clear(); r.s = 99; na = nf = 0; now = 0; scratched = -100000; scratchDown = false; quiet(); knobs(true);
    }
    void quiet() { for (auto &q : key) q = Key(); for (auto &q : trem) q.on = false; for (auto &q : g) { q.hush(); q.vdTo = 0; } na = nf = 0; nchord = 0; playing = false; stepAt = -1; lampStep = -1; foot = slide = ring = false; lowHeld = patHeld = -1; lastKey = -1; }
    void knobs(bool all = false)
    {
        (void)all; for (int i = 0; i < 2; i++) { g[i].pickup = k.pickup; g[i].decay = k.decay; g[i].noise = k.noise; if (std::fabs(front[i].tone - k.tone) > .001f) front[i].knob(k.tone); amp[i].gain(k.gain); amp[i].stack(k.bass, k.mid, k.treble); g[i].vdTo = std::min(1.f, wheel) * .42f + k.vib * .30f * std::min(1.f, std::max(0.f, (float)(now - struck) / 48000.f - .30f) * 2.6f); } behind.room(k.hall);
    }
    void playAs(int a) { artNow = artBefore = a; lampArt = a; }
    void patternSwitched() { for (auto &q : key) if (q.down) { if (q.str >= 0) both(0, DAMP, q.str, 0, 1.f); q.str = -1; } for (auto &t : trem) t.on = false; chordNew = true; }
    /* the pitch wheel bends; while the hand strums it is how hard it hits */
    void wheelBend(float x) { if (pattern()) { bendForce = x; x = 0; } else bendForce = 0; for (auto &q : g) for (int c = 0; c < 2; c++) q.bend[c] = 2 * x; }
    void bend(int ch, float x) { for (auto &q : g) q.bend[ch] = x; }
    void bendAt(int ch) { for (auto &q : g) q.bendNow[ch] = q.bend[ch]; }      /* a new note starts where its finger already is */
    void idleStep() { now += Q; for (auto &q : shown) { q.loud = 0; q.fret = -1; } if (!pattern()) lampStep = -1; lampSlot = k.slotNow; }
    double tuned(int n) const { return n + (semis ? semis[n & 127] : 0.); }
    void act(int who, double delayMs, int what, int str, double note = 0, float vel = 0, int art = 0, double from = 0, int ch = 1) { if (na >= NA) return; acts[na++] = { now + (long long)(delayMs * SR / 1000), who, what, str, art, ch, note, from, vel }; }
    /* both guitarists, each in his own way */
    void both(double ms, int what, int str, double note = 0, float vel = 0, int art = 0, double from = 0, int ch = 1)
    {
        const float h = .3f + 1.4f * k.human; act(0, ms + h * 2.2 * r.u(), what, str, note, std::min(1.f, vel * (1 + .07f * h * r.b())), art, from, ch); if (k.twice) act(1, ms + 4 + h * (3 + 8 * r.u()), what, str, note, std::min(1.f, vel * (1 + .09f * h * r.b())), art, from, ch);
    }
    bool stringFree(int s) const { for (auto &q : key) if (q.down && q.str == s) return false; return true; }
    /* a string and fret near the hand; those that sound are left alone if there is another */
    int place(double note, int art, unsigned used)
    {
        double src = note; if (art == HARM) src = note - (note >= 76 ? 24 : note >= 69 ? 19 : 12); int b = -1; double bs = 1e9;
        for (int s = 0; s < 6; s++) { const double f = src - OPENS[s]; if (f < -.6 || f > FRETS + .4) continue; double c = art == HARM ? f : std::fabs(f - k.fret) * .8 + (f < .5 ? 1.5 : 0); if (used >> s & 1) c += 60; if (!stringFree(s)) c += 14; else if (g[0].now(s).on && g[0].now(s).level > .002f && (ring || foot)) c += 5; if (c < bs) { bs = c; b = s; } }
        if (b < 0) b = note < 45 ? 0 : 5; if (k.solo && lastKey >= 0 && key[lastKey].down && key[lastKey].str >= 0 && std::fabs(note - lastNote) <= 4) b = key[lastKey].str; return b;
    }
    void low(int n, bool down, float vel)
    {
        if (n >= K_PAT) { const int i = n - K_PAT; if (down) { patHeld = i; k.slotNow = i; lampSlot = i; } else if (patHeld == i) patHeld = -1; return; }
        if (n >= K_OPEN && n <= K_DEAD) { if (down) { artBefore = artNow; artNow = n - K_OPEN; lowHeld = n; lowUsed = false; } else if (lowHeld == n) { if (lowUsed) artNow = artBefore; lowHeld = -1; } lampArt = artNow; return; }      /* tapped: it stays; held while playing: only as long as it is held */
        if (n == K_SLIDE) slide = down; else if (n == K_RING) { ring = down; if (!down) release(); }
        else if (down && n == K_STOP) { for (int s = 0; s < 6; s++) both(0, DAMP, s, 0, .5f); for (auto &t : trem) t.on = false; }
        else if (down && (n == K_DOWN || n == K_UP)) { for (int s = 0; s < 6; s++) if (g[0].now(s).on) { const double to = g[0].now(s).note + (n == K_UP ? 7 : -7); both(0, GLIDE, s, std::max((double)OPENS[s], to), .8f); both(230, DAMP, s, 0, 1.6f); } }
        else if (down && n == K_KNOCK) { thump = .5f * vel; thK = (float)std::exp(-1 / (.045 * SR)); knock = vel; }
        else if (down && n == K_SCRATCH) { strum(now - scratched > 48 * 230 || !scratchDown, DEAD, vel, 6); scratchDown = now - scratched > 48 * 230 || !scratchDown; scratched = now; }      /* quickly one after the other: down and up */
        else if (n == K_SCRAPE && down) both(0, STRIKE, -1, 0, vel, 5);
    }
    /* keys that were let go while the pedal or F#0 held them */
    void release() { if (ring || foot) return; for (int n = 0; n < 128; n++) if (key[n].kept) { key[n].kept = false; if (!key[n].down && key[n].str >= 0 && stringFree(key[n].str)) { both(0, DAMP, key[n].str, 0, key[n].art == HARM ? 4.f : 1.f); } } }
    void pedal(bool d) { foot = d; if (!d) release(); }
    void on(int n, float vel, int ch) { if (n < 0 || n > 127) return; if (n >= K_SCRAPE && n < K_END) { low(n, true, vel); return; } if (nf < 12) { if (nf == 0) gather = 4; fresh[nf++] = { n, ch, vel }; } }
    void off(int n)
    {
        if (n < 0 || n > 127) return; if (n >= K_SCRAPE && n < K_END) { low(n, false, 0); return; } if (nf) begin();
        auto &q = key[n]; if (!q.down) return; q.down = false; if (q.str >= 0) trem[q.str].on = trem[q.str].on && trem[q.str].note != n && trem[q.str].on; if (pattern()) { chordNew = true; return; } if (q.str < 0) return;
        const int s = q.str; if (n == lastKey) for (int back = 0, m = 0; m < 128; m++) if (key[m].down && key[m].str == s && key[m].order > back) { back = key[m].order; lastKey = m; }
        if (!stringFree(s)) { if (lastKey != n && key[lastKey].down && key[lastKey].str == s) { both(0, std::fabs(tuned(lastKey) - tuned(n)) > 4.5 ? GLIDE : HAMMER, s, tuned(lastKey), std::max(.4f, lastVel * .7f), key[lastKey].art, 0, key[lastKey].ch); lastNote = tuned(lastKey); } return; }      /* pulled off to the key that is still held */
        if (ring || foot) { q.kept = true; return; } both(0, DAMP, s, 0, q.art == HARM ? 4.f : 1.f);
        if (k.solo && n == lastKey) { int back = 0, m = -1; for (int i = 0; i < 128; i++) if (key[i].down && key[i].order > back) { back = key[i].order; m = i; } if (m >= 0) { auto &h = key[m]; const double note = tuned(m); h.str = place(note, artNow, 0); h.art = artNow; if (artNow == TREM) trem[h.str] = { true, m, h.str, h.ch, 0, h.vel, now }; else both(0, PLUCK, h.str, note, h.vel * .8f, artNow, 0, h.ch); lastKey = m; lastNote = note; } }      /* on another string: back to the key that is still held */
    }
    double strokes() const { double best = 60 / bpm / 6; for (int d : { 3, 4, 6, 8, 12, 16 }) if (const double t = 60 / bpm / d; std::fabs(std::log(t / .085)) < std::fabs(std::log(best / .085))) best = t; return best; }      /* the tremolo's pace: the part of a beat that is nearest to a real hand's */
    bool pattern() const { return k.pattern ? lowHeld < 0 || !lowUsed : patHeld >= 0; }
    void begin()
    {
        const int n = nf; nf = 0; std::sort(fresh, fresh + n, [](const New &a, const New &b) { return a.note < b.note; }); const int art = artNow; if (lowHeld >= 0) lowUsed = true; if (k.solo && n > 1) { fresh[0] = fresh[n - 1]; }
        const int m = k.solo ? 1 : n; if (pattern()) { for (int i = 0; i < n; i++) { auto &q = key[fresh[i].note]; q.down = true; q.str = -1; q.vel = fresh[i].vel; q.order = ++order; q.ch = fresh[i].ch; } chordNew = true; return; }
        unsigned used = 0; if (art == DEAD && m >= 3) { float v = 0; for (int i = 0; i < m; i++) v = std::max(v, fresh[i].vel); strum(true, DEAD, v, 6); }
        for (int i = 0; i < m; i++) {
            const int p = fresh[i].note; const double note = tuned(p); const float vel = fresh[i].vel; auto &q = key[p]; const bool held = lastKey >= 0 && lastKey != p && key[lastKey].down && key[lastKey].str >= 0 && g[0].now(key[lastKey].str).on, bound = m == 1 && held && !ring && std::fabs(note - lastNote) <= (slide || k.solo ? 12.5 : 4.5) && art <= MUTE && note - OPENS[key[lastKey].str] > -.6 && note - OPENS[key[lastKey].str] < FRETS + .4; const double ms = i * (6 + 8 * k.human) * (1.15 - .5 * vel); int s;
            if (bound && (slide || std::fabs(note - lastNote) > 4.5)) { s = key[lastKey].str; both(ms, GLIDE, s, note, vel); }
            else if (bound && (k.solo || vel < lastVel - .08f)) { s = key[lastKey].str; both(ms, HAMMER, s, note, std::max(vel, .45f), art, 0, fresh[i].ch); }
            else {
                s = place(note, art, used); used |= 1u << s; if (k.solo && !ring && !foot) for (int t = 0; t < 6; t++) if (t != s) { trem[t].on = false; if (g[0].now(t).on) both(ms, DAMP, t, 0, 1.f); }      /* one note at a time */ if (n == 1 && lastNote > 0 && std::fabs(note - lastNote) > 2.5 && s < 4 && art <= MUTE) both(ms, FINGER, s, 0, (float)std::min(1., std::fabs(note - lastNote) / 9.));
                if (art == TREM) { trem[s] = { true, p, s, fresh[i].ch, 0, vel, now + (long long)(ms * 48) }; } else if (art == DEAD && m >= 3) trem[s].on = false; else { trem[s].on = false; if (art == DEAD) both(ms, STRIKE, s, 0, vel, r.u() < .5f ? 3 : 4); both(ms, PLUCK, s, note, vel, art, slide ? note - 2 : 0, fresh[i].ch); }
            }
            for (auto &o : key) if (&o != &q && o.str == s && !o.down) o.str = -1; q.down = true; q.kept = false; q.str = s; q.ch = fresh[i].ch; q.art = art; q.vel = vel; q.order = ++order; lastKey = p; lastNote = note; lastVel = vel;
        }
    }
    void strum(bool down, int art, float vel, int most)
    {
        const double gap = (5 + 9 * k.human) * (1.25 - .6 * vel); if (art == DEAD) { both(0, STRIKE, -1, 0, vel, down ? 3 : 4); return; } (void)most;
        for (int i = 0; i < nchord; i++) { const int q = down ? i : nchord - 1 - i; if (!down && i >= std::max(3, nchord - 1) && nchord > 3) break; both(i * gap, PLUCK, strFor[q], tone_(q), vel * (down ? 1.f : .86f) * (art == MUTE ? .9f : 1.f), art); }
    }
    /* the held keys as a chord on the strings */
    double tone_(int i) const { return oneKey < 0 ? tuned(chord[i]) : chord[i] - oneKey + tuned(oneKey); }      /* a chord grown out of one key keeps its shape in any scale */
    void grip()
    {
        int c[12], n = 0; for (int i = 0; i < 128 && n < 12; i++) if (key[i].down) c[n++] = i; if (n == 0) return; const int before = nchord, was = nchord ? chord[0] : -1; oneKey = -1; if (n == 1 && k.shape > 0) { oneKey = c[0]; const auto &q = SHAPES[k.shape]; const int root = c[0]; n = 0; for (int i = 0; i < q.n; i++) if (root + q.at[i] <= 85) c[n++] = root + q.at[i]; }
        n = std::min(n, 6); nchord = n; for (int i = 0; i < n; i++) chord[i] = c[i];
        /* rising notes on rising strings, as close to the hand as it goes */
        int best[6] = {}; double bs = 1e9; int pick[6]; auto go = [&](auto &&self, int i, int from, double cost) -> void { if (cost >= bs) return; if (i == n) { bs = cost; std::copy(pick, pick + n, best); return; } for (int s = from; s <= 6 - (n - i); s++) { const double f = tone_(i) - OPENS[s]; const double c1 = f < -.6 ? 400 - 20 * f : f > FRETS + .4 ? 400 + 20 * f : std::fabs(f - k.fret) + (f < .5 ? -1.5 : 0); pick[i] = s; self(self, i + 1, s + 1, cost + c1); } }; go(go, 0, 0, 0.);
        std::copy(best, best + n, strFor); if (before && was != chord[0]) both(0, FINGER, 0, 0, .7f);
    }
    void step(int i, float swingMs)
    {
        const auto &p = PATTERNS[k.slot[k.slotNow] % NPAT]; const char c = p.play[i], f = p.force[i]; const float push = 1 + .35f * bendForce, vel = std::min(1.f, std::max(.12f, (.30f + .078f * (float)(f == '.' ? 6 : f - '0')) * push)); const double late = swingMs + (i & 1 ? 1.5 : 0) * k.human + 3 * k.human * r.u();
        auto tone = [&](int q, int art) { if (!nchord) return; int o = 0; while (q >= nchord) { q -= nchord; o += 12; } int s = strFor[q]; double note = tone_(q) + o; if (o) { if (note > 85) note -= 12; s = -1; for (int t = 5; t >= 0; t--) { const double fr = note - OPENS[t]; bool taken = false; for (int z = 0; z < nchord; z++) taken |= strFor[z] == t; if (fr >= -.5 && fr <= FRETS && !taken) { s = t; break; } } if (s < 0) s = std::min(5, strFor[nchord - 1]); if (note - OPENS[s] > FRETS || note < OPENS[s]) note = tone_(nchord - 1); } if (art == HARM && note < 62) note += 12; both(late, PLUCK, s, note, vel, art); };
        if (c == '.') return; if (c == '|') { for (int s = 0; s < 6; s++) both(late, DAMP, s, 0, .7f); return; }
        if (c >= '0' && c <= '5') tone(c - '0', OPEN); else if (c >= 'a' && c <= 'f') tone(c - 'a', MUTE); else if (c >= 'A' && c <= 'F') tone(c - 'A', HARM); else if (c == 'v' || c == '^') strum(c == 'v', OPEN, vel, 6); else if (c == 'm' || c == 'w') strum(c == 'm', MUTE, vel, 6); else if (c == 'x') strum(!(i & 1), DEAD, vel, 6);
        patArt = c >= 'a' && c <= 'f' ? MUTE : OPEN;
    }
    long long scratched = -100000; bool scratchDown = false;
    float bendForce = 0;      /* the pitch wheel, while the hand strums: how hard it hits */
    void hand()
    {
        if (!pattern()) { if (playing) { playing = false; lampStep = -1; for (int s = 0; s < 6; s++) both(0, DAMP, s, 0, 1.2f); nchord = 0; for (auto &q : key) q.str = -1; } return; }
        int held = 0; for (auto &q : key) held += q.down; if (chordNew) { chordNew = false; if (held) { grip(); if (!playing) { playing = true; stepAt = -1; beat = 0; } idle = 0; } }
        if (!playing) return; if (!held) { if (foot || ring) idle = 0; else if (++idle > (long long)(SR / Q * 60 / bpm * .14)) { playing = false; lampStep = -1; for (int s = 0; s < 6; s++) both(0, DAMP, s, 0, 1.2f); nchord = 0; return; } }
        const double sp = k.speed == 0 ? .5 : k.speed == 2 ? 2 : 1, per = 60 / bpm / 4 / sp; const double at = (rolling ? ppq * sp * 4 : beat * 4) + .0005; const int n = (int)std::floor(at); const int i = ((n % STEPS) + STEPS) % STEPS;
        if (n != stepAt) { const bool late = rolling && stepAt == -1 && at - n > .45; stepAt = n; lampStep = i; if (!late) step(i, i & 1 ? (float)(k.swing * .62 * per * 1000) : 0); } beat += Q / SR * bpm / 60 * sp;
    }
    void render(float *L, float *R)
    {
        for (int n = 0; n < 128; n++) if (const float t = semis ? semis[n] : 0.f; std::fabs(t - scaleWas[n]) > 1e-5f) { float now_[128]; for (int j = 0; j < 128; j++) now_[j] = semis ? semis[j] : 0.f; for (auto &q : g) q.rescale(scaleWas, now_); std::copy(now_, now_ + 128, scaleWas); break; }
        if (nf && --gather <= 0) begin(); hand(); lampSlot = k.slotNow;
        for (auto &t : trem) if (t.on) { while (t.next <= now + Q) { const float d = t.n & 1 ? .80f : .93f, sw = std::min(1.f, .66f + .012f * (float)t.n); const double ms = std::max(0., (double)(t.next - now) / 48); both(ms, PLUCK, t.str, tuned(t.note), t.vel * d * sw * (1 + .08f * r.b()), OPEN, 0, t.ch); t.n++; t.next += (long long)(SR * strokes() * (1 + .05 * k.human * r.b())); } }
        for (int j = 0; j < Q; j++) {
            for (int a = 0; a < na;) if (acts[a].t <= now) { const Act c = acts[a]; acts[a] = acts[--na]; auto &q = g[c.who]; switch (c.what) { case PLUCK: struck = now; q.start(c.note, c.vel, c.art, c.str, false, c.from, c.ch); break; case HAMMER: q.start(c.note, c.vel, c.art, c.str, true, 0, c.ch); break; case GLIDE: q.slideTo(c.str, c.note); break; case DAMP: q.damp(c.str, c.vel); break; case FINGER: q.finger(c.vel); break; case STRIKE: q.strike(c.art, c.vel, c.str); break; default: q.hush(); } } else a++;
            float x[2]; for (int i = 0; i < 2; i++) { x[i] = g[i].tick(); }
            if (thump > 1e-5f) { const float n = r.b() * thump; const float t = body[1].p(body[0].p(n)); x[0] += t * 1.6f; x[1] += t * 1.5f; thump *= thK; }
            dbl += ((k.twice ? 1.f : 0.f) - dbl) * .002f; float y[2]; for (int i = 0; i < 2; i++) y[i] = i && dbl < .001f ? 0.f : amp[i].p(front[i].p(x[i], k.comp, k.drive));
            const float one = 1 - dbl; float l = y[0] * (.93f * dbl + .74f * one) + y[1] * .10f * dbl, rr = y[1] * .93f * dbl + y[0] * (.10f * dbl + .74f * one); behind.run(l, rr, k.chorus, k.delay, k.hall); L[j] = l; R[j] = rr; now++;
        }
        any = na > 0 || thump > 1e-5f || playing; for (auto &q : g) any |= q.sounds(); const float dead = g[0].shotLevel(); for (int s = 0; s < 6; s++) { const auto &w = g[0].now(s); shown[s].loud = std::max(w.on ? w.level : 0.f, dead); shown[s].fret = w.on ? (float)(w.note + g[0].off(w) + g[0].bendNow[w.ch] - OPENS[s]) : -1.f; }
    }
};
}
