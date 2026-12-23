// MG-1880: album continuity percentiles (see the header).
#include "midigenesis/analysis/album_continuity.h"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

constexpr double kQuantum = 1e9;  // values compared at 1e-9

double round6(double v) { return std::round(v * 1e6) / 1e6; }
Json optNumber(const std::optional<double>& v) { return v ? Json(round6(*v)) : Json(); }

}  // namespace

std::optional<double> continuityOrderValue(const ContinuityPairValues& pairs, std::size_t n, const std::vector<std::size_t>& order) {
    double sum = 0.0;
    std::size_t count = 0;
    for (std::size_t p = 0; p + 1 < order.size(); ++p) {
        const auto& v = pairs[order[p] * n + order[p + 1]];
        if (!v) continue;
        sum += *v;
        ++count;
    }
    if (count == 0) return std::nullopt;
    return sum / static_cast<double>(count);
}

ContinuityReport albumContinuity(const std::vector<SeqTrack>& tracks, const SeqOptions& options) {
    ContinuityReport r;
    std::vector<const SeqTrack*> measured;
    for (const auto& t : tracks) {
        if (t.song) measured.push_back(&t);
        else r.notMeasured.push_back(t.id);
    }
    const std::size_t n = measured.size();
    for (const auto* t : measured) r.order.push_back(t->id);
    const auto& ids = album::albumSeamFieldIds();

    // Pair values, one measurement per ordered pair under the all-free join.
    std::vector<ContinuityPairValues> pairs(ids.size(), ContinuityPairValues(n * n));
    const album::PairRelation freeJoin;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            const SeamResult s = measureSeam(freeJoin, *measured[i]->song, *measured[j]->song);
            for (std::size_t m = 0; m < ids.size(); ++m)
                if (auto it = s.metrics.find(ids[m]); it != s.metrics.end()) pairs[m][i * n + j] = it->second.value;
        }

    std::vector<std::size_t> identity(n);
    std::iota(identity.begin(), identity.end(), std::size_t{0});
    std::vector<std::vector<long long>> values(ids.size());  // defined control values, quantised
    const auto add = [&](const std::vector<std::size_t>& order) {
        for (std::size_t m = 0; m < ids.size(); ++m)
            if (auto v = continuityOrderValue(pairs[m], n, order)) values[m].push_back(std::llround(*v * kQuantum));
    };
    bool selfIncluded = true;
    if (n < 2) {
        r.method = "none";
        r.orders = n;
    } else if (static_cast<long long>(n) <= options.exactLimit) {
        r.method = "exhaustive";
        std::vector<std::size_t> order = identity;
        do {
            add(order);
            ++r.orders;
        } while (std::next_permutation(order.begin(), order.end()));
    } else {
        r.method = "sampled";
        r.seed = options.seed;
        selfIncluded = false;
        RandomStream rng = RandomStream(options.seed).substream("album-sequence");
        for (std::size_t s = 0; s < options.samples; ++s) {
            std::vector<std::size_t> order = identity;
            rng.shuffle(order);
            add(order);
            ++r.orders;
        }
    }

    for (std::size_t m = 0; m < ids.size(); ++m) {
        ContinuityRow row;
        row.metric = ids[m];
        row.value = continuityOrderValue(pairs[m], n, identity);
        for (std::size_t p = 0; p + 1 < n; ++p)
            if (pairs[m][identity[p] * n + identity[p + 1]]) ++row.joins;
        row.controls = n < 2 ? 0 : values[m].size();
        if (row.value && row.controls >= 2) {
            const long long x = std::llround(*row.value * kQuantum);
            std::size_t lower = 0, equal = 0;
            for (long long v : values[m]) {
                if (v < x) ++lower;
                else if (v == x) ++equal;
            }
            double eq = static_cast<double>(equal);
            if (selfIncluded && eq > 0) eq -= 1.0;
            row.percentile = round6(100.0 * (static_cast<double>(lower) + eq / 2.0) / static_cast<double>(row.controls));
        }
        r.rows.push_back(row);
    }
    return r;
}

Json albumContinuityJson(const ContinuityReport& r) {
    Json j = Json::object();
    j["schema"] = kAlbumContinuitySchema;
    j["method"] = r.method;
    j["orders"] = Json(static_cast<std::uint64_t>(r.orders));
    if (r.seed) j["seed"] = Json(*r.seed);
    Json order = Json::array();
    for (const auto& id : r.order) order.push(id);
    j["order"] = order;
    Json rows = Json::array();
    for (const auto& row : r.rows) {
        Json o = Json::object();
        o["metric"] = row.metric;
        o["value"] = optNumber(row.value);
        o["joins"] = Json(static_cast<std::uint64_t>(row.joins));
        o["percentile"] = optNumber(row.percentile);
        o["controls"] = Json(static_cast<std::uint64_t>(row.controls));
        rows.push(o);
    }
    j["metrics"] = rows;
    Json nm = Json::array();
    for (const auto& id : r.notMeasured) nm.push(id);
    j["not_measured"] = nm;
    j["statement"] = kAlbumContinuityStatement;
    return j;
}

}  // namespace mg::analysis
