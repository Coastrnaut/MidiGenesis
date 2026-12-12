// MG-712 (R6-138) core.r6_metric_relation_declarations: every registered metric declares its expected behaviour under
// every declared relation (MG-707 catalogue + MG-287 velocity perturbation) before any metamorphic test runs.
// Checks completeness (registry size x relation count), planted defects (unknown id, relation, kind; missing map,
// direction, reason; duplicate; missing pair), the MG-287 tempo and velocity rows, the card field and the committed
// generated table document. MG-1058: the planted R12 3.5 fixtures (A1, A1 x0.82 both roundings, A3, A4) check the
// accent_alignment velocity cell and every invariant velocity_scale declaration against the formula; weight-profile
// targets without weight are refused; the old (E41-frozen) and new table sha256 are printed. `--write <repo root>` regenerates tests/resources/generated/engineering/rounds/round6/metric-relations.md.
// Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metric_validity.h"
#include "midigenesis/core/score.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kDocPath = "tests/resources/generated/engineering/rounds/round6/metric-relations.md";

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

// MG-1058: the relation table sha256 frozen by the E41 entry (tests/resources/generated/engineering/rounds/round6/metric-relations.md
// before MG-1058); printed beside the new hash for the lead's E41 deviation note.
const char* kE41FrozenTableSha256 = "61adeeaae33647f3554ee9e200054e58fa53874692f8bea3d58be05e84b4fcb0";

// MG-1058 fixture builder (R12 section 3.5): one Lead track, 64 eighths of C4 (240 ticks at 480 per quarter), the
// notes on even eighths at onVel and the others at offVel, in the given meter.
mg::Composition eighths(int onVel, int offVel, int num, int den) {
    mg::Composition c;
    c.timeMap.setMeter(0, num, den);
    mg::Track t;
    t.name = "lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 64; ++i) {
        mg::Note n;
        n.id = static_cast<mg::StableId>(i + 1);
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60;
        n.velocity = (i % 2 == 0) ? onVel : offVel;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// MG-1058 US2: one message per target that names a metric without a non-zero weight in the same profile.
std::vector<std::string> zeroWeightTargets(const std::vector<mg::analysis::WeightProfile>& profiles) {
    std::vector<std::string> out;
    for (const auto& p : profiles)
        for (const auto& [metric, target] : p.targets) {
            const auto w = p.weights.find(metric);
            if (w == p.weights.end() || !(w->second > 0.0)) out.push_back(p.name + ": target " + metric + " has no weight");
        }
    return out;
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
            if (rel.relation == "velocity_scale" && id == "rhythm.accent_alignment") {
                // MG-1058: MG-287's tolerance 0.05 fails on R12 fixture A1; the cell is known-change toward 0.5.
                check(rel.kind == "known-change" && rel.map == "does not move away from 0.5", id + "/velocity_scale known-change toward 0.5 (MG-1058)");
                check(rel.reason.find("MG-287") != std::string::npos, id + "/velocity_scale reason cites MG-287");
                continue;
            }
            const double tol = 1e-9;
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

    // MG-1058 (F13-d) US1 / US3: planted relation fixtures. Hand values verbatim from R12 section 3.5
    // (docs/lab/research-review-audit/rev12-construct-checks.md on research/paper; A1 and A3 also in P06,
    // mg1106-port-rules-goldens.md at 3c4062bd6).
    {
        const std::string acc = "rhythm.accent_alignment";
        const auto accValue = [&](const mg::Composition& c) {
            const auto r = findMetric(computeMetrics(c), acc);
            return r ? std::make_pair(r->value, r->confidence) : std::make_pair(-1.0, -1.0);
        };
        const auto near = [](double a, double b) { return std::fabs(a - b) <= 1e-9; };
        // A1 / A3 / A4 and their x0.82 variants (velocities given by R12, so both roundings are fixed by hand).
        const auto a1 = eighths(92, 68, 4, 4), a1r = eighths(75, 56, 4, 4), a1t = eighths(75, 55, 4, 4);
        const auto a3 = eighths(100, 60, 4, 4), a3s = eighths(82, 49, 4, 4);
        const auto a4 = eighths(92, 68, 6, 8), a4s = eighths(75, 56, 6, 8);
        struct Fx { const char* name; const mg::Composition* before; const mg::Composition* after; double vb, va; };
        const std::vector<Fx> fixtures = {{"A1 x0.82 round half up", &a1, &a1r, 0.875, 0.796875},
                                          {"A1 x0.82 truncated", &a1, &a1t, 0.875, 0.8125},
                                          {"A3 x0.82 (clamped)", &a3, &a3s, 1.0, 1.0},
                                          {"A4 6/8 x0.82", &a4, &a4s, 0.5, 0.5}};
        // SC-001: hand values (A1, both A1 x0.82 variants, A3 and A4: 5 of 5).
        int handOk = 0;
        for (const auto& [c, want, what] : std::vector<std::tuple<const mg::Composition*, double, std::string>>{
                 {&a1, 0.875, "A1"}, {&a1r, 0.796875, "A1 x0.82 75/56"}, {&a1t, 0.8125, "A1 x0.82 75/55"}, {&a3, 1.0, "A3"}, {&a4, 0.5, "A4"}}) {
            const double got = accValue(*c).first;
            check(near(got, want), "accent_alignment " + what + " = " + std::to_string(want) + " (got " + std::to_string(got) + ")");
            handOk += near(got, want) ? 1 : 0;
        }
        check(near(accValue(a3s).first, 1.0), "accent_alignment A3 x0.82 = 1.0 (clamped)");
        check(near(accValue(a4).second, 0.2) && near(accValue(a4s).first, 0.5), "accent_alignment A4 (6/8) = 0.5 with confidence 0.2, also after x0.82");
        // SC-002: the new declaration holds on every fixture; the old one (invariant, tolerance 0.05) fails on A1.
        const MetricRelation* decl = nullptr;
        if (const auto* spec = findMetricSpec(acc))
            for (const auto& rel : spec->card.relations)
                if (rel.relation == "velocity_scale") decl = &rel;
        check(decl && decl->kind == "known-change" && decl->map == "does not move away from 0.5",
              "accent_alignment/velocity_scale is known-change 'does not move away from 0.5' (MG-1058)");
        int newHolds = 0;
        bool oldFailsOnA1 = false;
        for (const auto& f : fixtures) {
            const double b = accValue(*f.before).first, a = accValue(*f.after).first;
            check(near(b, f.vb) && near(a, f.va), std::string("fixture ") + f.name + " hand values");
            const bool holds = std::fabs(a - 0.5) <= std::fabs(b - 0.5) + 1e-12;
            check(holds, std::string("new declaration holds on ") + f.name);
            newHolds += holds ? 1 : 0;
            if (std::string(f.name).rfind("A1", 0) == 0 && std::fabs(a - b) > 0.05) oldFailsOnA1 = true;
        }
        check(oldFailsOnA1, "old declaration (invariant, tolerance 0.05) fails on A1 (counterexample: 0.875 -> 0.796875)");
        std::printf("MG-1058 fixtures: hand values %d of 5; new declaration holds on %d of %zu; old declaration fails on A1: %s\n", handOk,
                    newHolds, fixtures.size(), oldFailsOnA1 ? "yes (counterexample recorded)" : "no");

        // US3: every invariant-with-tolerance declaration of the velocity_scale relation is evaluated on the listed
        // fixtures (all four pairs above); a change beyond the tolerance fails naming metric, relation and value.
        int evaluated = 0;
        for (const auto& f : fixtures) {
            const auto before = computeAllMetrics(*f.before), after = computeAllMetrics(*f.after);
            for (std::size_t i = 0; i < before.size() && i < after.size(); ++i) {
                const auto* spec = findMetricSpec(before[i].id);
                if (!spec || before[i].id != after[i].id) continue;
                for (const auto& rel : spec->card.relations) {
                    if (rel.relation != "velocity_scale" || rel.kind != "invariant") continue;
                    if (before[i].unknown || after[i].unknown) {
                        check(before[i].unknown == after[i].unknown, before[i].id + "/velocity_scale: unknown on one side only (" + f.name + ")");
                        continue;
                    }
                    ++evaluated;
                    const double d = std::fabs(after[i].value - before[i].value);
                    check(d <= rel.tolerance + 1e-12, before[i].id + "/velocity_scale: invariant within " + std::to_string(rel.tolerance) +
                                                          " but changed by " + std::to_string(d) + " on " + f.name);
                }
            }
        }
        std::printf("MG-1058 declaration evaluation: %d invariant velocity_scale values checked on %zu fixtures\n", evaluated, fixtures.size());
    }

    // MG-1058 US2: every weight-profile target names a metric with a non-zero weight in the same profile.
    {
        std::vector<WeightProfile> profiles = genreWeightProfiles();
        for (const auto& p : presetWeightProfiles()) profiles.push_back(p);
        const auto refused = zeroWeightTargets(profiles);
        for (const auto& m : refused) std::printf("  refused: %s\n", m.c_str());
        check(refused.empty(), "no weight-profile target without weight (" + std::to_string(profiles.size()) + " genre and preset profiles)");
        WeightProfile plantedProfile;
        plantedProfile.name = "planted_zero_weight";
        plantedProfile.weights = {{"rhythm.groove_consistency", 1.0}};
        plantedProfile.targets = {{"rhythm.syncopation", 0.3}};
        check(hasMessage(zeroWeightTargets({plantedProfile}), "planted_zero_weight: target rhythm.syncopation has no weight"),
              "planted zero-weight target refused naming profile and metric");
    }

    std::printf("relation_table_sha256 old=%s new=%s\n", kE41FrozenTableSha256, metricRelationsSha256().c_str());

    if (failures) {
        std::printf("r6_metric_relation_declarations_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_metric_relation_declarations_check: OK (%zu declarations, sha256 %s)\n", rows.size(), metricRelationsSha256().c_str());
    return 0;
}
