// MG-711 (R6-137) core.r6_property_harness: a correct interval metric passes 1,000 transposition cases with the
// rule-of-three bound (US1-2); out-of-range transposition is inapplicable with its reason (US1-3); known-change and
// undeclared declarations are not checkable (US1-4); unknown values are counted unknown; tempo equivariance is judged;
// a registered metric runs with its MG-712 declaration; the generator is deterministic and keeps its size bounds
// (US3-1, US3-3). Qt-free, offline.
#include "mg_test_main.h"

#include <set>
#include <string>

#include "midigenesis/midi/smf.h"
#include "pbt_test_util.h"

using namespace pbttest;
namespace pbt = mg::analysis::pbt;

namespace {
std::vector<std::uint8_t> smfOf(const mg::Composition& c) { return mg::midi::writeSmf(mg::midi::compositionToSmf(c)); }
}  // namespace

MG_TEST_MAIN(r6_property_harness_check) {
    // US1-2: correct metric, 1,000 cases, no violation, bound 3 / passed.
    {
        pbt::RunConfig cfg;
        cfg.cases = 1000;
        const auto r = pbt::runProperty(correctIntervals(), "transpose", cfg);
        std::printf("correct metric: cases %d applied %d identity %d passed %d unknown %d violations %d bound %.6f\n", r.cases, r.applied,
                    r.identity, r.passed, r.unknown, r.violations, r.detectableRateBound.value_or(-1.0));
        check(r.cases == 1000, "1,000 cases tried");
        check(r.violations == 0 && !r.counterexample, "0 violations for the correct metric");
        check(r.passed > 0 && r.detectableRateBound && std::abs(*r.detectableRateBound - 3.0 / r.passed) < 1e-15, "bound = 3 / passed cases");
        check(r.applied + r.identity + [&] {
                  int s = 0;
                  for (const auto& kv : r.inapplicable) s += kv.second;
                  return s;
              }() == r.cases,
              "applied + identity + inapplicable = cases");
        check(r.passed + r.unknown + r.notCheckable + r.violations == r.applied + r.identity, "every applicable case gets one verdict");
        const auto j = pbt::reportJson(r);
        check(j["schema"].asString() == pbt::kRunSchema, "run report schema");
        for (const char* k : {"metric", "relation", "kind", "tolerance", "seed", "cases", "applied", "identity", "inapplicable", "unknown",
                              "not_checkable", "passed", "violations", "detectable_rate_bound"})
            check(j.contains(k), std::string("run report has ") + k);
    }
    // US1-3: out-of-range transposition is inapplicable with its reason.
    {
        mg::Composition c = pbt::generateScore(pbt::caseSeed(pbt::kDefaultSeed, 0));
        mg::Track hi;
        hi.role = mg::TrackRole::Lead;
        hi.channel = 3;
        mg::Note n;
        n.start = 0;
        n.duration = 480;
        n.pitch = 125;
        n.velocity = 90;
        hi.notes.push_back(n);
        c.tracks.insert(c.tracks.begin(), hi);
        pbt::RelationCase rc;
        rc.relation = "transpose";
        rc.params.semitones = 5;
        const auto a = pbt::applyCase(c, rc);
        check(a.outcome == mg::analysis::mr::CaseOutcome::Inapplicable && a.reason == "transpose.out_of_range",
              "out-of-range transposition inapplicable with reason transpose.out_of_range");
        pbt::RelationCase bad;
        bad.relation = "no_such_relation";
        const auto b = pbt::applyCase(c, bad);
        check(b.outcome == mg::analysis::mr::CaseOutcome::Inapplicable && b.reason == "pbt.unknown_relation", "unknown relation inapplicable");
        pbt::RelationCase sec;
        sec.relation = "section_reorder";
        check(pbt::applyCase(c, sec).reason == "section_reorder.needs_mgl_document", "section_reorder on a song is inapplicable");
    }
    // US1-4: known-change and undeclared are not checkable; missing values are unknown.
    {
        pbt::RelationCase rc;
        rc.relation = "transpose";
        rc.params.semitones = 2;
        auto d = invariantUnderTranspose();
        d.kind = "known-change";
        check(pbt::judge(d, 1.0, 2.0, rc) == pbt::Verdict::NotCheckable, "known-change not checkable");
        d.kind = "undeclared";
        check(pbt::judge(d, 1.0, 1.0, rc) == pbt::Verdict::NotCheckable, "undeclared not checkable (never a pass)");
        d.kind = "invariant";
        check(pbt::judge(d, std::nullopt, 1.0, rc) == pbt::Verdict::Unknown, "unknown before -> unknown");
        check(pbt::judge(d, 1.0, std::nullopt, rc) == pbt::Verdict::Unknown, "unknown after -> unknown");
        check(pbt::judge(d, 1.0, 1.0 + 1e-10, rc) == pbt::Verdict::Pass, "within tolerance passes");
        check(pbt::judge(d, 1.0, 1.0 + 1e-6, rc) == pbt::Verdict::Violation, "outside tolerance violates");
        check(pbt::verdictName(pbt::Verdict::NotCheckable) == "not_checkable", "verdict name");

        auto m = correctIntervals();
        m.decl.kind = "undeclared";
        pbt::RunConfig cfg;
        cfg.cases = 50;
        const auto r = pbt::runProperty(m, "transpose", cfg);
        check(r.notCheckable + r.unknown == r.applied + r.identity && r.passed == 0 && !r.detectableRateBound, "undeclared run: all not checkable");

        pbt::MetricUnderTest u = correctIntervals();
        u.fn = [](const mg::Composition&) -> std::optional<double> { return std::nullopt; };
        const auto ru = pbt::runProperty(u, "transpose", cfg);
        check(ru.unknown == ru.applied + ru.identity && ru.passed == 0, "always-unknown metric counted unknown");
    }
    // Tempo equivariance "x 1/f": a seconds-length metric.
    {
        pbt::MetricUnderTest sec;
        sec.id = "test.length_seconds";
        sec.decl.relation = "tempo_scale";
        sec.decl.kind = "equivariant";
        sec.decl.map = "x 1/f";
        sec.decl.tolerance = 1e-5;
        sec.fn = [](const mg::Composition& c) -> std::optional<double> {
            mg::Tick end = 0;
            for (const auto& t : c.tracks)
                for (const auto& n : t.notes) end = std::max(end, n.start + n.duration);
            if (end == 0) return std::nullopt;
            return c.timeMap.tickToSeconds(end);
        };
        pbt::RunConfig cfg;
        cfg.cases = 200;
        const auto r = pbt::runProperty(sec, "tempo_scale", cfg);
        std::printf("tempo equivariance: passed %d violations %d inapplicable %zu\n", r.passed, r.violations, r.inapplicable.size());
        check(r.passed > 0 && r.violations == 0, "seconds length is equivariant x 1/f under tempo_scale");
        pbt::RelationCase rc;
        rc.relation = "tempo_scale";
        rc.params.factor = {2, 1};
        check(pbt::judge(sec.decl, 10.0, 5.0, rc) == pbt::Verdict::Pass, "x 1/f: 10 s -> 5 s at factor 2 passes");
        check(pbt::judge(sec.decl, 10.0, 10.0, rc) == pbt::Verdict::Violation, "x 1/f: unchanged length violates");
    }
    // A registered metric with its MG-712 declaration.
    {
        const auto m = pbt::registryMetric("melody.stepwise_ratio", "transpose");
        check(m.has_value(), "registryMetric finds melody.stepwise_ratio");
        if (m) {
            check(m->decl.relation == "transpose", "registry declaration is for transpose");
            pbt::RunConfig cfg;
            cfg.cases = 100;
            const auto r = pbt::runProperty(*m, "transpose", cfg);
            std::printf("melody.stepwise_ratio/transpose: kind %s passed %d violations %d notCheckable %d unknown %d\n", r.kind.c_str(), r.passed,
                        r.violations, r.notCheckable, r.unknown);
            check(r.cases == 100, "registry metric run completes");
            if (r.kind == "invariant") check(r.violations == 0, "declared-invariant registry metric holds under transpose");
        }
        check(!pbt::registryMetric("no.such.metric", "transpose"), "unknown metric id -> nullopt");
        check(!pbt::registryMetric("melody.stepwise_ratio", "no_such_relation"), "unknown relation -> nullopt");
    }
    // US3-1: deterministic generator.
    {
        std::set<std::vector<std::uint8_t>> distinct;
        for (std::uint64_t i = 0; i < 20; ++i) {
            const auto s = pbt::caseSeed(pbt::kDefaultSeed, i);
            const auto a = smfOf(pbt::generateScore(s));
            const auto b = smfOf(pbt::generateScore(s));
            check(a == b, "same seed -> byte-identical SMF (case " + std::to_string(i) + ")");
            distinct.insert(a);
        }
        check(distinct.size() >= 19, "different case seeds give different songs");
        check(smfOf(pbt::generateScore(pbt::caseSeed(1, 0))) != smfOf(pbt::generateScore(pbt::caseSeed(2, 0))), "another seed differs");
        check(pbt::caseSeed(pbt::kDefaultSeed, 7) == pbt::caseSeed(pbt::kDefaultSeed, 7), "case seed is a pure function");
    }
    // US3-3: size bounds and required elements.
    {
        pbt::GenSize size;
        size.maxTracks = 2;
        size.maxBars = 4;
        size.maxNotesPerBar = 3;
        bool sawDrums = false, sawSections = false;
        for (std::uint64_t i = 0; i < 300; ++i) {
            const auto c = pbt::generateScore(pbt::caseSeed(99, i), size);
            int pitched = 0;
            int bars = 0;
            for (const auto& s : c.sections) bars += s.bars;
            for (const auto& t : c.tracks) {
                if (pitchedTrack(t)) {
                    ++pitched;
                    check(t.notes.size() <= static_cast<std::size_t>(size.maxBars * size.maxNotesPerBar), "notes within bound");
                } else {
                    sawDrums = true;
                }
                for (const auto& n : t.notes) check(n.start < c.timeMap.barToTick(size.maxBars), "notes within the bar bound");
            }
            check(pitched >= 1 && pitched <= size.maxTracks, "1..maxTracks pitched tracks");
            check(!c.timeMap.tempos().empty() && !c.timeMap.meters().empty(), "tempo map and metre present");
            if (!c.sections.empty()) {
                sawSections = true;
                check(bars >= 1 && bars <= size.maxBars, "sections cover at most maxBars bars");
            }
        }
        check(sawDrums && sawSections, "drums and sections generated by size");
        pbt::GenSize none = size;
        none.drums = false;
        none.sections = false;
        for (std::uint64_t i = 0; i < 50; ++i) {
            const auto c = pbt::generateScore(pbt::caseSeed(99, i), none);
            check(c.sections.empty(), "no sections when disabled");
            for (const auto& t : c.tracks) check(pitchedTrack(t), "no drums when disabled");
        }
    }
    if (failures) {
        std::printf("r6_property_harness_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_property_harness_check: OK\n");
    return 0;
}
