// MG-2632 (extends MG-668, AC-2) backlog.r8_359.ac02: the omitted-target baseline of the adherence instrument, through
// `studio adherence --baseline` (mg_studio_cli, in process) and MCP evaluate.adherence `baseline: true` (mg_mcp).
// Song and plan main-01 (KEY C_MAJOR, TEMPO 124, METER 4/4) with brief sidecar main-01 (124, 4/4, C major):
//  - metre and key targets equal the product defaults (4/4, C major) and are marked target_is_default; tempo 124 is not;
//  - attainment counts every given field and the passes, and apart from them those beyond the defaults (11/11, 7/7);
//  - a plan with METER 3/4 has a metre target that is not the default (counted beyond the default);
//  - without the flag there is no baseline and the report equals the flagged report without it (outcome, failed_fields
//    unchanged); the MCP baseline equals the CLI baseline. Planted fault: no baseline (MG-668 behaviour) fails.
// Usage: adherence_baseline_check <source dir> <scratch dir>. Prints "adherence_baseline_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace st = mg::studio;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

struct Ran {
    int code = -1;
    Json env;
};

Ran adherence(const std::vector<std::string>& extra) {
    std::vector<std::string> args = {"studio", "adherence"};
    args.insert(args.end(), extra.begin(), extra.end());
    for (const char* a : {"--clock", "2026-01-01T00:00:00Z", "--seed", "1", "--json"}) args.push_back(a);
    std::ostringstream out, err;
    std::istringstream in;
    st::Host h;
    h.program = "adherence_baseline_check";
    Ran r;
    r.code = st::run(args, h, out, err, in, st::builtinRegistry());
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    if (r.code != 0) std::fprintf(stderr, "exit %d: %s %s\n", r.code, out.str().c_str(), err.str().c_str());
    return r;
}

const Json* entry(const Json& baseline, const std::string& part, const std::string& field) {
    for (const Json& e : baseline["fields"].asArray())
        if (e["part"].asString() == part && e["field"].asString() == field) return &e;
    return nullptr;
}

int run(const fs::path& src, const fs::path& scratch) {
    const fs::path plan = src / "tests/fixtures/r6/main/songs/main-01.mgl";
    const fs::path brief = src / "tests/fixtures/r6/main/sidecars/main-01.targets.json";
    const std::string p = plan.string(), b = brief.string();

    // Without the flag (MG-668 behaviour) and with it.
    const Ran plain = adherence({"--brief", b, "--plan", p, "--score", p});
    const Ran flagged = adherence({"--brief", b, "--plan", p, "--score", p, "--baseline"});
    CHECK(plain.code == 0 && flagged.code == 0);
    const Json& r0 = plain.env["result"];
    const Json& r1 = flagged.env["result"];
    CHECK(!r0.contains("baseline"));
    CHECK(r1.contains("baseline"));  // planted fault: an absent baseline fails here
    Json stripped = r1;
    stripped.mutObject().erase("baseline");
    CHECK(stripped.dump() == r0.dump());
    CHECK(r1["outcome"].asString() == "pass" && r1["failed_fields"].dump() == r0["failed_fields"].dump());

    const Json& bl = r1["baseline"];
    CHECK(bl["defaults"]["tempo"].asDouble() == 120.0 && bl["defaults"]["metre"].asString() == "4/4" &&
          bl["defaults"]["key"].asString() == "C major");
    CHECK(!bl["note"].asString().empty());
    for (const char* part : {"plan_vs_brief", "score_vs_plan"}) {
        const Json* t = entry(bl, part, "tempo");
        const Json* m = entry(bl, part, "metre");
        const Json* k = entry(bl, part, "key");
        CHECK(t && m && k);
        CHECK(!(*t)["target_is_default"].asBool(true) && (*t)["requested"].asString() == "124");
        CHECK((*m)["target_is_default"].asBool() && (*m)["requested"].asString() == "4/4" && (*m)["pass"].asBool());
        CHECK((*k)["target_is_default"].asBool() && (*k)["requested"].asString() == "C major");
    }
    CHECK(bl["fields"].asArray().size() == 6);
    // Counts from the report itself: every given field, and the four default-valued ones apart.
    int given = 0, passed = 0;
    for (const char* part : {"plan_vs_brief", "score_vs_plan"})
        for (const auto& [name, f] : r1[part].asObject())
            if (f["given"].asBool()) {
                ++given;
                if (f["pass"].isBool() && f["pass"].asBool()) ++passed;
            }
    const Json& at = bl["attainment"];
    std::printf("attainment: given=%d passed=%d beyond=%d/%d\n", static_cast<int>(at["given"].asDouble()),
                static_cast<int>(at["passed"].asDouble()), static_cast<int>(at["passed_beyond_default"].asDouble()),
                static_cast<int>(at["given_beyond_default"].asDouble()));
    CHECK(at["given"].asDouble() == given && at["passed"].asDouble() == passed);
    CHECK(at["given_beyond_default"].asDouble() == given - 4 && at["passed_beyond_default"].asDouble() == passed - 4);

    // A plan in 3/4: the metre target is no longer the default and is counted beyond it.
    {
        std::string text = readFile(plan);
        const auto at34 = text.find("METER 4/4");
        CHECK(at34 != std::string::npos);
        text.replace(at34, 9, "METER 3/4");
        fs::create_directories(scratch);
        const fs::path p34 = scratch / "main-01-34.mgl";
        std::ofstream(p34, std::ios::binary) << text;
        const Ran r = adherence({"--plan", p34.string(), "--score", p34.string(), "--baseline"});
        CHECK(r.code == 0);
        const Json* m = entry(r.env["result"]["baseline"], "score_vs_plan", "metre");
        CHECK(m && !(*m)["target_is_default"].asBool(true) && (*m)["requested"].asString() == "3/4");
        CHECK(entry(r.env["result"]["baseline"], "plan_vs_brief", "metre") == nullptr);  // no brief: score_vs_plan only
    }

    // MCP: baseline true adds instrument.baseline equal to the CLI's; absent, nothing is added.
    {
        mgtest::McpWorkspaceFixture f({{"main-01.mgl", readFile(plan)}});
        const auto o = f.open("main-01.mgl");
        Json a = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
        a["plan"] = Json(readFile(plan));
        auto r0m = f.call("evaluate.adherence", a);
        CHECK(!r0m.isError && !r0m.structured["instrument"].contains("baseline"));
        a["baseline"] = Json(true);
        auto r1m = f.call("evaluate.adherence", a);
        CHECK(!r1m.isError && r1m.structured["instrument"].contains("baseline"));
        const Ran cli = adherence({"--plan", p, "--score", p, "--baseline"});
        CHECK(cli.code == 0);
        CHECK(r1m.structured["instrument"]["baseline"].dump() == cli.env["result"]["baseline"].dump());
        CHECK(r1m.structured["revision"].asString() == o.revision);
    }
    std::printf("adherence_baseline_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(adherence_baseline_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: adherence_baseline_check <source dir> <scratch dir>\n");
        return 2;
    }
    return run(fs::path(argv[1]), fs::path(argv[2]));
}
