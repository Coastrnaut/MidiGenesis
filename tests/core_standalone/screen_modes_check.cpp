// Screen modes check (MG-1241..MG-1245): Qt-free checks of the originality screen report builder
// (midigenesis/analysis/originality_screen.h) on synthetic, project-owned material built here. One case per feature:
//   all_voice - MG-1241: a reference melody planted by MG-675 inner_voice and placed as the middle voice of a pad is
//               clear in top mode (the planted failure) and a hit in all_voice mode; an MG-675 re_rhythm level-4 copy
//               hits in the rhythm-invariant contour representation, which the report names; an unrelated reference
//               is clear in every representation; reports are byte-identical on rerun.
//   weighted  - MG-1242: with a declared synthetic background corpus of scale runs, a song quoting only the scale run
//               of a reference gets weighted_overlap < overlap (planted failure: weights all 1 gives equality) and a
//               song quoting only its distinctive phrase gets weighted_overlap > overlap (planted failure: inverted
//               weights); without a corpus no match carries a weighted value and the report says why; the outcome and
//               match order do not change; bad background provenance and duplicate labels are refused.
// Usage: screen_modes_check <case>.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/transform_suite.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

constexpr Tick kSixteenth = 120;  // ppq 480

Note makeNote(StableId id, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

// The dev song: an 8-bar sixteenth-note lead of scalar runs (contour mostly up-up-up-down), a three-voice pad of whole
// notes and a bass of whole notes. Written for this check (project-owned material).
Composition devSong() {
    Composition c;
    c.title = "screen dev song";
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    const int steps[] = {2, 2, 1, -3, 2, 1, 2, -2, 2, 2, 1, -5, 3, 2, -1, -2};
    StableId id = 1;
    for (int bar = 0; bar < 8; ++bar) {
        int p = 64 + (bar % 4) * 2;
        for (int i = 0; i < 16; ++i) {
            lead.notes.push_back(makeNote(id++, bar * 1920 + i * kSixteenth, kSixteenth, p));
            p += steps[(i + bar) % 16];
        }
    }
    Track pad;
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    Track bass;
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    for (int bar = 0; bar < 8; ++bar) {
        for (int k : {55, 59, 62}) pad.notes.push_back(makeNote(id++, bar * 1920, 1920, k + (bar % 2) * 2));
        bass.notes.push_back(makeNote(id++, bar * 1920, 1920, 36 + (bar % 2) * 2));
    }
    c.tracks = {lead, pad, bass};
    c.nextId = id;
    return c;
}

std::vector<Note> labelNotes(const Json& notes) {
    std::vector<Note> out;
    StableId id = 1;
    for (const auto& n : notes.asArray())
        out.push_back(makeNote(id++, n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt())));
    return out;
}

Composition oneTrack(const std::string& name, const std::vector<Note>& notes) {
    Composition c;
    Track t;
    t.name = name;
    t.role = TrackRole::Lead;
    t.notes = notes;
    c.tracks.push_back(std::move(t));
    return c;
}

analysis::ScreenSource sourceOf(const std::string& label, const Composition& song) {
    return {label, "original", Json(), analysis::screenLinesOf(song), song};
}

// A sixteenth-note zigzag (up 7, down 5) with no step or contour pattern of the dev song: the unrelated reference.
Composition unrelatedRef() {
    std::vector<Note> notes;
    int p = 60;
    for (int i = 0; i < 16; ++i) {
        notes.push_back(makeNote(static_cast<StableId>(i + 1), i * kSixteenth, kSixteenth, p));
        p += (i % 2 == 0) ? 7 : -5;
    }
    return oneTrack("ZIG", notes);
}

const Json* entryOf(const Json& report, const std::string& source, const std::string& repr) {
    for (const auto& e : report["representations"].asArray())
        if (e["source"].asString() == source && e["representation"].asString() == repr) return &e;
    return nullptr;
}

bool clearEverywhere(const Json& report, const std::string& source) {
    int seen = 0;
    for (const auto& e : report["representations"].asArray()) {
        if (e["source"].asString() != source) continue;
        ++seen;
        if (e["hit"].asBool()) return false;
    }
    return seen == 2;
}

int caseAllVoice() {
    using analysis::ScreenMode;
    const Composition dev = devSong();
    analysis::ScreenOptions top, all;
    all.mode = ScreenMode::AllVoice;

    // --- AC-1: MG-675 inner_voice planting; the planted notes become the middle voice of a three-voice pad. ---
    auto inner = analysis::plantTransform(dev, {"dev", "inner_voice", 1, 7});
    CHECK(inner.ok());
    const Json& label = inner.value().label;
    const Composition reference = oneTrack("REF", labelNotes(label["source"]["notes"]));
    const std::vector<Note> planted = labelNotes(label["occurrences"].asArray()[0]["notes"]);
    CHECK(planted.size() >= 7);
    Track pad;
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    StableId id = 1;
    for (std::size_t i = 0; i < planted.size(); ++i) {
        const Note& m = planted[i];
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 100 + static_cast<int>((i * 5) % 7)));  // unrelated top voice
        pad.notes.push_back(makeNote(id++, m.start, m.duration, m.pitch));                                // the planted line
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 30));                                     // held-pitch bass voice
    }
    Composition padSong;
    padSong.tracks.push_back(pad);
    const std::vector<analysis::ScreenSource> refs = {sourceOf("reference", reference), sourceOf("unrelated", unrelatedRef())};

    auto topReport = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, top);
    CHECK(topReport.ok());
    CHECK(topReport.value()["mode"].asString() == "top");
    CHECK(topReport.value()["outcome"].asString() == "clear");  // planted failure: the top-line screen misses it
    CHECK(!topReport.value().contains("representations"));

    auto allReport = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(allReport.ok());
    const Json& a = allReport.value();
    CHECK(a["mode"].asString() == "all_voice");
    CHECK(a["outcome"].asString() == "hit");
    const Json* innerInterval = entryOf(a, "reference", "interval");
    CHECK(innerInterval && (*innerInterval)["hit"].asBool() && (*innerInterval)["containment"].asDouble() == 1.0);
    CHECK(clearEverywhere(a, "unrelated"));  // AC-3
    CHECK(!a["detector"]["all_voice_note"].asString().empty());

    // --- AC-2: MG-675 re_rhythm level 4 (every inter-onset interval changed). ---
    auto rr = analysis::plantTransform(dev, {"dev", "re_rhythm", 4, 11});
    CHECK(rr.ok());
    const Json& rl = rr.value().label;
    const Composition rrRef = oneTrack("REF", labelNotes(rl["source"]["notes"]));
    const Composition rrCand = oneTrack("COPY", labelNotes(rl["occurrences"].asArray()[0]["notes"]));
    const std::vector<analysis::ScreenSource> rrRefs = {sourceOf("reference", rrRef), sourceOf("unrelated", unrelatedRef())};
    auto rrTop = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, top);
    CHECK(rrTop.ok() && rrTop.value()["outcome"].asString() == "clear");  // the rhythm-sensitive top-line screen misses it
    auto rrAll = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(rrAll.ok());
    const Json& b = rrAll.value();
    CHECK(b["outcome"].asString() == "hit");
    const Json* contour = entryOf(b, "reference", "contour");
    const Json* interval = entryOf(b, "reference", "interval");
    CHECK(contour && interval);
    CHECK((*contour)["hit"].asBool() && (*contour)["containment"].asDouble() == 1.0);
    CHECK((*contour)["rhythm"].asString() == "invariant" && (*interval)["rhythm"].asString() == "sensitive");
    CHECK(!(*interval)["hit"].asBool());  // the two representations are reported apart, not as one combined score
    for (const Json* e : {contour, interval}) {
        CHECK((*e)["transposition"].asString() == "invariant" && (*e)["n"].asInt() == 6);
        CHECK((*e)["voices"].asString() == "all" && (*e)["version"].asString() == "mg-743/1");
    }
    CHECK(b["representation_hits"].size() == 1 && b["representation_hits"].asArray()[0].asString() == "contour");
    CHECK(clearEverywhere(b, "unrelated"));  // AC-3

    // --- determinism ---
    auto again = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(again.ok() && again.value().dump() == b.dump());
    // A line too short for one n-gram is unknown and cannot hit.
    const std::vector<analysis::ScreenSource> shortRef = {sourceOf("short", oneTrack("S", std::vector<Note>(planted.begin(), planted.begin() + 3)))};
    auto shortReport = analysis::originalityScreenJson(padSong, shortRef, analysis::kScreenDefaultThreshold, false, all);
    CHECK(shortReport.ok());
    for (const auto& e : shortReport.value()["representations"].asArray()) CHECK(!e["known"].asBool() && !e["hit"].asBool() && !e.contains("containment"));
    return 0;
}


// A line of equal eighth notes from a start pitch and interval steps.
std::vector<Note> lineOf(int start, const std::vector<int>& steps, Tick at = 0) {
    std::vector<Note> out;
    int p = start;
    StableId id = 1;
    out.push_back(makeNote(id++, at, 240, p));
    for (int s : steps) {
        p += s;
        at += 240;
        out.push_back(makeNote(id++, at, 240, p));
    }
    return out;
}

const std::vector<int> kScaleSteps = {2, 2, 1, 2, 2, 2, 1, 2, 2, 1, 2, 2, 2};       // a major scale run
const std::vector<int> kPhraseSteps = {5, -3, 8, -7, 4, -1, 6, -9, 3, 2, -5, 7, -4};  // a distinctive phrase

double matchValue(const Json& report, const std::string& source, const char* field) {
    for (const auto& m : report["matches"].asArray())
        if (m["source"].asString() == source) return m[field].asDouble(-1.0);
    return -1.0;
}

std::string matchKeys(const Json& report) {
    std::string out = report["outcome"].asString();
    for (const auto& m : report["matches"].asArray())
        out += "|" + m["source"].asString() + "/" + m["track"].asString() + "/" + m["overlap"].dump();
    return out;
}

int caseWeighted() {
    // Reference: the scale run, then (a fifth higher) the distinctive phrase, one line of 28 notes.
    std::vector<int> refSteps = kScaleSteps;
    refSteps.push_back(7);
    refSteps.insert(refSteps.end(), kPhraseSteps.begin(), kPhraseSteps.end());
    const Composition reference = oneTrack("REF", lineOf(60, refSteps));
    // Background: three pieces with the scale run in other keys, each followed by its own material (never the phrase).
    std::vector<analysis::ScreenSource> background;
    const std::vector<std::vector<int>> tails = {{-1, -1, -2, 3}, {0, 4, -4, 0}, {-2, 5, -3, 1}};
    for (int i = 0; i < 3; ++i) {
        std::vector<int> steps = kScaleSteps;
        steps.insert(steps.end(), tails[static_cast<std::size_t>(i)].begin(), tails[static_cast<std::size_t>(i)].end());
        background.push_back(sourceOf("bg-" + std::to_string(i + 1), oneTrack("BG", lineOf(55 + 2 * i, steps))));
    }
    const Composition scaleQuote = oneTrack("A", lineOf(65, kScaleSteps));
    const Composition phraseQuote = oneTrack("B", lineOf(50, kPhraseSteps));
    const std::vector<analysis::ScreenSource> refs = {sourceOf("reference", reference)};
    analysis::ScreenOptions withCorpus;
    withCorpus.background = background;

    // AC-1: the commonplace scale run weighs less.
    auto a = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
    CHECK(a.ok());
    CHECK(a.value()["weighting"]["status"].asString() == "weighted" && a.value()["weighting"]["pieces"].asInt() == 3);
    CHECK(a.value()["weighting"]["background"].size() == 3 && !a.value()["weighting"]["rule"].asString().empty());
    const double ua = matchValue(a.value(), "reference", "overlap"), wa = matchValue(a.value(), "reference", "weighted_overlap");
    CHECK(ua > 0.0 && wa >= 0.0);
    CHECK(wa < ua);  // equal under the planted failure "weights all 1"
    // AC-2: the distinctive phrase weighs more.
    auto b = analysis::originalityScreenJson(phraseQuote, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
    CHECK(b.ok());
    const double ub = matchValue(b.value(), "reference", "overlap"), wb = matchValue(b.value(), "reference", "weighted_overlap");
    CHECK(ub > 0.0 && wb > ub);  // below under the planted failure "weights inverted"

    // AC-3: no corpus, no weighted value, and the reason is stated.
    for (const Composition* song : {&scaleQuote, &phraseQuote}) {
        auto plain = analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, analysis::ScreenOptions{});
        CHECK(plain.ok());
        CHECK(plain.value()["weighting"]["status"].asString() == "absent");
        CHECK(plain.value()["weighting"]["reason"].asString() == "no background corpus declared");
        CHECK(!plain.value()["matches"].asArray().empty());
        for (const auto& m : plain.value()["matches"].asArray()) CHECK(!m.contains("weighted_overlap"));
        auto weighted = analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
        CHECK(weighted.ok() && matchKeys(weighted.value()) == matchKeys(plain.value()));  // outcome and order unchanged
        CHECK(weighted.value().dump() ==
              analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, withCorpus).value().dump());
    }

    // Refusals: background provenance and duplicate background labels.
    analysis::ScreenOptions bad = withCorpus;
    bad.background[1].provenance = "scraped";
    auto badProv = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, bad);
    CHECK(!badProv.ok() && badProv.error().code == "screen.provenance");
    bad = withCorpus;
    bad.background[1].label = bad.background[0].label;
    auto dup = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, bad);
    CHECK(!dup.ok() && dup.error().code == "screen.label");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(screen_modes_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: screen_modes_check <case>\n");
        return 2;
    }
    const std::string which = argv[1];
    int rc = 2;
    if (which == "all_voice") rc = caseAllVoice();
    else if (which == "weighted") rc = caseWeighted();
    else std::fprintf(stderr, "unknown case %s\n", which.c_str());
    if (rc == 0) std::printf("screen_modes_check %s: OK\n", which.c_str());
    return rc;
}
