// MG-2630 (extends MG-667) backlog.r8_357.ac01: the seed-aware comparison of two plans and the sample statement of the
// single-sample comparison reports. Core cases: hand-computed values (A = 1..5, B = 2..6), unknown sides as null, never
// 0, the same realiser on both sides, a failing realisation (no partial result), one row per registered metric, byte-
// identical JSON, and a planted fault (difference computed as a - b). Sample cases: MCP evaluate.compare on a planted
// in-memory project (only `sample` is new), the durable-critique role tool evaluate_compare and
// orch::comparisonSample on a planted MG-502 comparison (its JSON and fingerprint unchanged). No provider object.
// Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "metric_reference_fixtures.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/orchestration/compare_metrics.h"
#include "midigenesis/orchestration/durable_critique.h"

#define SC_CHECK(x) do { if (!(x)) { std::printf("seed_comparison_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {
using Values = std::vector<std::optional<double>>;
bool near(double a, double b) { return std::fabs(a - b) < 1e-12; }

SeedRealise fixtureRealise(std::size_t offset) {
    return [offset](std::uint64_t seed) -> Result<SeedRealisation> {
        auto fx = testfx::metricReferenceFixtures();
        auto& [name, c] = fx[static_cast<std::size_t>((seed - 1 + offset) % fx.size())];
        return SeedRealisation{c, "hash-" + name};
    };
}

int core() {
    // Hand-computed: means 3 and 4, difference 1, SD sqrt(2.5) each; the interval brackets 1 and repeats exactly.
    const Values a{1, 2, 3, 4, 5}, b{2, 3, 4, 5, 6};
    const SeedComparisonRow r = compareSeedValues(a, b);
    SC_CHECK(r.a.mean && near(*r.a.mean, 3) && r.b.mean && near(*r.b.mean, 4));
    SC_CHECK(r.a.sd && near(*r.a.sd, std::sqrt(2.5)) && r.b.sd && near(*r.b.sd, std::sqrt(2.5)));
    SC_CHECK(r.difference && near(*r.difference, 1));
    SC_CHECK(r.differenceLow && r.differenceHigh && *r.differenceLow < 1 && *r.differenceHigh > 1);
    const SeedComparisonRow again = compareSeedValues(a, b);
    SC_CHECK(*again.differenceLow == *r.differenceLow && *again.differenceHigh == *r.differenceHigh);
    std::printf("hand: difference %.3f interval [%.3f, %.3f]\n", *r.difference, *r.differenceLow, *r.differenceHigh);
    // Planted fault: a difference computed as a - b gives -1 and is caught by the sign check.
    const double planted = *r.a.mean - *r.b.mean;
    const bool caught = !near(planted, *r.difference);
    std::printf("planted fault (difference computed as a - b): %s\n", caught ? "caught" : "MISSED");
    SC_CHECK(caught);
    // All-unknown side: nulls, never 0. One known value on a side: its mean only, no interval.
    const SeedComparisonRow none = compareSeedValues(Values{std::nullopt, std::nullopt}, b);
    SC_CHECK(!none.a.mean && !none.difference && !none.differenceLow && !none.differenceHigh && none.a.unknown == 2);
    const SeedComparisonRow one = compareSeedValues(Values{0.5, std::nullopt}, b);
    SC_CHECK(one.a.mean && near(*one.a.mean, 0.5) && !one.a.sd && one.difference && !one.differenceLow && !one.differenceHigh);

    // Bounds of N; a failing realisation on either side is passed through.
    for (int bad : {0, kMaxSeedVarianceN + 1}) {
        auto x = seedComparison(fixtureRealise(0), fixtureRealise(0), bad);
        SC_CHECK(!x.ok() && x.error().code == "analysis.seeds.n");
    }
    auto failing = [](std::uint64_t seed) -> Result<SeedRealisation> {
        if (seed == 2) return Result<SeedRealisation>::fail("ws.import.plan", "planted failure");
        return SeedRealisation{testfx::fxBase(), "h"};
    };
    for (bool onA : {true, false}) {
        auto x = onA ? seedComparison(failing, fixtureRealise(0), 3) : seedComparison(fixtureRealise(0), failing, 3);
        SC_CHECK(!x.ok() && x.error().code == "ws.import.plan");
    }
    // The same realiser on both sides: every known difference 0 with a finite interval; one row per metric.
    auto same = seedComparison(fixtureRealise(0), fixtureRealise(0), 4);
    SC_CHECK(same.ok());
    SC_CHECK(same.value().rows.size() == metricCount());
    std::size_t known = 0;
    for (const auto& row : same.value().rows) {
        if (row.a.known >= 2) {
            ++known;
            SC_CHECK(row.difference && *row.difference == 0.0);
            SC_CHECK(row.differenceLow && std::isfinite(*row.differenceLow) && row.differenceHigh && std::isfinite(*row.differenceHigh));
        }
        if (row.a.known == 0) SC_CHECK(!row.difference);
    }
    SC_CHECK(known > 0);
    // Two different realisers: byte-identical JSON on two runs, unknown numbers null.
    auto x1 = seedComparison(fixtureRealise(0), fixtureRealise(1), 3);
    auto x2 = seedComparison(fixtureRealise(0), fixtureRealise(1), 3);
    SC_CHECK(x1.ok() && x2.ok());
    const Json j = seedComparisonToJson(x1.value());
    SC_CHECK(j.dump() == seedComparisonToJson(x2.value()).dump());
    SC_CHECK(j["schema"].asString() == kSeedComparisonSchema && j["metric_count"].asInt() == static_cast<std::int64_t>(metricCount()));
    SC_CHECK(j["sample"]["seed_spread"].asBool() && j["sample"]["per_side"].asArray().size() == 2);
    // One seed per side: the sample claims no seed spread and no interval.
    auto lone = seedComparison(fixtureRealise(0), fixtureRealise(1), 1);
    SC_CHECK(lone.ok());
    const Json lj = seedComparisonToJson(lone.value())["sample"];
    SC_CHECK(!lj["seed_spread"].asBool() && !lj["interval"].asBool() && lj["per_side"].dump() == "[1,1]");
    // FR-005: the note names the narrow interval below 10 known values on a side, and the chance findings of many metrics.
    {
        const std::string few = "fewer than 10 seeds, the interval is too narrow to be read as 95 %";
        const std::string many = " metrics are compared, so some intervals leave out 0 by chance; a single row is no proof of a difference";
        const auto noteOf = [](const SeedComparison& c) { return seedComparisonToJson(c)["sample"]["note"].asString(); };
        const auto has = [](const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; };
        SC_CHECK(has(noteOf(x1.value()), few) && has(noteOf(x1.value()), "; " + std::to_string(metricCount()) + many));
        SC_CHECK(!has(noteOf(lone.value()), few) && !has(noteOf(lone.value()), many));  // one seed: no interval is given
        const BootstrapSettings boot;
        SeedComparison c;
        for (std::uint64_t seed = 1; seed <= 10; ++seed) c.seeds.push_back(seed);
        Values ten(10, 0.5), nine(10, 0.5);
        nine[3] = std::nullopt;
        c.rows = {compareSeedValues(ten, ten, boot)};
        SC_CHECK(!has(noteOf(c), few) && !has(noteOf(c), many));
        c.rows = {compareSeedValues(ten, nine, boot)};  // ten seeds, nine known values on one side
        SC_CHECK(c.rows[0].b.ciLow && has(noteOf(c), few) && !has(noteOf(c), many));
        c.rows = {compareSeedValues(ten, ten, boot), compareSeedValues(ten, ten, boot)};
        SC_CHECK(!has(noteOf(c), few) && has(noteOf(c), "; 2" + many));
    }
    for (const auto& m : j["metrics"].asArray()) {
        if (m["spec"]["known"].asInt() == 0) SC_CHECK(m["spec"]["mean"].isNull() && m["difference"].isNull() && m["unknown_any"].asBool());
    }
    std::printf("same realiser: %zu metrics with difference 0; rows %zu\n", known, same.value().rows.size());
    return 0;
}

const char* kSingleNote =
    "one sample per side: no seed spread or interval; use studio analyze seeds-compare for seed-aware comparison";

int sample() {
    const Json single = comparisonSampleToJson(singleSampleStatement(2));
    SC_CHECK(single.dump() == std::string(R"({"interval":false,"note":")") + kSingleNote + R"(","per_side":[1,1],"seed_spread":false})");
    // MCP evaluate.compare on a planted in-memory project against a transposed candidate.
    {
        mgtest::McpWorkspaceFixture f({{"study.mgl", mgtest::kSmallPlan}});
        const auto o = f.open("study.mgl");
        Json c = Json::object();
        c["session_id"] = Json(o.session);
        c["project_id"] = Json(o.project);
        c["transaction"] = Json(R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"adjust_track","track":"BASS","transpose":2}]})");
        const auto made = f.call("candidate.create", c);
        SC_CHECK(!made.isError);
        Json a = Json::object();
        a["session_id"] = Json(o.session);
        a["project_id"] = Json(o.project);
        a["candidate_b"] = made.structured["candidate_id"];
        const auto cmp = f.call("evaluate.compare", a);
        SC_CHECK(!cmp.isError);
        SC_CHECK(cmp.structured["sample"].dump() == single.dump());
        // Every earlier member is still there and nothing else is new.
        std::set<std::string> keys;
        for (const auto& [k, v] : cmp.structured.asObject()) keys.insert(k);
        const std::set<std::string> want{"assessment", "note", "objectives", "relation", "revision_a", "revision_b", "rows", "rows_total", "sample"};
        SC_CHECK(keys == want);
        const auto* tool = f.registry().find("evaluate.compare");
        SC_CHECK(tool);
        const Json& schema = tool->outputSchema;
        SC_CHECK(schema["properties"].contains("sample"));
        bool required = false;
        for (const auto& r : schema["required"].asArray()) required = required || r.asString() == "sample";
        SC_CHECK(!required);
    }
    // The durable-critique role tool on two planted versions.
    {
        const Composition prev = testfx::fxCMajorSong();
        Composition cur = prev;
        for (auto& t : cur.tracks)
            for (auto& n : t.notes) n.velocity = std::max(1, n.velocity - 10);
        orch::CritiqueToolContext ctx{&cur, &prev};
        const auto tools = orch::critiqueClientTools(ctx);
        const ai::ClientTool* compare = nullptr;
        for (const auto& t : tools)
            if (t.definition.name == "evaluate_compare") compare = &t;
        SC_CHECK(compare);
        Json in = Json::object();
        in["metric"] = Json(computeSymbolicMetrics(prev).front().id);
        const auto out = compare->handler(in);
        SC_CHECK(out.ok);
        auto parsed = Json::parse(out.content);
        SC_CHECK(parsed.ok() && parsed.value()["sample"].dump() == single.dump());
    }
    // orch::comparisonSample: one per column; the comparison's JSON and fingerprint are unchanged.
    {
        orch::MetricComparison m;
        m.columns.resize(3);
        m.fingerprint = "planted";
        const std::string before = m.toJson().dump();
        const auto s = orch::comparisonSample(m);
        SC_CHECK(s.perSide == std::vector<int>({1, 1, 1}) && !s.seedSpread && !s.interval && s.note == kSingleNote);
        SC_CHECK(m.toJson().dump() == before && m.fingerprint == "planted");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(seed_comparison_check) {
    if (core() != 0) return 1;
    if (sample() != 0) return 1;
    std::printf("seed_comparison_check: OK\n");
    return 0;
}
