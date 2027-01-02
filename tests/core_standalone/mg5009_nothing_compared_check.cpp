// MG-5009: the originality screen says "clear" only when every reference was compared. Every song here is made up.
// Cases:
//   nothing_compared  drums-only song, drums-only reference, reference without tracks, short lines: not_compared with the reason, in
//                     all three modes; no reference and an empty bar range stay not_screened
//   limits            the shortest pair that can be compared, and the one just below it, per mode; rhythm alone is not enough
//   some_compared     one reference compared and one left out: not_all_compared; a hit stays a hit; the list keeps the given order
//   same_bytes        with every reference compared the report has the keys it always had and no list
//   readers           command, assistant tool, comparison of detectors, album pair and search for varied songs take the word over
// Usage: mg5009_nothing_compared_check <case> <scratch dir>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/diversity_search.h"
#include "studio_core.h"

#define CHECK(x) do { if (!(x)) { std::printf("mg5009_nothing_compared_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using analysis::ScreenMode;
namespace fs = std::filesystem;
namespace st = mg::studio;

constexpr Tick kQuarter = 480;
const ScreenMode kModes[] = {ScreenMode::Top, ScreenMode::AllVoice, ScreenMode::Combined};

Track track(const std::string& name, TrackRole role, const std::vector<int>& pitches, Tick step = kQuarter, Tick from = 0, Tick apart = 0) {
    Track t;
    t.name = name;
    t.role = role;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(1000 * from + static_cast<Tick>(i) + 1);
        n.start = from + static_cast<Tick>(i) * (apart ? apart : step);
        n.duration = step;
        n.pitch = pitches[i];
        n.velocity = 90;
        t.notes.push_back(n);
    }
    return t;
}
Composition song(std::vector<Track> tracks) {
    Composition c;
    c.title = "made up";
    c.tracks = std::move(tracks);
    return c;
}
Composition melody(const std::vector<int>& pitches, Tick step = kQuarter) { return song({track("LEAD", TrackRole::Lead, pitches, step)}); }

// Two lines without a common step: one only rises, the other jumps up and down.
std::vector<int> rising(int count) {
    std::vector<int> p;
    for (int i = 0; i < count; ++i) p.push_back(50 + i);
    return p;
}
std::vector<int> zigzag(int count) {
    std::vector<int> p;
    for (int i = 0; i < count; ++i) p.push_back(60 + i / 2 * 2 + (i % 2) * 7);
    return p;
}
Composition drums() {
    Composition c = song({track("KIT", TrackRole::Drums, {36, 38, 36, 38, 36, 38, 36, 38, 36, 38, 36, 38, 36, 38, 36, 38})});
    c.tracks[0].channel = 9;  // a song file with a drum track on another channel is refused
    return c;
}

analysis::ScreenSource source(const std::string& label, const Composition& c) { return {label, "original", Json(), analysis::screenLinesOf(c), c}; }

Json screened(const Composition& c, const std::vector<analysis::ScreenSource>& refs, ScreenMode mode, analysis::ScreenOptions o = {}) {
    o.mode = mode;
    auto r = analysis::originalityScreenJson(c, refs, analysis::kScreenDefaultThreshold, false, o);
    if (!r.ok()) std::printf("  the screen failed: %s\n", r.error().message.c_str());
    return r.ok() ? r.value() : Json::object();
}

// "outcome; source=reason, source=reason"
std::string told(const Json& r) {
    std::string s = r["outcome"].asString();
    if (!r.contains("left_out")) return s;
    const char* sep = "; ";
    for (const auto& e : r["left_out"].asArray()) {
        s += sep + e["source"].asString() + "=" + e["reason"].asString();
        sep = ", ";
    }
    return s;
}
bool says(const Json& r, const std::string& want) {
    if (told(r) == want) return true;
    std::printf("  mode %s, wanted: %s\n  got: %s\n", r["mode"].asString().c_str(), want.c_str(), told(r).c_str());
    return false;
}

int nothingCompared() {
    const Composition lead = melody(rising(16)), eighths = melody(rising(6), kQuarter / 2);
    for (const ScreenMode mode : kModes) {
        CHECK(says(screened(drums(), {source("tune", lead)}, mode), "not_compared; tune=song_no_pitched_notes"));
        CHECK(says(screened(drums(), {source("kit", drums())}, mode), "not_compared; kit=song_no_pitched_notes"));
        CHECK(says(screened(lead, {source("kit", drums())}, mode), "not_compared; kit=reference_no_pitched_notes"));
        CHECK(says(screened(lead, {source("empty", Composition{})}, mode), "not_compared; empty=reference_no_pitched_notes"));
        CHECK(says(screened(eighths, {source("self", eighths)}, mode), "not_compared; self=song_too_short"));
        CHECK(says(screened(lead, {source("short", eighths)}, mode), "not_compared; short=reference_too_short"));
        // Unchanged: no reference at all, and bars in which no note starts.
        CHECK(says(screened(lead, {}, mode), "not_screened"));
        analysis::ScreenOptions bars;
        bars.firstBar = bars.lastBar = 2;
        const Composition gap = song({track("LEAD", TrackRole::Lead, {60, 62}, kQuarter, 0, 3 * 4 * kQuarter)});  // notes in bars 1 and 4
        const Json r = screened(gap, {source("tune", lead)}, mode, bars);
        CHECK(r["outcome"].asString() == "not_screened" && r["scope"]["reason"].asString() == "no notes of the screened tracks start in these bars");
        CHECK(r["left_out"].asArray()[0]["text"].asString() == "the chosen part of the song has no pitched notes to compare");
    }
    // Each reason as a sentence, with the minimum of the mode.
    const auto text = [](const Json& r) { return r["left_out"].asArray()[0]["text"].asString(); };
    CHECK(text(screened(drums(), {source("tune", lead)}, ScreenMode::Top)) == "the song has no pitched notes to compare");
    CHECK(text(screened(lead, {source("kit", drums())}, ScreenMode::Top)) == "the reference has no pitched notes to compare");
    CHECK(text(screened(eighths, {source("self", eighths)}, ScreenMode::Top)) ==
          "no line of the song reaches the minimum of this mode (7 notes, or 6 notes over 8 beats)");
    CHECK(text(screened(lead, {source("short", eighths)}, ScreenMode::Combined)) ==
          "no line of the reference reaches the minimum of this mode (8 notes over 8 beats with 3 different pitches)");
    CHECK(text(screened(eighths, {source("tune", lead)}, ScreenMode::Combined)) ==
          "no line of the song reaches the minimum of this mode (8 notes with 3 different pitches)");
    // Only one track was chosen: the sentence doesn't speak of the whole song.
    analysis::ScreenOptions chosen;
    chosen.tracks = {"SHORT"};
    const Composition two = song({track("LEAD", TrackRole::Lead, rising(16)), track("SHORT", TrackRole::Lead, rising(3))});
    CHECK(text(screened(two, {source("tune", lead)}, ScreenMode::Top, chosen)) ==
          "no line of the chosen part of the song reaches the minimum of this mode (7 notes, or 6 notes over 8 beats)");
    return 0;
}

int limits() {
    const Composition lead = melody(rising(16));
    // Top line and Every voice: 7 notes of any length; 6 notes over 8 beats, one tick less is too short.
    const Composition seven = melody(rising(7)), six = melody(rising(6), 640), sixShort = melody(rising(6), 639);
    for (const ScreenMode mode : {ScreenMode::Top, ScreenMode::AllVoice}) {
        CHECK(says(screened(seven, {source("self", seven)}, mode), "hit"));
        CHECK(says(screened(melody(rising(7), 60), {source("zigzag", melody(zigzag(7), 60))}, mode), "clear"));
        CHECK(says(screened(six, {source("self", six)}, mode), "hit"));
        CHECK(says(screened(sixShort, {source("self", sixShort)}, mode), "not_compared; self=song_too_short"));
        // 7 quarter notes allow only the overlap, 6 long notes only the equal run: no rule fits both.
        CHECK(says(screened(seven, {source("six long", six)}, mode), "not_compared; six long=no_common_rule"));
    }
    CHECK(screened(seven, {source("six long", six)}, ScreenMode::Top)["left_out"].asArray()[0]["text"].asString() ==
          "no rule of this mode fits both the song and the reference (7 notes, or 6 notes over 8 beats)");
    // The line lasts to its latest end, here that of its sixth note (9 beats), and not to the end of the last one (6 beats).
    Composition longSixth = melody(rising(7));
    longSixth.tracks[0].notes[5].duration = 4 * kQuarter;
    longSixth.tracks[0].notes[6].start = 5 * kQuarter + kQuarter / 2;
    longSixth.tracks[0].notes[6].duration = kQuarter / 2;
    Composition firstSix = longSixth;
    firstSix.tracks[0].notes.pop_back();
    CHECK(says(screened(longSixth, {source("first six", firstSix)}, ScreenMode::Top), "hit"));
    firstSix.tracks[0].notes[2].pitch += 5;
    CHECK(says(screened(longSixth, {source("one other pitch", firstSix)}, ScreenMode::Top), "clear"));
    // All tracks together: 8 notes, 8 beats of the reference, 3 pitches.
    const Composition eight = melody(rising(8));
    CHECK(says(screened(eight, {source("self", eight)}, ScreenMode::Combined), "hit"));
    CHECK(says(screened(seven, {source("self", seven)}, ScreenMode::Combined), "not_compared; self=song_too_short"));
    CHECK(says(screened(lead, {source("seven", seven)}, ScreenMode::Combined), "not_compared; seven=reference_too_short"));
    CHECK(says(screened(lead, {source("seven beats", melody(zigzag(14), kQuarter / 2))}, ScreenMode::Combined), "not_compared; seven beats=reference_too_short"));
    CHECK(says(screened(lead, {source("eight beats", melody(zigzag(16), kQuarter / 2))}, ScreenMode::Combined), "clear"));
    const std::vector<int> two = {60, 67, 60, 67, 60, 67, 60, 67, 60, 67, 60, 67};
    CHECK(says(screened(lead, {source("two pitches", melody(two))}, ScreenMode::Combined), "not_compared; two pitches=reference_too_short"));
    CHECK(says(screened(melody(two), {source("tune", lead)}, ScreenMode::Combined), "not_compared; tune=song_too_short"));
    // Two tracks of four notes that take turns form one line of eight. On its own each is too short for the top line.
    const Composition turns = song({track("A", TrackRole::Lead, {50, 52, 54, 56}, kQuarter, 0, 2 * kQuarter),
                                    track("B", TrackRole::Lead, {51, 53, 55, 57}, kQuarter, kQuarter, 2 * kQuarter)});
    CHECK(says(screened(turns, {source("one line", eight)}, ScreenMode::Combined), "hit"));
    CHECK(says(screened(turns, {source("one line", eight)}, ScreenMode::Top), "not_compared; one line=song_too_short"));
    // Every voice, five notes: only the rhythm can be compared, and that is no comparison of a tune. A hit by rhythm stays a hit.
    analysis::ScreenOptions onset;
    onset.features = {analysis::SimRepr::Onset};
    const Composition quarters = melody(rising(5)), halves = melody(rising(5), 2 * kQuarter);
    const Json r = screened(quarters, {source("halves", halves)}, ScreenMode::AllVoice, onset);
    CHECK(r["representations"].asArray()[0]["known"].asBool() && !r["representations"].asArray()[0]["hit"].asBool());
    CHECK(says(r, "not_compared; halves=song_too_short"));
    CHECK(says(screened(quarters, {source("self", quarters)}, ScreenMode::AllVoice, onset), "hit; self=song_too_short"));
    return 0;
}

int someCompared() {
    const Composition lead = melody(rising(16));
    const std::vector<analysis::ScreenSource> refs = {source("kit", drums()), source("other", melody(zigzag(16))), source("short", melody(rising(3)))};
    for (const ScreenMode mode : kModes) {
        CHECK(says(screened(lead, {refs[1], refs[0]}, mode), "not_all_compared; kit=reference_no_pitched_notes"));
        CHECK(says(screened(lead, {source("self", lead), refs[0]}, mode), "hit; kit=reference_no_pitched_notes"));
        const Json r = screened(lead, refs, mode);
        CHECK(says(r, "not_all_compared; kit=reference_no_pitched_notes, short=reference_too_short"));
        // FR-010: when the report counts eligible references (MG-3007, MG-3379), it is the number that was compared.
        if (r.contains("overlap") && r["overlap"].contains("eligible_sources")) {
            CHECK(r["overlap"]["eligible_sources"].asInt() == static_cast<std::int64_t>(refs.size() - r["left_out"].size()));
            const Json none = screened(drums(), refs, mode);
            CHECK(none["max_overlap"].isNull() && none["overlap"]["status"].asString() == "unknown");
        }
    }
    return 0;
}

int sameBytes() {
    const Composition lead = melody(rising(16));
    const std::vector<analysis::ScreenSource> refs = {source("zigzag", melody(zigzag(16))), source("longer", melody(zigzag(24)))};
    std::set<std::string> top = {"schema", "kind", "statement", "disclaimer", "mode", "detector", "threshold", "song_lines", "sources", "matches",
                                 "max_overlap", "weighting", "run_rule", "error_rates", "outcome"};
    std::set<std::string> all = top, combined = top;
    all.insert({"voice_locations", "representations", "representation_hits"});
    combined.insert({"local_summary", "outcome_rule", "spans", "within_song_reuse", "baseline"});
    for (const ScreenMode mode : kModes) {
        const Json r = screened(lead, refs, mode);
        CHECK(says(r, "clear"));
        const auto& want = mode == ScreenMode::Top ? top : mode == ScreenMode::AllVoice ? all : combined;
        std::set<std::string> have;
        for (const auto& [key, value] : r.asObject())
            if (key != "overlap") have.insert(key);  // MG-3007 may add it
        for (const auto& key : have)
            if (!want.count(key)) std::printf("  new key: %s\n", key.c_str());
        CHECK(have == want);
    }
    return 0;
}

// `studio screen` in process, with files as a person has them.
Json command(const fs::path& dir, const std::vector<std::string>& references) {
    Json list = Json::array();
    for (const auto& name : references) list.push(JsonObject{{"label", name}, {"provenance", "original"}, {"file", name + ".mgproj"}});
    std::ofstream(dir / "refs.json", std::ios::binary) << Json(JsonObject{{"schema", "midigenesis.screen_references/1"}, {"sources", list}}).dump();
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "mg5009_nothing_compared_check";
    const int code = st::run({"studio", "screen", "--references", (dir / "refs.json").string(), "--score", (dir / "song.mgproj").string(), "--clock",
                              "2026-01-01T00:00:00Z", "--seed", "1", "--json"}, h, out, err, in, st::builtinRegistry());
    const auto j = Json::parse(out.str());
    if (code != 0 || !j.ok()) std::printf("  exit %d: %s %s\n", code, out.str().c_str(), err.str().c_str());
    return code == 0 && j.ok() ? j.value()["result"] : Json::object();
}

int readers(const fs::path& dir) {
    const std::set<std::string> five = {"hit", "clear", "not_all_compared", "not_compared", "not_screened"};
    const Composition lead = melody(rising(16));
    // The command: exit 0, the word, the list, and all five words in its published description.
    fs::remove_all(dir);
    fs::create_directories(dir);
    CHECK(saveProject((dir / "song.mgproj").string(), lead).ok() && saveProject((dir / "kit.mgproj").string(), drums()).ok() &&
          saveProject((dir / "other.mgproj").string(), melody(zigzag(16))).ok());
    CHECK(says(command(dir, {"kit"}), "not_compared; kit=reference_no_pitched_notes"));
    CHECK(says(command(dir, {"other", "kit"}), "not_all_compared; kit=reference_no_pitched_notes"));
    const st::Registry commands = st::builtinRegistry();
    const auto* row = commands.find("screen");
    CHECK(row && std::set<std::string>(row->catalog.outcomes.begin(), row->catalog.outcomes.end()) == five);
    std::set<std::string> listed;
    for (const auto& w : row->catalog.output["properties"]["outcome"]["enum"].asArray()) listed.insert(w.asString());
    CHECK(listed == five && row->catalog.output["properties"].contains("left_out"));

    // The assistant tool: its own result check refuses a word that its list doesn't hold.
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    Json notes = Json::array();
    for (int i = 0; i < 3; ++i)
        notes.push(JsonObject{{"pitch", static_cast<std::int64_t>(60 + i)}, {"start", static_cast<std::int64_t>(i * 480)}, {"duration", static_cast<std::int64_t>(480)}});
    Json args = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    args["references"] = Json(JsonArray{JsonObject{{"label", "short"}, {"provenance", "original"}, {"notes", notes}}});
    const auto answer = f.call("score.screen", args);
    if (answer.isError) std::printf("  score.screen: %s\n", answer.text.c_str());
    CHECK(!answer.isError && says(answer.structured["screen"], "not_compared; short=reference_too_short"));

    // The comparison of detectors: no verdict, with the word as its reason, and on neither side of a conflict.
    analysis::ScreenOptions compare;
    compare.compareDetectors = true;
    const Json entry = screened(lead, {source("kit", drums())}, ScreenMode::Top, compare)["detector_comparison"]["entries"].asArray()[0];
    int screens = 0;
    for (const auto& v : entry["verdicts"].asArray()) {
        if (v["subsystem"].asString().rfind("near_literal_screen.", 0) != 0) continue;
        ++screens;
        CHECK(v["verdict"].asString() == "unknown" && v["score"].isNull() && v["reason"].asString().find("not_compared") != std::string::npos);
    }
    CHECK(screens > 0);
    for (const char* side : {"match_side", "no_match_side"})
        for (const auto& s : entry[side].asArray()) CHECK(s.asString().rfind("near_literal_screen.", 0) != 0);

    // An album pair takes the word over in both directions.
    const Composition kit = drums();
    const auto album = analysis::albumDuplicates({{"one", &lead}, {"two", &kit}}, {});
    CHECK(album.ok() && album.value().pairs.size() == 1);
    CHECK(album.value().pairs[0].screenAB.outcome == "not_compared" && album.value().pairs[0].screenBA.outcome == "not_compared");

    // The search for varied songs copies the word for every song that it keeps, and flags none.
    evo::DiversityConfig cfg;
    cfg.method = evo::DiversityMethod::QualityDiversity;
    cfg.evaluations = 8;
    cfg.seed = 5;
    cfg.gridLow = {0.0, 0.0};
    cfg.gridHigh = {1.0, 1.0};
    cfg.gridBins = {4, 4};
    evo::CompositionSearchOptions opt;
    opt.references = {source("kit", drums())};
    const auto search = evo::diversitySearchCompositions(lead, cfg, [](const Composition&) { return 0.5; }, opt);
    CHECK(search.ok());
    const Json kept = search.value().report.toJson()["reference_screen"];
    CHECK(kept["items"].size() > 0 && kept["flagged"].size() == 0);
    for (const auto& item : kept["items"].asArray()) CHECK(item["outcome"].asString() == "not_compared");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg5009_nothing_compared_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "nothing_compared") failed = nothingCompared();
    else if (wanted == "limits") failed = limits();
    else if (wanted == "some_compared") failed = someCompared();
    else if (wanted == "same_bytes") failed = sameBytes();
    else if (wanted == "readers" && argc > 2) failed = readers(fs::path(argv[2]));
    else std::printf("mg5009_nothing_compared_check: unknown case '%s'\n", wanted.c_str());
    if (failed == 0) std::printf("mg5009_nothing_compared_check %s: OK\n", wanted.c_str());
    return failed;
}
