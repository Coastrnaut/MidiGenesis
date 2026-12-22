// MG-2376 cross-instrument theme return (see theme_return.h). The event rule re-implements MG-214's
// (src/orchestration/specialists/form_specialist.cpp) so that analysis does not depend on orchestration; a parity test
// proves the single-track value equals orch::formSectionSimilarity. Read-only; Qt-free.
#include "theme_return.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>
#include <vector>

namespace mg::analysis::adherence_detail {

namespace {

using Event = std::tuple<int, Tick, int>;  // bar index in section, offset in bar, pitch (relative or absolute)

bool rhythm(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

std::set<Event> events(const Composition& c, const Track& t, const Section& s, int bars, bool absolute) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + bars);
    int lo = 128;
    for (const auto& n : t.notes)
        if (n.start >= a && n.start < b) lo = std::min(lo, n.pitch);
    std::set<Event> e;
    for (const auto& n : t.notes) {
        if (n.start < a || n.start >= b) continue;
        const int bar = c.timeMap.tickToBar(n.start).bar;
        e.insert({bar - s.startBar, n.start - c.timeMap.barToTick(bar), absolute ? n.pitch : n.pitch - lo});
    }
    return e;
}

double jaccard(const std::set<Event>& a, const std::set<Event>& b) {
    std::size_t inter = 0;
    for (const auto& x : a) inter += b.count(x);
    return static_cast<double>(inter) / static_cast<double>(a.size() + b.size() - inter);
}

}  // namespace

ThemeReturn crossTrackReturn(const Composition& c, const Section& source, const Section& target) {
    ThemeReturn r;
    const int n = std::min(source.bars, target.bars);
    std::vector<std::size_t> pitched;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (!rhythm(c.tracks[i])) pitched.push_back(i);
    std::vector<std::set<Event>> src, dst;
    for (std::size_t i : pitched) {
        src.push_back(n >= 1 ? events(c, c.tracks[i], source, n, false) : std::set<Event>{});
        dst.push_back(n >= 1 ? events(c, c.tracks[i], target, n, false) : std::set<Event>{});
    }
    auto none = [](const std::vector<std::set<Event>>& v) { return std::all_of(v.begin(), v.end(), [](const std::set<Event>& e) { return e.empty(); }); };
    if (none(src) || none(dst)) {
        r.reason = "no pitched notes";
        return r;
    }
    std::size_t bs = 0, bc = 0;
    for (std::size_t a = 0; a < pitched.size(); ++a) {
        if (src[a].empty()) continue;
        for (std::size_t b = 0; b < pitched.size(); ++b) {
            if (dst[b].empty()) continue;
            const double v = jaccard(src[a], dst[b]);
            if (v > r.similarity) {
                r.similarity = v;
                bs = a;
                bc = b;
            }
        }
    }
    const Track& st = c.tracks[pitched[bs]];
    const Track& ct = c.tracks[pitched[bc]];
    r.source = st.name;
    r.carrier = ct.name;
    r.exact = events(c, st, source, n, true) == events(c, ct, target, n, true);
    r.met = r.similarity >= 0.8 - 1e-12;
    r.similarity = std::round(r.similarity * 10000.0) / 10000.0;
    return r;
}

}  // namespace mg::analysis::adherence_detail
