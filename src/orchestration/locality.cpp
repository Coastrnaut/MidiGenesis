// Locality measure (MG-1938). See include/midigenesis/orchestration/locality.h.
#include "midigenesis/orchestration/locality.h"

#include <algorithm>
#include <map>
#include <optional>

namespace mg::orch {
namespace {

struct Placed {
    std::string track;
    int bar = 0;
    const Note* note = nullptr;
};

int startBar(const Composition& c, Tick t) { return c.timeMap.tickToBar(std::max<Tick>(t, 0)).bar + 1; }

std::map<StableId, Placed> index(const Composition& c) {
    std::map<StableId, Placed> m;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) m[n.id] = Placed{t.name, startBar(c, n.start), &n};
    return m;
}

bool covered(const std::vector<IngestScope>& scopes, const Placed& p) {
    for (const auto& s : scopes) {
        if (s.wholeSong) return true;
        if (p.bar < s.fromBar || p.bar > s.toBar) continue;
        if (s.tracks.empty() || std::find(s.tracks.begin(), s.tracks.end(), p.track) != s.tracks.end()) return true;
    }
    return false;
}

}  // namespace

LocalityCount measureLocality(const Composition& base, const Composition& result, const std::vector<IngestScope>& scopes) {
    LocalityCount out;
    const auto before = index(base);
    const auto after = index(result);
    std::map<StableId, std::pair<std::optional<Placed>, std::optional<Placed>>> all;
    for (const auto& [id, p] : before) all[id].first = p;
    for (const auto& [id, p] : after) all[id].second = p;
    for (const auto& [id, pair] : all) {
        const auto& [b, a] = pair;
        if ((b && covered(scopes, *b)) || (a && covered(scopes, *a))) continue;
        ++out.outside;
        std::string what;
        if (!a) what = "removed";
        else if (!b) what = "added";
        else if (b->track != a->track || !(*b->note == *a->note)) what = "changed";
        if (what.empty()) continue;
        ++out.changed;
        if (out.examples.size() < kMaxLocalityExamples) {
            const Placed& where = b ? *b : *a;
            out.examples.push_back(LocalityExample{where.track, where.bar, what});
        }
    }
    return out;
}

std::string localityReportLine(const LocalityCount& count) {
    return "locality: " + std::to_string(count.changed) + " of " + std::to_string(count.outside) +
           " notes outside the declared scope changed (secondary by-construction measure, not a quality or user-outcome claim)";
}

}  // namespace mg::orch
