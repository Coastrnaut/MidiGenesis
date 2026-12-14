// MG-749 (R6-162) core.r6_critique_consistency:
//  - every constructed slice pair of fixtures.json gives exactly its expected unchanged and flip counts;
//  - repeat identity holds on plan item 004 songs main-01 and main-02;
//  - identical scores: 0 flips and every known slice unchanged;
//  - a constructed median-shift score pair (bar 6 kept, bars 1-5 changed): bar 6 is an unchanged bar slice and its flip
//    equals the flag rule |value - median| >= 0.15 applied to both localisations independently;
//  - mock statement maps over mock seeds 1..5 do not differ; output byte-identical twice. Qt-free, offline.
// Usage: r6_critique_consistency_check <repo root>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_check_consistency.h"

using namespace mg;

namespace {

int failures = 0;
#define CHECK(cond)                                                                                 \
    do {                                                                                            \
        if (!(cond)) {                                                                              \
            std::printf("r6_critique_consistency_check: FAIL %s (line %d)\n", #cond, __LINE__); \
            ++failures;                                                                             \
        }                                                                                           \
    } while (0)

std::optional<Composition> compileSong(const std::string& path, std::uint64_t seed) {
    auto t = readText(path);
    if (!t.ok()) return std::nullopt;
    auto r = mgl::parseAny(t.value());
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

std::vector<orch::ConsistencySlice> slicesOf(const Json& a) {
    std::vector<orch::ConsistencySlice> out;
    for (const auto& s : a.asArray())
        out.push_back({s["metric"].asString(), s["kind"].asString(), static_cast<int>(s["bar"].asInt()), static_cast<int>(s["bars"].asInt()),
                       static_cast<int>(s["track"].asInt()), s["known"].asBool(), s["value"].asDouble(), s["flagged"].asBool()});
    return out;
}

// Six bars of 4/4, one lead track: bars 1-5 two notes each with velocities (lo, hi), bar 6 velocities (80, 90).
Composition velocityScore(int lo, int hi) {
    Composition c;
    const Tick bar = c.timeMap.ticksPerBar(0), quarter = bar / 4;
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (int b = 0; b < 6; ++b) {  // four notes per bar: the velocity range needs four pitched notes per slice
        const int v0 = b < 5 ? lo : 80, v1 = b < 5 ? hi : 90;
        for (int q = 0; q < 4; ++q)
            t.notes.push_back(Note{c.allocateId(), b * bar + q * quarter, quarter, 72 + 2 * (q % 2), q % 2 ? v1 : v0});
    }
    c.tracks.push_back(t);
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_consistency_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        std::printf("r6_critique_consistency_check: usage: r6_critique_consistency_check <repo root>\n");
        return 2;
    }
    const std::string root = argv[1];

    // ---- constructed slice pairs ----
    {
        auto t = readText(root + "/tests/r6/critique/consistency/fixtures.json");
        CHECK(t.ok());
        auto j = Json::parse(t.ok() ? t.value() : std::string("{}"));
        CHECK(j.ok());
        int n = 0;
        if (j.ok())
            for (const auto& c : j.value()["cases"].asArray()) {
                const auto p = orch::compareSlices(slicesOf(c["a"]), slicesOf(c["b"]));
                const bool same = p.unchanged == c["expected"]["unchanged"].asInt() && p.flips == c["expected"]["flips"].asInt();
                if (!same)
                    std::printf("r6_critique_consistency_check: case %s unchanged %d flips %d\n", c["id"].asString().c_str(), p.unchanged, p.flips);
                CHECK(same);
                ++n;
            }
        CHECK(n == 5);
        std::printf("r6_critique_consistency_check: %d constructed pairs scored\n", n);
    }

    // ---- repeat identity and mock stability on plan item 004 songs ----
    for (const char* id : {"main-01", "main-02"}) {
        auto s = compileSong(root + "/tests/fixtures/r6/main/songs/" + id + ".mgl", 20261203);
        CHECK(s.has_value());
        if (!s) continue;
        const auto r = orch::repeatIdentity(*s);
        CHECK(r.identical);
        const auto m = orch::mockMapStability(*s);
        CHECK(m.seeds.size() == 5);
        CHECK(m.mapsDiffering == 0);
        CHECK(!orch::mockStatementMap(*s, 1).empty());
        CHECK(orch::mockStabilityJson(m)["label"].asString() == "mock");
        CHECK(orch::mockStabilityJson(m)["cost_usd"].asDouble() == 0.0);
        // identical scores: nothing flips, every known slice unchanged
        const auto sl = orch::criticSlices(*s);
        int known = 0;
        for (const auto& x : sl) known += x.known ? 1 : 0;
        const auto same = orch::compareScores(*s, *s);
        CHECK(same.flips == 0 && same.unchanged == known);
        CHECK(orch::pairComparisonJson(same).dump() == orch::pairComparisonJson(orch::compareScores(*s, *s)).dump());
        std::printf("r6_critique_consistency_check: %s repeat identical %d, %d known slices, mock maps differing %d\n", id, r.identical, known,
                    m.mapsDiffering);
    }

    // ---- constructed median shift on scores ----
    {
        const std::string metric = "expression.velocity_range";
        const Composition a = velocityScore(40, 120), b = velocityScore(84, 86);
        const auto la = analysis::localizeMetric(a, metric), lb = analysis::localizeMetric(b, metric);
        CHECK(la.ok() && lb.ok());
        const Tick sixth = a.timeMap.ticksPerBar(0) * 5;  // the sixth bar, whatever the bar numbering base
        auto barSlice = [sixth](const analysis::MetricLocalization& l) -> const analysis::MetricSlice* {
            for (const auto& s : l.slices)
                if (s.kind == analysis::SliceKind::Bar && s.startTick == sixth) return &s;
            return nullptr;
        };
        const auto* sa = la.ok() ? barSlice(la.value()) : nullptr;
        const auto* sb = lb.ok() ? barSlice(lb.value()) : nullptr;
        CHECK(sa && sb && !sa->unknown && !sb->unknown && la->typicalBar && lb->typicalBar);
        if (!(sa && sb && la->typicalBar && lb->typicalBar))
            for (const auto* l : {&la, &lb})
                if (l->ok())
                    for (const auto& s : l->value().slices)
                        std::printf("r6_critique_consistency_check: slice kind %d start tick %lld bar %d unknown %d value %.3f\n",
                                    static_cast<int>(s.kind), static_cast<long long>(s.startTick), s.startBar, s.unknown ? 1 : 0, s.value);
        if (sa && sb && la->typicalBar && lb->typicalBar) {
            const bool fa = std::abs(sa->value - *la->typicalBar) >= 0.15, fb = std::abs(sb->value - *lb->typicalBar) >= 0.15;
            std::vector<orch::ConsistencySlice> xa, xb;
            for (const auto& s : orch::criticSlices(a, {metric}))
                if (s.kind == "bar") xa.push_back(s);
            for (const auto& s : orch::criticSlices(b, {metric}))
                if (s.kind == "bar") xb.push_back(s);
            const auto p = orch::compareSlices(xa, xb);
            std::printf("r6_critique_consistency_check: median shift bar 6 value %.3f, medians %.3f / %.3f, flags %d / %d, unchanged %d flips %d\n",
                        sa->value, *la->typicalBar, *lb->typicalBar, fa, fb, p.unchanged, p.flips);
            CHECK(p.unchanged == 1);
            CHECK(p.flips == (fa != fb ? 1 : 0));
            CHECK(fa != fb);  // the construction shifts the median across the threshold
        }
    }

    if (failures) {
        std::printf("r6_critique_consistency_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_consistency_check: OK\n");
    return 0;
}
