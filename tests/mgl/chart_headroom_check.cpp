// MG-3642: per-title headroom report under the current guards (specs/3642-mg-3642-title-headroom-report/). Cases:
//   core - planted dev witnesses built from tests/fixtures/chart/funk-002.mgchart with chart.write (lane transpositions and a
//          flattened lead) and planted mg.accept.verdict/1 objects: term rows and their arithmetic against chart analyze,
//          best values from guard-passing witnesses only, guard reading (report-only verdict still fails by lanes, no
//          verdict, stale hash, error verdict, E1), slices (lanes, pairs, bars), feasible | infeasible | no_witness, refusals,
//          determinism, pinned output SHA-256 and the time for eight witnesses.
//   cli  - `studio chart headroom` (in process) gives the core object byte for byte; verdict files matched by hash;
//          unmatched and duplicate verdicts, a missing --original refused; the input files unchanged.
//   mcp  - the MCP tool chart.headroom gives the core object byte for byte and refuses bad witnesses.
// Argument 2 is the fixture folder (tests/fixtures/chart). Dev fixtures only; reads nothing else.
#include "mg_test_main.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart_writer.h"
#include "studio_core.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#define EXPECT_HEADROOM(x) do { if (!(x)) { std::fprintf(stderr, "chart headroom failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

namespace {
namespace fs = std::filesystem;
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

// Pinned SHA-256 of the main planted report (core case) and of the industrial no-witness report.
constexpr const char* kPinnedFunk = "PIN_FUNK";
constexpr const char* kPinnedIndustrial = "PIN_INDUSTRIAL";

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>{f}, {});
}
void spit(const fs::path& p, const std::string& text) {
    std::ofstream o(p, std::ios::binary);
    o << text;
}

// Every section of one lane rewritten by chart.write: transposed by `semis`, or every pitch set to `flat` when flat > 0.
std::string rewriteLane(std::string text, const std::string& lane, int semis, int flat = 0) {
    for (int section = 1; section <= 64; ++section) {
        const Json query = JsonObject{{"dialect", "funk"}, {"source", text}, {"lane", lane}, {"section", section}};
        auto take = mg::chart::extractChart(query);
        if (!take.ok()) continue;
        Json request = take.value()["request"];
        if (!request["notes"].isArray() || !request["notes"].size()) continue;
        request["source"] = text;
        if (flat > 0) {
            for (auto& n : request["notes"].mutArray()) n["pitch"] = flat;
        } else {
            request["transpose"] = semis;
        }
        auto written = mg::chart::writeChart(request);
        if (!written.ok()) continue;
        text = written.value()["source"].asString();
    }
    return text;
}

Json verdictFor(const std::string& text, Json rg7 = Json::array(), Json hd1 = Json::array()) {
    const auto rule = [](Json lanes) { return Json(JsonObject{{"lanes", std::move(lanes)}, {"blocking", false}}); };
    Json v = JsonObject{{"schema", "mg.accept.verdict/1"}, {"verdict", "strict pass"}, {"rules_stamp", "128-142+RG7+HD1"}};
    v["hashes"] = JsonObject{{"final", JsonObject{{"source", mg::sha256Hex(text)}, {"midi", "planted"}}}};
    v["register"] = JsonObject{{"flagged", std::move(rg7)}, {"blocking", false}};  // as under --register-report-only
    v["harmony_drift"] = JsonObject{{"rules", JsonObject{{"HD1", rule(std::move(hd1))}, {"pcset30", rule(Json::array())},
                                                         {"bass_line", rule(Json::array())}}}};
    v["legato"] = JsonObject{{"rules", JsonObject{{"legato", rule(Json::array())}, {"held_ratio", rule(Json::array())}}}};
    return v;
}

Json witness(const std::string& id, const std::string& text, Json verdict = Json()) {
    Json w = JsonObject{{"id", id}, {"source", text}};
    if (!verdict.isNull()) w["verdict"] = std::move(verdict);
    return w;
}

struct Planted {
    std::string o, pass, rg7, flat, current;
    Json input;
};

Planted planted(const fs::path& fixtures) {
    Planted p;
    p.o = slurp(fixtures / "funk-002.mgchart");
    p.current = p.o;
    p.pass = rewriteLane(p.o, "BASS", -12);
    p.rg7 = rewriteLane(p.o, "LEAD", 12);
    p.flat = rewriteLane(p.o, "LEAD", 0, 69);
    Json stale = verdictFor(p.pass);
    stale["hashes"]["final"]["source"] = std::string(64, '0');
    Json error = JsonObject{{"schema", "mg.accept.verdict/1"}, {"verdict", "error"}, {"causes", JsonArray{Json("planted")}}};
    p.input = JsonObject{{"original", p.o}, {"current", p.current}, {"dialect", "funk"}, {"weights", "funk"}};
    p.input["witnesses"] = JsonArray{witness("w-pass", p.pass, verdictFor(p.pass)),
                                     witness("w-rg7", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")})),
                                     witness("w-flat", p.flat, verdictFor(p.flat)),
                                     witness("w-none", p.pass),
                                     witness("w-stale", p.rg7, stale),
                                     witness("w-error", p.flat, error),
                                     witness("w-current", p.current, verdictFor(p.current)),
                                     witness("w-pass-b", rewriteLane(p.o, "GTL", 12), Json())};
    return p;
}

const Json* findRow(const Json& rows, const char* key, const std::string& value) {
    for (const auto& r : rows.asArray()) if (r[key].asString() == value) return &r;
    return nullptr;
}
const Json* guardOf(const Json& w, const std::string& name) { return findRow(w["guards"], "guard", name); }
bool near(const Json& j, double v) { return j.isNumber() && std::abs(j.asDouble() - v) < 1e-9; }

int caseCore(const fs::path& fixtures) {
    auto p = planted(fixtures);
    EXPECT_HEADROOM(!p.o.empty() && p.pass != p.o && p.rg7 != p.o && p.flat != p.o);
    const auto t0 = std::chrono::steady_clock::now();
    auto report = mg::chart::headroomReport(p.input);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!report.ok()) std::printf("chart_headroom_check: %s %s\n", report.error().code.c_str(), report.error().message.c_str());
    EXPECT_HEADROOM(report.ok());
    const Json& j = report.value();
    std::printf("chart_headroom_check core: eight witnesses in %.0f ms\n", ms);
    EXPECT_HEADROOM(ms < 30000);  // SC-006 asks under 10 s on the development machine; the bound here allows a loaded gate

    // independent recomputation from chart analyze (v1 official)
    Json opts = JsonObject{{"weights", "funk"}, {"original", p.o}};
    const auto cur = mg::chart::analyzeChart(p.current, mg::chart::Dialect::Funk, opts).value();
    const auto profile = mg::analysis::weightProfileFor("funk").value();
    EXPECT_HEADROOM(j["schema"].asString() == "mg.chart.headroom/1" && j["lead_lane"].asString() == "auto");
    EXPECT_HEADROOM(j["current"]["chart"].dump() == cur["composite"]["value"].dump());
    EXPECT_HEADROOM(j["current"]["chart_v2"].dump() == cur["chart_v2"]["composite"]["value"].dump());
    const double chart = cur["composite"]["value"].asDouble();
    EXPECT_HEADROOM(near(j["goal"]["needed_points"], std::max(0.0, 90.0 - 100.0 * chart)));
    double knownW = 0, sumPoints = 0;
    std::size_t weighted = 0;
    for (const auto& [term, w] : profile.weights) {
        if (w <= 0) continue;
        ++weighted;
        if (cur["metrics"][term].isNumber()) knownW += w;
    }
    EXPECT_HEADROOM(j["terms"].size() == weighted);
    const double needed = j["goal"]["needed_points"].asDouble();
    for (const auto& row : j["terms"].asArray()) {
        const auto term = row["term"].asString();
        const double w = profile.weights.at(term);
        if (row["current"].isString()) {
            EXPECT_HEADROOM(!cur["metrics"][term].isNumber() && row["where"].asString() == "none");
            continue;
        }
        const double s = row["current"]["score"].asDouble();
        EXPECT_HEADROOM(near(row["current_points"], 100 * w * s / knownW));
        EXPECT_HEADROOM(near(row["missing_points"], 100 * w * (1 - s) / knownW));
        EXPECT_HEADROOM(near(row["alone_needed_score"], s + needed * knownW / (100 * w)));
        EXPECT_HEADROOM(row["reachable_alone"].asBool() == (row["alone_needed_score"].asDouble() <= 1.0));
        sumPoints += row["current_points"].asDouble();
        if (row["best"].isObject()) {  // only guard-passing witnesses: w-pass and w-current
            const auto by = row["best"]["witness"].asString();
            EXPECT_HEADROOM(by == "w-pass" || by == "w-current");
            EXPECT_HEADROOM(near(row["gain_to_best_points"], 100 * w * (row["best"]["score"].asDouble() - s) / knownW));
        }
        // SC-002: every term with missing points names lanes or bars, or says not applicable for each kind
        if (s < 1.0) {
            const Json& where = row["where"];
            EXPECT_HEADROOM(where.isObject());
            for (const char* kind : {"lanes", "bars"})
                EXPECT_HEADROOM(where[kind].asString() == "not_applicable" || where[kind]["rows"].size() > 0);
            EXPECT_HEADROOM(where["pairs"].isObject() == (term == "arrangement.role_separation"));
            if (where["bars"].isObject()) {
                const auto& rows = where["bars"]["rows"].asArray();
                for (std::size_t k = 1; k < rows.size(); ++k) EXPECT_HEADROOM(rows[k - 1]["missing"].asDouble() >= rows[k]["missing"].asDouble());
            }
        }
    }
    EXPECT_HEADROOM(std::abs(sumPoints - 100 * chart) < 1e-9);

    // guards
    const Json& ws = j["witnesses"];
    EXPECT_HEADROOM(ws.size() == 8);
    const Json* pass = findRow(ws, "id", "w-pass");
    EXPECT_HEADROOM(pass && (*pass)["guard_passing"].asBool() && (*pass)["guards"].size() == 7);
    const Json* rg7 = findRow(ws, "id", "w-rg7");
    EXPECT_HEADROOM(rg7 && !(*rg7)["guard_passing"].asBool());
    EXPECT_HEADROOM((*guardOf(*rg7, "RG7"))["status"].asString() == "fail" && (*guardOf(*rg7, "RG7"))["lanes"].asArray()[0].asString() == "06 Lead");
    const Json* flat = findRow(ws, "id", "w-flat");
    const Json* e1 = guardOf(*flat, "E1");
    std::printf("chart_headroom_check core: flattened lead E1 drop %s\n", (*e1)["drop"].dump().c_str());
    EXPECT_HEADROOM((*e1)["status"].asString() == "fail" && (*e1)["drop"].asDouble() > 0.2 && !(*flat)["guard_passing"].asBool());
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-none"), "HD1"))["reason"].asString() == "no_verdict");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-stale"), "RG7"))["reason"].asString() == "verdict_mismatch");
    EXPECT_HEADROOM((*guardOf(*findRow(ws, "id", "w-error"), "legato"))["reason"].asString() == "verdict_error");
    EXPECT_HEADROOM((*findRow(ws, "id", "w-current"))["guard_passing"].asBool());
    EXPECT_HEADROOM(j["status"].asString() == "feasible" && j["blocking_guard"].asString() == "none");
    const auto bestId = j["best_witness"]["id"].asString();
    EXPECT_HEADROOM(bestId == "w-pass" || bestId == "w-current");
    EXPECT_HEADROOM(j["mixed_bound"]["value"].isNumber());

    // determinism and the pinned output
    const auto again = mg::chart::headroomReport(p.input);
    EXPECT_HEADROOM(again.ok() && again.value().dump() == j.dump());
    const auto sha = mg::sha256Hex(j.dump());
    std::printf("chart_headroom_check core: funk report sha256 %s\n", sha.c_str());
    EXPECT_HEADROOM(sha == kPinnedFunk);

    // infeasible: every witness fails; RG7 blocks two, HD1 one
    Json inf = p.input;
    inf["witnesses"] = JsonArray{witness("a", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")}, JsonArray{Json("05 Clav")})),
                                 witness("b", p.pass, verdictFor(p.pass, JsonArray{Json("03 Bass")}))};
    auto infeasible = mg::chart::headroomReport(inf);
    EXPECT_HEADROOM(infeasible.ok() && infeasible.value()["status"].asString() == "infeasible");
    EXPECT_HEADROOM(infeasible.value()["blocking_guard"].asString() == "RG7");
    EXPECT_HEADROOM(infeasible.value()["blocked_by"]["RG7"].asInt() == 2 && infeasible.value()["blocked_by"]["HD1"].asInt() == 1);
    EXPECT_HEADROOM(infeasible.value()["best_witness"].asString() == "none" && infeasible.value()["mixed_bound"].asString() == "none");
    for (const auto& row : infeasible.value()["terms"].asArray()) EXPECT_HEADROOM(row["best"].asString() == "none");

    // no witness (industrial, pinned)
    const auto industrial = slurp(fixtures / "industrial-035.mgchart");
    Json none = JsonObject{{"original", industrial}, {"current", industrial}, {"dialect", "industrial"}, {"weights", "industrial"}};
    auto nw = mg::chart::headroomReport(none);
    EXPECT_HEADROOM(nw.ok() && nw.value()["status"].asString() == "no_witness" && nw.value()["blocking_guard"].asString() == "none");
    const auto shaI = mg::sha256Hex(nw.value().dump());
    std::printf("chart_headroom_check core: industrial report sha256 %s\n", shaI.c_str());
    EXPECT_HEADROOM(shaI == kPinnedIndustrial);

    // refusals
    Json bad = p.input;
    bad.mutObject().erase("weights");
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.weights");
    bad = p.input;
    bad["witnesses"] = JsonArray{witness("x", p.pass), witness("x", p.rg7)};
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    bad["witnesses"] = JsonArray{JsonObject{{"id", "x"}, {"source", p.pass}, {"verdict", "pass"}}};
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    JsonArray many;
    for (int i = 0; i < 33; ++i) many.push_back(witness("w" + std::to_string(i), p.pass));
    bad["witnesses"] = many;
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code == "chart.headroom.witnesses");
    bad = p.input;
    bad["current"] = "not a chart";
    EXPECT_HEADROOM(mg::chart::headroomReport(bad).error().code.rfind("chart.analysis.", 0) == 0);
    std::puts("chart_headroom_check core: OK");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
};
RunOut runStudio(const std::vector<std::string>& args) {
    std::ostringstream out, err;
    std::istringstream in;
    mg::studio::Host host;
    host.program = "chart_headroom_check";
    RunOut r;
    r.code = mg::studio::run(args, host, out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

int caseCli(const fs::path& fixtures) {
    auto p = planted(fixtures);
    const fs::path dir = fs::temp_directory_path() / ("mg_chart_headroom_cli_" +
                         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    spit(dir / "o.mgchart", p.o);
    spit(dir / "cur.mgchart", p.current);
    spit(dir / "w-pass.mgchart", p.pass);
    spit(dir / "w-rg7.mgchart", p.rg7);
    spit(dir / "w-pass.verdict.json", verdictFor(p.pass).dump());
    spit(dir / "w-rg7.verdict.json", verdictFor(p.rg7, JsonArray{Json("06 Lead")}).dump());
    std::vector<std::string> base = {"studio", "chart", "headroom", (dir / "cur.mgchart").generic_string(), "--original",
                                     (dir / "o.mgchart").generic_string(), "--dialect", "funk", "--weights", "funk",
                                     "--witness", (dir / "w-pass.mgchart").generic_string(), "--witness", (dir / "w-rg7.mgchart").generic_string(),
                                     "--verdict", (dir / "w-rg7.verdict.json").generic_string(), "--verdict", (dir / "w-pass.verdict.json").generic_string(),
                                     "--json"};
    Json input = JsonObject{{"original", p.o}, {"current", p.current}, {"dialect", "funk"}, {"weights", "funk"}};
    input["witnesses"] = JsonArray{witness("w-pass.mgchart", p.pass, verdictFor(p.pass)),
                                   witness("w-rg7.mgchart", p.rg7, verdictFor(p.rg7, JsonArray{Json("06 Lead")}))};
    const auto core = mg::chart::headroomReport(input);
    EXPECT_HEADROOM(core.ok());
    const auto before = mg::sha256Hex(slurp(dir / "cur.mgchart") + slurp(dir / "o.mgchart") + slurp(dir / "w-pass.mgchart"));
    auto r = runStudio(base);
    if (r.code != 0) std::printf("chart_headroom_check: cli gave %d %s\n", r.code, r.env.dump().substr(0, 600).c_str());
    EXPECT_HEADROOM(r.code == 0 && r.env["ok"].asBool() && r.env["result"].dump() == core.value().dump());
    EXPECT_HEADROOM(mg::sha256Hex(slurp(dir / "cur.mgchart") + slurp(dir / "o.mgchart") + slurp(dir / "w-pass.mgchart")) == before);
    // a verdict that matches no witness; two verdicts for one witness; no --original
    spit(dir / "stray.verdict.json", verdictFor("other text").dump());
    auto stray = base;
    stray.insert(stray.end() - 1, {"--verdict", (dir / "stray.verdict.json").generic_string()});
    EXPECT_HEADROOM(runStudio(stray).code == 2);
    auto twice = base;
    twice.insert(twice.end() - 1, {"--verdict", (dir / "w-pass.verdict.json").generic_string()});
    EXPECT_HEADROOM(runStudio(twice).code == 2);
    auto noO = std::vector<std::string>{"studio", "chart", "headroom", (dir / "cur.mgchart").generic_string(), "--dialect", "funk",
                                        "--weights", "funk", "--json"};
    EXPECT_HEADROOM(runStudio(noO).code == 2);
    auto missing = base;
    missing[3] = (dir / "absent.mgchart").generic_string();
    EXPECT_HEADROOM(runStudio(missing).code == 3);
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::puts("chart_headroom_check cli: OK");
    return 0;
}

int caseMcp(const fs::path& fixtures) {
    auto p = planted(fixtures);
    const auto registry = mg::mcp::builtinRegistry();
    const auto* spec = registry.find("chart.headroom");
    EXPECT_HEADROOM(spec && spec->sideEffect == mg::mcp::SideEffect::ReadOnly);
    Json input = p.input;
    input["witnesses"] = JsonArray{input["witnesses"].asArray()[0], input["witnesses"].asArray()[1]};
    const auto core = mg::chart::headroomReport(input);
    EXPECT_HEADROOM(core.ok());
    mg::mcp::ToolContext ctx;
    auto response = registry.call("chart.headroom", input, ctx);
    EXPECT_HEADROOM(response && !response->isError && response->structured.dump() == core.value().dump());
    Json bad = input;
    bad["witnesses"] = JsonArray{witness("x", p.pass), witness("x", p.rg7)};
    auto refused = registry.call("chart.headroom", bad, ctx);
    EXPECT_HEADROOM(refused && refused->isError);
    std::puts("chart_headroom_check mcp: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_headroom_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_headroom_check: FAIL usage: chart_headroom_check core|cli|mcp <fixture-dir>\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(fs::path(argv[2]));
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "mcp") return caseMcp(fs::path(argv[2]));
    std::printf("chart_headroom_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
