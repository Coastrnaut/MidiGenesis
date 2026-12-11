// MG-1140: listening-excerpt start and section lookup (see listening_excerpt.h).
#include "midigenesis/analysis/listening_excerpt.h"

#include <algorithm>
#include <vector>

namespace mg::analysis::listen {

namespace {

// Exact microseconds * ppq of a tick (integer; the tempo map is stepwise integer).
std::int64_t microsTimesPpq(const TimeMap& tm, Tick t) {
    const Rational r = tm.tickToMicros(t);
    return r.num * (tm.ppq() / r.den);
}

}  // namespace

ExcerptStart excerptStart(const Composition& c) {
    ExcerptStart e;
    Tick lastOff = 0;
    bool any = false;
    for (const auto& tr : c.tracks)
        for (const auto& n : tr.notes) {
            any = true;
            lastOff = std::max(lastOff, n.end());
        }
    e.noNotes = !any;
    const TimeMap& tm = c.timeMap;
    e.lengthSeconds = any ? tm.tickToMicros(lastOff).toDouble() / 1e6 : 0.0;
    if (!any || e.lengthSeconds < kShortSongSeconds) return e;  // bar 1, S = 0
    const std::int64_t lenMp = microsTimesPpq(tm, lastOff);
    int k = 0;
    while (10 * microsTimesPpq(tm, tm.barToTick(k)) < 3 * lenMp) ++k;
    e.startBarIndex = k;
    e.startBar = k + 1;
    e.startTick = tm.barToTick(k);
    e.startSeconds = tm.tickToMicros(e.startTick).toDouble() / 1e6;
    e.startFraction = e.startSeconds / e.lengthSeconds;
    return e;
}

std::string cutUtf8(const std::string& s, std::size_t maxBytes, bool& truncated) {
    truncated = s.size() > maxBytes;
    if (!truncated) return s;
    std::size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;  // s[n] is the first byte cut off
    return s.substr(0, n);
}

SectionAtStart sectionAtBar(const Composition& c, int k) {
    SectionAtStart r;
    std::vector<const Section*> map;
    for (const auto& s : c.sections) map.push_back(&s);
    std::stable_sort(map.begin(), map.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    r.count = static_cast<int>(map.size());
    if (map.empty()) return r;
    int best = -1;
    for (std::size_t i = 0; i < map.size(); ++i)
        if (map[i]->startBar <= k && k < map[i]->startBar + map[i]->bars &&
            (best < 0 || map[i]->startBar >= map[static_cast<std::size_t>(best)]->startBar))
            best = static_cast<int>(i);
    if (best < 0) {
        r.status = k < map.front()->startBar ? "before_first" : "after_last";
        return r;
    }
    const Section& s = *map[static_cast<std::size_t>(best)];
    r.status = "in_section";
    r.label = cutUtf8(s.label, kSectionLabelMaxBytes, r.labelTruncated);
    r.type = s.type;
    r.index = best + 1;
    return r;
}

}  // namespace mg::analysis::listen
