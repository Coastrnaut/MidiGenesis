// MG-1248..MG-1253 literature metrics over MCP: metrics.catalog lists every literature-family metric once with its
// formula and source (the registry entry, the catalog golden is docs/metrics/metric-registry.json), and evaluate.metrics
// with family `literature` returns exactly those ids in registry order, each value equal to computeSymbolicMetrics on
// the opened score (no separate computation path). Planted failure: a missing id fails the listing check. Qt-free
// (mg_mcp over mg_core), offline. Prints "literature_metrics_mcp_check: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mcp/tool_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
const std::vector<std::string> kIds = {"harmony.melody_onset_chord_tone_ratio", "harmony.melodic_anchoring_index", "form.structureness_short",
                                       "form.structureness_mid", "form.structureness_long", "rhythm.cross_track_beat_sync",
                                       "rhythm.cross_track_beat_dispersion", "rhythm.measured_swing_ratio",
                                       "form.section_exact_repeat_share"};

// The ids listed by metrics.catalog for family `literature`, each once; empty on a missing id.
bool listsAll(const std::set<std::string>& listed, const std::vector<std::string>& want) {
    for (const auto& id : want)
        if (!listed.count(id)) return false;
    return listed.size() == want.size();
}
}  // namespace

MG_TEST_MAIN(literature_metrics_mcp_check) {
    using mgtest::args;
    namespace an = mg::analysis;
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});

    auto cat = f.call("metrics.catalog", args({{"family", mg::Json("literature")}, {"limit", mg::Json(std::int64_t{100})}}));
    CHECK(!cat.isError);
    std::set<std::string> listed;
    for (const auto& it : cat.structured["items"].asArray()) {
        const std::string id = it["id"].asString();
        CHECK(listed.insert(id).second);
        CHECK(it["family"].asString() == "literature" && it["kind"].asString() == "descriptor");
        const an::MetricSpec* s = an::findMetricSpec(id);
        CHECK(s && !s->formula.empty() && !s->source.empty() && s->source.find("original implementation") != std::string::npos);
    }
    CHECK(listsAll(listed, kIds));
    // Planted failure: a catalog without one of the ids is refused by the same check.
    std::set<std::string> missing = listed;
    missing.erase("rhythm.measured_swing_ratio");
    CHECK(!listsAll(missing, kIds));
    // MG-1253: the section repeat metric names its publication in the catalog.
    const an::MetricSpec* repeat = an::findMetricSpec("form.section_exact_repeat_share");
    CHECK(repeat && repeat->source.find("arXiv:2010.07518") != std::string::npos);
    missing = listed;
    missing.erase("form.section_exact_repeat_share");
    CHECK(!listsAll(missing, kIds));

    const auto o = f.open("a.mgl");
    auto m = f.call("evaluate.metrics", args({{"session_id", mg::Json(o.session)}, {"project_id", mg::Json(o.project)},
                                              {"family", mg::Json("literature")}}));
    CHECK(!m.isError);
    const auto& items = m.structured["items"].asArray();
    CHECK(items.size() == kIds.size());
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    const auto direct = an::computeSymbolicMetrics(score);
    std::size_t knownCount = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        CHECK(items[i]["id"].asString() == kIds[i]);
        const an::MetricValue* d = nullptr;
        for (const auto& v : direct) if (v.id == kIds[i]) d = &v;
        CHECK(d != nullptr);
        CHECK(items[i]["unknown"].asBool(false) == d->unknown);
        if (!d->unknown) {
            ++knownCount;
            CHECK(std::fabs(items[i]["value"].asDouble(-1.0) - d->value) < 1e-12);
        }
    }
    CHECK(knownCount > 0);
    std::printf("literature_metrics_mcp_check: catalog lists %zu ids; evaluate.metrics returned %zu (%zu known)\n", listed.size(), items.size(), knownCount);
    std::printf("literature_metrics_mcp_check: OK\n");
    return 0;
}
