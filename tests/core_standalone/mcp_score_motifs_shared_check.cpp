// MG-2045 mcp.score_motifs_shared (Qt-free): MCP `score.motifs` on a planted workspace song returns `shared` equal to
// the core list analysis::findSharedMotifs of the same compiled song, beside its unchanged paged items and themes; the
// planted song plays one theme on two parts, so the list is not empty. Read only; the temporary workspace is removed.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "mcp_workspace_fixture.h"
#include "midigenesis/analysis/shared_motifs.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

const char* kSong = R"MGL(MGL 1
COMPOSITION "Shared hook"
KEY C_MAJOR
TEMPO 110
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK ECHO { ROLE PAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
)MGL";

}  // namespace

MG_TEST_MAIN(mcp_score_motifs_shared_check) {
    using namespace mg;
    auto parsed = mgl::parseAny(kSong);
    CHECK(parsed.ok());
    auto compiled = mgl::compile(*parsed.document);
    CHECK(compiled.ok());
    const Json core = analysis::sharedMotifsJson(analysis::findSharedMotifs(*compiled.composition));
    CHECK(!core.asArray().empty());

    mgtest::McpWorkspaceFixture f({{"song.mgl", kSong}});
    const auto o = f.open("song.mgl");
    const auto r = f.call("score.motifs", mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}));
    CHECK(!r.isError);
    CHECK(r.structured.contains("items") && r.structured.contains("themes") && r.structured.contains("themes_truncated"));
    CHECK(r.structured.contains("shared") && r.structured.contains("shared_truncated"));
    CHECK(r.structured["shared"].dump() == core.dump());
    CHECK(r.structured["shared_truncated"].asBool(true) == false);
    std::printf("mcp_score_motifs_shared_check: %zu shared entries equal the core list\n", core.asArray().size());
    std::printf("mcp_score_motifs_shared_check: OK\n");
    return 0;
}
