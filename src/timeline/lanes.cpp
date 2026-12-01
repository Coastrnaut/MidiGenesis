// Arrangement timeline track lanes (MG-434). See include/midigenesis/timeline/lanes.h.
#include "midigenesis/timeline/lanes.h"

#include <algorithm>

namespace mg::tl {

roll::TrackStyle laneStyle(const roll::TrackPalette& p, StableId id, roll::Theme t, const roll::TrackLayerModel* layers) {
    return roll::trackStyle(p, id, t, layers ? layers->find(id) : nullptr);
}

TickSpan columnSpan(const roll::Viewport& vp, std::int64_t x) {
    const Tick a = vp.firstTickAtX(x);
    return {a, std::max(a + 1, vp.firstTickAtX(x + 1))};
}

DensityStrip densityStrip(const roll::TrackItems* items, const roll::Viewport& vp) {
    DensityStrip d;
    const std::int64_t w = std::max(0, vp.width);
    d.counts.assign(static_cast<std::size_t>(w), 0);
    if (!items || w == 0) return d;
    // Candidates: notes overlapping [span(0).begin, span(w-1).end); each is tested only on nearby columns.
    const Tick lo = columnSpan(vp, 0).begin;
    const Tick hi = columnSpan(vp, w - 1).end;
    std::vector<std::uint32_t> idx;
    items->query({lo, hi}, {roll::kMinPitch, roll::kMaxPitch}, idx);
    for (std::uint32_t i : idx) {
        const roll::NoteItem& n = items->items[i];
        const std::int64_t x0 = std::max<std::int64_t>(0, vp.xOfTick(n.start) - 1);
        const std::int64_t x1 = std::min<std::int64_t>(w - 1, vp.xOfTick(n.end()) + 1);
        for (std::int64_t x = x0; x <= x1; ++x) {
            const TickSpan s = columnSpan(vp, x);
            if (n.start < s.end && n.end() > s.begin) ++d.counts[static_cast<std::size_t>(x)];
        }
    }
    for (auto c : d.counts) d.max = std::max(d.max, c);
    return d;
}

bool anySolo(const Timeline& tl) {
    return std::any_of(tl.lanes().begin(), tl.lanes().end(), [](const TrackLane& l) { return l.solo; });
}

LaneCues laneCues(const TrackLane& lane, bool solo) {
    LaneCues c;
    auto badge = [&](bool on, const char* b) {
        if (!on) return;
        if (!c.badges.empty()) c.badges += ' ';
        c.badges += b;
    };
    badge(lane.muted, "M");
    badge(lane.solo, "S");
    badge(lane.locked, "L");
    c.silencedBySolo = solo && !lane.solo;
    c.description = lane.name + ", track " + std::to_string(lane.trackId) + ": " + std::to_string(lane.noteCount) + " notes in " +
                    std::to_string(lane.clips.size()) + " clips";
    if (lane.muted) c.description += ", muted";
    if (lane.solo) c.description += ", solo";
    if (lane.locked) c.description += ", locked";
    if (c.silencedBySolo) c.description += ", silent (another track is soloed)";
    return c;
}

int laneTop(const TimelineLayout& l, std::size_t lane) { return l.lanesY() + static_cast<int>(lane) * l.laneHeight; }

std::optional<std::size_t> laneAt(const TimelineLayout& l, std::int64_t y, std::size_t laneCount) {
    if (y < l.lanesY() || l.laneHeight <= 0) return std::nullopt;
    const auto i = static_cast<std::size_t>((y - l.lanesY()) / l.laneHeight);
    if (i >= laneCount) return std::nullopt;
    return i;
}

roll::PixelRect clipRect(const Clip& c, const roll::Viewport& vp, int top, int laneHeight) {
    const std::int64_t x0 = vp.xOfTick(c.begin);
    const std::int64_t x1 = std::max(x0 + 1, vp.xOfTick(c.end));
    return {x0, top + 2, x1 - x0, std::max(1, laneHeight - 4)};
}

}  // namespace mg::tl
