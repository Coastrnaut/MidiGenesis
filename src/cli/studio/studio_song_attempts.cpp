// MG-1406: see studio_song_attempts.h.
#include "studio_song_attempts.h"

#include <algorithm>
#include <numeric>

namespace mg::studio {

int bestAttempt(const std::vector<Attempt>& attempts) {
    int best = -1;
    for (int i = 0; i < static_cast<int>(attempts.size()); ++i) {
        const Attempt& a = attempts[static_cast<std::size_t>(i)];
        if (a.failed) continue;
        if (best < 0) {
            best = i;
            continue;
        }
        const Attempt& b = attempts[static_cast<std::size_t>(best)];
        if (a.score > b.score || (a.score == b.score && a.seed < b.seed)) best = i;
    }
    return best;
}

Json attemptsJson(const std::vector<Attempt>& attempts, int kept, const std::string& profile, const std::string& profileNote) {
    std::vector<std::size_t> order(attempts.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return attempts[x].seed < attempts[y].seed; });
    Json list = Json::array();
    for (std::size_t i : order) {
        const Attempt& a = attempts[i];
        Json e = Json::object();
        e["seed"] = Json(static_cast<std::int64_t>(a.seed));
        e["outcome"] = a.failed ? "failed" : static_cast<int>(i) == kept ? "kept" : "scored";
        if (a.failed) {
            e["reason"] = a.reason;
        } else {
            e["score"] = a.score;
            e["coverage"] = a.coverage;
            gen::addEngineSwaps(e, a.engineSwaps);
        }
        list.push(e);
    }
    Json out = Json::object();
    out["requested"] = Json(static_cast<std::int64_t>(attempts.size()));
    out["kept_seed"] = kept >= 0 ? Json(static_cast<std::int64_t>(attempts[static_cast<std::size_t>(kept)].seed)) : Json();
    out["profile"] = profile;
    if (!profileNote.empty()) out["profile_note"] = profileNote;
    out["list"] = list;
    return out;
}

}  // namespace mg::studio
