// MG-3828 core.harmony.harmonize_key_change: a melody whose key changes is harmonized in the key that holds in each bar.
// The chords of a key are read here from its own scale (every chord tone of the pop grammar is a scale note), not from the
// code under test.
//   1. C major, Eb major from bar 5: each chord fits the key at its start, none crosses the change, at least 80% of the
//      strong-beat notes are chord tones on each side, the counts cover both sides;
//      planted: the first key for the whole song is seen by the same checks;
//   2. no change, a change to the key that holds, a change after the last melody bar: exactly the one-key chords and notes;
//   3. a change before the melody, several changes, two at one bar, major to minor, a first key that is not declared;
//   4. an unknown later scale is refused and the song stays as it was.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/harmonize.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
constexpr Tick kBar = 1920;

std::vector<int> scaleOf(const KeySignature& k) {
    std::vector<int> v = k.scale == "minor" ? std::vector<int>{0, 2, 3, 5, 7, 8, 10} : std::vector<int>{0, 2, 4, 5, 7, 9, 11};
    for (int& p : v) p = (p + k.tonic) % 12;
    if (k.scale == "minor") v.push_back((k.tonic + 11) % 12);  // the raised seventh of the V chord
    return v;
}
bool inKey(const std::vector<int>& pcs, const KeySignature& k) {
    const auto scale = scaleOf(k);
    return !pcs.empty() && std::all_of(pcs.begin(), pcs.end(), [&](int p) { return std::count(scale.begin(), scale.end(), p) > 0; });
}

// Quarter notes from `firstBar`: one tonic triad, then other chords of the key, in major degrees above `tonic`.
std::vector<Note> phrase(int tonic, int firstBar) {
    const int bars[4][4] = {{12, 16, 19, 16}, {9, 12, 16, 12}, {5, 9, 12, 9}, {7, 11, 14, 11}};
    std::vector<Note> v;
    for (int b = 0; b < 4; ++b)
        for (int q = 0; q < 4; ++q) v.push_back(Note{0, (firstBar + b) * kBar + q * 480, 440, 60 + tonic + bars[b][q], 90});
    return v;
}
Composition songOf(std::vector<Note> notes, KeySignature key, std::vector<KeyChange> changes) {
    Composition c;
    c.key = key;
    c.keyChanges = std::move(changes);
    Track t;
    t.id = c.allocateId();
    t.name = "MEL";
    t.role = TrackRole::Lead;
    t.notes = std::move(notes);
    for (auto& n : t.notes) n.id = c.allocateId();
    c.tracks.push_back(std::move(t));
    return c;
}
std::vector<Note> twoPhrases(int second) {
    auto v = phrase(0, 0);
    const auto w = phrase(second, 4);
    v.insert(v.end(), w.begin(), w.end());
    return v;
}
// Every chord fits the key at its start and ends no later than the next change.
bool followsKeys(const Composition& c, const std::vector<std::pair<int, KeySignature>>& keys) {
    for (const auto& ch : c.chords) {
        std::size_t k = 0;
        while (k + 1 < keys.size() && keys[k + 1].first * kBar <= ch.start) ++k;
        if (!inKey(ch.pitchClasses, keys[k].second)) return false;
        if (k + 1 < keys.size() && ch.start + ch.duration > keys[k + 1].first * kBar) return false;
    }
    return !c.chords.empty();
}
// Share of the notes on beats 1 and 3 in [a, b) bars that the new track plays at that moment.
double share(const Composition& c, int a, int b) {
    int strong = 0, held = 0;
    for (const auto& m : c.tracks.front().notes) {
        if (m.start % 960 != 0 || m.start < a * kBar || m.start >= b * kBar) continue;
        ++strong;
        const auto& h = c.tracks.back().notes;
        held += std::any_of(h.begin(), h.end(), [&](const Note& n) { return n.start <= m.start && m.start < n.end() && n.pitch % 12 == m.pitch % 12; }) ? 1 : 0;
    }
    return strong ? static_cast<double>(held) / strong : 0.0;
}
}  // namespace

MG_TEST_MAIN(harmonize_key_change_check) {
    const KeySignature c{0, "major"}, eb{3, "major"}, g{7, "major"}, cMinor{0, "minor"};

    // 1.
    const Composition start = songOf(twoPhrases(3), c, {{4, eb}});
    Composition song = start;
    HarmonizeSongReport rep;
    CHECK(harmonizeSong(song, 0, {}, &rep).ok());
    CHECK(followsKeys(song, {{0, c}, {4, eb}}));
    CHECK(share(song, 0, 4) >= 0.8 && share(song, 4, 8) >= 0.8);
    CHECK(rep.keysDiffer && rep.keys == (std::vector<KeyStretch>{{0, 3, c}, {4, 7, eb}}));
    CHECK(keyStretchText(rep.keys) == "C major from bar 1, Eb major from bar 5");
    CHECK(rep.chords.strongNotes == 16 && static_cast<int>(rep.chords.romans.size()) == rep.chords.spans);
    std::vector<std::string> symbols;
    for (const auto& ch : song.chords) symbols.push_back(ch.symbol);
    std::sort(symbols.begin(), symbols.end());
    CHECK(rep.chords.distinctChords == std::unique(symbols.begin(), symbols.end()) - symbols.begin());
    // Planted: the first key is used for the whole song.
    Composition planted = songOf(twoPhrases(3), c, {});
    CHECK(harmonizeSong(planted, 0).ok());
    std::printf("share after the change %.2f, with the first key for the whole song %.2f\n", share(song, 4, 8), share(planted, 4, 8));
    CHECK(!followsKeys(planted, {{0, c}, {4, eb}}));
    CHECK(share(planted, 4, 8) < 0.8);

    // 2. one key: the result of the one-key harmonizer
    HarmonizeSongReport one;
    CHECK(!([&] { Composition x = songOf(twoPhrases(3), c, {}); return harmonizeSong(x, 0, {}, &one).ok() && one.keysDiffer; }()));
    HarmonizeOptions o;
    o.strongTolerance = 60;
    HarmonizeReport oneKey;
    const auto old = harmonizeMelody(start.tracks[0].notes, start.timeMap, c, 0, 8, o, &oneKey);
    CHECK(old.ok() && planted.chords == old.value());
    CHECK(one.chords.romans == oneKey.romans && one.chords.distinctChords == oneKey.distinctChords && one.chords.strongShare == oneKey.strongShare);
    for (const auto& changes : std::vector<std::vector<KeyChange>>{{{4, c}}, {{8, eb}}, {{4, eb}, {4, c}}}) {
        Composition same = songOf(twoPhrases(3), c, changes);
        HarmonizeSongReport r;
        CHECK(harmonizeSong(same, 0, {}, &r).ok());
        CHECK(!r.keysDiffer && same.chords == planted.chords && same.tracks.back().notes == planted.tracks.back().notes);
    }

    // 3. a change before the melody enters
    Composition late = songOf(phrase(3, 4), c, {{2, eb}});
    CHECK(harmonizeSong(late, 0, {}, &rep).ok());
    CHECK(followsKeys(late, {{0, eb}}) && rep.keysDiffer && keyStretchText(rep.keys) == "Eb major from bar 5");
    // several changes, two at one bar (the last one listed holds), listed out of order
    auto three = twoPhrases(3);
    const auto third = phrase(7, 8);
    three.insert(three.end(), third.begin(), third.end());
    Composition many = songOf(three, c, {{8, cMinor}, {8, g}, {4, eb}});
    CHECK(harmonizeSong(many, 0, {}, &rep).ok());
    CHECK(followsKeys(many, {{0, c}, {4, eb}, {8, g}}) && rep.keys.size() == 3);
    // major to minor, the first key not declared
    auto minorEnd = phrase(0, 0);
    for (int b = 4; b < 8; ++b)
        for (int q = 0; q < 4; ++q) minorEnd.push_back(Note{0, b * kBar + q * 480, 440, 72 + (q % 2 ? 7 : 3), 90});
    Composition mode = songOf(minorEnd, c, {{4, cMinor}});
    mode.keyDeclared = false;
    CHECK(harmonizeSong(mode, 0, {}, &rep).ok());
    CHECK(rep.keyAssumed && followsKeys(mode, {{0, c}, {4, cMinor}}) && share(mode, 4, 8) >= 0.8);

    // 4. an unknown later scale
    Composition bad = songOf(twoPhrases(3), c, {{4, KeySignature{3, "no-such-scale"}}});
    const Composition before = bad;
    const auto refused = harmonizeSong(bad, 0);
    CHECK(!refused.ok() && refused.error().code == "harmonize.bad_key");
    CHECK(toJson(bad) == toJson(before));
    std::printf("harmonize_key_change_check: OK\n");
    return 0;
}
