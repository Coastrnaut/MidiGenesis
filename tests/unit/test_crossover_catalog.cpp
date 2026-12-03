// MG-278 crossover catalog (written before the implementation). Property tests over five kinds, four parent
// pairs (same form; different form and key; different track order with an unpaired track; swapped roles) and
// many seeds: every child validates, keeps A's form / time map / key, every note and chord has exactly one
// origin, unrepaired origins satisfy the exact transposition / shift formulas, A's locked material is kept.
#include "mg_test_main.h"
#include <QtTest>

#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::evo;

namespace {
constexpr Tick kBar = 1920;

Composition makeParent(std::uint64_t seed, int tonic, const std::string& scale, const std::vector<std::pair<std::string, int>>& form,
                       const std::vector<TrackRole>& roles) {
    Composition c;
    c.title = "parent" + std::to_string(seed);
    c.key.tonic = tonic; c.key.scale = scale;
    int bar = 0;
    for (auto& [label, n] : form) { Section s; s.label = label; s.type = label; s.startBar = bar; s.bars = n; c.sections.push_back(s); bar += n; }
    const int total = bar;
    RandomStream rng(seed);
    auto sc = theory::findScale(scale).value();
    bool minor = scale == "minor";
    const std::vector<std::string> romans = minor ? std::vector<std::string>{"i", "iv", "v", "i"} : std::vector<std::string>{"I", "vi", "IV", "V7"};
    for (int b = 0; b < total; ++b) {
        auto ch = theory::romanToChord(romans[static_cast<std::size_t>(b % 4)], c.key).value();
        ChordEvent e; e.start = b * kBar; e.duration = kBar; e.roman = romans[static_cast<std::size_t>(b % 4)]; e.root = ch.root;
        e.pitchClasses = ch.pitchClasses(); e.symbol = ch.symbol(false);
        c.chords.push_back(e);
    }
    int channel = 0;
    for (auto role : roles) {
        Track t; t.id = c.allocateId(); t.name = roleName(role); t.role = role;
        if (role == TrackRole::Drums) t.channel = kPercussionChannel; else { if (channel == 9) ++channel; t.channel = channel++; }
        t.program = theory::defaultInstrumentFor(role).program;
        for (int b = 0; b < total; ++b) {
            Tick s0 = b * kBar;
            const auto& chord = c.chords[static_cast<std::size_t>(b)];
            auto add = [&](Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; t.notes.push_back(n); };
            if (role == TrackRole::Lead) {
                std::set<int> pos;
                int k = rng.range(2, 5);
                while (static_cast<int>(pos.size()) < k) pos.insert(rng.range(0, 15));
                std::vector<int> ps(pos.begin(), pos.end());
                for (std::size_t i = 0; i < ps.size(); ++i) {
                    int next = i + 1 < ps.size() ? ps[i + 1] : 16;
                    int len = std::min(next - ps[i], rng.range(1, 4));
                    int p = theory::degreeToPitch(rng.range(0, 9), 60 + tonic, sc) + (rng.chance(0.1) ? 1 : 0);
                    add(s0 + ps[i] * 120, len * 120, p, rng.range(60, 110));
                }
            } else if (role == TrackRole::Piano || role == TrackRole::Pad) {
                int prev = 0;
                for (int pc : chord.pitchClasses) { int p = (role == TrackRole::Pad ? 60 : 48) + pc; while (p <= prev) p += 12; prev = p; add(s0, kBar, p, 70); }
            } else if (role == TrackRole::Bass) {
                add(s0, kBar / 2, 36 + chord.root, 90); add(s0 + kBar / 2, kBar / 2, 36 + chord.root + (rng.chance(0.5) ? 7 : 0), 85);
            } else if (role == TrackRole::Drums) {
                for (int q = 0; q < 4; ++q) add(s0 + q * 480, 120, q % 2 ? 38 : 36, 100);
            }
        }
        t.sortEvents();
        c.tracks.push_back(t);
    }
    return c;
}

using R = TrackRole;
Composition parentA() { return makeParent(1, 0, "major", {{"verse", 4}, {"chorus", 4}}, {R::Lead, R::Piano, R::Bass, R::Drums}); }
Composition parentB1() { return makeParent(2, 0, "major", {{"verse", 4}, {"chorus", 4}}, {R::Lead, R::Piano, R::Bass, R::Drums}); }
Composition parentB2() { return makeParent(3, 7, "major", {{"intro", 2}, {"chorus", 4}, {"verse", 2}}, {R::Lead, R::Piano, R::Bass, R::Drums}); }
Composition parentB3() { return makeParent(4, 2, "minor", {{"verse", 6}, {"chorus", 4}}, {R::Bass, R::Drums, R::Pad, R::Lead}); }

std::string js(const Composition& c) { return toJson(c).dump(); }

struct Pair { std::string name; Composition a, b; int transpose; };
std::vector<Pair> pairs() {
    return {{"same-form", parentA(), parentB1(), 0},
            {"form-and-key", parentA(), parentB2(), 5},
            {"track-order", parentA(), parentB3(), -2},
            {"swapped", parentB2(), parentA(), -5}};
}

const Note* findNote(const Composition& c, StableId id) {
    for (auto& t : c.tracks) for (auto& n : t.notes) if (n.id == id) return &n;
    return nullptr;
}
bool lockedSec(const Composition& c, Tick t) {
    for (auto& s : c.sections) if (s.locked && t >= c.timeMap.barToTick(s.startBar) && t < c.timeMap.barToTick(s.startBar + s.bars)) return true;
    return false;
}

// Independent checks of a child against its parents (FR-003, FR-006, SC-001, SC-002).
void checkChild(const Composition& a, const Composition& b, const CrossoverChild& x, const std::string& tag) {
    const Composition& c = x.child;
    auto diags = validateComposition(c);
    QVERIFY2(!hasErrors(diags), (tag + " " + formatDiagnostics(diags)).c_str());
    // A's frame is kept
    Composition fa = a, fc = c;
    for (auto& t : fa.tracks) t.notes.clear();
    for (auto& t : fc.tracks) t.notes.clear();
    fa.chords.clear(); fc.chords.clear(); fa.metadata.clear(); fc.metadata.clear(); fa.nextId = fc.nextId = 0;
    QVERIFY2(js(fa) == js(fc), tag.c_str());
    QVERIFY2(c.metadata.count("lineage") && c.metadata.at("lineage").rfind("crossover." + crossoverKindName(x.kind) + "(", 0) == 0, tag.c_str());
    // one origin per note
    std::set<StableId> ids, originIds;
    for (auto& t : c.tracks) for (auto& n : t.notes) ids.insert(n.id);
    for (auto& o : x.noteOrigins) QVERIFY2(originIds.insert(o.childNoteId).second, tag.c_str());
    QVERIFY2(ids == originIds, tag.c_str());
    for (auto& o : x.noteOrigins) {
        const Note* n = findNote(c, o.childNoteId);
        QVERIFY(n);
        if (o.parent == 'A') {
            QCOMPARE(o.sourceNoteId, o.childNoteId);
            const Note* s = findNote(a, o.sourceNoteId);
            QVERIFY2(s, tag.c_str());
            if (!o.repaired) QVERIFY2(*s == *n, tag.c_str());
            else { Note t = *n; t.pitch = s->pitch; QVERIFY2(t == *s, tag.c_str()); }
        } else {
            QCOMPARE(o.parent, 'B');
            QVERIFY(o.childNoteId >= a.nextId);   // fresh identity
            const Note* s = findNote(b, o.sourceNoteId);
            QVERIFY2(s, tag.c_str());
            QCOMPARE(n->start, s->start + o.shift);
            if (o.pitchSourceId) {
                const Note* ps = findNote(a, o.pitchSourceId);
                QVERIFY2(ps, tag.c_str());
                if (!o.repaired) { QCOMPARE(n->pitch, ps->pitch); QCOMPARE(n->duration, s->duration); QCOMPARE(n->velocity, s->velocity); }
            } else if (!o.repaired) {
                QCOMPARE(n->pitch, s->pitch + o.transpose);
                QCOMPARE(n->duration, s->duration);
                QCOMPARE(n->velocity, s->velocity);
            } else {
                QVERIFY(n->duration <= s->duration);
            }
        }
    }
    // one origin per chord
    QCOMPARE(x.chordOrigins.size(), c.chords.size());
    for (std::size_t i = 0; i < x.chordOrigins.size(); ++i) {
        const auto& o = x.chordOrigins[i];
        QCOMPARE(o.childChordIndex, i);
        const auto& ch = c.chords[i];
        if (o.parent == 'A') { QVERIFY(o.sourceChordIndex < a.chords.size()); QVERIFY2(a.chords[o.sourceChordIndex] == ch, tag.c_str()); }
        else {
            QVERIFY(o.sourceChordIndex < b.chords.size());
            const auto& s = b.chords[o.sourceChordIndex];
            QCOMPARE(ch.root, ((s.root + o.transpose) % 12 + 12) % 12);
            std::set<int> want; for (int p : s.pitchClasses) want.insert(((p + o.transpose) % 12 + 12) % 12);
            QVERIFY(std::set<int>(ch.pitchClasses.begin(), ch.pitchClasses.end()) == want);
            QVERIFY(ch.duration <= s.duration);
        }
    }
    for (std::size_t i = 1; i < c.chords.size(); ++i) QVERIFY(c.chords[i - 1].start <= c.chords[i].start);
    QVERIFY(!x.spans.empty());
}
}  // namespace

class TestCrossoverCatalog : public QObject {
    Q_OBJECT
private slots:
    void kindNames() {
        QCOMPARE(crossoverKinds().size(), std::size_t(5));
        for (auto k : crossoverKinds()) { auto r = crossoverKindFromName(crossoverKindName(k)); QVERIFY(r.ok()); QVERIFY(r.value() == k); }
        QCOMPARE(crossoverKindName(CrossoverKind::Harmonic), std::string("harmonic"));
        auto bad = crossoverKindFromName("zip");
        QVERIFY(!bad.ok()); QCOMPARE(bad.error().code, std::string("crossover.unknown_kind"));
    }

    void fixturesValid() { for (auto& p : pairs()) { QVERIFY(!hasErrors(validateComposition(p.a))); QVERIFY(!hasErrors(validateComposition(p.b))); } }

    void propertyAllKindsValid() {
        int children = 0, repaired = 0, exactB = 0;
        for (auto& p : pairs()) {
            for (auto kind : crossoverKinds()) {
                for (std::uint64_t seed = 1; seed <= 25; ++seed) {
                    RandomStream r1(seed), r2(seed);
                    auto x = crossoverWithProvenance(p.a, "pa", p.b, "pb", kind, r1);
                    std::string tag = p.name + "/" + crossoverKindName(kind) + "/" + std::to_string(seed);
                    QVERIFY2(x.ok(), (tag + " " + (x.ok() ? "" : x.error().code + " " + x.error().message)).c_str());
                    auto y = crossoverWithProvenance(p.a, "pa", p.b, "pb", kind, r2);
                    QVERIFY(y.ok());
                    QCOMPARE(js(x.value().child), js(y.value().child));
                    QCOMPARE(x.value().noteOrigins.size(), y.value().noteOrigins.size());
                    QCOMPARE(x.value().transpose, p.transpose);
                    QVERIFY(x.value().kind == kind);
                    checkChild(p.a, p.b, x.value(), tag);
                    if (QTest::currentTestFailed()) return;
                    for (auto& o : x.value().noteOrigins) { repaired += o.repaired; exactB += (o.parent == 'B' && !o.repaired); }
                    ++children;
                }
            }
        }
        QVERIFY(children >= 500);
        QVERIFY(repaired > 0);   // repair paths are exercised
        QVERIFY(exactB > 0);     // and unrepaired B origins are checked by the exact formula
    }

    void kindSemantics() {
        Composition a = parentA(), b = parentB1();
        for (std::uint64_t seed = 1; seed <= 15; ++seed) {
            {   // section: at least one section from B, at least one kept from A
                RandomStream rng(seed);
                auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Section, rng).value();
                std::set<std::string> fromB;
                for (auto& s : x.spans) { QCOMPARE(s.parent, 'B'); QVERIFY(s.unit.rfind("section ", 0) == 0); fromB.insert(s.unit); }
                QVERIFY(!fromB.empty());
                QVERIFY(fromB.size() < a.sections.size());
            }
            {   // phrase: one phrase span on one track
                RandomStream rng(seed);
                auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Phrase, rng).value();
                QVERIFY(!x.spans.empty());
                for (auto& s : x.spans) { QVERIFY(s.unit.rfind("phrase ", 0) == 0); QVERIFY(s.track >= 0); }
            }
            {   // rhythm: inserted notes take their pitch from A, in A's onset order, cyclically
                RandomStream rng(seed);
                CrossoverOptions opt; opt.track = 0;  // Lead
                auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Rhythm, rng, opt).value();
                std::vector<std::pair<Tick, StableId>> ins;
                for (auto& o : x.noteOrigins) if (o.parent == 'B') { QVERIFY(o.pitchSourceId != 0); ins.push_back({findNote(x.child, o.childNoteId)->start, o.pitchSourceId}); }
                QVERIFY(!ins.empty());
                std::sort(ins.begin(), ins.end());
                std::vector<StableId> distinct;
                for (auto& [s, id] : ins) if (std::find(distinct.begin(), distinct.end(), id) == distinct.end()) distinct.push_back(id);
                for (std::size_t i = 0; i < ins.size(); ++i) QCOMPARE(ins[i].second, distinct[i % distinct.size()]);
                for (std::size_t i = 1; i < distinct.size(); ++i) QVERIFY(findNote(a, distinct[i - 1])->start < findNote(a, distinct[i])->start);
            }
            {   // harmonic: some chords from B, all chords of one section
                RandomStream rng(seed);
                auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Harmonic, rng).value();
                int fromB = 0; for (auto& o : x.chordOrigins) fromB += o.parent == 'B';
                QVERIFY(fromB >= 1);
                QCOMPARE(x.spans.size(), std::size_t(1));
                QVERIFY(x.spans[0].unit.rfind("section ", 0) == 0);
            }
            {   // motif: one bar; its first inserted note has A's first pitch of that bar
                RandomStream rng(seed);
                CrossoverOptions opt; opt.track = 0;
                auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Motif, rng, opt).value();
                QCOMPARE(x.spans.size(), std::size_t(1));
                QVERIFY(x.spans[0].unit.rfind("bar ", 0) == 0);
                int bar = x.spans[0].startBar;
                Tick s0 = bar * kBar, s1 = s0 + kBar;
                const Note* firstA = nullptr;
                for (auto& n : a.tracks[0].notes) if (n.start >= s0 && n.start < s1 && (!firstA || n.start < firstA->start || (n.start == firstA->start && n.pitch < firstA->pitch))) firstA = &n;
                QVERIFY(firstA);
                const Note* firstC = nullptr;
                for (auto& n : x.child.tracks[0].notes) if (n.start >= s0 && n.start < s1 && (!firstC || n.start < firstC->start || (n.start == firstC->start && n.pitch < firstC->pitch))) firstC = &n;
                QVERIFY(firstC);
                QCOMPARE(firstC->pitch, theory::snapToScale(firstA->pitch, a.key.tonic, theory::findScale(a.key.scale).value()));
            }
        }
    }

    void tilingWhenBSectionShorter() {
        // A verse (4 bars) <- B2 verse (2 bars): the B bars repeat
        Composition a = parentA(), b = parentB2();
        bool sawTiling = false;
        for (std::uint64_t seed = 1; seed <= 20 && !sawTiling; ++seed) {
            RandomStream rng(seed);
            auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Section, rng).value();
            for (auto& s : x.spans) if (s.unit == "section verse") {
                std::map<StableId, int> uses;
                for (auto& o : x.noteOrigins) if (o.parent == 'B') ++uses[o.sourceNoteId];
                for (auto& [id, n] : uses) if (n >= 2) sawTiling = true;
            }
        }
        QVERIFY(sawTiling);
    }

    void locksPreserved() {
        Composition a = parentA();
        a.tracks[0].locked = true;                                    // Lead locked
        for (std::size_t i = 0; i < a.tracks[1].notes.size(); i += 2) a.tracks[1].notes[i].locked = true;
        a.chords[1].locked = true;
        a.sections[1].locked = true;                                  // chorus locked
        Composition b = parentB1();
        int ok = 0;
        for (auto kind : crossoverKinds())
            for (std::uint64_t seed = 1; seed <= 10; ++seed) {
                RandomStream rng(seed);
                auto x = crossoverWithProvenance(a, "a", b, "b", kind, rng);
                if (!x.ok()) { QVERIFY2(x.error().code == "crossover.locked" || x.error().code == "crossover.no_material", x.error().code.c_str()); continue; }
                ++ok;
                const Composition& c = x.value().child;
                checkChild(a, b, x.value(), "locks/" + crossoverKindName(kind));
                if (QTest::currentTestFailed()) return;
                QVERIFY(c.tracks[0].notes == a.tracks[0].notes);
                for (std::size_t i = 0; i < a.tracks[1].notes.size(); i += 2) { const Note* n = findNote(c, a.tracks[1].notes[i].id); QVERIFY(n && *n == a.tracks[1].notes[i]); }
                QVERIFY(c.chords.size() >= 2);
                bool chordKept = false; for (auto& ch : c.chords) if (ch == a.chords[1]) chordKept = true;
                QVERIFY(chordKept);
                // locked section: exactly A's material
                for (std::size_t ti = 0; ti < a.tracks.size(); ++ti) {
                    std::vector<Note> wa, wc;
                    for (auto& n : a.tracks[ti].notes) if (lockedSec(a, n.start)) wa.push_back(n);
                    for (auto& n : c.tracks[ti].notes) if (lockedSec(a, n.start)) wc.push_back(n);
                    QVERIFY2(wa == wc, crossoverKindName(kind).c_str());
                }
                std::vector<ChordEvent> ca, cc;
                for (auto& e : a.chords) if (lockedSec(a, e.start)) ca.push_back(e);
                for (auto& e : c.chords) if (lockedSec(a, e.start)) cc.push_back(e);
                QVERIFY(ca == cc);
            }
        QVERIFY(ok >= 20);
    }

    void typedErrors() {
        Composition a = parentA(), b = parentB1();
        auto expect = [&](const Composition& pa, const Composition& pb, CrossoverKind k, CrossoverOptions opt, const std::string& code) {
            RandomStream rng(5);
            auto x = crossoverWithProvenance(pa, "a", pb, "b", k, rng, opt);
            QVERIFY2(!x.ok(), code.c_str());
            QVERIFY2(x.error().code == code, (x.error().code + " expected " + code).c_str());
            QVERIFY(!x.error().message.empty());
        };
        { Composition bb = b; bb.timeMap = TimeMap(960); expect(a, bb, CrossoverKind::Section, {}, "crossover.incompatible"); }
        { Composition bb = b; bb.timeMap.setMeter(0, 3, 4); expect(a, bb, CrossoverKind::Phrase, {}, "crossover.incompatible"); }
        { Composition bb = b; bb.tracks = {bb.tracks[3]}; expect(a, bb, CrossoverKind::Motif, {}, "crossover.no_material"); }   // drums only: no pitched partner
        { Composition bb = b; for (auto& t : bb.tracks) t.notes.clear(); expect(a, bb, CrossoverKind::Phrase, {}, "crossover.no_material"); }
        { Composition bb = b; bb.chords.clear(); expect(a, bb, CrossoverKind::Harmonic, {}, "crossover.no_material"); }
        { Composition aa = a; for (auto& t : aa.tracks) t.locked = true; for (auto& c : aa.chords) c.locked = true; expect(aa, b, CrossoverKind::Section, {}, "crossover.locked"); }
        { Composition aa = a; aa.tracks[0].locked = true; CrossoverOptions o; o.track = 0; expect(aa, b, CrossoverKind::Rhythm, o, "crossover.locked"); }
        { CrossoverOptions o; o.track = 9; expect(a, b, CrossoverKind::Phrase, o, "crossover.bad_options"); }
        { Composition bb = b; bb.tracks.erase(bb.tracks.begin()); CrossoverOptions o; o.track = 0; expect(a, bb, CrossoverKind::Motif, o, "crossover.bad_options"); }  // Lead without partner
    }

    void sizeLimitRefused() {
        Composition a = parentA(), b = parentB1();
        Track pad; pad.id = a.allocateId(); pad.name = "Pad"; pad.role = TrackRole::Pad; pad.channel = 5;   // unpaired in B
        for (int i = 0; i < 200001; ++i) { Note n; n.id = a.allocateId(); n.start = i * 10; n.duration = 10; n.pitch = 60; pad.notes.push_back(n); }
        a.tracks.push_back(pad);
        RandomStream rng(1);
        CrossoverOptions o; o.track = 0;
        auto x = crossoverWithProvenance(a, "a", b, "b", CrossoverKind::Phrase, rng, o);
        QVERIFY(!x.ok());
        QCOMPARE(x.error().code, std::string("crossover.size_limit"));
    }

    void round1CrossoverUnchanged() {
        // the MG-090 operator still refuses differing forms, as before
        RandomStream rng(1);
        QVERIFY(!crossover(parentA(), parentB2(), rng).ok());
        RandomStream rng2(1);
        QVERIFY(crossover(parentA(), parentB1(), rng2).ok());
    }
};

MG_QTEST_GUILESS_MAIN(test_crossover_catalog, TestCrossoverCatalog)
#include "test_crossover_catalog.moc"
