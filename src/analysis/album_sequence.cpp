// MG-765 (R6-101): album sequencing with relation objectives and an exact permutation baseline (see the header).
// Step costs come from the MG-759 measurements (measurePair, measureSeam), taken once per distinct step declaration and
// ordered pair of measured tracks; a declaration with free key, free tempo and no seam band costs nothing, so it is not
// measured. Orders are enumerated in lexicographic order of input positions (exhaustive) or drawn by a seeded
// Fisher-Yates shuffle (sampled); the first best order in that sense is kept, so ties go to the input rank.
// Qt-free, offline, deterministic.
#include "midigenesis/analysis/album_sequence.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

constexpr double kDistanceQuantum = 1e9;  // seam distance compared at 1e-9 band widths

struct StepCost {
    std::size_t relation = 0, seam = 0;
    double distance = 0.0;
};

// Cost table of one step declaration over every ordered pair (i, j), i != j, of the n measured tracks.
struct CostTable {
    std::vector<StepCost> cells;  // i * n + j
};

bool costsNothing(const album::PairRelation& d) {
    return d.key == "free" && d.tempo.relation == "free" && d.seams.empty();
}

CostTable measureTable(const album::PairRelation& d, const std::vector<const Composition*>& songs) {
    const std::size_t n = songs.size();
    CostTable t;
    t.cells.assign(n * n, StepCost{});
    if (costsNothing(d)) return t;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            StepCost& c = t.cells[i * n + j];
            if (d.key != "free" || d.tempo.relation != "free") {
                const PairResult p = measurePair(d, *songs[i], *songs[j]);
                c.relation += p.keyOutcome.outcome == "fail" ? 1 : 0;
                c.relation += p.tempoOutcome.outcome == "fail" ? 1 : 0;
            }
            if (!d.seams.empty()) {
                const SeamResult s = measureSeam(d, *songs[i], *songs[j]);
                for (const auto& [id, m] : s.metrics) {
                    if (m.outcome.outcome == "fail") ++c.seam;
                    if (m.band && m.value) {
                        const auto [lo, hi] = *m.band;
                        const double v = *m.value;
                        c.distance += std::max({0.0, lo - v, v - hi}) / std::max(hi - lo, 1e-9);
                    }
                }
            }
        }
    return t;
}

struct Evaluated {
    std::size_t violations = 0;
    long long distance = 0;  // quantised
    bool operator<(const Evaluated& o) const { return std::tie(violations, distance) < std::tie(o.violations, o.distance); }
    bool operator==(const Evaluated& o) const = default;
};

double round6(double v) { return std::round(v * 1e6) / 1e6; }

std::optional<double> percentileOf(const Evaluated& x, const std::vector<Evaluated>& sorted, bool selfIncluded) {
    if (sorted.size() < 2) return std::nullopt;
    const auto lo = std::lower_bound(sorted.begin(), sorted.end(), x);
    const auto hi = std::upper_bound(sorted.begin(), sorted.end(), x);
    const double worse = static_cast<double>(sorted.end() - hi);
    double equal = static_cast<double>(hi - lo);
    if (selfIncluded && equal > 0) equal -= 1.0;  // half of the OTHER orders with an equal value (FR-003)
    return round6(100.0 * (worse + equal / 2.0) / static_cast<double>(sorted.size()));
}

Json optNumber(const std::optional<double>& v) { return v ? Json(round6(*v)) : Json(); }

Json objectiveJson(const SeqObjective& o) {
    Json j = Json::object();
    Json order = Json::array();
    for (const auto& id : o.order) order.push(id);
    j["order"] = order;
    Json v = Json::object();
    v["total"] = Json(static_cast<std::uint64_t>(o.total()));
    v["relation"] = Json(static_cast<std::uint64_t>(o.relation));
    v["seam"] = Json(static_cast<std::uint64_t>(o.seam));
    v["profile"] = Json(static_cast<std::uint64_t>(o.profile));
    j["violations"] = v;
    j["seam_distance"] = Json(std::round(o.seamDistance * kDistanceQuantum) / kDistanceQuantum);
    j["percentile"] = optNumber(o.percentile);
    return j;
}

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

SeqCurvePoint curvePoint(int position, const SeqTrack& t) {
    SeqCurvePoint p;
    p.position = position;
    p.track = t.id;
    p.energy = t.energy;
    const Composition& c = *t.song;
    p.tempo = c.timeMap.bpmAt(0);
    std::size_t notes = 0;
    double pitchSum = 0.0;
    for (const auto& tr : c.tracks) {
        if (!pitched(tr)) continue;
        for (const auto& n : tr.notes) {
            ++notes;
            pitchSum += n.pitch;
        }
    }
    const Tick end = c.endTick();
    if (end > 0) {
        const int bars = c.timeMap.tickToBar(end - 1).bar + 1;
        p.density = static_cast<double>(notes) / static_cast<double>(bars);
    }
    if (notes > 0) p.registerMean = pitchSum / static_cast<double>(notes);
    return p;
}

}  // namespace

Result<SeqReport> albumSequence(const std::vector<SeqTrack>& tracks, const album::RelationPlan& given,
                                const ProfileScorer* profile, const SeqOptions& options) {
    if (auto s = album::validateRelationPlan(given); !s.ok()) return s.error();
    SeqReport r;
    r.profile = profile ? options.profile : std::string("none");
    r.planSource = options.planSource;

    std::vector<std::size_t> measured;  // indices into `tracks`
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        if (tracks[i].song) measured.push_back(i);
        else r.notMeasured.push_back(tracks[i].id);
    }
    const std::size_t n = measured.size();
    std::vector<const Composition*> songs;
    for (auto i : measured) songs.push_back(tracks[i].song);

    // Plan length: one step per adjacent pair of measured tracks, else the all-free default (measure only).
    album::RelationPlan plan = given;
    const std::size_t steps = n > 0 ? n - 1 : 0;
    if (plan.pairs.size() != steps) {
        r.planReason = "the plan has " + std::to_string(plan.pairs.size()) + " steps for " + std::to_string(n) +
                       " measured tracks (" + std::to_string(steps) + " needed); the all-free default is used";
        r.planSource = "default";
        plan = album::defaultRelationPlan(n);
    }

    std::vector<std::size_t> identity(n);
    std::iota(identity.begin(), identity.end(), std::size_t{0});
    const auto fill = [&](SeqObjective& o, const std::vector<std::size_t>& order) {
        o.indices = order;
        o.order.clear();
        for (auto k : order) o.order.push_back(tracks[measured[k]].id);
    };

    if (n < 2) {
        r.nothingToOrder = true;
        r.method = "none";
        r.orders = n;
        fill(r.chosen, identity);
        fill(r.current, identity);
        if (n == 1) r.distribution[0] = 1;
        for (std::size_t k = 0; k < n; ++k) r.curves.push_back(curvePoint(static_cast<int>(k) + 1, tracks[measured[k]]));
        return r;
    }

    // Cost tables, one per distinct declaration (canonical JSON of the step).
    std::map<std::string, std::size_t> tableOf;
    std::vector<CostTable> tables;
    std::vector<std::size_t> stepTable(steps);
    for (std::size_t p = 0; p < steps; ++p) {
        album::RelationPlan one;
        one.pairs = {plan.pairs[p]};
        const std::string key = album::relationPlanToJson(one).dump();
        auto it = tableOf.find(key);
        if (it == tableOf.end()) {
            it = tableOf.emplace(key, tables.size()).first;
            tables.push_back(measureTable(plan.pairs[p], songs));
        }
        stepTable[p] = it->second;
    }

    const auto score = [&](const std::vector<std::size_t>& order, SeqObjective* out) -> Result<Evaluated> {
        std::size_t relation = 0, seam = 0, prof = 0;
        double distance = 0.0;
        for (std::size_t p = 0; p < steps; ++p) {
            const StepCost& c = tables[stepTable[p]].cells[order[p] * n + order[p + 1]];
            relation += c.relation;
            seam += c.seam;
            distance += c.distance;
        }
        if (profile) {
            const auto s = (*profile)(order);
            if (!s) return Result<Evaluated>::fail("ws.album.order_profile", "unknown order profile " + options.profile);
            prof = *s;
        }
        if (out) {
            out->relation = relation;
            out->seam = seam;
            out->profile = prof;
            out->seamDistance = distance;
        }
        return Evaluated{relation + seam + prof, std::llround(distance * kDistanceQuantum)};
    };

    std::vector<Evaluated> values;
    std::vector<std::size_t> best;
    Evaluated bestValue;
    const auto consider = [&](const std::vector<std::size_t>& order, const Evaluated& v) {
        if (best.empty() || v < bestValue || (v == bestValue && order < best)) {
            best = order;
            bestValue = v;
        }
    };

    auto current = score(identity, &r.current);
    if (!current.ok()) return current.error();
    fill(r.current, identity);
    bool selfIncluded = true;
    if (static_cast<long long>(n) <= options.exactLimit) {
        r.method = "exhaustive";
        std::vector<std::size_t> order = identity;
        do {
            auto v = score(order, nullptr);
            if (!v.ok()) return v.error();
            values.push_back(v.value());
            consider(order, v.value());
        } while (std::next_permutation(order.begin(), order.end()));
    } else {
        r.method = "sampled";
        r.seed = options.seed;
        selfIncluded = false;
        RandomStream rng = RandomStream(options.seed).substream("album-sequence");
        consider(identity, current.value());
        for (std::size_t s = 0; s < options.samples; ++s) {
            std::vector<std::size_t> order = identity;
            rng.shuffle(order);
            auto v = score(order, nullptr);
            if (!v.ok()) return v.error();
            values.push_back(v.value());
            consider(order, v.value());
        }
    }
    r.orders = values.size();
    for (const auto& v : values) ++r.distribution[v.violations];
    std::sort(values.begin(), values.end());

    (void)score(best, &r.chosen);
    fill(r.chosen, best);
    r.chosen.percentile = percentileOf(bestValue, values, selfIncluded);
    r.current.percentile = percentileOf(current.value(), values, selfIncluded);
    for (std::size_t k = 0; k < n; ++k) r.curves.push_back(curvePoint(static_cast<int>(k) + 1, tracks[measured[best[k]]]));
    return r;
}

Json albumSequenceJson(const SeqReport& r) {
    Json j = Json::object();
    j["schema"] = kAlbumSequenceSchema;
    j["method"] = r.method;
    j["orders"] = Json(static_cast<std::uint64_t>(r.orders));
    if (r.seed) j["seed"] = Json(*r.seed);
    j["profile"] = r.profile;
    j["plan_source"] = r.planSource;
    if (!r.planReason.empty()) j["plan_reason"] = r.planReason;
    j["chosen"] = objectiveJson(r.chosen);
    j["current"] = objectiveJson(r.current);
    Json d = Json::object();
    for (const auto& [v, count] : r.distribution) d[std::to_string(v)] = Json(static_cast<std::uint64_t>(count));
    j["distribution"] = d;
    Json curves = Json::array();
    for (const auto& p : r.curves) {
        Json c = Json::object();
        c["position"] = Json(p.position);
        c["track"] = p.track;
        c["energy"] = optNumber(p.energy);
        c["tempo"] = optNumber(p.tempo);
        c["density"] = optNumber(p.density);
        c["register"] = optNumber(p.registerMean);
        curves.push(c);
    }
    j["curves"] = curves;
    Json nm = Json::array();
    for (const auto& id : r.notMeasured) nm.push(id);
    j["not_measured"] = nm;
    j["statement"] = r.nothingToOrder ? std::string("Nothing to order: fewer than two measured tracks. ") + kAlbumSequenceStatement
                                      : std::string(kAlbumSequenceStatement);
    return j;
}

}  // namespace mg::analysis
