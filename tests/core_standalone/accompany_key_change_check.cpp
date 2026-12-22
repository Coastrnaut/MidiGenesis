// MG-3849 core.harmony.accompany_key_change: the accompaniment of a played part follows the song's key changes.
// Contract: specs/3849-mg-3849-accompany-played-part-key-changes/contracts/accompany-keys.md.
// The keys are read here from each key's own scale (every chord tone of the pop grammar is a scale note), not from the
// code under test.
//   1. C major, Eb major from bar 5: every chord and every CHORDS note fits the key at its start, none crosses the
//      change, a chord starts at bar 5, the bass plays the roots, the report lists both stretches and sums the spans;
//      planted: the old single-key reading (C major for the whole part) is caught by the same check;
//   2. a late part (from bar 3) over the same change: two stretches, bars 3-4 and 5-8; the key map is copied;
//   3. single key, a change at the first played bar, a change after the last played bar: the result is byte-identical
//      to the old single-key path, rebuilt here from harmonizeMelody in the key sounding at the first played bar.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/harmonize.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::gen;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr Tick kBar = 1920;
const KeySignature kC{0, "major"};
const KeySignature kEb{3, "major"};

bool inKey(const std::vector<int>& pcs, const KeySignature& k) {
    std::vector<int> scale{0, 2, 4, 5, 7, 9, 11};
    for (int& p : scale) p = (p + k.tonic) % 12;
    return !pcs.empty() && std::all_of(pcs.begin(), pcs.end(), [&](int p) { return std::count(scale.begin(), scale.end(), theory::pc(p)) > 0; });
}

// Quarter notes over four bars from `firstBar`: I, vi, IV, V of the major key on `tonic`.
void phrase(std::vector<Note>& v, int tonic, int firstBar, int bars = 4) {
    const int arps[4][4] = {{12, 16, 19, 16}, {9, 12, 16, 12}, {5, 9, 12, 9}, {7, 11, 14, 11}};
    for (int b = 0; b < bars; ++b)
        for (int q = 0; q < 4; ++q) v.push_back(Note{0, (firstBar + b) * kBar + q * 480, 440, 60 + tonic + arps[(4 - bars + b) % 4][q], 90});
}

Composition songOf(std::vector<Note> notes, std::vector<KeyChange> changes) {
    Composition c;
    c.title = "Played";
    c.key = kC;
    c.keyChanges = std::move(changes);
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    t.notes = std::move(notes);
    for (auto& n : t.notes) n.id = c.allocateId();
    c.tracks.push_back(std::move(t));
    return c;
}

const Track* named(const Composition& c, const std::string& n) {
    for (const auto& t : c.tracks)
        if (t.name == n) return &t;
    return nullptr;
}

// keys: (first bar, key) in bar order. Every chord and CHORDS note fits the key at its start; no chord crosses a change.
bool followsKeys(const Composition& c, const std::vector<std::pair<int, KeySignature>>& keys) {
    auto keyAt = [&](Tick t) {
        std::size_t k = 0;
        while (k + 1 < keys.size() && keys[k + 1].first * kBar <= t) ++k;
        return k;
    };
    for (const auto& ch : c.chords) {
        const auto k = keyAt(ch.start);
        if (!inKey(ch.pitchClasses, keys[k].second)) return false;
        if (k + 1 < keys.size() && ch.start + ch.duration > keys[k + 1].first * kBar) return false;
    }
    if (const auto* t = named(c, "CHORDS"))
        for (const auto& n : t->notes)
            if (!inKey({n.pitch}, keys[keyAt(n.start)].second)) return false;
    return !c.chords.empty();
}

// The accompaniment as it was before MG-3849: one harmonizeMelody pass in the key sounding at the first played bar.
Composition oldSingleKey(const Composition& played) {
    const AccompanyOptions o;
    const Track& part = played.tracks.front();
    const Tick tol = played.timeMap.ppq() / 8;
    std::vector<Note> notes = part.notes;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    const auto [firstBar, lastBar] = melodyBarRange(notes, played.timeMap, tol);
    KeySignature key = played.key;
    for (const auto& kc : played.keyChanges)
        if (kc.bar <= firstBar) key = kc.key;
    HarmonizeOptions ho;
    ho.grammar = o.grammar;
    ho.splitBars = o.splitBars;
    ho.low = o.chordLow;
    ho.high = o.chordHigh;
    ho.strongTolerance = tol;
    auto chords = harmonizeMelody(notes, played.timeMap, key, firstBar, lastBar - firstBar + 1, ho);
    Composition out;
    if (!chords) return out;
    out.title = played.title + " (accompaniment)";
    out.timeMap = played.timeMap;
    out.key = played.key;
    out.keyChanges = played.keyChanges;
    out.keyDeclared = played.keyDeclared;
    out.tempoDeclared = played.tempoDeclared;
    out.nextId = played.nextId;
    out.tracks.push_back(part);
    out.chords = chords.value();
    Track ct;
    ct.id = out.allocateId();
    ct.name = "CHORDS";
    ct.role = TrackRole::Chords;
    ct.channel = 1;
    ct.engine = "accompany";
    for (auto n : chordTrackNotes(out.chords, o.chordLow, o.chordHigh)) {
        n.id = out.allocateId();
        ct.notes.push_back(n);
    }
    Track bass;
    bass.id = out.allocateId();
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    bass.channel = 2;
    bass.program = 32;
    bass.engine = "accompany";
    for (const auto& c : out.chords) {
        int p = o.bassLow;
        while (p <= o.bassHigh && theory::pc(p) != theory::pc(c.root)) ++p;
        if (p > o.bassHigh) continue;
        bass.notes.push_back(Note{out.allocateId(), c.start, c.duration, p, 80});
    }
    out.tracks.push_back(std::move(ct));
    out.tracks.push_back(std::move(bass));
    return out;
}

void stepTwoKeys() {
    std::vector<Note> notes;
    phrase(notes, 0, 0);
    phrase(notes, 3, 4);
    const auto src = songOf(notes, {KeyChange{4, kEb}});
    AccompanyReport rep;
    auto acc = accompanyPlayedPart(src, src.tracks[0].id, {}, &rep);
    check(acc.ok(), "two-key accompaniment ok");
    if (!acc.ok()) return;
    const auto& a = acc.value();
    check(followsKeys(a, {{0, kC}, {4, kEb}}), "every chord and chord-track note fits the key at its start; none crosses bar 5");
    check(std::any_of(a.chords.begin(), a.chords.end(), [](const ChordEvent& c) { return c.start == 4 * kBar; }), "a chord starts at bar 5");
    const auto* bass = named(a, "BASS");
    bool roots = bass && bass->notes.size() == a.chords.size();
    for (std::size_t i = 0; roots && i < a.chords.size(); ++i)
        roots = bass->notes[i].start == a.chords[i].start && theory::pc(bass->notes[i].pitch) == theory::pc(a.chords[i].root);
    check(roots, "the bass plays each chord's root at its start");
    check(rep.keys.size() == 2 && rep.keys[0] == KeyStretch{0, 3, kC} && rep.keys[1] == KeyStretch{4, 7, kEb},
          "report lists C major bars 1-4 and Eb major bars 5-8");
    HarmonizeReport h1, h2;
    HarmonizeOptions ho;
    ho.strongTolerance = 480 / 8;
    (void)harmonizeMelody(notes, src.timeMap, kC, 0, 4, ho, &h1);
    (void)harmonizeMelody(notes, src.timeMap, kEb, 4, 4, ho, &h2);
    check(rep.spans == h1.spans + h2.spans && rep.strongNotes == h1.strongNotes + h2.strongNotes, "report spans and strong notes are sums over the stretches");
    // planted: the old single-key reading over the same song
    const auto planted = oldSingleKey(src);
    check(!planted.chords.empty() && !followsKeys(planted, {{0, kC}, {4, kEb}}), "planted single-key accompaniment is caught by the key check");
    std::string text;
    for (const auto& c : a.chords) text += c.symbol + " ";
    std::printf("two keys: %zu chords (%s), stretches: %s\n", a.chords.size(), text.c_str(), keyStretchText(rep.keys).c_str());
}

void stepLate() {
    std::vector<Note> notes;
    phrase(notes, 0, 2, 2);
    phrase(notes, 3, 4);
    auto src = songOf(notes, {KeyChange{4, kEb}});
    src.keyDeclared = false;
    AccompanyReport rep;
    auto acc = accompanyPlayedPart(src, src.tracks[0].id, {}, &rep);
    check(acc.ok() && rep.keys.size() == 2 && rep.keys[0] == KeyStretch{2, 3, kC} && rep.keys[1] == KeyStretch{4, 7, kEb},
          "late part: stretches bars 3-4 and 5-8");
    if (!acc.ok()) return;
    check(followsKeys(acc.value(), {{0, kC}, {4, kEb}}), "late part: chords in the key of each stretch");
    check(acc.value().key == src.key && acc.value().keyChanges == src.keyChanges && !acc.value().keyDeclared, "key, key changes and key-declared flag copied");
}

void stepSingleKey() {
    struct Case {
        std::string name;
        std::vector<KeyChange> changes;
        int firstBar;
    };
    for (const Case& c : {Case{"one key", {}, 0}, Case{"change at the first played bar", {KeyChange{2, kEb}}, 2},
                          Case{"change before the first played bar", {KeyChange{1, kEb}}, 2}, Case{"change after the last played bar", {KeyChange{12, kEb}}, 0},
                          Case{"change to the key that holds", {KeyChange{4, kC}}, 0}}) {
        std::vector<Note> notes;
        const int tonic = c.firstBar > 0 && !c.changes.empty() && c.changes[0].bar <= c.firstBar ? 3 : 0;
        phrase(notes, tonic, c.firstBar);
        phrase(notes, tonic, c.firstBar + 4);
        const auto src = songOf(notes, c.changes);
        AccompanyReport rep;
        auto acc = accompanyPlayedPart(src, src.tracks[0].id, {}, &rep);
        const auto old = oldSingleKey(src);
        check(acc.ok() && !old.chords.empty() && toJson(acc.value()).dump() == toJson(old).dump(), "byte-identical to the single-key result: " + c.name);
        check(rep.keys.size() == 1, "one stretch: " + c.name);
    }
}
}  // namespace

MG_TEST_MAIN(accompany_key_change_check) {
    stepTwoKeys();
    stepLate();
    stepSingleKey();
    if (failures) {
        std::printf("accompany_key_change_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("accompany_key_change_check: OK\n");
    return 0;
}
