// MG-277 mutation catalog (written before the implementation). Every operator is checked for: seed determinism,
// a generic touch invariant (only declared fields of editable material change), an independent per-operator
// postcondition oracle, full-lock refusal and partial-lock preservation. Oracles below re-implement the spec
// formulas independently of src/evolution/mutation_catalog.cpp.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::evo;

namespace {
constexpr Tick kPpq = 480, kBar = 1920;
const int kMajor[7] = {0, 2, 4, 5, 7, 9, 11};

bool inCMajor(int p) { int q = ((p % 12) + 12) % 12; return std::find(std::begin(kMajor), std::end(kMajor), q) != std::end(kMajor); }
// nearest C-major pitch, ties downward
int snapC(int p) {
    if (inCMajor(p)) return p;
    for (int d = 1; d < 12; ++d) { if (inCMajor(p - d)) return p - d; if (inCMajor(p + d)) return p + d; }
    return p;
}
// k diatonic steps from an in-scale pitch
int stepC(int p, int k) {
    int q = p;
    int dir = k > 0 ? 1 : -1;
    for (int i = 0; i < std::abs(k); ++i) { q += dir; while (!inCMajor(q)) q += dir; }
    return q;
}

Note mk(Composition& c, Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; return n; }

ChordEvent chord(const std::string& roman, Tick s, int bass = -1) {
    KeySignature key; key.tonic = 0; key.scale = "major";
    auto ch = theory::romanToChord(roman, key).value();
    ChordEvent e; e.start = s; e.duration = kBar; e.roman = roman; e.root = ch.root; e.symbol = ch.symbol(false);
    e.pitchClasses = ch.pitchClasses(); e.bass = bass;
    return e;
}

// 8 bars 4/4, C major, sections verse (0-3) / chorus (4-7). Lead satisfies every note operator's precondition.
Composition fixture() {
    Composition c;
    c.title = "mg277";
    c.key.tonic = 0; c.key.scale = "major";
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.7, 0.6, false}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 81;
    struct N { Tick s, d; int p, v; };
    const N ln[] = {{0, 480, 60, 80}, {480, 480, 64, 90}, {960, 240, 67, 70}, {1440, 480, 67, 85},
                    {1920, 960, 65, 100}, {3120, 240, 66, 60}, {3360, 480, 69, 75},
                    {3840, 480, 72, 88}, {4330, 470, 71, 66}, {4800, 960, 69, 72},
                    {5760, 1920, 67, 81},
                    {7680, 480, 64, 77}, {8160, 480, 62, 83}, {8640, 960, 60, 90},
                    {9600, 240, 62, 64}, {9840, 240, 64, 68}, {10080, 480, 65, 79}, {10560, 960, 67, 95},
                    {11520, 480, 69, 86}, {12000, 480, 67, 74}, {12480, 480, 65, 71}, {12960, 480, 64, 69},
                    {13440, 1920, 60, 92}};
    for (auto& x : ln) lead.notes.push_back(mk(c, x.s, x.d, x.p, x.v));
    lead.controls.push_back({0, ControlType::ControlChange, 7, 100});
    lead.controls.push_back({kBar * 2, ControlType::ControlChange, 64, 127});
    c.tracks.push_back(lead);
    Track piano; piano.id = c.allocateId(); piano.name = "Piano"; piano.role = TrackRole::Piano; piano.channel = 1;
    const int roots[] = {0, 9, 5, 7, 0, 2, 7, 0};
    for (int b = 0; b < 8; ++b) {
        int r = 48 + roots[b];
        for (int iv : {0, 4, 7}) piano.notes.push_back(mk(c, b * kBar, kBar, r + iv, 70));
    }
    c.tracks.push_back(piano);
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 2; bass.program = 38;
    for (int b = 0; b < 8; ++b) bass.notes.push_back(mk(c, b * kBar, kBar, 36 + roots[b], 90));
    c.tracks.push_back(bass);
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = kPercussionChannel;
    for (int b = 0; b < 8; ++b) for (int q = 0; q < 4; ++q) drums.notes.push_back(mk(c, b * kBar + q * kPpq, 120, q % 2 ? 38 : 36, 100));
    c.tracks.push_back(drums);
    const char* romans[] = {"I", "vi", "IV", "V7", "I", "ii", "V", "I"};
    for (int b = 0; b < 8; ++b) c.chords.push_back(chord(romans[b], b * kBar, b == 6 ? 11 : -1));
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

std::string js(const Composition& c) { return toJson(c).dump(); }

bool lockedSectionAt(const Composition& c, Tick t) {
    for (auto& s : c.sections)
        if (s.locked && t >= c.timeMap.barToTick(s.startBar) && t < c.timeMap.barToTick(s.startBar + s.bars)) return true;
    return false;
}
bool editableNote(const Composition& c, const Track& t, const Note& n, Tick a, Tick b) {
    return !t.locked && !n.locked && n.start >= a && n.start < b && !lockedSectionAt(c, n.start);
}
bool editableChord(const Composition& c, const ChordEvent& e, Tick a, Tick b) {
    return !e.locked && e.start >= a && e.start < b && !lockedSectionAt(c, e.start);
}
std::vector<Note> editable(const Composition& c, int ti, Tick a, Tick b) {
    std::vector<Note> v;
    for (auto& n : c.tracks[static_cast<std::size_t>(ti)].notes) if (editableNote(c, c.tracks[static_cast<std::size_t>(ti)], n, a, b)) v.push_back(n);
    std::stable_sort(v.begin(), v.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    return v;
}
std::map<StableId, Note> byId(const Track& t) { std::map<StableId, Note> m; for (auto& n : t.notes) m[n.id] = n; return m; }

struct Ctx {
    const Composition& before;
    const Composition& after;
    const MutationReport& r;
    std::vector<Note> e;                 // editable notes before
    std::map<StableId, Note> a;          // after notes by id
    std::vector<Note> added;             // after notes that are new, onset order
    Tick ra, rb;
};
int afterPitch(const Ctx& x, const Note& n) { return x.a.at(n.id).pitch; }

bool sameContent(const ChordEvent& x, const ChordEvent& y) {
    return x.symbol == y.symbol && x.roman == y.roman && x.root == y.root && x.pitchClasses == y.pitchClasses && x.bass == y.bass;
}
std::set<int> pcsOf(const ChordEvent& e) { return std::set<int>(e.pitchClasses.begin(), e.pitchClasses.end()); }
std::vector<std::size_t> changedChordIdx(const Composition& b, const Composition& a) {
    std::vector<std::size_t> v;
    for (std::size_t i = 0; i < b.chords.size(); ++i) if (!(b.chords[i] == a.chords[i])) v.push_back(i);
    return v;
}
const ChordEvent* chordAt(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (auto& e : c.chords) if (e.start <= t && t < e.start + e.duration) best = &e;
    return best;
}
int roleLow(const Track& t) { return theory::defaultInstrumentFor(t.role).low; }
int roleHigh(const Track& t) { return theory::defaultInstrumentFor(t.role).high; }

using Oracle = std::function<void(const Ctx&)>;

std::map<std::string, Oracle> oracles() {
    std::map<std::string, Oracle> o;
    auto eachPitch = [](std::function<int(const Ctx&, std::size_t)> f) {
        return [f](const Ctx& x) { for (std::size_t i = 0; i < x.e.size(); ++i) QCOMPARE(afterPitch(x, x.e[i]), f(x, i)); };
    };
    auto changedCount = [](const Ctx& x) { int n = 0; for (auto& e : x.e) if (x.a.count(e.id) && !(x.a.at(e.id) == e)) ++n; return n; };
    // ---- motif
    o["motif.transpose_diatonic"] = [](const Ctx& x) {
        int k = x.r.parameter; QVERIFY(k != 0 && std::abs(k) <= 3);
        for (auto& n : x.e) QCOMPARE(afterPitch(x, n), stepC(snapC(n.pitch), k));
    };
    o["motif.transpose_chromatic"] = [](const Ctx& x) {
        int k = x.r.parameter; QVERIFY(k != 0 && std::abs(k) <= 5);
        for (auto& n : x.e) QCOMPARE(afterPitch(x, n), n.pitch + k);
    };
    o["motif.invert"] = eachPitch([](const Ctx& x, std::size_t i) { return 2 * x.e[0].pitch - x.e[i].pitch; });
    o["motif.retrograde"] = eachPitch([](const Ctx& x, std::size_t i) { return x.e[x.e.size() - 1 - i].pitch; });
    o["motif.retrograde_inversion"] = eachPitch([](const Ctx& x, std::size_t i) { return 2 * x.e[0].pitch - x.e[x.e.size() - 1 - i].pitch; });
    o["motif.rotate_pitches"] = eachPitch([](const Ctx& x, std::size_t i) { return x.e[(i + 1) % x.e.size()].pitch; });
    o["motif.swap_adjacent"] = [](const Ctx& x) {
        std::vector<std::size_t> ch;
        for (std::size_t i = 0; i < x.e.size(); ++i) if (afterPitch(x, x.e[i]) != x.e[i].pitch) ch.push_back(i);
        QCOMPARE(ch.size(), std::size_t(2));
        QCOMPARE(ch[1], ch[0] + 1);
        QCOMPARE(afterPitch(x, x.e[ch[0]]), x.e[ch[1]].pitch);
        QCOMPARE(afterPitch(x, x.e[ch[1]]), x.e[ch[0]].pitch);
    };
    o["motif.octave_note"] = [changedCount](const Ctx& x) {
        QCOMPARE(changedCount(x), 1);
        for (auto& n : x.e) { int d = afterPitch(x, n) - n.pitch; QVERIFY(d == 0 || d == 12 || d == -12); }
    };
    o["motif.octave_region"] = [](const Ctx& x) {
        int d = afterPitch(x, x.e[0]) - x.e[0].pitch; QVERIFY(d == 12 || d == -12);
        for (auto& n : x.e) QCOMPARE(afterPitch(x, n) - n.pitch, d);
    };
    o["motif.contour_expand"] = eachPitch([](const Ctx& x, std::size_t i) { int p0 = x.e[0].pitch; return snapC(p0 + 2 * (x.e[i].pitch - p0)); });
    o["motif.contour_compress"] = eachPitch([](const Ctx& x, std::size_t i) { int p0 = x.e[0].pitch; return snapC(p0 + (x.e[i].pitch - p0) / 2); });
    o["motif.step_one_note"] = [changedCount](const Ctx& x) {
        QCOMPARE(changedCount(x), 1);
        for (auto& n : x.e) { int p = afterPitch(x, n); if (p != n.pitch) QVERIFY(p == stepC(snapC(n.pitch), 1) || p == stepC(snapC(n.pitch), -1)); }
    };
    o["motif.repeat_previous_pitch"] = [changedCount](const Ctx& x) {
        QCOMPARE(changedCount(x), 1);
        for (std::size_t i = 0; i < x.e.size(); ++i) if (afterPitch(x, x.e[i]) != x.e[i].pitch) { QVERIFY(i >= 1); QCOMPARE(afterPitch(x, x.e[i]), x.e[i - 1].pitch); }
    };
    o["motif.snap_to_scale"] = eachPitch([](const Ctx& x, std::size_t i) { return snapC(x.e[i].pitch); });
    o["motif.snap_to_chord_tone"] = [](const Ctx& x) {
        for (auto& n : x.e) {
            const ChordEvent* ch = chordAt(x.before, n.start);
            int want = n.pitch;
            if (ch) {
                auto pcs = pcsOf(*ch);
                auto isCt = [&](int p) { return pcs.count(((p % 12) + 12) % 12) > 0; };
                if (!isCt(n.pitch)) for (int d = 1; d < 12; ++d) { if (isCt(n.pitch - d)) { want = n.pitch - d; break; } if (isCt(n.pitch + d)) { want = n.pitch + d; break; } }
            }
            QCOMPARE(afterPitch(x, n), want);
        }
    };
    o["motif.passing_tone"] = [](const Ctx& x) {
        QCOMPARE(x.added.size(), std::size_t(1));
        const Note& nw = x.added[0];
        bool found = false;
        for (std::size_t i = 0; i + 1 < x.e.size(); ++i) {
            const Note& m = x.e[i];
            const Note& am = x.a.at(m.id);
            if (am == m) continue;
            found = true;
            QCOMPARE(am.duration, m.duration / 2);
            QCOMPARE(nw.start, m.start + m.duration / 2);
            QCOMPARE(nw.duration, m.duration - m.duration / 2);
            int iv = std::abs(x.e[i + 1].pitch - m.pitch);
            QVERIFY(iv == 3 || iv == 4);
            QVERIFY(nw.pitch > std::min(m.pitch, x.e[i + 1].pitch) && nw.pitch < std::max(m.pitch, x.e[i + 1].pitch));
            QVERIFY(inCMajor(nw.pitch));
            QCOMPARE(nw.velocity, m.velocity);
        }
        QVERIFY(found);
    };
    o["motif.neighbor_embellish"] = [changedCount](const Ctx& x) {
        QCOMPARE(x.added.size(), std::size_t(1));
        QCOMPARE(changedCount(x), 1);
        for (auto& m : x.e) {
            const Note& am = x.a.at(m.id);
            if (am == m) continue;
            QCOMPARE(am.duration, m.duration / 2);
            QCOMPARE(x.added[0].start, m.start + m.duration / 2);
            QCOMPARE(x.added[0].duration, m.duration - m.duration / 2);
            QCOMPARE(x.added[0].pitch, stepC(snapC(m.pitch), 1));
        }
    };
    o["motif.fragment_repeat"] = [](const Ctx& x) {
        Tick half = (x.rb - x.ra) / 2, mid = x.ra + half;
        std::multiset<std::tuple<Tick, Tick, int, int>> want, got;
        for (auto& n : x.e) {
            if (n.start >= mid) QVERIFY(!x.a.count(n.id));
            else { QVERIFY(x.a.at(n.id) == n); want.insert({n.start + half, n.duration, n.pitch, n.velocity}); }
        }
        for (auto& n : x.added) got.insert({n.start, n.duration, n.pitch, n.velocity});
        QVERIFY(want == got);
    };
    o["motif.sequence"] = [](const Ctx& x) {
        Tick b1 = x.ra + kBar, b2 = x.ra + 2 * kBar;
        std::multiset<std::tuple<Tick, Tick, int, int>> want, got;
        for (auto& n : x.e) {
            if (n.start >= b1 && n.start < b2) QVERIFY(!x.a.count(n.id));
            else QVERIFY(x.a.at(n.id) == n);
            if (n.start < b1) want.insert({n.start + kBar, n.duration, stepC(snapC(n.pitch), 1), n.velocity});
        }
        for (auto& n : x.added) got.insert({n.start, n.duration, n.pitch, n.velocity});
        QVERIFY(want == got);
    };
    // ---- rhythm
    auto oneOnsetShift = [changedCount](Tick d) {
        return [changedCount, d](const Ctx& x) {
            QCOMPARE(changedCount(x), 1);
            for (auto& n : x.e) { auto& m = x.a.at(n.id); if (!(m == n)) { QCOMPARE(m.start, n.start + d); QVERIFY(m.start >= x.ra && m.start < x.rb); } }
        };
    };
    o["rhythm.shift_later"] = oneOnsetShift(kPpq / 4);
    o["rhythm.shift_earlier"] = oneOnsetShift(-kPpq / 4);
    o["rhythm.split_note"] = [changedCount](const Ctx& x) {
        QCOMPARE(x.added.size(), std::size_t(1)); QCOMPARE(changedCount(x), 1);
        for (auto& n : x.e) {
            auto& m = x.a.at(n.id); if (m == n) continue;
            QCOMPARE(m.duration, n.duration / 2);
            QCOMPARE(x.added[0].start, n.start + n.duration / 2);
            QCOMPARE(x.added[0].duration, n.duration - n.duration / 2);
            QCOMPARE(x.added[0].pitch, n.pitch); QCOMPARE(x.added[0].velocity, n.velocity);
        }
    };
    o["rhythm.merge_repeated"] = [changedCount](const Ctx& x) {
        QCOMPARE(x.r.removedNotes.size(), std::size_t(1)); QCOMPARE(changedCount(x), 1);
        for (std::size_t i = 0; i + 1 < x.e.size(); ++i) {
            if (x.a.count(x.e[i + 1].id)) continue;
            const Note& m = x.e[i]; const Note& r = x.e[i + 1];
            QCOMPARE(m.pitch, r.pitch); QVERIFY(m.end() <= r.start);
            QCOMPARE(x.a.at(m.id).duration, r.end() - m.start);
        }
    };
    o["rhythm.dot_note"] = [changedCount](const Ctx& x) {
        QCOMPARE(changedCount(x), 1);
        const Track& t = x.before.tracks[static_cast<std::size_t>(x.r.track)];
        for (auto& n : x.e) {
            auto& m = x.a.at(n.id); if (m == n) continue;
            Tick lim = x.rb;
            for (auto& o2 : t.notes) if (o2.start > n.start) lim = std::min(lim, o2.start);
            QCOMPARE(m.duration, std::min<Tick>(n.duration * 3 / 2, lim - n.start));
            QVERIFY(m.duration > n.duration);
        }
    };
    o["rhythm.halve_durations"] = [](const Ctx& x) { for (auto& n : x.e) QCOMPARE(x.a.at(n.id).duration, std::max<Tick>(1, n.duration / 2)); };
    o["rhythm.legato"] = [](const Ctx& x) {
        const Track& t = x.before.tracks[static_cast<std::size_t>(x.r.track)];
        for (auto& n : x.e) {
            Tick nx = x.rb;
            for (auto& o2 : t.notes) if (o2.start > n.start) nx = std::min(nx, o2.start);
            QCOMPARE(x.a.at(n.id).duration, std::max(n.duration, nx - n.start));
        }
    };
    o["rhythm.quantize_sixteenth"] = [](const Ctx& x) {
        Tick g = kPpq / 4;
        for (auto& n : x.e) {
            Tick r = n.start % g, s = 2 * r <= g ? n.start - r : n.start - r + g;
            if (s >= x.rb) s = n.start - r;
            QCOMPARE(x.a.at(n.id).start, s);
        }
    };
    o["rhythm.swing_eighths"] = [](const Ctx& x) {
        for (auto& n : x.e) {
            auto& m = x.a.at(n.id);
            if (n.start % kPpq == kPpq / 2) { QCOMPARE(m.start, n.start + kPpq / 6); QCOMPARE(m.duration, std::min(n.duration, x.rb - m.start)); }
            else QVERIFY(m == n);
        }
    };
    o["rhythm.syncopate"] = [changedCount](const Ctx& x) {
        QCOMPARE(changedCount(x), 1);
        for (auto& n : x.e) { auto& m = x.a.at(n.id); if (m == n) continue; QCOMPARE(n.start % kPpq, Tick(0)); QCOMPARE(m.start, n.start - kPpq / 2); QCOMPARE(m.end(), n.end()); }
    };
    o["rhythm.rest_insert"] = [](const Ctx& x) { QCOMPARE(x.r.removedNotes.size(), std::size_t(1)); QVERIFY(x.added.empty()); QVERIFY(x.r.changedNotes.empty()); };
    o["rhythm.fill_gap"] = [](const Ctx& x) {
        QCOMPARE(x.added.size(), std::size_t(1));
        Tick best = -1; std::size_t bi = 0;
        for (std::size_t i = 0; i + 1 < x.e.size(); ++i) { Tick g = x.e[i + 1].start - x.e[i].end(); if (g > best) { best = g; bi = i; } }
        QVERIFY(best >= kPpq / 2);
        QCOMPARE(x.added[0].start, x.e[bi].end());
        QCOMPARE(x.added[0].duration, std::min(best, kPpq));
        QCOMPARE(x.added[0].pitch, x.e[bi].pitch);
        QCOMPARE(x.added[0].velocity, x.e[bi].velocity);
    };
    o["rhythm.rotate_bar"] = [](const Ctx& x) {
        Tick b0 = x.before.timeMap.barToTick(x.r.parameter), b1 = x.before.timeMap.barToTick(x.r.parameter + 1);
        for (auto& n : x.e) {
            auto& m = x.a.at(n.id);
            if (n.start < b0 || n.start >= b1) { QVERIFY(m == n); continue; }
            Tick s = b0 + (n.start - b0 + kPpq / 4) % (b1 - b0);
            QCOMPARE(m.start, s); QCOMPARE(m.duration, std::min(n.duration, b1 - s));
        }
    };
    o["rhythm.augment"] = [](const Ctx& x) {
        for (auto& n : x.e) {
            Tick s = x.ra + 2 * (n.start - x.ra);
            if (s >= x.rb) { QVERIFY(!x.a.count(n.id)); continue; }
            QCOMPARE(x.a.at(n.id).start, s); QCOMPARE(x.a.at(n.id).duration, std::min(2 * n.duration, x.rb - s));
        }
    };
    o["rhythm.diminish"] = [](const Ctx& x) {
        for (auto& n : x.e) { QCOMPARE(x.a.at(n.id).start, x.ra + (n.start - x.ra) / 2); QCOMPARE(x.a.at(n.id).duration, std::max<Tick>(1, n.duration / 2)); }
    };
    // ---- harmony
    auto oneChord = [](std::function<void(const ChordEvent&, const ChordEvent&, const Ctx&, std::size_t)> f) {
        return [f](const Ctx& x) {
            auto ch = changedChordIdx(x.before, x.after);
            QCOMPARE(ch.size(), std::size_t(1));
            QVERIFY(x.r.changedChords == ch);
            const auto& b = x.before.chords[ch[0]]; const auto& a = x.after.chords[ch[0]];
            QCOMPARE(a.start, b.start); QCOMPARE(a.duration, b.duration);
            f(b, a, x, ch[0]);
        };
    };
    o["harmony.substitute"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx& x, std::size_t) {
        QVERIFY(a.roman != b.roman);
        auto ch = theory::romanToChord(a.roman, x.before.key);
        QVERIFY(ch.ok());
        QCOMPARE(a.root, ch.value().root);
        QVERIFY(a.pitchClasses == ch.value().pitchClasses());
    });
    o["harmony.tritone_substitute"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        auto p = pcsOf(b);
        QVERIFY(p.count((b.root + 4) % 12) && p.count((b.root + 10) % 12));
        int r = (b.root + 6) % 12;
        QCOMPARE(a.root, r);
        QVERIFY(pcsOf(a) == (std::set<int>{r, (r + 4) % 12, (r + 7) % 12, (r + 10) % 12}));
    });
    auto degreeOfC = [](int pc) { for (int i = 0; i < 7; ++i) if (kMajor[i] == pc) return i; return -1; };
    auto triadC = [](int deg) { std::set<int> s; for (int k : {0, 2, 4}) s.insert(kMajor[(deg + k) % 7]); return s; };
    o["harmony.relative_swap"] = oneChord([degreeOfC, triadC](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        int d = degreeOfC(b.root); QVERIFY(d >= 0);
        int nd = (d + 5) % 7;
        QCOMPARE(a.root, kMajor[nd]);
        QVERIFY(pcsOf(a) == triadC(nd));
    });
    o["harmony.add_seventh"] = oneChord([degreeOfC](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        QCOMPARE(b.pitchClasses.size(), std::size_t(3));
        auto want = pcsOf(b); want.insert(kMajor[(degreeOfC(b.root) + 6) % 7]);
        QVERIFY(pcsOf(a) == want); QCOMPARE(a.root, b.root);
    });
    o["harmony.reduce_to_triad"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        QVERIFY(b.pitchClasses.size() > 3); QCOMPARE(a.pitchClasses.size(), std::size_t(3)); QCOMPARE(a.root, b.root);
        auto pb = pcsOf(b); for (int pc : a.pitchClasses) QVERIFY(pb.count(pc));
        auto pa = pcsOf(a);
        QVERIFY(pa.count((a.root + 3) % 12) || pa.count((a.root + 4) % 12));
    });
    o["harmony.sus4"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        QCOMPARE(b.pitchClasses.size(), std::size_t(3));
        QVERIFY(pcsOf(a) == (std::set<int>{b.root, (b.root + 5) % 12, (b.root + 7) % 12}));
    });
    o["harmony.first_inversion"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        auto p = pcsOf(b); int third = p.count((b.root + 4) % 12) ? (b.root + 4) % 12 : (b.root + 3) % 12;
        QCOMPARE(a.bass, third); QVERIFY(pcsOf(a) == p);
    });
    o["harmony.second_inversion"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        auto p = pcsOf(b); int fifth = p.count((b.root + 7) % 12) ? (b.root + 7) % 12 : p.count((b.root + 6) % 12) ? (b.root + 6) % 12 : (b.root + 8) % 12;
        QCOMPARE(a.bass, fifth); QVERIFY(pcsOf(a) == p);
    });
    o["harmony.root_position"] = oneChord([](const ChordEvent& b, const ChordEvent& a, const Ctx&, std::size_t) {
        QVERIFY(b.bass != -1 && b.bass != b.root); QCOMPARE(a.bass, -1); QVERIFY(pcsOf(a) == pcsOf(b));
    });
    o["harmony.swap_adjacent"] = [](const Ctx& x) {
        auto ch = changedChordIdx(x.before, x.after);
        QCOMPARE(ch.size(), std::size_t(2)); QCOMPARE(ch[1], ch[0] + 1);
        QVERIFY(sameContent(x.after.chords[ch[0]], x.before.chords[ch[1]]));
        QVERIFY(sameContent(x.after.chords[ch[1]], x.before.chords[ch[0]]));
        QCOMPARE(x.after.chords[ch[0]].start, x.before.chords[ch[0]].start);
    };
    o["harmony.repeat_previous"] = oneChord([](const ChordEvent&, const ChordEvent& a, const Ctx& x, std::size_t k) {
        QVERIFY(k >= 1); QVERIFY(sameContent(a, x.before.chords[k - 1]));
    });
    // ---- arrangement
    o["arrangement.thin_alternate"] = [](const Ctx& x) { for (std::size_t i = 0; i < x.e.size(); ++i) QCOMPARE(x.a.count(x.e[i].id) == 0, i % 2 == 1); };
    o["arrangement.dropout"] = [](const Ctx& x) { for (auto& n : x.e) QVERIFY(!x.a.count(n.id)); QVERIFY(x.added.empty()); };
    auto allowed = [](const Ctx& x) {
        const Track& t = x.before.tracks[static_cast<std::size_t>(x.r.track)];
        int lo = roleLow(t), hi = roleHigh(t);
        for (auto& n : x.e) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        return std::pair<int, int>(std::max(0, lo), std::min(127, hi));
    };
    o["arrangement.octave_double"] = [allowed](const Ctx& x) {
        auto [lo, hi] = allowed(x);
        std::multiset<std::tuple<Tick, Tick, int, int>> want, got;
        for (auto& n : x.e) { int p = n.pitch + 12 <= hi ? n.pitch + 12 : n.pitch - 12 >= lo ? n.pitch - 12 : -1; if (p >= 0) want.insert({n.start, n.duration, p, n.velocity}); }
        for (auto& n : x.added) got.insert({n.start, n.duration, n.pitch, n.velocity});
        QVERIFY(want == got);
    };
    o["arrangement.harmonize_third"] = [allowed](const Ctx& x) {
        auto [lo, hi] = allowed(x);
        std::multiset<std::tuple<Tick, Tick, int, int>> want, got;
        for (auto& n : x.e) { int p = stepC(snapC(n.pitch), 2); if (p >= lo && p <= hi) want.insert({n.start, n.duration, p, n.velocity}); }
        for (auto& n : x.added) got.insert({n.start, n.duration, n.pitch, n.velocity});
        QVERIFY(want == got);
    };
    o["arrangement.pedal_tonic"] = [](const Ctx& x) {
        const Track& t = x.before.tracks[static_cast<std::size_t>(x.r.track)];
        int lowest = 127; long sum = 0; for (auto& n : t.notes) { lowest = std::min(lowest, n.pitch); sum += n.velocity; }
        int vel = t.notes.empty() ? 80 : static_cast<int>(std::lround(double(sum) / double(t.notes.size())));
        int p = lowest - 1; while (((p % 12) + 12) % 12 != x.before.key.tonic) --p;
        if (p < roleLow(t)) { p = roleLow(t); while (((p % 12) + 12) % 12 != x.before.key.tonic) ++p; }
        std::vector<Note> want;
        for (int b = x.before.timeMap.tickToBar(x.ra).bar; x.before.timeMap.barToTick(b) < x.rb; ++b)
            if (!lockedSectionAt(x.before, x.before.timeMap.barToTick(b))) { Note n; n.start = x.before.timeMap.barToTick(b); n.duration = x.before.timeMap.ticksPerBar(b); want.push_back(n); }
        QCOMPARE(x.added.size(), want.size());
        for (std::size_t i = 0; i < want.size(); ++i) {
            QCOMPARE(x.added[i].start, want[i].start); QCOMPARE(x.added[i].duration, want[i].duration);
            QCOMPARE(x.added[i].pitch, p); QCOMPARE(x.added[i].velocity, vel);
        }
    };
    o["arrangement.copy_bar"] = [](const Ctx& x) {
        int dest = x.r.parameter;
        Tick s0 = x.ra, s1 = x.ra + kBar, d0 = x.before.timeMap.barToTick(dest), d1 = x.before.timeMap.barToTick(dest + 1);
        QVERIFY(d0 != s0);
        std::multiset<std::tuple<Tick, Tick, int, int>> want, got;
        for (auto& n : x.e) {
            if (n.start >= d0 && n.start < d1) QVERIFY(!x.a.count(n.id)); else QVERIFY(x.a.at(n.id) == n);
            if (n.start >= s0 && n.start < s1) want.insert({n.start - s0 + d0, n.duration, n.pitch, n.velocity});
        }
        for (auto& n : x.added) got.insert({n.start, n.duration, n.pitch, n.velocity});
        QVERIFY(want == got);
    };
    o["arrangement.change_program"] = [](const Ctx& x) {
        const Track& b = x.before.tracks[static_cast<std::size_t>(x.r.track)]; const Track& a = x.after.tracks[static_cast<std::size_t>(x.r.track)];
        QVERIFY(a.program != b.program); QVERIFY(a.notes == b.notes);
        bool known = false; for (auto& p : theory::instruments()) if (p.role == b.role && p.program == a.program) known = true;
        QVERIFY(known);
    };
    // ---- expression
    auto vel = [](std::function<int(const Ctx&, const Note&)> f) {
        return [f](const Ctx& x) { for (auto& n : x.e) QCOMPARE(x.a.at(n.id).velocity, std::clamp(f(x, n), 1, 127)); };
    };
    o["expression.velocity_up"] = vel([](const Ctx&, const Note& n) { return static_cast<int>(std::lround(1.2 * n.velocity)); });
    o["expression.velocity_down"] = vel([](const Ctx&, const Note& n) { return static_cast<int>(std::lround(0.8 * n.velocity)); });
    o["expression.crescendo"] = vel([](const Ctx& x, const Note& n) { return n.velocity + static_cast<int>(std::lround(-12.0 + 24.0 * double(n.start - x.ra) / double(x.rb - x.ra))); });
    o["expression.decrescendo"] = vel([](const Ctx& x, const Note& n) { return n.velocity + static_cast<int>(std::lround(12.0 - 24.0 * double(n.start - x.ra) / double(x.rb - x.ra))); });
    o["expression.accent_downbeats"] = vel([](const Ctx& x, const Note& n) { return x.before.timeMap.tickToBar(n.start).tickInBar == 0 ? n.velocity + 15 : n.velocity; });
    o["expression.ghost_offbeats"] = vel([](const Ctx&, const Note& n) { return n.start % kPpq != 0 ? (n.velocity + 1) / 2 : n.velocity; });
    o["expression.humanize_velocity"] = [](const Ctx& x) { for (auto& n : x.e) QVERIFY(std::abs(x.a.at(n.id).velocity - n.velocity) <= 6); };
    o["expression.humanize_timing"] = [](const Ctx& x) {
        for (auto& n : x.e) { Tick s = x.a.at(n.id).start; QVERIFY(std::abs(s - n.start) <= kPpq / 48); QVERIFY(s >= x.ra && s < x.rb); }
    };
    o["expression.flatten_velocity"] = [](const Ctx& x) {
        long sum = 0; for (auto& n : x.e) sum += n.velocity;
        int m = static_cast<int>(std::lround(double(sum) / double(x.e.size())));
        for (auto& n : x.e) QCOMPARE(x.a.at(n.id).velocity, m);
    };
    auto art = [](std::function<Articulation(const Note&)> f) { return [f](const Ctx& x) { for (auto& n : x.e) QCOMPARE(x.a.at(n.id).articulation, f(n)); }; };
    o["expression.articulation_staccato"] = art([](const Note&) { return Articulation::Staccato; });
    o["expression.articulation_legato"] = art([](const Note&) { return Articulation::Legato; });
    o["expression.articulation_accent_beats"] = art([](const Note& n) { return n.start % kPpq == 0 ? Articulation::Accent : n.articulation; });
    auto ccOracle = [](int cc, std::function<std::vector<ControlEvent>(const Ctx&, int bar)> perBar) {
        return [cc, perBar](const Ctx& x) {
            const Track& b = x.before.tracks[static_cast<std::size_t>(x.r.track)]; const Track& a = x.after.tracks[static_cast<std::size_t>(x.r.track)];
            auto key = [](const ControlEvent& e) { return std::make_tuple(e.tick, static_cast<int>(e.type), e.a, e.b); };
            std::multiset<std::tuple<Tick, int, int, int>> want, got;
            for (auto& e : b.controls) {
                bool inBar = e.tick >= x.ra && e.tick < x.rb && !lockedSectionAt(x.before, x.before.timeMap.barToTick(x.before.timeMap.tickToBar(e.tick).bar));
                if (!(inBar && e.type == ControlType::ControlChange && e.a == cc)) want.insert(key(e));
            }
            for (int bar = x.before.timeMap.tickToBar(x.ra).bar; x.before.timeMap.barToTick(bar) < x.rb; ++bar)
                if (!lockedSectionAt(x.before, x.before.timeMap.barToTick(bar))) for (auto& e : perBar(x, bar)) want.insert(key(e));
            for (auto& e : a.controls) got.insert(key(e));
            QVERIFY(want == got);
            QVERIFY(a.notes == b.notes);
        };
    };
    o["expression.sustain_pedal"] = ccOracle(64, [](const Ctx& x, int bar) {
        Tick s = x.before.timeMap.barToTick(bar), e = x.before.timeMap.barToTick(bar + 1);
        return std::vector<ControlEvent>{{s, ControlType::ControlChange, 64, 127}, {e - 1, ControlType::ControlChange, 64, 0}};
    });
    o["expression.swell_cc11"] = ccOracle(11, [](const Ctx& x, int bar) {
        Tick s = x.before.timeMap.barToTick(bar), beat = x.before.timeMap.ticksPerBeat(bar);
        int nb = static_cast<int>(x.before.timeMap.ticksPerBar(bar) / beat);
        std::vector<ControlEvent> v;
        for (int j = 0; j < nb; ++j) v.push_back({s + j * beat, ControlType::ControlChange, 11, nb > 1 ? 64 + static_cast<int>(std::lround(63.0 * j / (nb - 1))) : 127});
        return v;
    });
    return o;
}

int targetTrackFor(const MutationOpInfo& op) { return op.family == MutationFamily::Harmony ? -1 : 0; }

// Generic invariant: only declared fields of editable material changed; report is exact.
void checkGeneric(const MutationOpInfo& op, const Composition& before, const Composition& after, const MutationReport& r) {
    QVERIFY2(!hasErrors(validateComposition(after)), op.id.c_str());
    Composition sb = before, sa = after;
    for (auto& t : sb.tracks) { t.notes.clear(); t.controls.clear(); t.program = 0; }
    for (auto& t : sa.tracks) { t.notes.clear(); t.controls.clear(); t.program = 0; }
    sb.chords.clear(); sa.chords.clear(); sb.nextId = sa.nextId = 0;
    QCOMPARE(js(sa), js(sb));  // everything except notes, controls, program, chords is identical
    Tick a = r.regionStart, b = r.regionEnd;
    QCOMPARE(before.chords.size(), after.chords.size());
    std::vector<std::size_t> chChanged;
    for (std::size_t i = 0; i < before.chords.size(); ++i) {
        if (before.chords[i] == after.chords[i]) continue;
        QVERIFY2(op.touches & TouchChords, op.id.c_str());
        QVERIFY2(editableChord(before, before.chords[i], a, b), op.id.c_str());
        chChanged.push_back(i);
    }
    QVERIFY(chChanged == r.changedChords);
    std::set<StableId> changed, added, removed;
    for (std::size_t ti = 0; ti < before.tracks.size(); ++ti) {
        const Track& tb = before.tracks[ti]; const Track& ta = after.tracks[ti];
        bool target = static_cast<int>(ti) == r.track;
        if (!target) { QVERIFY2(tb == ta, op.id.c_str()); continue; }
        if (tb.program != ta.program) QVERIFY2((op.touches & TouchProgram) && !tb.locked, op.id.c_str());
        if (!(tb.controls == ta.controls)) QVERIFY2((op.touches & TouchControls) && !tb.locked, op.id.c_str());
        auto am = byId(ta);
        for (auto& n : tb.notes) {
            bool ed = editableNote(before, tb, n, a, b);
            auto it = am.find(n.id);
            if (!ed) { QVERIFY2(it != am.end() && it->second == n, op.id.c_str()); continue; }
            if (it == am.end()) { QVERIFY2(op.touches & TouchRemoveNotes, op.id.c_str()); removed.insert(n.id); continue; }
            const Note& m = it->second;
            if (m == n) continue;
            changed.insert(n.id);
            if (m.pitch != n.pitch) QVERIFY2(op.touches & TouchPitch, op.id.c_str());
            if (m.start != n.start) QVERIFY2(op.touches & TouchOnset, op.id.c_str());
            if (m.duration != n.duration) QVERIFY2(op.touches & TouchDuration, op.id.c_str());
            if (m.velocity != n.velocity) QVERIFY2(op.touches & TouchVelocity, op.id.c_str());
            if (m.articulation != n.articulation) QVERIFY2(op.touches & TouchArticulation, op.id.c_str());
            QCOMPARE(m.locked, n.locked); QCOMPARE(m.motifId, n.motifId);
        }
        auto bm = byId(tb);
        for (auto& n : ta.notes)
            if (!bm.count(n.id)) {
                QVERIFY2(op.touches & TouchAddNotes, op.id.c_str());
                QVERIFY2(n.start >= a && n.start < b && !lockedSectionAt(before, n.start), op.id.c_str());
                QVERIFY(n.id >= before.nextId);
                added.insert(n.id);
            }
    }
    QVERIFY2((std::vector<StableId>(changed.begin(), changed.end()) == r.changedNotes), op.id.c_str());
    QVERIFY2((std::vector<StableId>(added.begin(), added.end()) == r.addedNotes), op.id.c_str());
    QVERIFY2((std::vector<StableId>(removed.begin(), removed.end()) == r.removedNotes), op.id.c_str());
    QVERIFY2(!changed.empty() || !added.empty() || !removed.empty() || !chChanged.empty() ||
             !(before.tracks[static_cast<std::size_t>(std::max(0, r.track))] == after.tracks[static_cast<std::size_t>(std::max(0, r.track))]), op.id.c_str());
}

void checkOracle(const std::map<std::string, Oracle>& os, const MutationOpInfo& op, const Composition& before, const Composition& after, const MutationReport& r) {
    auto it = os.find(op.id);
    QVERIFY2(it != os.end(), ("missing oracle for " + op.id).c_str());
    Ctx x{before, after, r, {}, {}, {}, r.regionStart, r.regionEnd};
    if (r.track >= 0) {
        x.e = editable(before, r.track, r.regionStart, r.regionEnd);
        x.a = byId(after.tracks[static_cast<std::size_t>(r.track)]);
        auto bm = byId(before.tracks[static_cast<std::size_t>(r.track)]);
        for (auto& n : after.tracks[static_cast<std::size_t>(r.track)].notes) if (!bm.count(n.id)) x.added.push_back(n);
        std::stable_sort(x.added.begin(), x.added.end(), [](const Note& p, const Note& q) { return p.start != q.start ? p.start < q.start : p.pitch < q.pitch; });
        // removed notes are absent from x.a; only operators declaring removal may drop notes
        for (auto& n : x.e) if (!x.a.count(n.id) && !(op.touches & TouchRemoveNotes)) QFAIL(op.id.c_str());
    }
    it->second(x);
}
}  // namespace

class TestMutationCatalog : public QObject {
    Q_OBJECT
private slots:
    void fixtureIsValid() { QVERIFY(!hasErrors(validateComposition(fixture()))); }

    void catalogCountAndFamilies() {
        const auto& cat = mutationCatalog();
        QVERIFY2(cat.size() >= 50, std::to_string(cat.size()).c_str());
        QCOMPARE(mutationCatalogSize(), cat.size());
        // MG-1507: version 2 follows the metre of the bar or the key at its place.
        const std::set<std::string> followsMetreOrKey = {
            "motif.transpose_diatonic", "motif.contour_expand", "motif.contour_compress",
            "motif.step_one_note", "motif.snap_to_scale", "motif.passing_tone", "motif.neighbor_embellish",
            "motif.sequence", "rhythm.swing_eighths", "rhythm.syncopate", "harmony.substitute",
            "harmony.tritone_substitute", "harmony.relative_swap", "harmony.add_seventh",
            "harmony.reduce_to_triad", "harmony.sus4", "harmony.first_inversion", "harmony.second_inversion",
            "harmony.swap_adjacent", "harmony.repeat_previous", "arrangement.harmonize_third",
            "arrangement.pedal_tonic", "expression.ghost_offbeats", "expression.articulation_accent_beats"};
        QCOMPARE(followsMetreOrKey.size(), std::size_t(24));
        std::set<std::string> ids;
        std::map<MutationFamily, int> fam;
        for (auto& op : cat) {
            QVERIFY2(ids.insert(op.id).second, op.id.c_str());
            QVERIFY(op.id.rfind(mutationFamilyName(op.family) + ".", 0) == 0);
            QVERIFY(!op.description.empty() && !op.changes.empty() && !op.preserves.empty());
            QVERIFY(op.touches != 0);
            QCOMPARE(op.version, followsMetreOrKey.count(op.id) ? 2 : 1);
            QVERIFY(findMutationOp(op.id) == &op);
            ++fam[op.family];
        }
        QCOMPARE(fam.size(), std::size_t(5));
        for (auto& [f, n] : fam) QVERIFY2(n >= 5, mutationFamilyName(f).c_str());
        QVERIFY(findMutationOp("motif.nope") == nullptr);
        QCOMPARE(cat.size(), std::size_t(66));
        QCOMPARE(std::string(kMutationCatalogVersion), std::string("mg.mutations.v1"));
    }

    void everyOperatorDeterministicPostconditionAndValid() {
        auto os = oracles();
        const Composition base = fixture();
        for (const auto& op : mutationCatalog()) {
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                Composition c1 = base, c2 = base;
                RandomStream r1(seed), r2(seed);
                MutationTarget t; t.track = targetTrackFor(op);
                auto a = applyMutation(c1, op.id, t, r1);
                QVERIFY2(a.ok(), (op.id + ": " + (a.ok() ? "" : a.error().code + " " + a.error().message)).c_str());
                auto b = applyMutation(c2, op.id, t, r2);
                QVERIFY(b.ok());
                QCOMPARE(js(c1), js(c2));
                QCOMPARE(a.value().description, b.value().description);
                QVERIFY(a.value().changedNotes == b.value().changedNotes);
                QCOMPARE(a.value().parameter, b.value().parameter);
                QCOMPARE(a.value().opId, op.id);
                QVERIFY(!a.value().description.empty());
                checkGeneric(op, base, c1, a.value());
                if (QTest::currentTestFailed()) { qWarning("generic invariant failed for %s seed %llu", op.id.c_str(), static_cast<unsigned long long>(seed)); return; }
                checkOracle(os, op, base, c1, a.value());
                if (QTest::currentTestFailed()) { qWarning("postcondition failed for %s seed %llu", op.id.c_str(), static_cast<unsigned long long>(seed)); return; }
            }
        }
    }

    void regionTargetsRespected() {
        auto os = oracles();
        const Composition base = fixture();
        for (const auto& op : mutationCatalog()) {
            Composition c = base;
            RandomStream rng(11);
            MutationTarget t; t.track = targetTrackFor(op); t.startBar = 4; t.bars = 4;
            auto r = applyMutation(c, op.id, t, rng);
            if (!r.ok()) { QVERIFY2(r.error().code == "mutation.not_applicable" || r.error().code == "mutation.no_material", (op.id + " " + r.error().code).c_str()); QCOMPARE(js(c), js(base)); continue; }
            QCOMPARE(r.value().regionStart, 4 * kBar); QCOMPARE(r.value().regionEnd, 8 * kBar);
            checkGeneric(op, base, c, r.value());
            if (QTest::currentTestFailed()) { qWarning("region generic failed for %s", op.id.c_str()); return; }
            checkOracle(os, op, base, c, r.value());
            if (QTest::currentTestFailed()) { qWarning("region postcondition failed for %s", op.id.c_str()); return; }
        }
    }

    void fullLockRefusedUnchanged() {
        for (const auto& op : mutationCatalog()) {
            std::vector<Composition> variants;
            Composition v1 = fixture();
            if (op.family == MutationFamily::Harmony) { for (auto& ch : v1.chords) ch.locked = true; }
            else v1.tracks[0].locked = true;
            variants.push_back(v1);
            Composition v2 = fixture();
            for (auto& s : v2.sections) s.locked = true;
            variants.push_back(v2);
            if (op.family != MutationFamily::Harmony && !(op.touches & (TouchProgram | TouchControls))) {
                Composition v3 = fixture();
                for (auto& n : v3.tracks[0].notes) n.locked = true;
                variants.push_back(v3);
            }
            for (auto& v : variants) {
                Composition c = v;
                RandomStream rng(3);
                MutationTarget t; t.track = targetTrackFor(op);
                auto r = applyMutation(c, op.id, t, rng);
                QVERIFY2(!r.ok(), op.id.c_str());
                QVERIFY2(r.error().code == "mutation.locked", (op.id + " " + r.error().code).c_str());
                QCOMPARE(js(c), js(v));
            }
            // automatic track choice with every track locked
            Composition all = fixture();
            for (auto& t : all.tracks) t.locked = true;
            for (auto& ch : all.chords) ch.locked = true;
            Composition c = all;
            RandomStream rng(4);
            auto r = applyMutation(c, op.id, MutationTarget{}, rng);
            QVERIFY2(!r.ok() && r.error().code == "mutation.locked", op.id.c_str());
            QCOMPARE(js(c), js(all));
        }
    }

    void partialLocksPreserved() {
        int ok1 = 0, total = 0;
        for (const auto& op : mutationCatalog()) {
            for (int scenario = 0; scenario < 2; ++scenario) {
                Composition base = fixture();
                if (scenario == 0) {
                    for (std::size_t i = 0; i < base.tracks[0].notes.size(); i += 2) base.tracks[0].notes[i].locked = true;
                    base.chords[2].locked = true; base.chords[3].locked = true;
                } else {
                    base.sections[1].locked = true;
                }
                for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                    Composition c = base;
                    RandomStream rng(seed);
                    MutationTarget t; t.track = targetTrackFor(op);
                    auto r = applyMutation(c, op.id, t, rng);
                    ++total;
                    if (!r.ok()) {
                        const auto& code = r.error().code;
                        QVERIFY2(code == "mutation.not_applicable" || code == "mutation.locked" || code == "mutation.no_material", (op.id + " " + code).c_str());
                        QCOMPARE(js(c), js(base));
                        continue;
                    }
                    if (scenario == 0) ++ok1;
                    checkGeneric(op, base, c, r.value());  // includes: every non-editable (locked) note / chord identical
                    if (QTest::currentTestFailed()) { qWarning("partial lock failed for %s scenario %d", op.id.c_str(), scenario); return; }
                    if (scenario == 0) for (std::size_t i = 0; i < base.tracks[0].notes.size(); i += 2) {
                        const Note& n = base.tracks[0].notes[i];
                        auto m = byId(c.tracks[0]);
                        QVERIFY(m.count(n.id) && m.at(n.id) == n);
                    }
                    if (scenario == 1) for (auto& t2 : c.tracks) for (auto& n : t2.notes)
                        if (n.start >= 4 * kBar) { bool existed = false; for (auto& t3 : base.tracks) for (auto& o : t3.notes) if (o == n) existed = true; QVERIFY2(existed, op.id.c_str()); }
                }
            }
        }
        QVERIFY2(ok1 * 2 >= total / 2, "most operators still apply with alternate notes locked");
    }

    void typedErrors() {
        const Composition base = fixture();
        auto expect = [&](Composition c, const std::string& op, MutationTarget t, const std::string& code) {
            Composition before = c;
            RandomStream rng(9);
            auto r = applyMutation(c, op, t, rng);
            QVERIFY2(!r.ok(), (op + " expected " + code).c_str());
            QVERIFY2(r.error().code == code, (op + ": got " + r.error().code + " expected " + code).c_str());
            QVERIFY(!r.error().message.empty());
            QCOMPARE(js(c), js(before));
        };
        expect(base, "motif.nope", {0, 0, 0}, "mutation.unknown_op");
        expect(base, "motif.invert", {7, 0, 0}, "mutation.bad_target");
        expect(base, "motif.invert", {-2, 0, 0}, "mutation.bad_target");
        expect(base, "motif.invert", {0, -1, 0}, "mutation.bad_target");
        expect(base, "motif.invert", {0, 0, -1}, "mutation.bad_target");
        expect(base, "motif.invert", {0, 6, 4}, "mutation.bad_target");
        expect(base, "motif.invert", {3, 0, 0}, "mutation.no_material");       // drums: unpitched
        expect(base, "expression.sustain_pedal", {3, 0, 0}, "mutation.no_material");
        { Composition c = base; c.tracks[0].notes.clear(); expect(c, "rhythm.split_note", {0, 0, 0}, "mutation.no_material"); }
        { Composition c = base; c.chords.clear(); expect(c, "harmony.sus4", {}, "mutation.no_material"); }
        { Composition c; expect(c, "motif.invert", {}, "mutation.no_material"); }
        // precondition failures
        expect(base, "motif.snap_to_scale", {2, 0, 0}, "mutation.not_applicable");   // bass already in scale
        expect(base, "rhythm.merge_repeated", {2, 0, 0}, "mutation.not_applicable"); // no repeated pitches in bass
        {
            Composition c = base;
            c.tracks[0].notes.clear();
            for (int i = 0; i < 3; ++i) c.tracks[0].notes.push_back(mk(c, i * 480, 480, i == 1 ? 62 : 60, 80));
            expect(c, "motif.retrograde", {0, 0, 0}, "mutation.not_applicable");      // palindrome
        }
        {
            Composition c = base;   // lead notes at both range edges: no octave move fits
            c.tracks[0].notes.clear();
            c.tracks[0].notes.push_back(mk(c, 0, 480, 36, 80));
            c.tracks[0].notes.push_back(mk(c, 480, 480, 96, 80));
            expect(c, "motif.octave_region", {0, 0, 0}, "mutation.out_of_range");
        }
        {
            Composition c = base;   // size bound
            c.tracks[0].notes.clear();
            for (int i = 0; i < 15000; ++i) c.tracks[0].notes.push_back(mk(c, i * 10, 10, 60 + (i % 12), 80));
            c.sections.clear();
            expect(c, "arrangement.octave_double", {0, 0, 0}, "mutation.size_limit");
        }
        // region resolution
        auto whole = resolveMutationRegion(base, {});
        QVERIFY(whole.ok()); QCOMPARE(whole.value().first, Tick(0)); QCOMPARE(whole.value().second, 8 * kBar);
        auto part = resolveMutationRegion(base, {0, 2, 3});
        QVERIFY(part.ok()); QCOMPARE(part.value().first, 2 * kBar); QCOMPARE(part.value().second, 5 * kBar);
        QVERIFY(!resolveMutationRegion(base, {0, 7, 2}).ok());
        QVERIFY(inLockedSection([&] { auto c = base; c.sections[0].locked = true; return c; }(), 100));
        QVERIFY(!inLockedSection(base, 100));
    }

    void automaticTrackChoiceIsSeededAndEligible() {
        const Composition base = fixture();
        std::set<int> chosen;
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            Composition c = base;
            RandomStream rng(seed);
            auto r = applyMutation(c, "expression.velocity_down", {}, rng);
            QVERIFY(r.ok());
            chosen.insert(r.value().track);
        }
        QVERIFY(chosen.size() >= 2);
        Composition c = base;
        c.tracks[0].locked = true; c.tracks[1].locked = true;
        for (std::uint64_t seed = 1; seed <= 10; ++seed) {
            Composition d = c;
            RandomStream rng(seed);
            auto r = applyMutation(d, "motif.transpose_chromatic", {}, rng);
            QVERIFY(r.ok());
            QCOMPARE(r.value().track, 2);   // the only unlocked pitched track
        }
    }

    void round1OperatorsUnchanged() {
        QCOMPARE(kRound1MutationCount, std::size_t(6));
        const Mutation ms[] = {Mutation::Phrase, Mutation::Rhythm, Mutation::Chord, Mutation::Octave, Mutation::Arrangement, Mutation::Instrumentation};
        const char* names[] = {"phrase", "rhythm", "chord", "octave", "arrangement", "instrumentation"};
        for (int i = 0; i < 6; ++i) { QCOMPARE(mutationName(ms[i]), std::string(names[i])); QVERIFY(findMutationOp(names[i]) == nullptr); }
    }

    void boundedTime() {
        QElapsedTimer t; t.start();
        const Composition base = fixture();
        for (const auto& op : mutationCatalog()) for (std::uint64_t s = 1; s <= 5; ++s) { Composition c = base; RandomStream rng(s); (void)applyMutation(c, op.id, {}, rng); }
        QVERIFY2(t.elapsed() < 10000, std::to_string(t.elapsed()).c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_mutation_catalog, TestMutationCatalog)
#include "test_mutation_catalog.moc"
