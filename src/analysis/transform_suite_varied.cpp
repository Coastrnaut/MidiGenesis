// MG-1875 (CAP-0349 part 4): the varied-repeat plant of the one planting library. The MG-792 section transplant at the
// request seed, then a seeded set of V = floor(f * N + 0.5) of its N copied pitched notes moved by a whole step; the
// label states f, N, V and V/N exactly (no band). See include/midigenesis/analysis/transform_suite.h. Labels come from
// construction only: no metric, evaluation or detector header. The portable RandomStream only; one draw per statement.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

bool pitched(const Track& t) { return t.channel != 9 && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

Json noteJson(const Track& t, const Note& n) {
    Json j = Json::object();
    j["start"] = static_cast<std::int64_t>(n.start);
    j["duration"] = static_cast<std::int64_t>(n.duration);
    j["pitch"] = n.pitch;
    j["velocity"] = n.velocity;
    j["track"] = t.name;
    j["track_id"] = static_cast<std::int64_t>(t.id);
    return j;
}

bool sameNote(const Json& a, const Track& t, const Note& n) {
    return a["track"].asString() == t.name && a["track_id"].asInt() == static_cast<std::int64_t>(t.id) &&
           a["start"].asInt() == static_cast<std::int64_t>(n.start) &&
           a["duration"].asInt() == static_cast<std::int64_t>(n.duration) && a["pitch"].asInt() == n.pitch &&
           a["velocity"].asInt() == n.velocity;
}

struct Copied {
    std::size_t track = 0, note = 0;  // index in the output
    std::size_t added = 0;            // index in changes.added_notes
};

}  // namespace

Result<PlantResult> plantVariedRepeat(const Composition& input, const VariedRepeatRequest& request) {
    const double f = request.variedFraction;
    if (!std::isfinite(f) || f < 0.0 || f > 1.0)
        return Result<PlantResult>::fail("transform.bad_fraction", "the varied fraction must be between 0 and 1");
    PlantRequest base;
    base.songId = request.songId;
    base.transform = "section_transplant";
    base.level = 1;
    base.seed = request.seed;
    auto planted = plantCopy(input, base);
    if (!planted.ok()) return planted;
    PlantResult res = planted.value();
    Composition& out = res.output;
    Json& L = res.label;

    // The copied notes of pitched tracks, each matched once to its note in the output, in label order.
    const Json added = L["changes"]["added_notes"];
    std::vector<Json> addedAfter(added.asArray().begin(), added.asArray().end());
    std::vector<Copied> copied;
    std::vector<std::vector<bool>> used(out.tracks.size());
    for (std::size_t ti = 0; ti < out.tracks.size(); ++ti) used[ti].assign(out.tracks[ti].notes.size(), false);
    for (std::size_t a = 0; a < added.asArray().size(); ++a) {
        const Json& entry = added.asArray()[a];
        for (std::size_t ti = 0; ti < out.tracks.size(); ++ti) {
            const Track& t = out.tracks[ti];
            if (!pitched(t)) continue;
            bool found = false;
            for (std::size_t ni = 0; ni < t.notes.size() && !found; ++ni) {
                if (used[ti][ni] || !sameNote(entry, t, t.notes[ni])) continue;
                used[ti][ni] = true;
                copied.push_back({ti, ni, a});
                found = true;
            }
            if (found) break;
        }
    }
    const std::int64_t n = static_cast<std::int64_t>(copied.size());
    if (n == 0) return Result<PlantResult>::fail("transform.no_source", "the repeat holds no pitched note to vary");
    const std::int64_t v = static_cast<std::int64_t>(std::floor(f * static_cast<double>(n) + 0.5));

    // A seeded partial Fisher-Yates picks the V varied notes.
    std::vector<std::size_t> order(copied.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    RandomStream rng = RandomStream(request.seed).substream("varied");
    for (std::int64_t i = 0; i < v; ++i) {
        const std::uint64_t r = rng.below(static_cast<std::uint64_t>(n - i));
        std::swap(order[static_cast<std::size_t>(i)], order[static_cast<std::size_t>(i) + static_cast<std::size_t>(r)]);
    }
    std::vector<std::size_t> chosen(order.begin(), order.begin() + v);
    std::stable_sort(chosen.begin(), chosen.end());

    Json variedNotes = Json::array();
    for (std::size_t c : chosen) {
        Track& t = out.tracks[copied[c].track];
        Note& note = t.notes[copied[c].note];
        Json pair = Json::object();
        pair["before"] = noteJson(t, note);
        note.pitch = note.pitch <= 125 ? note.pitch + 2 : note.pitch - 2;
        pair["after"] = noteJson(t, note);
        addedAfter[copied[c].added] = noteJson(t, note);
        variedNotes.push(pair);
    }
    for (auto& t : out.tracks) t.sortEvents();

    Json gen = Json::object();
    gen["name"] = "transform_suite_varied";
    gen["version"] = kVariedRepeatVersion;
    L["generator"] = gen;
    L["transform"] = "varied_repeat";
    L["params"]["varied_fraction"] = f;
    L["params"]["repeat_notes"] = n;
    L["params"]["varied_notes"] = v;
    L["params"]["achieved_fraction"] = static_cast<double>(v) / static_cast<double>(n);
    Json occ = L["occurrences"].asArray().front();
    occ["type"] = "varied_repeat";
    Json occs = Json::array();
    occs.push(occ);
    L["occurrences"] = occs;
    Json addedJson = Json::array();
    for (const auto& a : addedAfter) addedJson.push(a);
    L["changes"]["added_notes"] = addedJson;
    L["changes"]["varied_notes"] = variedNotes;
    L["output_sha256"] = compositionSha256(out);
    return res;
}

}  // namespace mg::analysis
