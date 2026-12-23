// MG-4160 mcp.mg4160.rest: the MCP tool melody.apply_motif reads R (as plan text writes a rest) and r as the same rest, and the
// two candidates have the same notes; a name that is no pitch and no rest is still refused. Planted fault: without the R
// mapping in the tool, R is refused with mcp.melody.bad_pitch and this check fails (specs/4160-*).
#include "mcp_workspace_fixture.h"
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/ast.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;

const char* kSong = R"(MGL 1
COMPOSITION "Rest spelling"
TEMPO 120
KEY D_MINOR
SECTION A 4 BARS
HARMONY { Dm | Bb | F | C }
THEME MAIN { MOTIF D5 F5 A5 G5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK MEL { ROLE lead; THEME MAIN }
)";

Json motif(const std::string& second) {
    Json m = Json::array();
    for (const std::string& p : std::vector<std::string>{"D5", second, "A5", "G5"}) m.push(Json(p));
    return m;
}
}  // namespace

MG_TEST_MAIN(mg4160_mcp_rest_check) {
    mgtest::McpWorkspaceFixture f({{"song.mgl", kSong}});
    const auto o = f.open("song.mgl");
    mcp::Session* s = f.ws()->session(o.session);
    CHECK(s);
    Json rhythm = Json::array();
    for (int i = 0; i < 4; ++i) rhythm.push(Json("1/4"));
    const auto call = [&](const std::string& second) {
        return f.call("melody.apply_motif", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)},
                                                  {"base_revision", Json(o.revision)}, {"theme", Json("MAIN")},
                                                  {"motif", motif(second)}, {"rhythm", rhythm}}));
    };
    const auto upper = call("R");
    if (upper.isError) std::fprintf(stderr, "R: %s\n", upper.text.c_str());
    CHECK(!upper.isError);
    const auto lower = call("r");
    CHECK(!lower.isError);
    const auto& a = s->candidates.at(upper.structured["candidate_id"].asString()).project;
    const auto& b = s->candidates.at(lower.structured["candidate_id"].asString()).project;
    CHECK(a.plan.themes.size() == 1 && a.plan.themes[0].motif.size() == 4 && a.plan.themes[0].motif[1] == mgl::kRest);
    CHECK(a.plan.themes[0].motif == b.plan.themes[0].motif);
    CHECK(a.score.tracks.size() == b.score.tracks.size());
    for (std::size_t i = 0; i < a.score.tracks.size(); ++i) CHECK(a.score.tracks[i].notes == b.score.tracks[i].notes);
    const auto bad = call("x");
    CHECK(bad.isError && bad.text.find("mcp.melody.bad_pitch") != std::string::npos);
    std::printf("mg4160_mcp_rest_check: OK\n");
    return 0;
}
