// MG-646 (R6-006) Qt-free per-metric validity record check: links only mg_core and runs in every preset.
// Every registered metric carries a complete validity card (construct, evidence status, reference, known failure modes,
// interpretation "diagnostic, not quality"); exactly the five X6 known-groups passes stated in
// docs/lab/paper/experiments.md are `checked` and cite that check; every other metric is `unchecked`; the registry
// export carries every card; negative self-checks prove each card defect is detected, also by the catalog check.
// Usage: r6_metric_validity_check ; prints "r6_metric_validity_check: OK" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_catalog.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

// Independent list from docs/lab/paper/experiments.md X6 ("known-groups pass: yes"); not read from the registry.
const std::set<std::string> kX6Checked = {"melody.phrase_development", "melody.leap_recovery", "harmony.chord_tone_ratio",
                                          "melody.stepwise_ratio", "melody.motif_recurrence"};
// X6 rows that did not pass: misassigned (interval entropy, accent alignment) or not measurable (gap fill).
const std::set<std::string> kX6NotPassed = {"melody.interval_entropy", "rhythm.accent_alignment", "interval.gap_fill"};

bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
bool anyContains(const std::vector<std::string>& v, const std::string& part) {
    for (const auto& s : v) if (contains(s, part)) return true;
    return false;
}

int registryCards() {
    std::size_t checked = 0;
    for (const auto& s : metricRegistry()) {
        const auto problems = metricCardProblems(s);
        CHECK_MSG(problems.empty(), s.id + (problems.empty() ? std::string() : ": " + problems.front()));
        CHECK_MSG(!s.card.construct.empty(), s.id + " construct");
        CHECK_MSG(!s.card.reference.empty(), s.id + " reference");
        CHECK_MSG(!s.card.failureModes.empty(), s.id + " failure modes");
        CHECK_MSG(s.card.interpretation == "diagnostic, not quality", s.id + " interpretation");
        CHECK_MSG(s.card.status != EvidenceStatus::LiteratureOnly, s.id + " literature-only is unused in MG-646");
        if (kX6Checked.count(s.id)) {
            CHECK_MSG(s.card.status == EvidenceStatus::Checked, s.id + " should be checked (X6)");
            CHECK_MSG(contains(s.card.reference, "docs/lab/paper/experiments.md X6"), s.id + " reference must cite X6");
            ++checked;
        } else {
            CHECK_MSG(s.card.status == EvidenceStatus::Unchecked, s.id + " must be unchecked (no cited check)");
        }
        if (kX6NotPassed.count(s.id)) CHECK_MSG(contains(s.card.failureModes, "X6"), s.id + " failure modes should state the X6 result");
    }
    CHECK(checked == kX6Checked.size());
    // Edge case: X6 passes that disagree with MG-287 name the disagreement.
    CHECK(contains(findMetricSpec("melody.leap_recovery")->card.failureModes, "MG-287"));
    CHECK(contains(findMetricSpec("melody.phrase_development")->card.failureModes, "MG-287"));
    CHECK(evidenceStatusName(EvidenceStatus::Checked) == "checked");
    CHECK(evidenceStatusName(EvidenceStatus::LiteratureOnly) == "literature-only");
    CHECK(evidenceStatusName(EvidenceStatus::Unchecked) == "unchecked");
    return 0;
}

int exportCards() {
    auto j = Json::parse(registryJson());
    CHECK(j.ok());
    const Json& metrics = j.value()["metrics"];
    CHECK(metrics.size() == metricCount());
    std::size_t checked = 0;
    for (const auto& e : metrics.asArray()) {
        const std::string id = e["id"].asString();
        const Json& card = e["card"];
        CHECK_MSG(card.isObject(), id + " card in export");
        for (const char* f : {"construct", "evidence_status", "reference", "known_failure_modes", "interpretation"})
            CHECK_MSG(!card[f].asString().empty(), id + " export card field " + f);
        CHECK_MSG(card["interpretation"].asString() == "diagnostic, not quality", id);
        if (card["evidence_status"].asString() == "checked") ++checked;
    }
    CHECK(checked == kX6Checked.size());
    return 0;
}

MetricSpec goodCopy() {
    MetricSpec s = *findMetricSpec("melody.stepwise_ratio");
    return s;
}

int negativeSelfChecks() {
    int detected = 0;
    {
        MetricSpec s = goodCopy();
        CHECK(metricCardProblems(s).empty());
    }
    {
        MetricSpec s = goodCopy();
        s.card = MetricCard{};  // card missing entirely
        auto p = metricCardProblems(s);
        CHECK(anyContains(p, "melody.stepwise_ratio: card missing construct"));
        ++detected;
    }
    {
        MetricSpec s = goodCopy();
        s.card.construct.clear();
        CHECK(anyContains(metricCardProblems(s), "card missing construct"));
        ++detected;
    }
    {
        MetricSpec s = goodCopy();
        s.card.reference.clear();
        CHECK(anyContains(metricCardProblems(s), "card missing reference"));
        ++detected;
    }
    {
        MetricSpec s = goodCopy();
        s.card.failureModes.clear();
        CHECK(anyContains(metricCardProblems(s), "card missing known failure modes"));
        ++detected;
    }
    {
        MetricSpec s = goodCopy();
        s.card.interpretation = "quality score";
        CHECK(anyContains(metricCardProblems(s), "card bad interpretation"));
        ++detected;
    }
    {
        MetricSpec s = *findMetricSpec("harmony.dissonance_rate");
        s.card.status = EvidenceStatus::Checked;  // claims checked; reference cites no docs/lab/paper check
        CHECK(anyContains(metricCardProblems(s), "harmony.dissonance_rate: card checked without a cited docs/lab/paper check"));
        ++detected;
    }
    {
        MetricSpec s = *findMetricSpec("harmony.dissonance_rate");
        s.card.status = EvidenceStatus::LiteratureOnly;
        CHECK(anyContains(metricCardProblems(s), "card literature-only without a cited docs/lab/paper check"));
        ++detected;
    }
    {
        // The catalog completeness check counts a card gap as a field gap (FR-012).
        std::vector<MetricSpec> reg = metricRegistry();
        CHECK(summarizeCatalog(reg).incomplete.empty());
        reg.back().card = MetricCard{};
        CHECK(anyContains(summarizeCatalog(reg).incomplete, reg.back().id + ": card missing construct"));
        ++detected;
    }
    std::printf("r6_metric_validity_check: %d negative self-checks detected\n", detected);
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_metric_validity_check) {
    if (int r = registryCards()) return r;
    if (int r = exportCards()) return r;
    if (int r = negativeSelfChecks()) return r;
    std::printf("r6_metric_validity_check: OK (%zu metrics with cards, %zu checked)\n", metricCount(), kX6Checked.size());
    return 0;
}
