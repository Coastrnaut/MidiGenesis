// MG-1626 backlog.cap_0227.ac01_partial_overlap_detected: a region merge names what only partly overlaps the region. A base
// song of 12 bars and an alternative that changes: note A (starts bar 4, lasts 2 bars), the chord at bar 4 (lasts 2 bars),
// the section that starts at bar 3 (4 bars), note B (starts bar 7, lasts 4 bars) and note E (starts bar 4, sounds into bar
// 5, locked); note C (starts bar 4, sounds into bar 5) is unchanged and note D (starts bar 4, ends exactly at the region
// start) is changed. Staged over bars 5-8 with chords and sections: left_out names note:A, note:E once, the chord and the
// section, all partial_overlap, and neither C nor D; note A is not taken; note B is taken whole (its 4-bar length kept).
// The same merge over bars 1-12 names no partial_overlap. Qt-free, pure (mergeEnvelopes); nothing is stored.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::printf("partial_overlap_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;

constexpr Tick kBar = 1920;  // 4/4 at 480 per quarter

struct Ids {
    StableId track = 0, a = 0, b = 0, c = 0, d = 0, e = 0;
};

Composition baseSong(Ids& ids) {
    Composition s;
    s.title = "Overlap";
    Track t;
    t.id = s.allocateId();
    t.name = "Lead";
    ids.track = t.id;
    const auto add = [&](StableId& id, int bar1, Tick length, int pitch, bool locked = false) {
        Note n;
        n.id = s.allocateId();
        n.start = (bar1 - 1) * kBar;
        n.duration = length;
        n.pitch = pitch;
        n.velocity = 90;
        n.locked = locked;
        id = n.id;
        t.notes.push_back(n);
    };
    add(ids.a, 4, 2 * kBar, 60);
    add(ids.b, 7, 4 * kBar, 62);
    add(ids.c, 4, kBar + 480, 64);
    add(ids.d, 4, kBar, 65);
    add(ids.e, 4, kBar + 960, 67, true);
    s.tracks.push_back(t);
    ChordEvent ch;
    ch.start = 3 * kBar;
    ch.duration = 2 * kBar;
    ch.symbol = "C";
    s.chords.push_back(ch);
    Section sec;
    sec.label = "verse";
    sec.type = "verse";
    sec.startBar = 2;  // bar 3
    sec.bars = 4;
    s.sections.push_back(sec);
    Section tail;
    tail.label = "outro";
    tail.type = "outro";
    tail.startBar = 6;
    tail.bars = 6;
    s.sections.push_back(tail);
    return s;
}

Note* noteOf(Composition& s, StableId id) {
    for (auto& t : s.tracks)
        for (auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

bool named(const StagedMerge& m, const std::string& part, const std::string& reason, int times = 1) {
    int n = 0;
    for (const auto& l : m.leftOut)
        if (l.part == part && l.reason == reason) ++n;
    return n == times;
}
bool mentions(const StagedMerge& m, const std::string& part) {
    for (const auto& l : m.leftOut)
        if (l.part == part) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(partial_overlap_check) {
    Ids ids;
    const Composition base = baseSong(ids);
    Composition other = base;
    noteOf(other, ids.a)->pitch += 2;
    noteOf(other, ids.b)->pitch += 2;
    noteOf(other, ids.d)->pitch += 2;
    noteOf(other, ids.e)->pitch += 2;
    other.chords[0].symbol = "Am";
    other.sections[0].energy = 0.9;
    const RevisionEnvelope b = envelopeFromScore(base).take(), c = b, i = envelopeFromScore(other).take();

    MergeScope scope;
    scope.begin = 4 * kBar;  // bars 5-8
    scope.end = 8 * kBar;
    scope.chords = true;
    scope.sections = true;
    auto staged = mergeEnvelopes(&b, c, i, scope);
    CHECK(staged.ok());
    const StagedMerge& m = staged.value();
    for (const auto& l : m.leftOut) std::printf("left_out %s %s\n", l.part.c_str(), l.reason.c_str());
    const std::string A = "note:" + std::to_string(ids.a), E = "note:" + std::to_string(ids.e);
    CHECK(named(m, A, "partial_overlap"));
    CHECK(named(m, E, "partial_overlap"));  // once
    CHECK(named(m, "chord:" + std::to_string(3 * kBar), "partial_overlap"));
    CHECK(named(m, "section:2", "partial_overlap"));
    CHECK(!mentions(m, "note:" + std::to_string(ids.c)));  // unchanged
    CHECK(!mentions(m, "note:" + std::to_string(ids.d)));  // ends at the region start
    // A is not taken; B is taken whole.
    Composition proposed = m.proposed.score;
    CHECK(noteOf(proposed, ids.a) && noteOf(proposed, ids.a)->pitch == 60);
    CHECK(noteOf(proposed, ids.b) && noteOf(proposed, ids.b)->pitch == 64 && noteOf(proposed, ids.b)->duration == 4 * kBar);
    CHECK(proposed.chords.size() == 1 && proposed.chords[0].symbol == "C");
    // The whole song as the region: nothing only partly overlaps.
    MergeScope all = scope;
    all.begin = 0;
    all.end = 12 * kBar;
    auto whole = mergeEnvelopes(&b, c, i, all);
    CHECK(whole.ok());
    for (const auto& l : whole.value().leftOut) CHECK(l.reason != "partial_overlap");
    // Without chords and sections in scope, the chord and the section are not named as partial (outside the scope).
    MergeScope notesOnly = scope;
    notesOnly.chords = false;
    notesOnly.sections = false;
    auto onlyNotes = mergeEnvelopes(&b, c, i, notesOnly);
    CHECK(onlyNotes.ok());
    CHECK(!named(onlyNotes.value(), "chord:" + std::to_string(3 * kBar), "partial_overlap") && named(onlyNotes.value(), A, "partial_overlap"));
    std::printf("partial_overlap_check: OK (note A, note E, the chord and the section named partial_overlap; C, D not named; B taken whole)\n");
    return 0;
}
