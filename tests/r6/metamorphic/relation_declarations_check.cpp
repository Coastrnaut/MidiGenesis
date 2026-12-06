// MG-712 (R6-138) core.r6_metric_relation_declarations: every registered metric declares its expected behaviour under
// every declared relation (MG-707 catalogue + MG-287 velocity perturbation) before any metamorphic test runs.
// Checks completeness (registry size x relation count), planted defects (unknown id, relation, kind; missing map,
// direction, reason; duplicate; missing pair), the MG-287 tempo and velocity rows, the card field and the committed
// generated table document. `--write <repo root>` regenerates docs/lab/engineering/rounds/round6/metric-relations.md.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metric_validity.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kDocPath = "docs/lab/engineering/rounds/round6/metric-relations.md";

std::string readAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    std::string s = o.str(), out;
    for (char c : s)
        if (c != '\r') out += c;
    return out;
}

bool hasMessage(const std::vector<std::string>& msgs, const std::string& needle) {
    for (const auto& m : msgs)
        if (m.find(needle) != std::string::npos) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_metric_relation_declarations_check, int argc, char** argv) {
    using namespace mg::analysis;
    const auto& keys = metricRelationKeys();
    if (argc == 3 && std::string(argv[1]) == "--write") {
        const auto p = std::filesystem::path(argv[2]) / kDocPath;
        std::ofstream f(p, std::ios::binary);
        f << metricRelationsMarkdown();
        std::printf("wrote %s\n", kDocPath);
        return f ? 0 : 2;
    }
    if (argc != 2) {
        std::printf("usage: r6_metric_relation_declarations_check <repo root> | --write <repo root>\n");
        return 2;
    }

    // US1-1: count and completeness.
    check(keys.size() == 9, "nine declared relations");
    const auto rows = metricRelationRows();
    check(rows.size() == metricCount() * keys.size(), "rows = registry size x relation count (" + std::to_string(rows.size()) + " vs " +
                                                         std::to_string(metricCount() * keys.size()) + ")");
    const auto problems = validateMetricRelationRows(rows);
    for (const auto& p : problems) std::printf("  problem: %s\n", p.c_str());
    check(problems.empty(), "built declarations validate");
    std::set<std::pair<std::string, std::string>> pairs;
    for (const auto& r : rows) pairs.insert({r.id, r.decl.relation});
    check(pairs.size() == rows.size(), "every (id, relation) pair once");
    std::map<std::string, int> kinds;
    for (const auto& r : rows) ++kinds[r.decl.kind];
    std::printf("kinds: invariant %d, equivariant %d, known-change %d, undeclared %d\n", kinds["invariant"], kinds["equivariant"],
                kinds["known-change"], kinds["undeclared"]);

    // US1-2 / US1-3: planted defects, one message naming the row each.
    auto planted = [&](auto mutate, const std::string& needle, const std::string& what) {
        auto copy = rows;
        mutate(copy);
        check(hasMessage(validateMetricRelationRows(copy), needle), "planted " + what + " refused (" + needle + ")");
    };
    planted([](auto& v) { v[0].id = "no.such_metric"; }, "no.such_metric/transpose: unknown metric id", "unknown id");
    planted([](auto& v) { v[1].decl.relation = "rotate"; }, "/rotate: unknown relation", "unknown relation");
    planted([](auto& v) { v[2].decl.kind = "mostly"; }, "unknown kind mostly", "unknown kind");
    planted([](auto& v) { v[3].decl.kind = "equivariant"; v[3].decl.map.clear(); }, "equivariant without map", "equivariant without map");
    planted([](auto& v) { v[4].decl.kind = "known-change"; v[4].decl.map.clear(); }, "known-change without direction", "known-change without direction");
    planted([](auto& v) { v[5].decl.reason.clear(); }, "missing reason", "missing reason");
    planted([](auto& v) { v.push_back(v[6]); }, "duplicate declaration", "duplicate");
    planted([](auto& v) { v.erase(v.begin() + 7); }, "missing declaration", "missing pair");
    planted([](auto& v) { v[8].decl.kind = "invariant"; v[8].decl.tolerance = -1.0; }, "negative tolerance", "negative tolerance");

    // US1-4: MG-287 tested expectations (tempo x1.3 and velocity x0.82: invariant 1e-9, accent alignment 0.05).
    for (const auto& id : mg::validity::studiedMetrics()) {
        const auto* spec = findMetricSpec(id);
        check(spec != nullptr, id + " registered");
        if (!spec) continue;
        for (const auto& rel : spec->card.relations) {
            if (rel.relation != "tempo_scale" && rel.relation != "velocity_scale") continue;
            const double tol = (rel.relation == "velocity_scale" && id == "rhythm.accent_alignment") ? 0.05 : 1e-9;
            check(rel.kind == "invariant", id + "/" + rel.relation + " invariant as MG-287 tested");
            check(rel.tolerance == tol, id + "/" + rel.relation + " tolerance as MG-287");
            check(rel.reason.find("MG-287") != std::string::npos, id + "/" + rel.relation + " reason cites MG-287");
        }
    }

    // US1-5 and US2-3: every card holds its rows, in key order, each with a reason.
    for (const auto& s : metricRegistry()) {
        check(s.card.relations.size() == keys.size(), s.id + " card has nine relations");
        for (std::size_t k = 0; k < s.card.relations.size() && k < keys.size(); ++k) {
            const auto& r = s.card.relations[k];
            check(r.relation == keys[k], s.id + " relation order");
            check(!r.reason.empty(), s.id + "/" + r.relation + " reason");
            if (r.kind == "invariant") check(r.tolerance >= 0.0, s.id + "/" + r.relation + " tolerance");
        }
        check(metricRelationsJson(s.card).isArray() && metricRelationsJson(s.card).asArray().size() == keys.size(), s.id + " card JSON");
    }

    // US2-1 / US2-2: committed document current; hash sensitive to a reason edit.
    const std::string doc = metricRelationsMarkdown();
    check(doc.find(metricRelationsSha256()) != std::string::npos, "document states the table sha256");
    const std::string committed = readAll(std::filesystem::path(argv[1]) / kDocPath);
    check(committed == doc, std::string(kDocPath) + " is current (regenerate: mg_core_tests r6_metric_relation_declarations_check --write <repo root>)");
    auto edited = rows;
    edited[0].decl.reason += " (edited)";
    check(metricRelationsCanonical(edited) != metricRelationsCanonical(rows), "an edited reason changes the canonical text and hash");

    if (failures) {
        std::printf("r6_metric_relation_declarations_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_metric_relation_declarations_check: OK (%zu declarations, sha256 %s)\n", rows.size(), metricRelationsSha256().c_str());
    return 0;
}
