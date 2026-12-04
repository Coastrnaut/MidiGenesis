// MG-195 test helper (not shipped): runs the export.musicxml MCP tool on a few original fixture plans in a temporary workspace
// (export granted, as the user would at launch) and writes each returned MusicXML document into the directory given as argv[1]
// so that tests/cmake/mcp_musicxml_xsd_test.cmake can validate it against the vendored MusicXML 4.0 XSD. The MCP server itself
// never writes files; this helper only stands in for the user saving the returned content.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>

#include "../support/mcp_workspace_fixture.h"

namespace {

const char* kPlans[][2] = {
    {"trio", R"(MGL 1
COMPOSITION "Export trio"
TEMPO 96
KEY G_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { G | C | D | G }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER G1..G2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)"},
    {"waltz", R"(MGL 1
COMPOSITION "Small waltz"
TEMPO 132
KEY D_MINOR
METER 3/4
SECTION A 8 BARS
HARMONY { i | iv | V | i }
TRACK PIANO { ROLE piano; ENGINE comp_block }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)"},
    // Research mismatch item 10: tempo changes after bar 1 and a key change are written and must stay XSD-valid.
    {"changes", R"(MGL 1
COMPOSITION "Tempo and key changes"
TEMPO 100
TEMPO 120 AT BAR 3
TEMPO 90 AT BAR 5 BEAT 2
KEY C_MAJOR
METER 4/4
SECTION A 8 BARS
HARMONY { C | F | G | C | Eb | Ab | Bb | Eb; MODULATE Eb_MAJOR AT BAR 5 }
TRACK PIANO { ROLE piano; ENGINE comp_block }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)"},
    {"bass", nullptr},
};

}  // namespace

MG_TEST_MAIN_ARGS(mcp_export_dump, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mcp_export_dump OUTDIR\n");
        return 2;
    }
    try {
        const std::filesystem::path out(argv[1]);
        std::filesystem::create_directories(out);
        int written = 0;
        for (const auto& p : kPlans) {
            const std::string name = p[0];
            mgtest::McpWorkspaceFixture f({{name + ".mgl", p[1] ? p[1] : mgtest::kSmallPlan}});
            f.setExportAllowed(true);
            const auto o = f.open(name + ".mgl");
            auto r = f.call("export.musicxml", mgtest::args({{"session_id", mg::Json(o.session)}, {"project_id", mg::Json(o.project)}}));
            if (r.isError) {
                std::fprintf(stderr, "export.musicxml failed for %s: %s\n", name.c_str(), r.text.c_str());
                return 1;
            }
            std::ofstream(out / (name + ".musicxml"), std::ios::binary) << r.structured["xml"].asString();
            ++written;
        }
        std::printf("mcp_export_dump: %d documents\n", written);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_export_dump: %s\n", e.what());
        return 1;
    }
}
