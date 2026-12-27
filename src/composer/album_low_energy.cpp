// MG-1423: the low-energy sequence profile. See midigenesis/composer/album_low_energy.h.
#include "midigenesis/composer/album_low_energy.h"

#include <algorithm>
#include <numeric>

namespace mg::album {

LowEnergyPlan lowEnergyPlan(const std::vector<TrackReadings>& readings) {
    LowEnergyPlan p;
    const std::size_t n = readings.size();
    if (n == 0) return p;
    p.zone = (n + 2) / 3;
    std::vector<std::size_t> idx(n);
    std::iota(idx.begin(), idx.end(), std::size_t{0});
    std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return readings[a].energy < readings[b].energy; });
    p.lowSet.assign(idx.begin(), idx.begin() + static_cast<std::ptrdiff_t>(p.zone));
    return p;
}

std::size_t lowEnergyBreaks(const LowEnergyPlan& plan, const std::vector<std::size_t>& order) {
    std::size_t breaks = 0;
    for (std::size_t pos = 0; pos < order.size() && pos < plan.zone; ++pos)
        if (std::find(plan.lowSet.begin(), plan.lowSet.end(), order[pos]) != plan.lowSet.end()) ++breaks;
    return breaks;
}

Json lowEnergyJson(const LowEnergyPlan& plan, const std::vector<TrackReadings>& readings, const std::vector<std::size_t>& order) {
    JsonArray low, zone, positions;
    for (std::size_t k : plan.lowSet) {
        low.push_back(Json(JsonObject{{"energy", Json(readings[k].energy)}, {"id", Json(readings[k].trackId)}}));
        std::size_t at = 0;
        for (std::size_t pos = 0; pos < order.size(); ++pos)
            if (order[pos] == k) at = pos + 1;
        positions.push_back(Json(JsonObject{{"id", Json(readings[k].trackId)}, {"position", Json(static_cast<std::int64_t>(at))}}));
    }
    for (std::size_t z = 1; z <= plan.zone; ++z) zone.push_back(Json(static_cast<std::int64_t>(z)));
    const std::size_t breaks = lowEnergyBreaks(plan, order);
    const std::string statement = breaks == 0
        ? "advisory: the proposed order keeps the " + std::to_string(plan.lowSet.size()) + " lowest-energy " +
              (plan.lowSet.size() == 1 ? "song" : "songs") + " out of the first " + std::to_string(plan.zone) +
              (plan.zone == 1 ? " position" : " positions") + "; the album is not re-ordered"
        : "advisory: the proposed order still places " + std::to_string(breaks) + " lowest-energy " + (breaks == 1 ? "song" : "songs") +
              " in the first " + std::to_string(plan.zone) + (plan.zone == 1 ? " position" : " positions") + "; the album is not re-ordered";
    return Json(JsonObject{{"breaks", Json(static_cast<std::int64_t>(breaks))},
                           {"keeps_away", Json(breaks == 0)},
                           {"low_set", Json(std::move(low))},
                           {"opener_zone", Json(std::move(zone))},
                           {"positions", Json(std::move(positions))},
                           {"profile", Json(kLowEnergyProfileName)},
                           {"statement", Json(statement)}});
}

}  // namespace mg::album
