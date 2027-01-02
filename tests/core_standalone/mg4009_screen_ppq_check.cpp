// MG-4009: a reference given as notes can state its ticks per quarter note, and an assumed grid is named. Every melody is made up.
// Cases:
//   read      through score.screen: one melody in 480, 960 and 96 ticks, a hit only by its exact run, gives one result
//   combined  all tracks together: a copy in 96 ticks is found, and eighth notes in 960 ticks are not taken for quarters
//   named     without a grid: today's report plus ppq 480 and "assumed"; stated and song; a song built from given notes is not "song"
//   refused   0, -480, 32768 and a grid that differs from the reference's own song, each with the label
//   album     two album songs in 960 ticks give the screen of 480, and hit_tracks names a track that hit only by the exact run
// Usage: mg4009_screen_ppq_check <case>
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/analysis/originality_screen.h"

#define CHECK(x) do { if (!(x)) { std::printf("mg4009_screen_ppq_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using analysis::ScreenMode;

const char* kSong = R"(MGL 1
COMPOSITION "Grid study"
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
TRACK LEAD { ROLE LEAD }
PATCH TRACK LEAD BARS 1..4 { NOTE C5 AT BAR 1 LENGTH 1/4; NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/4; NOTE D5 AT BAR 1 BEAT 3 LENGTH 1/4; NOTE G5 AT BAR 1 BEAT 4 LENGTH 1/4; NOTE F5 AT BAR 2 LENGTH 1/4; NOTE B4 AT BAR 2 BEAT 2 LENGTH 1/4; NOTE A4 AT BAR 2 BEAT 3 LENGTH 1/4; NOTE C5 AT BAR 2 BEAT 4 LENGTH 1/4; NOTE E4 AT BAR 3 LENGTH 1/4; NOTE G4 AT BAR 3 BEAT 2 LENGTH 1/4; NOTE D4 AT BAR 3 BEAT 3 LENGTH 1/4; NOTE F4 AT BAR 3 BEAT 4 LENGTH 1/4; NOTE A4 AT BAR 4 LENGTH 1/4; NOTE E4 AT BAR 4 BEAT 2 LENGTH 1/4; NOTE B4 AT BAR 4 BEAT 3 LENGTH 1/4; NOTE G4 AT BAR 4 BEAT 4 LENGTH 1/4 }
)";
const std::vector<int> kTune = {72, 76, 74, 79, 77, 71, 69, 72, 64, 67, 62, 65, 69, 64, 71, 67};  // the notes of kSong

// Eight notes of the tune inside a trill of half steps, which the tune never has: 40 notes, 2 of 34 sequences shared.
std::vector<int> longReference() {
    std::vector<int> p;
    for (int i = 0; i < 16; ++i) p.push_back(60 + i % 2);
    p.insert(p.end(), kTune.begin() + 4, kTune.begin() + 12);
    for (int i = 0; i < 16; ++i) p.push_back(60 + i % 2);
    return p;
}

std::vector<Note> notesOf(const std::vector<int>& pitches, Tick step) {
    std::vector<Note> out;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = static_cast<StableId>(i + 1);
        n.start = static_cast<Tick>(i) * step;
        n.duration = step;
        n.pitch = pitches[i];
        n.velocity = 90;
        out.push_back(n);
    }
    return out;
}
Composition songIn(int ppq, const std::vector<int>& pitches, Tick step) {
    Composition c;
    c.timeMap = TimeMap(ppq);
    Track t;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    t.notes = notesOf(pitches, step);
    c.tracks.push_back(t);
    return c;
}
// A reference as the assistant tool builds it: lines without a song.
analysis::ScreenSource given(const std::string& label, const std::vector<int>& pitches, Tick step, std::optional<int> ppq) {
    analysis::ScreenSource s;
    s.label = label;
    s.provenance = "original";
    s.lines = {{"melody", notesOf(pitches, step)}};
    s.ppq = ppq;
    s.notesGiven = true;
    return s;
}
Json screened(const Composition& c, const std::vector<analysis::ScreenSource>& refs, ScreenMode mode = ScreenMode::Top) {
    analysis::ScreenOptions o;
    o.mode = mode;
    auto r = analysis::originalityScreenJson(c, refs, analysis::kScreenDefaultThreshold, false, o);
    if (!r.ok()) std::printf("  the screen failed: %s\n", r.error().message.c_str());
    return r.ok() ? r.value() : Json::object();
}
std::string refusal(const Composition& c, const analysis::ScreenSource& s) {
    auto r = analysis::originalityScreenJson(c, {s});
    return r.ok() ? "accepted" : r.error().code + ": " + r.error().message;
}

struct Tool {
    mgtest::McpWorkspaceFixture f = mgtest::McpWorkspaceFixture({{"song.mgl", kSong}});
    mgtest::McpWorkspaceFixture::Opened o = f.open("song.mgl");
    static Json reference(const std::string& label, const std::vector<int>& pitches, int step, std::optional<int> ppq) {
        Json notes = Json::array();
        for (std::size_t i = 0; i < pitches.size(); ++i)
            notes.push(mgtest::args({{"pitch", Json(pitches[i])}, {"start", Json(static_cast<int>(i) * step)}, {"duration", Json(step)}}));
        Json r = mgtest::args({{"label", Json(label)}, {"provenance", Json("original")}, {"notes", notes}});
        if (ppq) r["ppq"] = Json(*ppq);
        return r;
    }
    mgtest::ToolCall screen(JsonArray references) {
        return f.call("score.screen", mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"references", Json(std::move(references))}}));
    }
};

int read() {
    Tool t;
    const auto tune = longReference();
    const auto r = t.screen({Tool::reference("in 480", tune, 480, 480), Tool::reference("in 960", tune, 960, 960), Tool::reference("in 96", tune, 96, 96)});
    if (r.isError) std::printf("  %s\n", r.text.c_str());
    CHECK(!r.isError);
    const Json& s = r.structured["screen"];
    CHECK(s["outcome"].asString() == "hit" && s["max_overlap"].asDouble() < s["threshold"]["value"].asDouble() && s["matches"].size() == 3);
    const Json& first = s["matches"].asArray()[0];
    CHECK(first["shared_run"]["notes"].asInt() == 8 && first["shared_run"]["beats"].asDouble() == 8.0);
    CHECK(first["passage"]["reference"]["bars"].dump() == "[5,6]");
    for (const auto& m : s["matches"].asArray()) {
        if (!m["run_hit"].asBool()) std::printf("  %s: %s\n", m["source"].asString().c_str(), m["shared_run"].dump().c_str());
        CHECK(m["run_hit"].asBool() && m["overlap"].asDouble() == first["overlap"].asDouble());
        CHECK(m["shared_run"].dump() == first["shared_run"].dump());
        CHECK(m["passage"]["reference"]["bars"].dump() == first["passage"]["reference"]["bars"].dump());
        CHECK(m["passage"]["song"].dump() == first["passage"]["song"].dump());
    }
    return 0;
}

int combined() {
    const std::vector<int> eight(kTune.begin(), kTune.begin() + 8);
    const Composition quarters = songIn(480, kTune, 480), eighths = songIn(480, eight, 240);
    std::string first;
    for (const int ppq : {480, 960, 96}) {
        const Json r = screened(quarters, {given("copy", eight, ppq, ppq)}, ScreenMode::Combined);
        if (r["outcome"].asString() != "hit") std::printf("  %d ticks: %s\n", ppq, r["outcome"].asString().c_str());
        CHECK(r["outcome"].asString() == "hit" && r["spans"]["entries"].size() == 1);
        const Json& span = r["spans"]["entries"].asArray()[0];
        const std::string told = span["notes_equal"].dump() + " " + span["beats"].dump() + " " + span["reference"]["bars"].dump();
        if (first.empty()) first = told;
        CHECK(told == first && span["beats"].asDouble() == 8.0);
    }
    // Eight eighth notes last 4 beats, under the minimum of 8; read in 480 ticks they would last 8 and be a hit.
    const Json r = screened(eighths, {given("eighths", eight, 480, 960)}, ScreenMode::Combined);
    if (r["outcome"].asString() == "hit") std::printf("  eighth notes were read as quarter notes\n");
    CHECK(r["outcome"].asString() == "not_compared");
    return 0;
}

int named() {
    Tool t;
    const auto r = t.screen({Tool::reference("plain", kTune, 480, std::nullopt), Tool::reference("stated", kTune, 480, 480)});
    CHECK(!r.isError);
    const auto& sources = r.structured["screen"]["sources"].asArray();
    CHECK(sources[0]["ppq"].asInt() == 480 && sources[0]["ppq_source"].asString() == "assumed");
    CHECK(sources[1]["ppq"].asInt() == 480 && sources[1]["ppq_source"].asString() == "stated");
    // Nothing else is new, and the result without a grid is the one of 480.
    std::set<std::string> keys;
    for (const auto& [k, v] : sources[0].asObject()) keys.insert(k);
    CHECK(keys == (std::set<std::string>{"label", "provenance", "version", "version_source", "approval", "approved_by", "lines", "ppq", "ppq_source"}));
    const auto& m = r.structured["screen"]["matches"].asArray();
    CHECK(m.size() == 2 && m[0]["shared_run"].dump() == m[1]["shared_run"].dump() && m[0]["passage"].dump() == m[1]["passage"].dump());

    // A song that was read from a file, and a song that a tool built from given notes.
    const Composition song = songIn(960, kTune, 960);
    analysis::ScreenSource own = given("own", kTune, 960, std::nullopt);
    own.score = song;
    own.notesGiven = false;
    analysis::ScreenSource assumed = given("assumed", kTune, 480, std::nullopt), stated = given("stated", kTune, 960, 960);
    assumed.score = songIn(480, kTune, 480);
    stated.score = song;
    const Json s = screened(song, {own, assumed, stated})["sources"];
    const char* want[] = {"960 song", "480 assumed", "960 stated"};
    for (std::size_t i = 0; i < 3; ++i) {
        const Json& e = s.asArray()[i];
        const std::string got = std::to_string(e["ppq"].asInt()) + " " + e["ppq_source"].asString();
        if (got != want[i]) std::printf("  wanted %s, got %s\n", want[i], got.c_str());
        CHECK(got == want[i]);
    }
    return 0;
}

int refused() {
    Tool t;
    for (const int ppq : {0, -480, 32768}) {
        const auto r = t.screen({Tool::reference("good", kTune, 480, 480), Tool::reference("odd one", kTune, 480, ppq)});
        if (!r.isError || r.text.find("source 'odd one': ppq must be 1 to 32767") == std::string::npos) std::printf("  ppq %d: %s\n", ppq, r.text.substr(0, 300).c_str());
        CHECK(r.isError && r.text.find("source 'odd one': ppq must be 1 to 32767") != std::string::npos);
    }
    const Composition song = songIn(480, kTune, 480);
    CHECK(refusal(song, given("edge", kTune, 1, 1)) == "accepted" && refusal(song, given("edge", kTune, 32767, 32767)) == "accepted");
    analysis::ScreenSource own = given("own", kTune, 480, 960);
    own.score = song;
    CHECK(refusal(song, own) == "screen.ppq: source 'own': ppq 960 differs from the 480 of its song");
    own.ppq = 480;
    CHECK(refusal(song, own) == "accepted");
    return 0;
}

int album() {
    std::string first;
    for (const int ppq : {480, 960}) {
        const Composition a = songIn(ppq, kTune, ppq), b = songIn(ppq, longReference(), ppq);
        const auto r = analysis::albumDuplicates({{"one", &a}, {"two", &b}}, {});
        CHECK(r.ok() && r.value().pairs.size() == 1);
        const auto& p = r.value().pairs[0];
        std::string told;
        for (const auto* side : {&p.screenAB, &p.screenBA}) {
            told += side->outcome + " " + Json(side->maxOverlap).dump();
            for (const auto& track : side->hitTracks) told += " " + track;
            told += "; ";
        }
        std::printf("  %d ticks: %s\n", ppq, told.c_str());
        CHECK(p.screenAB.outcome == "hit" && p.screenAB.maxOverlap < analysis::kScreenDefaultThreshold && p.screenBA.outcome == "hit");
        CHECK(p.screenAB.hitTracks == std::vector<std::string>{"LEAD"} && p.screenBA.hitTracks == std::vector<std::string>{"LEAD"});
        if (first.empty()) first = told;
        CHECK(told == first);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4009_screen_ppq_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "read") failed = read();
    else if (wanted == "combined") failed = combined();
    else if (wanted == "named") failed = named();
    else if (wanted == "refused") failed = refused();
    else if (wanted == "album") failed = album();
    else std::printf("mg4009_screen_ppq_check: unknown case '%s'\n", wanted.c_str());
    if (failed == 0) std::printf("mg4009_screen_ppq_check %s: OK\n", wanted.c_str());
    return failed;
}
