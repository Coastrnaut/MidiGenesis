// MG-3027: melody phrases as the phrase-length metric splits them, and cadences that close a phrase without a rest.
// One case for each CTest entry; the melodies are made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/phrase_boundaries.h"

using namespace mg;

#define PB_CHECK(x) do { if (!(x)) { std::printf("phrase_boundaries_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

Note noteAt(Tick start, Tick length, int pitch) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    return n;
}

// Quarter notes from `from` (in beats) for `count` beats.
void quarters(Track& t, int from, int count) {
    for (int i = 0; i < count; ++i) t.notes.push_back(noteAt((from + i) * kBeat, kBeat, 72 + (i % 5)));
}

// 1:1 to 3:1 (8 quarters), a 1-beat rest, 3:2 to 5:1 (7), a 2-beat rest, 5:3 to 9:1 (14).
Composition threePhrases(Tick shortGap = 0) {
    Composition c;
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    quarters(lead, 0, 8);
    quarters(lead, 9, 7);
    quarters(lead, 18, 14);
    if (shortGap > 0) {  // a gap of half a beat inside the first phrase
        lead.notes[3].duration -= shortGap;
    }
    c.tracks = {lead};
    return c;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int rests() {
    const auto c = threePhrases();
    const auto r = analysis::phraseBoundaryReport(c);
    PB_CHECK(r.source == "lead" && r.phrases.size() == 3);
    PB_CHECK(r.phrases[0].startText == "1:1" && r.phrases[0].endText == "3:1" && near(r.phrases[0].quarters, 8) && !r.phrases[0].restBefore);
    PB_CHECK(r.phrases[1].startText == "3:2" && r.phrases[1].endText == "5:1" && near(r.phrases[1].quarters, 7) && near(*r.phrases[1].restBefore, 1));
    PB_CHECK(r.phrases[2].startText == "5:3" && r.phrases[2].endText == "9:1" && near(r.phrases[2].quarters, 14) && near(*r.phrases[2].restBefore, 2));
    // FR-003: the durations equal the metric's phrase lengths.
    const auto lengths = analysis::phraseLengths(c);
    PB_CHECK(lengths.size() == r.phrases.size());
    for (std::size_t i = 0; i < lengths.size(); ++i) PB_CHECK(near(lengths[i], r.phrases[i].quarters));
    // A half-beat gap is no break.
    const auto half = analysis::phraseBoundaryReport(threePhrases(kBeat / 2));
    PB_CHECK(half.phrases.size() == 3 && near(half.phrases[0].quarters, 8));
    // No melody: source none, the note, no phrases.
    const auto none = analysis::phraseBoundaryReport(Composition{});
    PB_CHECK(none.source == "none" && none.note == "no melody" && none.phrases.empty());
    return 0;
}

// A 2-section song in C major: A (bars 1-4) ends G7 -> C, B (bars 5-8). The lead runs through bar 5 with no rest, or
// with a one-beat rest before it.
Composition cadenceSong(bool restBefore) {
    Composition c;
    c.keyDeclared = true;
    c.key = KeySignature{0, "major"};
    c.sections.push_back({"A", "verse", 0, 4});
    c.sections.push_back({"B", "verse", 4, 4});
    Track keys;
    keys.name = "KEYS";
    keys.role = TrackRole::Piano;
    for (int b = 0; b < 8; ++b) {
        if (b == 3) {
            for (int p : {43, 59, 62, 65}) keys.notes.push_back(noteAt(3 * kBar, 2 * kBeat, p));          // G7, beats 1-2
            for (int p : {48, 64, 67}) keys.notes.push_back(noteAt(3 * kBar + 2 * kBeat, 2 * kBeat, p));  // C, beats 3-4
        } else {
            for (int p : {48, 64, 67}) keys.notes.push_back(noteAt(b * kBar, kBar, p));
        }
    }
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    for (int beat = 0; beat < 14; ++beat) lead.notes.push_back(noteAt(beat * kBeat, kBeat, 74));
    lead.notes.push_back(noteAt(14 * kBeat, restBefore ? kBeat : 2 * kBeat, 72));  // C5 from bar 4 beat 3
    for (int beat = 16; beat < 32; ++beat) lead.notes.push_back(noteAt(beat * kBeat, kBeat, 76));
    c.tracks = {keys, lead};
    return c;
}

int cadence() {
    const auto r = analysis::phraseBoundaryReport(cadenceSong(false));
    PB_CHECK(r.phrases.size() == 1 && r.boundaries.size() == 2);
    PB_CHECK(r.boundaries[0].bar == 5 && r.boundaries[0].kind == "PAC" && r.boundaries[0].cadence && r.boundaries[0].join == "no_rest" && r.boundaries[0].phrase == 1);
    PB_CHECK(r.boundaries[1].bar == 9 && r.boundaries[1].join == "song_end");
    int noRest = 0;
    for (const auto& b : r.boundaries) noRest += b.cadence && b.join == "no_rest" ? 1 : 0;
    PB_CHECK(noRest == 1);
    // With a one-beat rest before bar 5 it is a rest break, and the cadence is shown on it.
    const auto rest = analysis::phraseBoundaryReport(cadenceSong(true));
    PB_CHECK(rest.phrases.size() == 2 && rest.boundaries[0].join == "rest" && rest.boundaries[0].cadence);
    // No melody: join none, song_end for the last.
    auto keysOnly = cadenceSong(false);
    keysOnly.tracks.pop_back();
    keysOnly.tracks[0].role = TrackRole::Drums;
    const auto none = analysis::phraseBoundaryReport(keysOnly);
    PB_CHECK(none.phrases.empty() && none.boundaries.size() == 2 && none.boundaries[0].join == "none" && none.boundaries[1].join == "song_end");
    PB_CHECK(!none.boundaries[0].cadence);  // unknown or none is no cadence boundary
    return 0;
}

// The report held against the metric and the song (not against the report's own code).
bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const auto lengths = analysis::phraseLengths(c);
    const auto& phrases = j["phrases"].asArray();
    if (phrases.size() != lengths.size()) return false;
    for (std::size_t i = 0; i < lengths.size(); ++i) {
        if (!near(phrases[i]["quarters"].asDouble(-1), lengths[i])) return false;
        if (i > 0 && phrases[i]["rest_before"].asDouble(0) < 1.0) return false;  // a break needs a rest of at least one beat
    }
    // Every section end where the melody runs on through an onset inside a phrase must be named no_rest.
    for (const auto& b : j["boundaries"].asArray()) {
        if (b["join"].asString() == "song_end") continue;
        const Tick at = c.timeMap.barToTick(static_cast<int>(b["bar"].asInt()) - 1);
        bool startsPhrase = false, onsetAfter = false;
        Tick latestEnd = 0, firstAfter = -1;
        for (const auto& t : c.tracks)
            if (t.role == TrackRole::Lead)
                for (const auto& n : t.notes) {
                    if (n.start < at) latestEnd = std::max(latestEnd, n.end());
                    else if (firstAfter < 0 || n.start < firstAfter) firstAfter = n.start;
                }
        onsetAfter = firstAfter >= 0;
        startsPhrase = onsetAfter && firstAfter - latestEnd >= kBeat;
        if (onsetAfter && !startsPhrase && b["join"].asString() != "no_rest") return false;
    }
    return true;
}

int planted() {
    int rejected = 0;
    const auto a = threePhrases();
    const Json real = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(a));
    PB_CHECK(real["schema"].asString() == "mg.phrase_boundaries/1" && reportFollowsTheSong(a, real));
    Json pf1 = real;  // a duration that differs from the metric's length
    pf1["phrases"].mutArray()[1]["quarters"] = Json(8.0);
    rejected += reportFollowsTheSong(a, pf1) ? 0 : 1;
    const auto h = threePhrases(kBeat / 2);
    const Json realHalf = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(h));
    PB_CHECK(reportFollowsTheSong(h, realHalf));
    Json pf2 = realHalf;  // a rest break shown for a gap under one beat
    auto& list = pf2["phrases"].mutArray();
    Json extra = list[0];
    extra["rest_before"] = Json(0.5);
    list.insert(list.begin() + 1, extra);
    rejected += reportFollowsTheSong(h, pf2) ? 0 : 1;
    const auto s = cadenceSong(false);
    const Json realCadence = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(s));
    PB_CHECK(reportFollowsTheSong(s, realCadence));
    Json pf3 = realCadence;  // the no-rest cadence boundary missing
    pf3["boundaries"].mutArray()[0]["join"] = Json("rest");
    rejected += reportFollowsTheSong(s, pf3) ? 0 : 1;
    PB_CHECK(rejected == 3);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(phrase_boundaries_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "rests") failed = rests();
    if (wanted == "cadence") failed = cadence();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("phrase_boundaries_check %s: OK\n", wanted.c_str());
    return failed;
}
