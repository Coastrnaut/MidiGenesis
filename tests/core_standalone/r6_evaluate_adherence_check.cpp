// MG-668 (R6-007) mcp.r6_evaluate_adherence: Qt-free check of the read-only MCP tool evaluate.adherence extended with
// the optional `plan` input (links mg_mcp, and through it only mg_core). On a project opened from the frozen plan item 004
// plan main-01: `plan` alone adds the per-field `instrument` report (all score_vs_plan fields pass, realised and
// shipped keys labelled); a plan with a planted TEMPO fails score_vs_plan.tempo with the signed margin; `brief` with
// `plan` adds plan_vs_brief; `brief` or `mgl` alone is the unchanged the album plan output (no `instrument`); both brief forms,
// unknown fields, nothing at all and a plan that does not load are refused; the revision is unchanged; the tool count
// equals the committed interop catalog (no second adherence tool). Usage: r6_evaluate_adherence_check <source dir>.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/tool_registry.h"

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

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    if (at != std::string::npos) text.replace(at, from.size(), to);
    return text;
}

int run(const fs::path& src) {
    const std::string plan = readFile(src / "tests/fixtures/r6/main/songs/main-01.mgl");
    CHECK(!plan.empty());
    // Tool count: unchanged against the committed interop catalog (one line per tool).
    {
        std::ifstream cat(src / "tests/fixtures/mcp/interop/tools.catalog.txt");
        std::size_t lines = 0;
        bool listed = false;
        for (std::string l; std::getline(cat, l);) {
            if (!l.empty()) ++lines;
            listed = listed || l.rfind("evaluate.adherence ", 0) == 0;
        }
        CHECK(listed && lines == mcp::builtinRegistry().size());
    }

    mgtest::McpWorkspaceFixture f({{"main-01.mgl", plan}});
    const auto o = f.open("main-01.mgl");
    const Json target = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});

    // plan alone: the instrument report, all score-vs-plan fields pass.
    Json a = target;
    a["plan"] = Json(plan);
    auto r = f.call("evaluate.adherence", a);
    CHECK(!r.isError);
    const Json& in = r.structured["instrument"];
    std::printf("plan only: outcome=%s realised=%s shipped=%s\n", in["outcome"].asString().c_str(), in["realised_key"]["key"].asString().c_str(),
                in["shipped"]["key"].asString().c_str());
    CHECK(in["schema"].asString() == "midigenesis.adherence_instrument/1" && in["outcome"].asString() == "pass");
    for (const char* fld : {"tempo", "metre", "key", "length", "sections", "chords"}) CHECK(in["score_vs_plan"][fld]["pass"].asBool());
    CHECK(in["plan_vs_brief"].isNull());
    CHECK(in["realised_key"]["evidence"].asString() == "notes_only" && in["shipped"]["label"].asString() == "shipped");
    CHECK(r.structured["revision"].asString() == o.revision && !r.structured["assessment"]["aesthetic_judgement"].asBool(true));

    // MG-3375: segments true lists the parts of the notes in the instrument report and leaves the rest of it as it is.
    CHECK(!in["chord_fit"].contains("segments"));
    Json sa = a;
    sa["segments"] = Json(true);
    auto rs = f.call("evaluate.adherence", sa);
    CHECK(!rs.isError && !rs.structured["instrument"]["chord_fit"]["segments"].asArray().empty());
    CHECK(rs.structured["instrument"]["score_vs_plan"].dump() == in["score_vs_plan"].dump());

    // Planted plan tempo: score_vs_plan.tempo fails with the signed margin (song 124, plan 132).
    Json t = target;
    t["plan"] = Json(replaced(plan, "TEMPO 124", "TEMPO 132"));
    auto rt = f.call("evaluate.adherence", t);
    CHECK(!rt.isError);
    CHECK(rt.structured["instrument"]["outcome"].asString() == "fail");
    CHECK(!rt.structured["instrument"]["score_vs_plan"]["tempo"]["pass"].asBool(true));
    CHECK(rt.structured["instrument"]["score_vs_plan"]["tempo"]["margin"].asDouble() == -8.0);
    CHECK(rt.structured["instrument"]["failed_fields"].asArray().size() == 1);

    // brief (brief/1 fields) with plan: plan_vs_brief appears; a brief key mismatch fails plan_vs_brief.key only.
    Json b = target;
    b["plan"] = Json(plan);
    b["brief"] = mgtest::args({{"tempo", Json(124)}, {"meter", Json("4/4")}, {"key", Json("D major")}});
    auto rb = f.call("evaluate.adherence", b);
    CHECK(!rb.isError);
    CHECK(rb.structured["instrument"]["plan_vs_brief"]["tempo"]["pass"].asBool());
    CHECK(!rb.structured["instrument"]["plan_vs_brief"]["key"]["pass"].asBool(true));
    CHECK(rb.structured["instrument"]["plan_vs_brief"]["key"]["margin"].asDouble() == -2.0);
    CHECK(rb.structured["instrument"]["plan_vs_brief"]["length"]["given"].asBool(true) == false);
    CHECK(rb.structured["adherence"]["prompt"].isObject());  // the Round 5 document is still there

    // brief or mgl alone: the album plan output, no instrument.
    Json legacy = target;
    legacy["mgl"] = Json(plan);
    auto rl = f.call("evaluate.adherence", legacy);
    CHECK(!rl.isError && rl.structured["instrument"].isNull() && rl.structured["adherence"]["source"].asString() == "mgl");

    // Refusals.
    CHECK(f.call("evaluate.adherence", target).isError);  // nothing
    Json both = b;
    both["mgl"] = Json(plan);
    CHECK(f.call("evaluate.adherence", both).isError);  // brief and mgl
    Json extra = a;
    extra["path"] = Json("C:/x.mid");
    CHECK(f.call("evaluate.adherence", extra).isError);  // unknown field
    Json badPlan = target;
    badPlan["plan"] = Json("MGL 1\nTEMPO fast\n");
    auto rp = f.call("evaluate.adherence", badPlan);
    CHECK(rp.isError && rp.text.find("adherence.plan.load") != std::string::npos);

    // Read only: the project revision is unchanged.
    auto summary = f.call("score.summary", target);
    CHECK(!summary.isError && summary.structured["revision"].asString() == o.revision);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_evaluate_adherence_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_evaluate_adherence_check <source dir>\n");
        return 2;
    }
    if (int rc = run(fs::path(argv[1]))) return rc;
    std::printf("r6_evaluate_adherence_check: OK\n");
    return 0;
}
