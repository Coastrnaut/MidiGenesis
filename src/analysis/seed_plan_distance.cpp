// MG-2309: between-seed and between-plan fingerprint distances (seed_plan_distance.h). Qt-free, no I/O.
#include "midigenesis/analysis/seed_plan_distance.h"

#include <algorithm>
#include <cstddef>
#include <optional>

#include "midigenesis/analysis/diversity.h"

namespace mg::analysis {

namespace {

constexpr int kUnitSteps = 4;

struct Group {
    std::size_t pairs = 0;
    std::size_t unknown = 0;
    double sum = 0.0;
    std::size_t known = 0;
    double min = 0.0;
    double max = 0.0;

    void add(const std::optional<double>& d) {
        ++pairs;
        if (!d) {
            ++unknown;
            return;
        }
        if (known == 0 || *d < min) min = *d;
        if (known == 0 || *d > max) max = *d;
        sum += *d;
        ++known;
    }
    std::optional<double> mean() const {
        if (known == 0) return std::nullopt;
        return sum / static_cast<double>(known);
    }
    Json toJson() const {
        Json g = Json::object();
        g["pairs"] = Json(static_cast<std::int64_t>(pairs));
        g["unknown"] = Json(static_cast<std::int64_t>(unknown));
        if (known == 0) {
            g["mean"] = Json();
            g["min"] = Json();
            g["max"] = Json();
        } else {
            g["mean"] = Json(*mean());
            g["min"] = Json(min);
            g["max"] = Json(max);
        }
        return g;
    }
};

}  // namespace

Result<Json> seedPlanDistanceJson(const std::vector<PlanSongs>& plans) {
    if (plans.size() < 2) return Result<Json>::fail("analysis.seeds.compare", "a distance comparison needs at least 2 plans");
    const auto& seeds = plans.front().seeds;
    std::size_t total = 0;
    for (const auto& p : plans) {
        if (p.seeds != seeds) return Result<Json>::fail("analysis.seeds.compare", "every plan must be realised with the same seeds");
        if (p.songs.size() != p.seeds.size())
            return Result<Json>::fail("analysis.seeds.compare", "every plan must have one song per seed");
        total += p.songs.size();
    }
    if (total > static_cast<std::size_t>(kMaxComparedSongs))
        return Result<Json>::fail("analysis.seeds.compare",
                                  "a distance comparison takes at most " + std::to_string(kMaxComparedSongs) + " songs (plans x seeds)");

    // Each song is fingerprinted once.
    std::vector<std::vector<InvariantFingerprint>> prints(plans.size());
    for (std::size_t i = 0; i < plans.size(); ++i)
        for (const auto& song : plans[i].songs) prints[i].push_back(invariantFingerprint(song, kUnitSteps, FingerprintVoices::Top));

    auto distance = [&](std::size_t pa, std::size_t sa, std::size_t pb, std::size_t sb) -> std::optional<double> {
        const FingerprintComparison c = compareFingerprints(prints[pa][sa], prints[pb][sb]);
        if (!c.known) return std::nullopt;
        return c.distance;
    };

    Json pairs = Json::array();
    auto addPair = [&](const char* kind, std::size_t pa, std::size_t sa, std::size_t pb, std::size_t sb, const std::optional<double>& d) {
        Json p = Json::object();
        p["kind"] = kind;
        p["plan_a"] = Json(static_cast<std::int64_t>(pa));
        p["seed_a"] = Json(seeds[sa]);
        p["plan_b"] = Json(static_cast<std::int64_t>(pb));
        p["seed_b"] = Json(seeds[sb]);
        p["distance"] = d ? Json(*d) : Json();
        pairs.push(std::move(p));
    };

    // Between seed: within each plan, seed a < seed b.
    Group seedPooled;
    Json perPlan = Json::array();
    for (std::size_t i = 0; i < plans.size(); ++i) {
        Group g;
        for (std::size_t a = 0; a < seeds.size(); ++a)
            for (std::size_t b = a + 1; b < seeds.size(); ++b) {
                const auto d = distance(i, a, i, b);
                addPair("between_seed", i, a, i, b, d);
                g.add(d);
                seedPooled.add(d);
            }
        Json row = g.toJson();
        row["plan"] = Json(static_cast<std::int64_t>(i));
        perPlan.push(std::move(row));
    }
    // Between plan: plan i < plan j, every seed a with every seed b.
    Group planPooled;
    Json perPair = Json::array();
    for (std::size_t i = 0; i < plans.size(); ++i)
        for (std::size_t j = i + 1; j < plans.size(); ++j) {
            Group g;
            for (std::size_t a = 0; a < seeds.size(); ++a)
                for (std::size_t b = 0; b < seeds.size(); ++b) {
                    const auto d = distance(i, a, j, b);
                    addPair("between_plan", i, a, j, b, d);
                    g.add(d);
                    planPooled.add(d);
                }
            Json row = g.toJson();
            Json which = Json::array();
            which.push(Json(static_cast<std::int64_t>(i)));
            which.push(Json(static_cast<std::int64_t>(j)));
            row["plans"] = which;
            perPair.push(std::move(row));
        }

    Json out = Json::object();
    out["distance"] = "invariant_fingerprint";
    out["version"] = "1";
    out["unit_steps"] = Json(kUnitSteps);
    out["voices"] = fingerprintVoicesName(FingerprintVoices::Top);
    out["statement"] = kSeedPlanDistanceStatement;
    Json seedList = Json::array();
    for (auto s : seeds) seedList.push(Json(s));
    out["seeds"] = seedList;
    Json planList = Json::array();
    for (const auto& p : plans) {
        Json e = Json::object();
        e["file"] = p.file;
        e["sha256"] = p.sha256;
        planList.push(std::move(e));
    }
    out["plans"] = planList;
    out["pairs"] = pairs;
    Json bs = Json::object();
    bs["pooled"] = seedPooled.toJson();
    bs["per_plan"] = perPlan;
    out["between_seed"] = bs;
    Json bp = Json::object();
    bp["pooled"] = planPooled.toJson();
    bp["per_pair"] = perPair;
    out["between_plan"] = bp;
    const auto ms = seedPooled.mean();
    const auto mp = planPooled.mean();
    out["difference"] = ms && mp ? Json(*mp - *ms) : Json();
    return out;
}

}  // namespace mg::analysis
