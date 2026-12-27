// MG-2039: duration-aware chord fit (span reading). Qt-free. Planted: an E held over a bar of C then a bar of F reads
// 0.5 on the span reading where the onset reading says 1.0; a C held over the same reads 1.0; a C held over a bar of C
// and a bar with no chord reads 1.0 with one bar uncovered; a track never under a chord has no share; a track with no
// note crossing a chord change reads span = onset. The adherence instrument shows the span share and uncovered ticks
// beside the unchanged onset fields, with span_pass_line null and the outcome unaffected. Test evaluation.chord_fit_span.
// MG-3375, the parts one by one (spanChordFitSegments): an E held over C then G has two parts, a chord tone of C and none
// of G; time under no chord is a part without a verdict; a chord written again cuts too; a bar of F and eight eighths of
// chord tones over C read 0.5 by time and 8/9 by count; the parts of every song here add up to the totals.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chord_fit_span.h"
#include "midigenesis/analysis/metric_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d) [%s]\n", #x, __FILE__, __LINE__, label); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

constexpr Tick kBar = 1920;  // 480 ppq, 4/4

ChordEvent chord(Tick start, Tick len, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = len;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}

Track track(int id, const char* name, std::vector<std::pair<Tick, Tick>> spans, int pitch) {
    Track t;
    t.id = static_cast<StableId>(id);
    t.name = name;
    t.role = TrackRole::Lead;
    StableId nid = static_cast<StableId>(id * 100);
    for (const auto& [s, d] : spans) {
        Note n;
        n.id = nid++;
        n.start = s;
        n.duration = d;
        n.pitch = pitch;
        t.notes.push_back(n);
    }
    return t;
}

Composition base() {
    Composition c;
    c.title = "span";
    c.key = KeySignature{0, "major"};
    c.chords = {chord(0, kBar, 0, {0, 4, 7}), chord(kBar, kBar, 5, {5, 9, 0})};  // C then F, then no chord
    return c;
}

const SpanChordFit* find(const std::vector<SpanChordFit>& v, const std::string& name) {
    for (const auto& x : v)
        if (x.track == name) return &x;
    return nullptr;
}
const TrackChordFit* findOnset(const std::vector<TrackChordFit>& v, const std::string& name) {
    for (const auto& x : v)
        if (x.track == name) return &x;
    return nullptr;
}

int heldNotes() {
    const char* label = "held notes";
    Composition c = base();
    c.tracks.push_back(track(1, "E", {{0, 2 * kBar}}, 64));
    c.tracks.push_back(track(2, "C", {{0, 2 * kBar}}, 60));
    c.tracks.push_back(track(3, "Gap", {{kBar, 2 * kBar}}, 60));       // bar 2 over F, bar 3 with no chord
    c.tracks.push_back(track(4, "Never", {{3 * kBar, kBar}}, 62));      // only where no chord sounds
    c.tracks.push_back(track(5, "Even", {{0, kBar}, {kBar, kBar / 2}, {kBar + kBar / 2, kBar / 2}}, 60));
    const auto span = spanChordFitByTrack(c, harmonicSettingsFrom(c));
    const auto onset = melodyChordFitByTrack(c, harmonicSettingsFrom(c));
    const auto* e = find(span, "E");
    CHECK(e && e->share && std::fabs(*e->share - 0.5) < 1e-12 && e->uncoveredTicks == 0);
    CHECK(findOnset(onset, "E") && std::fabs(findOnset(onset, "E")->chordToneTime - 1.0) < 1e-12);  // the onset reading
    const auto* cc = find(span, "C");
    CHECK(cc && cc->share && *cc->share == 1.0);
    const auto* g = find(span, "Gap");
    CHECK(g && g->share && *g->share == 1.0 && g->uncoveredTicks == kBar && g->coveredTicks == kBar);
    const auto* nv = find(span, "Never");
    CHECK(nv && !nv->share && nv->uncoveredTicks == kBar && nv->coveredTicks == 0);
    const auto* ev = find(span, "Even");
    CHECK(ev && ev->share && findOnset(onset, "Even") && std::fabs(*ev->share - findOnset(onset, "Even")->chordToneTime) < 1e-12);
    CHECK(span.size() == onset.size());
    return 0;
}

int tensions() {
    const char* label = "planned tensions";
    Composition c = base();
    c.metadata["analysis.tensions"] = "2";  // D over C, G over F count as chord tones
    c.tracks.push_back(track(1, "D", {{0, 2 * kBar}}, 62));
    const auto span = spanChordFitByTrack(c, harmonicSettingsFrom(c));
    const auto* d = find(span, "D");
    CHECK(d && d->share && std::fabs(*d->share - 0.5) < 1e-12);  // D is root+2 of C, not of F (G would be)
    return 0;
}

// The parts add up to the totals of spanChordFitByTrack, track by track.
bool sumsMatch(const Composition& c) {
    const auto totals = spanChordFitByTrack(c, harmonicSettingsFrom(c));
    const auto parts = spanChordFitSegments(c, harmonicSettingsFrom(c));
    if (totals.size() != parts.size()) return false;
    for (std::size_t i = 0; i < totals.size(); ++i) {
        std::int64_t tone = 0, covered = 0, uncovered = 0;
        for (const auto& seg : parts[i].segments) {
            if (seg.end <= seg.start) return false;
            (seg.chord ? covered : uncovered) += seg.end - seg.start;
            if (seg.chordTone) tone += seg.end - seg.start;
        }
        if (parts[i].track != totals[i].track || tone != totals[i].chordToneTicks || covered != totals[i].coveredTicks ||
            uncovered != totals[i].uncoveredTicks)
            return false;
    }
    return true;
}

int segments() {
    const char* label = "segments";
    Composition c = base();
    c.chords = {chord(0, kBar, 0, {0, 4, 7}), chord(kBar, kBar, 7, {7, 11, 2})};  // C, then G
    c.tracks.push_back(track(1, "E", {{0, 2 * kBar}}, 64));
    c.tracks.push_back(track(2, "Late", {{kBar + kBar / 2, kBar}, {0, kBar}}, 67));  // half a bar past the chord map
    const auto s = spanChordFitSegments(c, harmonicSettingsFrom(c));
    CHECK(s.size() == 2 && s[0].track == "E" && s[0].trackIndex == 0 && s[1].trackIndex == 1);
    CHECK(s[0].segments.size() == 2);
    const auto& first = s[0].segments[0];
    const auto& second = s[0].segments[1];
    CHECK(first.note == 0 && first.pitch == 64 && first.start == 0 && first.end == kBar && first.chord && *first.chord == 0 && first.chordTone);
    CHECK(second.start == kBar && second.end == 2 * kBar && second.chord && *second.chord == 1 && !second.chordTone);
    CHECK(s[0].countShare && *s[0].countShare == 0.5);
    // The stored note order holds: note 0 (over G, then under nothing), then note 1.
    CHECK(s[1].segments.size() == 3 && s[1].segments[0].note == 0 && s[1].segments[0].chordTone);
    CHECK(s[1].segments[1].note == 0 && !s[1].segments[1].chord && !s[1].segments[1].chordTone && s[1].segments[1].start == 2 * kBar);
    CHECK(s[1].segments[2].note == 1 && s[1].countShare && *s[1].countShare == 1.0);
    CHECK(sumsMatch(c));

    // The same chord written again is a new event: it cuts, and the note counts twice.
    Composition again = base();
    again.chords = {chord(0, kBar, 0, {0, 4, 7}), chord(kBar, kBar, 0, {0, 4, 7})};
    again.tracks.push_back(track(1, "E", {{0, 2 * kBar}}, 64));
    const auto r = spanChordFitSegments(again, harmonicSettingsFrom(again));
    CHECK(r.size() == 1 && r[0].segments.size() == 2 && r[0].segments[1].chord && *r[0].segments[1].chord == 1 && r[0].segments[1].chordTone);
    CHECK(sumsMatch(again));

    // A note without length has no part; drums have none either.
    Composition odd = base();
    odd.tracks.push_back(track(1, "Zero", {{0, 0}, {0, kBar}}, 60));
    odd.tracks.push_back(track(2, "Kit", {{0, kBar}}, 36));
    odd.tracks.back().role = TrackRole::Drums;
    const auto z = spanChordFitSegments(odd, harmonicSettingsFrom(odd));
    CHECK(z.size() == 1 && z[0].segments.size() == 1 && z[0].segments[0].note == 1);
    CHECK(sumsMatch(odd));
    return 0;
}

int countBesideTime() {
    const char* label = "count beside time";
    Composition c = base();
    c.chords = {chord(0, 2 * kBar, 0, {0, 4, 7})};
    std::vector<std::pair<Tick, Tick>> eighths;
    for (int i = 0; i < 8; ++i) eighths.push_back({kBar + i * (kBar / 8), kBar / 8});
    c.tracks.push_back(track(1, "Lead", eighths, 64));
    Note f;
    f.id = 900;
    f.start = 0;
    f.duration = kBar;
    f.pitch = 65;  // F, not in C major
    c.tracks[0].notes.insert(c.tracks[0].notes.begin(), f);
    const auto s = spanChordFitSegments(c, harmonicSettingsFrom(c));
    const auto t = spanChordFitByTrack(c, harmonicSettingsFrom(c));
    CHECK(s.size() == 1 && s[0].segments.size() == 9);
    CHECK(s[0].countShare && std::fabs(*s[0].countShare - 8.0 / 9.0) < 1e-12);
    CHECK(t[0].share && std::fabs(*t[0].share - 0.5) < 1e-12);
    CHECK(sumsMatch(c));
    return 0;
}

int instrument() {
    const char* label = "instrument";
    const char* plan = "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS { TYPE VERSE; HARMONY h }\nHARMONY h { C | F }\n"
                       "TRACK PAD { ROLE pad; ENGINE pad_voice_led; FOLLOW HARMONY h }\n";
    const auto p = instrumentPlanFromMgl(plan);
    CHECK(p.ok());
    Composition c = base();
    c.tracks.push_back(track(1, "E", {{0, 2 * kBar}}, 64));
    const auto doc = adherenceInstrumentJson(nullptr, p.value(), c);
    CHECK(doc.ok());
    const Json& cf = doc.value()["chord_fit"];
    CHECK(cf["span_pass_line"].isNull() && cf["span_note"].isString());
    CHECK(cf["span_note"].asString().find("no pass line until research calibrates one") != std::string::npos);
    CHECK(cf["in_outcome"].isBool() && !cf["in_outcome"].asBool());
    const Json& t = cf["tracks"].asArray().front();
    CHECK(t["track"].asString() == "E");
    CHECK(std::fabs(t["span_chord_tone_time"].asDouble() - 0.5) < 1e-12 && t["uncovered_ticks"].asInt() == 0);
    CHECK(std::fabs(t["chord_tone_time"].asDouble() - 1.0) < 1e-12 && t["pass"].asBool());  // onset reading unchanged
    // No chord map: both new fields null with the existing reason.
    Composition bare = c;
    bare.chords.clear();
    const auto none = adherenceInstrumentJson(nullptr, p.value(), bare);
    CHECK(none.ok());
    Json listed = none.value();
    addChordFitSegments(listed, bare);
    CHECK(listed["chord_fit"]["segments"].isArray() && listed["chord_fit"]["segments"].asArray().empty());
    CHECK(listed["chord_fit"]["tracks"].asArray().front()["span_chord_tone_count"].isNull());
    CHECK(chordFitSegmentsText(listed).find("\nE: segments 0, not judged (no chord map)\n") != std::string::npos);
    const Json& nt = none.value()["chord_fit"]["tracks"].asArray().front();
    CHECK(nt["span_chord_tone_time"].isNull() && nt["uncovered_ticks"].isNull() && nt["reason"].asString() == "no chord map");
    return 0;
}
}  // namespace

MG_TEST_MAIN(chord_fit_span_check) {
    if (int rc = heldNotes()) return rc;
    if (int rc = tensions()) return rc;
    if (int rc = segments()) return rc;
    if (int rc = countBesideTime()) return rc;
    if (int rc = instrument()) return rc;
    std::printf("chord_fit_span_check: OK\n");
    return 0;
}
