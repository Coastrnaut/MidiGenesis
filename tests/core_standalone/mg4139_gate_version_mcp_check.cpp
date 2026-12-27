// MG-4139 (lead ruling 2026-12-22) Qt-free check: the MCP tools that give a hard gate verdict name the range check
// version that gave it, beside the verdict. evaluate.gate gives range_check_version beside passed; evolve.search
// (stored), evolve.rank (ranked) give gate_range_check_version beside gate_passed; evolve.refine gives
// best_gate_range_check_version beside best_gate_passed. Fields are added, none renamed or removed. Each case also
// feeds its planted fault (the answer without the version) through the same reader and checks that it is refused.
// Offline, in memory; no provider.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/analysis.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {
using mg::Json;
using mg::JsonArray;
using mgtest::args;

// A cello (PROGRAM 42) in the bass role down to E1: range check 2 fails it.
const char* kCello = R"(MGL 1
COMPOSITION "Cello Bass Floor"
TEMPO 90
KEY D_MINOR
METER 4/4
SECTION VERSE 2 BARS { TYPE verse }
HARMONY { Dm | Bb }
THEME LOW { MOTIF E1 F1 A1 D2; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK BASS { ROLE bass; THEME LOW; PROGRAM 42 }
)";

const char* kDuo = R"(MGL 1
COMPOSITION "Duo study"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch; REGISTER C4..C6 }
)";

// The reader: an answer names its verdict's version when it has the verdict and the version equals the gate's.
bool named(const Json& o, const char* verdict, const char* version) {
    return o.isObject() && o.contains(verdict) && o.contains(version) && o[version].asInt() == mg::analysis::kRangeCheckVersion;
}
// The planted fault: the same answer without the version must be refused by the reader.
bool plantedRefused(Json o, const char* verdict, const char* version) {
    o.mutObject().erase(version);
    return !named(o, verdict, version);
}

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }
Json objectives() { return Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}})}); }

int gate() {
    mgtest::McpWorkspaceFixture f({{"cello.mgl", kCello}});
    const auto o = f.open("cello.mgl");
    const auto g = f.call("evaluate.gate", target(o));
    CHECK_MSG(!g.isError, g.text);
    const Json& s = g.structured;
    CHECK_MSG(!s["passed"].asBool(true) && named(s, "passed", "range_check_version"), s.dump());
    bool range = false;
    for (const auto& d : s["diagnostics"].asArray()) range = range || d["code"].asString() == "gate.range";
    CHECK_MSG(range, s.dump());
    CHECK_MSG(plantedRefused(s, "passed", "range_check_version"), "an answer without the version was accepted");
    return 0;
}

int evolve() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    f.setToolBudget(std::chrono::minutes(10));
    const auto o = f.open("duo.mgl");
    Json sa = target(o);
    sa["base_revision"] = Json(o.revision);
    sa["genes"] = Json(JsonArray{args({{"track", Json("LEAD")}, {"section", Json("B")},
                                       {"strategies", Json(JsonArray{Json("contour_arch"), Json("contour_wave")})}})});
    sa["objectives"] = objectives();
    sa["population"] = Json(2);
    sa["generations"] = Json(1);
    sa["max_evaluations"] = Json(4);
    sa["keep"] = Json(1);
    sa["seed"] = Json(7);
    const auto s = f.call("evolve.search", sa);
    CHECK_MSG(!s.isError, s.text);
    const auto& stored = s.structured["stored"].asArray();
    CHECK_MSG(!stored.empty(), s.structured.dump());
    JsonArray cands;
    for (const auto& st : stored) {
        CHECK_MSG(named(st, "gate_passed", "gate_range_check_version"), st.dump());
        CHECK_MSG(plantedRefused(st, "gate_passed", "gate_range_check_version"), "stored: an entry without the version was accepted");
        cands.emplace_back(st["candidate_id"]);
    }
    Json ra = target(o);
    ra["candidates"] = Json(cands);
    ra["objectives"] = objectives();
    const auto r = f.call("evolve.rank", ra);
    CHECK_MSG(!r.isError, r.text);
    const auto& ranked = r.structured["ranked"].asArray();
    CHECK_MSG(!ranked.empty(), r.structured.dump());
    for (const auto& e : ranked) {
        CHECK_MSG(named(e, "gate_passed", "gate_range_check_version"), e.dump());
        CHECK_MSG(plantedRefused(e, "gate_passed", "gate_range_check_version"), "ranked: an entry without the version was accepted");
    }
    Json fa = target(o);
    fa["method"] = Json("hill_climb");
    fa["objectives"] = objectives();
    fa["iterations"] = Json(4);
    fa["seed"] = Json(3);
    const auto rf = f.call("evolve.refine", fa);
    CHECK_MSG(!rf.isError, rf.text);
    CHECK_MSG(named(rf.structured, "best_gate_passed", "best_gate_range_check_version"), rf.structured.dump());
    CHECK_MSG(plantedRefused(rf.structured, "best_gate_passed", "best_gate_range_check_version"), "refine: an answer without the version was accepted");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4139_gate_version_mcp_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int rc = 1;
    if (name == "gate") rc = gate();
    else if (name == "evolve") rc = evolve();
    else CHECK_MSG(false, "unknown case " + name);
    if (rc != 0) return 1;
    std::printf("mg4139_gate_version_mcp_check %s: OK\n", name.c_str());
    return 0;
}
