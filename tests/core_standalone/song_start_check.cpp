// MG-2135 (CAP-0511 AC-3): a new song starts with zero notes and only the structure of its brief, and its state hash
// matches the recorded empty-start hash. Planted bad start states (a note, a chord carried from a prior song, the
// structure of another brief) are refused with their codes. Argument: the fixture tests/fixtures/song_start/empty-start.json.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/song_start.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace {

const char* g_case = "";
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed in %s: %s (%s:%d)\n", g_case, #x, __FILE__, __LINE__); return 1; } } while (0)

std::size_t noteCount(const mg::Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_start_core_check, int argc, char** argv) {
    using namespace mg;
    g_case = "fixture";
    CHECK(argc >= 2);
    std::ifstream in(argv[1], std::ios::binary);
    CHECK(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    auto fixture = Json::parse(ss.str());
    CHECK(fixture.ok());
    auto brief = composer::parseBrief(fixture.value()["brief"].dump());
    CHECK(brief.ok());
    const std::string recorded = fixture.value()["sha256"].asString();

    g_case = "recorded_start";
    const Composition start = composer::songStartState(brief.value());
    CHECK(noteCount(start) == 0);
    CHECK(start.tracks.empty() && start.chords.empty() && start.motifs.empty());
    CHECK(start.sections.size() == 1 && start.sections[0].label == "song" && start.sections[0].bars == 11);
    CHECK(start.timeMap.meterAtBar(0).numerator == 3 && start.timeMap.meterAtBar(0).denominator == 4);
    CHECK(start.tempoDeclared && !start.keyDeclared);
    const std::string hash = composer::songStateHash(start);
    std::printf("empty-start hash %s (recorded %s)\n", hash.c_str(), recorded.c_str());
    CHECK(hash == recorded);
    CHECK(composer::checkSongStart(start, brief.value()).ok());

    g_case = "deterministic";
    CHECK(composer::songStateHash(composer::songStartState(brief.value())) == hash);

    g_case = "empty_brief_defaults";
    const Composition bare = composer::songStartState(composer::SongBrief{});
    CHECK(noteCount(bare) == 0 && bare.sections.empty() && bare.tracks.empty());
    CHECK(bare.timeMap.meterAtBar(0).numerator == 4 && bare.timeMap.meterAtBar(0).denominator == 4);
    CHECK(!bare.tempoDeclared && !bare.keyDeclared);

    g_case = "carried_notes";  // fail case: the initial state carries notes from a prior song
    Composition carried = start;
    Track lead;
    lead.name = "lead";
    Note n;
    n.start = 0;
    n.duration = 480;
    n.pitch = 60;
    n.velocity = 90;
    lead.notes.push_back(n);
    carried.tracks.push_back(lead);
    auto r1 = composer::checkSongStart(carried, brief.value());
    CHECK(!r1.ok() && r1.error().code == "composer.start.carried_notes");
    CHECK(r1.error().message.find("1 notes") != std::string::npos);
    CHECK(composer::songStateHash(carried) != recorded);

    g_case = "carried_material";
    Composition chords = start;
    ChordEvent ch;
    ch.start = 0;
    ch.duration = 1440;
    ch.symbol = "C";
    chords.chords.push_back(ch);
    auto r2 = composer::checkSongStart(chords, brief.value());
    CHECK(!r2.ok() && r2.error().code == "composer.start.carried_material");

    g_case = "structure";
    composer::SongBrief other = brief.value();
    other.tempo = 140.0;
    auto r3 = composer::checkSongStart(composer::songStartState(other), brief.value());
    CHECK(!r3.ok() && r3.error().code == "composer.start.structure");

    std::printf("song_start_check: OK (0 notes, hash matches the recorded empty-start hash, 3/3 planted states refused)\n");
    return 0;
}
