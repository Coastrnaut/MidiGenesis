// Screen modes check (MG-1241..MG-1245): Qt-free checks of the originality screen report builder
// (midigenesis/analysis/originality_screen.h) on synthetic, project-owned material built here. One case per feature:
//   all_voice - MG-1241: a reference melody planted by MG-675 inner_voice and placed as the middle voice of a pad is
//               clear in top mode (the planted failure) and a hit in all_voice mode; an MG-675 re_rhythm level-4 copy
//               hits in the rhythm-invariant contour representation, which the report names; an unrelated reference
//               is clear in every representation; reports are byte-identical on rerun.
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

}  // namespace

MG_TEST_MAIN_ARGS(screen_modes_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: screen_modes_check <case>\n");
        return 2;
    }
    const std::string which = argv[1];
    int rc = 2;
    if (which == "all_voice") rc = caseAllVoice();
    else std::fprintf(stderr, "unknown case %s\n", which.c_str());
    if (rc == 0) std::printf("screen_modes_check %s: OK\n", which.c_str());
    return rc;
}
