// MG-2309 (extends MG-085, source R8-036) backlog.r8_036.ac01 / backlog.r8_036.ac01_planted: between-seed and between-plan
// fingerprint distances of seedPlanDistanceJson (Qt-free, planted songs built in code, no provider, no file written).
// Modes:
//   ac01           planted songs: exact pair counts and order, every distance equal to an independent compareFingerprints of
//                  the songs, means equal to the mean of their pairs to 1e-12, difference > 0, unknown pairs counted and
//                  left out of every mean, one seed gives null between-seed mean and difference, 2 x 33 songs refused.
//                  Prints "seed_plan_distance_check ac01: OK".
//   planted        five faults applied to copies of the ac01 report, each rejected by checkComparison.
//                  Prints "seed_plan_distance_check planted: OK (5 rejected)".
//   file <path>    checkComparison (to 1e-9) on the "result" of a saved `studio analyze seeds --compare --json` answer
//                  (used by backlog.r8_036.ac01_cli). Prints "seed_plan_distance_check file: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/seed_plan_distance.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

using SongKey = std::pair<std::int64_t, std::int64_t>;  // plan index, seed

struct Stats {
    std::int64_t pairs = 0, unknown = 0, known = 0;
    double sum = 0.0, min = 0.0, max = 0.0;
    void add(const Json& d) {
        ++pairs;
        if (d.isNull()) {
            ++unknown;
            return;
        }
        const double v = d.asDouble();
        if (known == 0 || v < min) min = v;
        if (known == 0 || v > max) max = v;
        sum += v;
        ++known;
    }
};

bool close(const Json& got, double want, double tol) { return got.isNumber() && std::fabs(got.asDouble() - want) <= tol; }

std::string checkGroup(const Json& g, const Stats& s, double tol, const std::string& where) {
    if (!g.isObject()) return where + ": missing";
    if (!g["pairs"].isInt() || g["pairs"].asInt() != s.pairs) return where + ": pairs is not the number of its pairs";
    if (!g["unknown"].isInt() || g["unknown"].asInt() != s.unknown) return where + ": unknown is not the number of its unknown pairs";
    if (s.known == 0) {
        if (!g["mean"].isNull() || !g["min"].isNull() || !g["max"].isNull()) return where + ": mean/min/max must be null without a known pair";
        return {};
    }
    if (!close(g["mean"], s.sum / static_cast<double>(s.known), tol)) return where + ": mean is not the mean of its known pairs";
    if (!close(g["min"], s.min, tol) || !close(g["max"], s.max, tol)) return where + ": min/max are not those of its known pairs";
    return {};
}

// The one validator of both modes and of the CLI answer. report: an object holding "distance_comparison". noPrint: songs
// (plan, seed) known to have no fingerprint; when given, a pair is null exactly when it involves one of them. Returns ""
// when the comparison holds, else the first reason.
std::string checkComparison(const Json& report, const std::set<SongKey>* noPrint = nullptr, double tol = 1e-12) {
    if (!report.isObject() || !report["distance_comparison"].isObject()) return "no distance_comparison in the report";
    const Json& c = report["distance_comparison"];
    if (c["distance"].asString() != "invariant_fingerprint" || c["version"].asString() != "1" || !c["unit_steps"].isInt() ||
        c["unit_steps"].asInt() != 4 || c["voices"].asString() != "top")
        return "distance name, version, unit_steps or voices";
    if (c["statement"].asString() != kSeedPlanDistanceStatement) return "statement";
    const auto& seeds = c["seeds"].asArray();
    const auto& plans = c["plans"].asArray();
    if (!c["seeds"].isArray() || seeds.empty()) return "seeds";
    for (std::size_t i = 0; i < seeds.size(); ++i)
        if (!seeds[i].isInt() || seeds[i].asInt() != static_cast<std::int64_t>(i + 1)) return "seeds are not 1..N";
    if (!c["plans"].isArray() || plans.size() < 2) return "plans";
    for (const auto& p : plans)
        if (!p["file"].isString() || !p["sha256"].isString()) return "plan without file or sha256";
    const std::size_t n = seeds.size();
    const std::size_t np = plans.size();

    // Expected pair order: within each plan seed a < seed b (between_seed), then plan i < plan j, every seed with every seed.
    struct Want {
        const char* kind;
        std::size_t pa, sa, pb, sb;
    };
    std::vector<Want> want;
    for (std::size_t i = 0; i < np; ++i)
        for (std::size_t a = 0; a < n; ++a)
            for (std::size_t b = a + 1; b < n; ++b) want.push_back({"between_seed", i, a, i, b});
    for (std::size_t i = 0; i < np; ++i)
        for (std::size_t j = i + 1; j < np; ++j)
            for (std::size_t a = 0; a < n; ++a)
                for (std::size_t b = 0; b < n; ++b) want.push_back({"between_plan", i, a, j, b});
    const auto& pairs = c["pairs"].asArray();
    if (!c["pairs"].isArray() || pairs.size() != want.size()) return "number of pairs";

    std::vector<Stats> perPlan(np);
    std::vector<std::vector<Stats>> perPair(np, std::vector<Stats>(np));
    Stats seedPooled, planPooled;
    for (std::size_t k = 0; k < pairs.size(); ++k) {
        const Json& p = pairs[k];
        const Want& w = want[k];
        const std::string at = "pair " + std::to_string(k);
        if (p["plan_a"].asInt(-1) != static_cast<std::int64_t>(w.pa) || p["plan_b"].asInt(-1) != static_cast<std::int64_t>(w.pb) ||
            p["seed_a"].asInt(-1) != seeds[w.sa].asInt() || p["seed_b"].asInt(-1) != seeds[w.sb].asInt())
            return at + ": plans or seeds out of order";
        // A pair of two songs of the same plan is between_seed, of two plans between_plan.
        if (p["kind"].asString() != w.kind) return at + ": kind does not match its plans";
        const Json& d = p["distance"];
        if (!d.isNull() && !(d.isNumber() && d.asDouble() >= 0.0 && d.asDouble() <= 1.0)) return at + ": distance outside 0..1";
        if (noPrint) {
            const bool shouldBeUnknown = noPrint->count({static_cast<std::int64_t>(w.pa), seeds[w.sa].asInt()}) > 0 ||
                                         noPrint->count({static_cast<std::int64_t>(w.pb), seeds[w.sb].asInt()}) > 0;
            if (shouldBeUnknown != d.isNull()) return at + ": a pair with a song without fingerprint must be unknown (null), and only such a pair";
        }
        if (w.pa == w.pb) {
            perPlan[w.pa].add(d);
            seedPooled.add(d);
        } else {
            perPair[w.pa][w.pb].add(d);
            planPooled.add(d);
        }
    }

    const Json& bs = c["between_seed"];
    const auto& pp = bs["per_plan"].asArray();
    if (!bs["per_plan"].isArray() || pp.size() != np) return "between_seed.per_plan size";
    for (std::size_t i = 0; i < np; ++i) {
        if (pp[i]["plan"].asInt(-1) != static_cast<std::int64_t>(i)) return "between_seed.per_plan order";
        if (auto e = checkGroup(pp[i], perPlan[i], tol, "between_seed.per_plan[" + std::to_string(i) + "]"); !e.empty()) return e;
    }
    if (auto e = checkGroup(bs["pooled"], seedPooled, tol, "between_seed.pooled"); !e.empty()) return e;
    const Json& bp = c["between_plan"];
    const auto& pr = bp["per_pair"].asArray();
    if (!bp["per_pair"].isArray() || pr.size() != np * (np - 1) / 2) return "between_plan.per_pair size";
    std::size_t r = 0;
    for (std::size_t i = 0; i < np; ++i)
        for (std::size_t j = i + 1; j < np; ++j, ++r) {
            const Json& which = pr[r]["plans"];
            if (which.size() != 2 || which.asArray()[0].asInt(-1) != static_cast<std::int64_t>(i) ||
                which.asArray()[1].asInt(-1) != static_cast<std::int64_t>(j))
                return "between_plan.per_pair order";
            if (auto e = checkGroup(pr[r], perPair[i][j], tol, "between_plan.per_pair[" + std::to_string(r) + "]"); !e.empty()) return e;
        }
    if (auto e = checkGroup(bp["pooled"], planPooled, tol, "between_plan.pooled"); !e.empty()) return e;

    const Json& diff = c["difference"];
    if (seedPooled.known == 0 || planPooled.known == 0) {
        if (!diff.isNull()) return "difference must be null when a pooled mean is unknown";
    } else {
        const double wantDiff = planPooled.sum / static_cast<double>(planPooled.known) - seedPooled.sum / static_cast<double>(seedPooled.known);
        if (!close(diff, wantDiff, tol)) return "difference is not the pooled between_plan mean minus the pooled between_seed mean";
    }
    return {};
}

// ---------------- planted songs ----------------

// One lead track; onsets from `gaps` (ticks between onsets), pitches as given, duration 200.
Composition song(const std::vector<int>& pitches, const std::vector<int>& gaps) {
    Composition c;
    c.timeMap.setTempo(0, 120.0);
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Lead;
    t.channel = 0;
    Tick at = 0;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = 200;
        n.pitch = pitches[i];
        t.notes.push_back(n);
        at += gaps[i % gaps.size()];
    }
    c.tracks.push_back(t);
    return c;
}

// Plan A: even onsets (every rhythm class 0); seed s changes one note near the end (a different one per seed).
Composition planA(int seed) {
    std::vector<int> p{60, 62, 64, 65, 67, 69, 71, 72, 74, 72, 71, 69};
    p[static_cast<std::size_t>(12 - seed)] += 5;  // the last, 11th or 10th note: most 4-step units stay shared
    return song(p, {240});
}
// Plan B: alternating 240/480 gaps (rhythm classes +2/-2, never 0), so no 4-step unit is shared with plan A.
Composition planB(int seed) {
    std::vector<int> p{55, 50, 57, 52, 59, 54, 61, 56, 63, 58, 65, 60};
    p[static_cast<std::size_t>(12 - seed)] -= 4;
    return song(p, {240, 480});
}
Composition shortSong() { return song({60, 64, 67}, {240}); }

PlanSongs plan(const std::string& file, const std::vector<Composition>& songs) {
    PlanSongs p;
    p.file = file;
    p.sha256 = std::string(64, file[0] == 'a' ? 'a' : 'b');
    for (std::size_t i = 0; i < songs.size(); ++i) p.seeds.push_back(static_cast<std::uint64_t>(i + 1));
    p.songs = songs;
    return p;
}

// The planted report: plans A and B, seeds 1..3; with `withShort`, B's seed 3 is a 3-note song (no fingerprint).
Json report(bool withShort, std::vector<PlanSongs>* used = nullptr) {
    std::vector<PlanSongs> plans{plan("a.mgl", {planA(1), planA(2), planA(3)}),
                                 plan("b.mgl", {planB(1), planB(2), withShort ? shortSong() : planB(3)})};
    if (used) *used = plans;
    Json r = Json::object();
    auto j = seedPlanDistanceJson(plans);
    if (j.ok()) r["distance_comparison"] = j.value();
    return r;
}

double meanOf(const std::vector<double>& v) {
    double s = 0.0;
    for (double x : v) s += x;
    return s / static_cast<double>(v.size());
}

const std::set<SongKey> kAllFingerprinted;

int ac01() {
    // 1. Two plans x 3 seeds: 3 + 3 between_seed pairs, 9 between_plan pairs.
    std::vector<PlanSongs> plans;
    const Json r = report(false, &plans);
    const std::string e = checkComparison(r, &kAllFingerprinted, 1e-12);
    if (!e.empty()) std::fprintf(stderr, "ac01 report rejected: %s\n", e.c_str());
    CHECK(e.empty());
    const Json& c = r["distance_comparison"];
    CHECK(c["pairs"].size() == 15);
    const Json& bs = c["between_seed"];
    const Json& bp = c["between_plan"];
    CHECK(bs["per_plan"].asArray()[0]["pairs"].asInt() == 3 && bs["per_plan"].asArray()[1]["pairs"].asInt() == 3);
    CHECK(bs["pooled"]["pairs"].asInt() == 6 && bs["pooled"]["unknown"].asInt() == 0);
    CHECK(bp["per_pair"].size() == 1 && bp["pooled"]["pairs"].asInt() == 9 && bp["pooled"]["unknown"].asInt() == 0);
    CHECK(c["plans"].asArray()[0]["file"].asString() == "a.mgl" && c["plans"].asArray()[1]["file"].asString() == "b.mgl");
    // Every distance equals an independent fingerprint comparison of the two songs (units of 4 steps, top line).
    std::vector<double> seedD, planD;
    for (const auto& p : c["pairs"].asArray()) {
        const auto& sa = plans[static_cast<std::size_t>(p["plan_a"].asInt())].songs[static_cast<std::size_t>(p["seed_a"].asInt() - 1)];
        const auto& sb = plans[static_cast<std::size_t>(p["plan_b"].asInt())].songs[static_cast<std::size_t>(p["seed_b"].asInt() - 1)];
        const FingerprintComparison fc =
            compareFingerprints(invariantFingerprint(sa, 4, FingerprintVoices::Top), invariantFingerprint(sb, 4, FingerprintVoices::Top));
        CHECK(fc.known && p["distance"].isNumber() && p["distance"].asDouble() == fc.distance);
        if (p["kind"].asString() == "between_plan") {
            CHECK(p["distance"].asDouble() == 1.0);  // no shared unit between the plans
            planD.push_back(fc.distance);
        } else {
            CHECK(p["distance"].asDouble() < 1.0);  // seed variants share most units
            seedD.push_back(fc.distance);
        }
    }
    CHECK(seedD.size() == 6 && planD.size() == 9);
    CHECK(std::fabs(bs["pooled"]["mean"].asDouble() - meanOf(seedD)) <= 1e-12);
    CHECK(std::fabs(bp["pooled"]["mean"].asDouble() - meanOf(planD)) <= 1e-12);
    CHECK(c["difference"].isNumber() && c["difference"].asDouble() > 0.0);
    CHECK(std::fabs(c["difference"].asDouble() - (meanOf(planD) - meanOf(seedD))) <= 1e-12);
    // Deterministic: byte-identical on a rerun.
    CHECK(report(false)["distance_comparison"].dump(1) == c.dump(1));

    // 2. A 3-note song has no fingerprint: its pairs are unknown, counted in `unknown`, never in a mean.
    const Json rs = report(true);
    CHECK(invariantFingerprint(shortSong(), 4, FingerprintVoices::Top).empty());
    const std::set<SongKey> shortSongs{{1, 3}};
    const std::string es = checkComparison(rs, &shortSongs, 1e-12);
    if (!es.empty()) std::fprintf(stderr, "short-song report rejected: %s\n", es.c_str());
    CHECK(es.empty());
    const Json& cs = rs["distance_comparison"];
    CHECK(cs["between_seed"]["per_plan"].asArray()[1]["unknown"].asInt() == 2);
    CHECK(cs["between_seed"]["per_plan"].asArray()[1]["pairs"].asInt() == 3);
    CHECK(cs["between_plan"]["pooled"]["unknown"].asInt() == 3 && cs["between_plan"]["pooled"]["pairs"].asInt() == 9);
    CHECK(cs["between_plan"]["pooled"]["mean"].asDouble() == 1.0);  // the six known pairs, not (6 + 0 + 0 + 0) / 9

    // 3. One seed: no between_seed pair, mean null, difference null; one between_plan pair.
    auto one = seedPlanDistanceJson({plan("a.mgl", {planA(1)}), plan("b.mgl", {planB(1)})});
    CHECK(one.ok());
    Json r1 = Json::object();
    r1["distance_comparison"] = one.value();
    CHECK(checkComparison(r1, &kAllFingerprinted).empty());
    CHECK(one.value()["between_seed"]["pooled"]["pairs"].asInt() == 0 && one.value()["between_seed"]["pooled"]["mean"].isNull());
    CHECK(one.value()["between_plan"]["pooled"]["pairs"].asInt() == 1 && one.value()["difference"].isNull());

    // 3b. The unit size is the near-duplicate default of 4 steps: two songs whose distance at 3 steps differs from the
    // one at 4 (all intervals different, the last one changed: 1 of 3 units differ at 4 steps, 1 of 4 at 3 steps).
    // A comparison that used another unit size would not match (the planted fault fingerprint-unit-steps).
    {
        const Composition x = song({60, 61, 63, 66, 70, 75, 81, 88}, {240});
        const Composition y = song({60, 61, 63, 66, 70, 75, 81, 87}, {240});
        const FingerprintComparison f4 =
            compareFingerprints(invariantFingerprint(x, 4, FingerprintVoices::Top), invariantFingerprint(y, 4, FingerprintVoices::Top));
        const FingerprintComparison f3 =
            compareFingerprints(invariantFingerprint(x, 3, FingerprintVoices::Top), invariantFingerprint(y, 3, FingerprintVoices::Top));
        CHECK(f4.known && f3.known && f4.distance != f3.distance);  // the case can tell the unit sizes apart
        auto u = seedPlanDistanceJson({plan("a.mgl", {x, y}), plan("b.mgl", {y, x})});
        CHECK(u.ok());
        CHECK(u.value()["unit_steps"].asInt() == 4);
        const Json& up = u.value()["pairs"].asArray()[0];
        CHECK(up["kind"].asString() == "between_seed" && up["plan_a"].asInt() == 0);
        CHECK(up["distance"].isNumber() && up["distance"].asDouble() == f4.distance);
    }

    // 4. Refusals: 2 plans x 33 seeds (66 songs), one plan, seed lists that differ.
    std::vector<Composition> many(33);
    auto big = seedPlanDistanceJson({plan("a.mgl", many), plan("b.mgl", many)});
    CHECK(!big.ok() && big.error().code == "analysis.seeds.compare");
    std::vector<Composition> limit(32);
    CHECK(seedPlanDistanceJson({plan("a.mgl", limit), plan("b.mgl", limit)}).ok());  // 64 songs is allowed
    auto single = seedPlanDistanceJson({plan("a.mgl", {planA(1), planA(2)})});
    CHECK(!single.ok() && single.error().code == "analysis.seeds.compare");
    auto uneven = seedPlanDistanceJson({plan("a.mgl", {planA(1), planA(2)}), plan("b.mgl", {planB(1)})});
    CHECK(!uneven.ok() && uneven.error().code == "analysis.seeds.compare");

    std::printf("seed_plan_distance_check: between_seed mean %.6f, between_plan mean %.6f, difference %.6f\n",
                bs["pooled"]["mean"].asDouble(), bp["pooled"]["mean"].asDouble(), c["difference"].asDouble());
    std::printf("seed_plan_distance_check ac01: OK\n");
    return 0;
}

// Recompute a group's counts, mean, min and max as a (wrong) implementation would, from the given distances.
void refill(Json& g, const std::vector<std::optional<double>>& ds) {
    std::int64_t unknown = 0;
    std::vector<double> known;
    for (const auto& d : ds) {
        if (d) known.push_back(*d);
        else ++unknown;
    }
    g["pairs"] = Json(static_cast<std::int64_t>(ds.size()));
    g["unknown"] = Json(unknown);
    if (known.empty()) return;
    double mn = known[0], mx = known[0];
    for (double x : known) {
        mn = std::min(mn, x);
        mx = std::max(mx, x);
    }
    g["mean"] = Json(meanOf(known));
    g["min"] = Json(mn);
    g["max"] = Json(mx);
}

int planted() {
    const Json base = report(true);  // includes unknown pairs (B's seed 3 has 3 notes)
    const std::set<SongKey> shortSongs{{1, 3}};
    CHECK(checkComparison(base, &shortSongs).empty());  // the clean report passes
    int rejected = 0;
    auto expectRejected = [&](const char* name, const Json& bad) {
        const std::string e = checkComparison(bad, &shortSongs);
        std::printf("planted %s: %s\n", name, e.empty() ? "ACCEPTED" : ("rejected (" + e + ")").c_str());
        if (!e.empty()) ++rejected;
    };

    // 1. The passed MG-085/MG-667 state: the seed report without the comparison.
    {
        Json bad = base;
        bad.mutObject().erase("distance_comparison");
        bad["schema"] = "mg.analyze_seeds.v1";
        expectRejected("no_comparison", bad);
    }
    // 2. A same-plan pair counted as between_plan (the first pair: plan 0 seed 1 with plan 0 seed 2).
    {
        Json bad = base;
        Json& p0 = bad["distance_comparison"]["pairs"].mutArray()[0];
        p0["kind"] = "between_plan";
        expectRejected("same_plan_as_between_plan", bad);
    }
    // 3. An unknown pair counted as distance 0, with every count, mean and the difference recomputed to match.
    {
        Json bad = base;
        Json& c = bad["distance_comparison"];
        std::vector<std::optional<double>> seedAll, planAll;
        auto& pairs = c["pairs"].mutArray();
        for (auto& p : pairs) {
            if (p["distance"].isNull()) p["distance"] = Json(0.0);
        }
        std::vector<std::optional<double>> perPlan0, perPlan1;
        for (const auto& p : pairs) {
            const double d = p["distance"].asDouble();
            if (p["kind"].asString() == "between_seed") {
                seedAll.push_back(d);
                (p["plan_a"].asInt() == 0 ? perPlan0 : perPlan1).push_back(d);
            } else {
                planAll.push_back(d);
            }
        }
        refill(c["between_seed"]["per_plan"].mutArray()[0], perPlan0);
        refill(c["between_seed"]["per_plan"].mutArray()[1], perPlan1);
        refill(c["between_seed"]["pooled"], seedAll);
        refill(c["between_plan"]["per_pair"].mutArray()[0], planAll);
        refill(c["between_plan"]["pooled"], planAll);
        c["difference"] = Json(c["between_plan"]["pooled"]["mean"].asDouble() - c["between_seed"]["pooled"]["mean"].asDouble());
        expectRejected("unknown_as_zero", bad);
    }
    // 4. A pooled mean that is not the mean of its known pairs.
    {
        Json bad = base;
        Json& m = bad["distance_comparison"]["between_seed"]["pooled"]["mean"];
        m = Json(m.asDouble() + 0.01);
        expectRejected("pooled_mean_off", bad);
    }
    // 5. The difference with its sign flipped.
    {
        Json bad = base;
        Json& d = bad["distance_comparison"]["difference"];
        CHECK(d.asDouble() > 0.0);
        d = Json(-d.asDouble());
        expectRejected("difference_sign", bad);
    }
    CHECK(rejected == 5);
    std::printf("seed_plan_distance_check planted: OK (%d rejected)\n", rejected);
    return 0;
}

int fileMode(const char* path) {
    std::ifstream in(path, std::ios::binary);
    CHECK(in.good());
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    CHECK(j.ok());
    const Json& result = j.value()["result"];
    const std::string e = checkComparison(result, nullptr, 1e-9);
    if (!e.empty()) std::fprintf(stderr, "answer rejected: %s\n", e.c_str());
    CHECK(e.empty());
    std::printf("seed_plan_distance_check file: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(seed_plan_distance_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "planted") return planted();
    if (mode == "file" && argc > 2) return fileMode(argv[2]);
    std::fprintf(stderr, "usage: seed_plan_distance_check ac01|planted|file <answer.json>\n");
    return 2;
}
