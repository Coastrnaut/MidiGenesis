// MG-2502: every theme of a song is listed as checked or skipped, with the reason (arrange::buildThemeCheck, and evaluate.diagnose with
// motif_check). The song of the spec: A placed twice, B (written as A backwards) placed once, C never placed, "ghost" only on a note.
// Then an unknown relation counted by its reason, two themes with one id, themes too short to call derived, an empty song, the reply of the
// MCP tool with and without motif_check, and the time on 200 bars. Usage: mg2502_theme_check_check; prints "mg2502_theme_check_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/arrange/motif_lane.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

const MotifDef kA{"A", {0, 2, 1, 4}, {480, 480, 240, 960}, "written"};
const MotifDef kBackwards{"B", {4, 1, 2, 0}, {960, 240, 480, 480}, ""};

Composition songOf(std::vector<MotifDef> motifs) {
    Composition c;
    c.key = {0, "major"};
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    c.tracks.push_back(t);
    c.motifs = std::move(motifs);
    return c;
}

// The notes of `m` from C5 in C major, tagged with its id.
void place(Composition& c, const MotifDef& m, Tick at, const std::string& tag) {
    static const int major[] = {0, 2, 4, 5, 7, 9, 11};
    for (std::size_t i = 0; i < m.degrees.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = m.durations[i];
        n.pitch = 72 + 12 * (m.degrees[i] / 7) + major[m.degrees[i] % 7];
        n.motifId = tag;
        c.tracks[0].notes.push_back(n);
        at += m.durations[i];
    }
}

// One line per theme: id | checked or skipped | occurrences | known | unknown by reason | skip reason | source, relation, also | lineage
std::string text(const arrange::ThemeCheck& t) {
    std::string out;
    for (const auto& e : t.entries) {
        out += e.id + "|" + (e.checked ? "checked" : "skipped") + "|" + std::to_string(e.occurrences) + "|" + std::to_string(e.known) + "|";
        for (const auto& [reason, count] : e.unknownByReason) out += reason + " " + std::to_string(count) + ";";
        out += "|" + e.skipReason + "|";
        if (e.derived) out += e.source + ", " + e.relation;
        for (const auto& also : e.alsoMatches) out += ", also " + also;
        out += "|" + e.lineage + "\n";
    }
    std::printf("%s%s\n", out.c_str(), t.note.c_str());
    return out;
}

int core() {
    Composition song = songOf({kA, kBackwards, {"C", {0, 6, 3}, {480, 480, 480}, ""}});
    place(song, kA, 0, "A");
    place(song, kA, 1920 * 4, "A");
    place(song, kBackwards, 1920 * 8, "B");
    place(song, {"", {0}, {480}, ""}, 1920 * 12, "ghost");
    const Composition before = song;
    CHECK(text(arrange::buildThemeCheck(song)) ==
          "A|checked|2|2||||written\n"
          "B|checked|1|1|||A, retrograde|\n"
          "C|skipped|0|0||no tagged notes||\n"
          "ghost|skipped|1|0||motif not stored||\n");
    CHECK(song.motifs == before.motifs && song.tracks[0].notes == before.tracks[0].notes);

    // Every occurrence unknown: still checked. One with a wrong pitch, two with a wrong rhythm.
    Composition altered = songOf({kA});
    place(altered, {"", {0, 2, 1, 5}, {480, 480, 240, 960}, ""}, 0, "A");
    for (const Tick at : {1920 * 4, 1920 * 8}) place(altered, {"", {0, 2, 1, 4}, {480, 240, 240, 960}, ""}, at, "A");
    CHECK(text(arrange::buildThemeCheck(altered)) ==
          "A|checked|3|0|pitches do not match a supported transformation 1;rhythm does not match a supported transformation 2;|||written\n");

    // Two themes with one id: the notes belong to the first one. A copy is derived too, and every other source is named.
    Composition twice = songOf({kA, {"A", kA.degrees, kA.durations, "again"}, {"copy", kA.degrees, kA.durations, ""}});
    place(twice, kA, 0, "A");
    CHECK(text(arrange::buildThemeCheck(twice)) ==
          "A|checked|1|1||||written\n"
          "A|skipped|0|0||an earlier theme has this id|A, original|again\n"
          "copy|skipped|0|0||no tagged notes|A, original, also A|\n");

    // Short themes: the first one and the first two notes of A say nothing, the first three do; two notes against two do.
    const Composition brief = songOf({kA, {"one", {0}, {480}, ""}, {"two", {0, 2}, {480, 480}, ""}, {"three", {0, 2, 1}, {480, 480, 240}, ""}, {"pair", {1, 3}, {480, 480}, ""}});
    CHECK(text(arrange::buildThemeCheck(brief)) ==
          "A|skipped|0|0||no tagged notes||written\n"
          "one|skipped|0|0||no tagged notes||\n"
          "two|skipped|0|0||no tagged notes||\n"
          "three|skipped|0|0||no tagged notes|A, fragment (first 3 of 4 notes), original|\n"
          "pair|skipped|0|0||no tagged notes|two, transposed up 1 scale steps (also matches: retrograde inversion)|\n");

    const auto none = arrange::buildThemeCheck(songOf({}));
    CHECK(none.entries.empty() && none.note == "No stored motifs" && arrange::buildThemeCheck(song).note.empty());
    return 0;
}

int tool() {
    const std::string plan = "MGL 1\nKEY C_MAJOR\nSECTION A 4 BARS\nHARMONY h { C | G | C | G }\n"
                             "THEME T { MOTIF E4 D4 C4; RHYTHM 1/2 1/2 1/1 }\nTRACK L { ROLE LEAD; THEME T }\n";
    mgtest::McpWorkspaceFixture f({{"song.mgl", plan}});
    const auto o = f.open("song.mgl");
    Json a = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"metric", Json("melody.stepwise_ratio")}});
    const auto plain = f.call("evaluate.diagnose", a);
    if (plain.isError) std::fprintf(stderr, "%s\n", plain.structured.dump().c_str());
    CHECK(!plain.isError && !plain.structured.contains("motif_check"));
    a["motif_check"] = Json(false);
    CHECK(f.call("evaluate.diagnose", a).structured.dump() == plain.structured.dump());
    a["motif_check"] = Json(true);
    const auto asked = f.call("evaluate.diagnose", a);
    CHECK(!asked.isError);
    std::printf("%s\n", asked.structured["motif_check"].dump().c_str());
    const Json& entries = asked.structured["motif_check"]["entries"];
    CHECK(entries.isArray() && entries.asArray().size() == 1);
    CHECK(entries.asArray()[0]["status"].asString() == "checked" && entries.asArray()[0]["occurrences"].asInt() > 0);
    CHECK(entries.asArray()[0]["stored"].asBool() && !entries.asArray()[0]["derived"].asBool(true) && !entries.asArray()[0].contains("skip_reason"));
    Json rest = asked.structured;
    rest.mutObject().erase("motif_check");
    CHECK(rest.dump() == plain.structured.dump());
    return 0;
}

// SC-004: 200 bars, 20 themes; the best of five, so a busy machine doesn't count.
int duration() {
    std::vector<MotifDef> themes;
    for (int i = 0; i < 20; ++i) themes.push_back({"theme" + std::to_string(i), {0, i % 7, (i / 7) + 1, 4}, {480, 480, 480, 480}, ""});
    Composition song = songOf(themes);
    for (int bar = 0; bar < 200; ++bar) place(song, themes[static_cast<std::size_t>(bar % 20)], bar * Tick{1920}, themes[static_cast<std::size_t>(bar % 20)].id);
    double best = 1e9;
    for (int run = 0; run < 5; ++run) {
        const auto from = std::chrono::steady_clock::now();
        CHECK(arrange::buildThemeCheck(song).entries.size() == 20);
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
    }
    std::printf("200 bars, 20 themes: %.2f ms\n", best);
    CHECK(best < 50);
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg2502_theme_check_check) {
    if (core() || tool() || duration()) return 1;
    std::printf("mg2502_theme_check_check: OK\n");
    return 0;
}
