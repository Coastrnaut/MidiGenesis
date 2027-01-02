// MG-3351 (mcp.protected_track_mix): the MCP plan tool arrangement.apply never changes a locked part's mute or program: each
// is refused (mcp.workspace.transaction_refused, mgl.tx.locked_track), no candidate is made and the project revision
// is unchanged; the same changes on an unlocked part succeed. Qt-free; temporary workspace root.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "mcp_workspace_fixture.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using mg::Json;
using mgtest::args;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

const char* kDuo = R"(MGL 1
COMPOSITION "Duo study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
HARMONY main { i | iv | V | i }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
)";
}  // namespace

MG_TEST_MAIN(protected_track_mix_mcp_check) {
    int refusedCount = 0, acceptedCount = 0;
    for (const char* field : {"mute", "program"}) {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        auto& proj = f.ws()->session(o.session)->open.at(o.project);
        for (auto& t : proj.project.score.tracks)
            if (t.name == "LEAD") t.locked = true;
        proj.revision = mg::mgl::revisionOf(proj.project);
        const std::string before = proj.revision;
        const Json value = std::string(field) == "mute" ? Json(true) : Json(33);
        auto arrange = [&](const std::string& track, const std::string& base) {
            Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(base)}});
            Json change = args({{"track", Json(track)}});
            change[field] = value;
            a["changes"] = Json(mg::JsonArray{change});
            return f.call("arrangement.apply", a);
        };
        const auto candidates = [&] { return f.call("candidate.list", args({{"session_id", Json(o.session)}})).structured["candidates"].size(); };
        const std::size_t none = candidates();
        const auto locked = arrange("LEAD", before);
        const bool lockedRefused = locked.isError && contains(locked.text, "mcp.workspace.transaction_refused") &&
                                   contains(locked.text, "mgl.tx.locked_track") && !locked.structured.contains("candidate_id") &&
                                   proj.revision == before && none == 0 && candidates() == 0;
        if (lockedRefused) ++refusedCount;
        else std::printf("FAIL %s on the locked LEAD: %s\n", field, locked.text.c_str());
        const auto open = arrange("BASS", before);
        if (!open.isError && candidates() == 1) ++acceptedCount;
        else std::printf("FAIL %s on the unlocked BASS: %s\n", field, open.text.c_str());
    }
    check(refusedCount == 2, "2 refusals on the locked part (" + std::to_string(refusedCount) + ")");
    check(acceptedCount == 2, "2 acceptances on the unlocked part (" + std::to_string(acceptedCount) + ")");
    if (failures) {
        std::printf("protected_track_mix_mcp_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("protected_track_mix_mcp_check: OK\n");
    return 0;
}
