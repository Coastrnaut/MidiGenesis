// Time axis of the arrangement timeline (MG-1386). See include/midigenesis/timeline/time_axis.h.
#include "midigenesis/timeline/time_axis.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "midigenesis/pianoroll/scene.h"

namespace mg::tl {

namespace {

constexpr std::int64_t kMicrosPerSecond = 1'000'000;

Error outOfRange() { return Error{"timeline.time_range", "the song is too long for the time view"}; }

// Start and end in places; the end is at least one place after the start.
Status toPlaces(const TimeMap& tm, Tick& begin, Tick& end) {
    const auto b = placeOfTick(tm, begin);
    const auto e = placeOfTick(tm, end);
    if (!b.ok()) return b.error();
    if (!e.ok()) return e.error();
    begin = b.value();
    end = std::max(begin + 1, e.value());
    return okStatus();
}

}  // namespace

Result<Tick> placeOfTick(const TimeMap& tm, Tick tick) {
    if (tick < 0) return outOfRange();
    try {
        const Rational us = tm.tickToMicros(tick);
        const std::int64_t second = us.den * kMicrosPerSecond;  // den <= 32,767
        const std::int64_t seconds = us.num / second;
        if (seconds >= roll::kMaxTick / kPlacesPerSecond) return outOfRange();
        return Tick{seconds * kPlacesPerSecond + (us.num % second) * kPlacesPerSecond / second};
    } catch (const std::overflow_error&) {
        return outOfRange();
    }
}

Tick tickAtPlace(const TimeMap& tm, Tick place) {
    if (place < 0) return 0;
    // Every tick before the start of the next place belongs to this one or an earlier one.
    const Tick next = std::min(place, roll::kMaxTick) + 1;
    Tick tick = 0;
    try {
        tick = tm.microsToTickExact(Rational(next * kMicrosPerSecond, kPlacesPerSecond));
    } catch (const std::overflow_error&) {
        return roll::kMaxTick;
    }
    const auto at = placeOfTick(tm, tick);
    return tick > 0 && at.ok() && at.value() > place ? tick - 1 : tick;  // the tick exactly at the next place
}

Result<Timeline> timeCopy(const Timeline& tl) {
    Timeline out = tl;
    const TimeMap& tm = tl.timeMap_;
    for (auto& s : out.sections_)
        if (auto st = toPlaces(tm, s.begin, s.end); !st.ok()) return st.error();
    for (auto& r : out.regions_)
        if (auto st = toPlaces(tm, r.begin, r.end); !st.ok()) return st.error();
    for (auto& lane : out.lanes_)
        for (auto& c : lane.clips) {
            if (auto st = toPlaces(tm, c.begin, c.end); !st.ok()) return st.error();
            if (auto st = toPlaces(tm, c.firstStart, c.lastEnd); !st.ok()) return st.error();
        }
    const auto end = placeOfTick(tm, tl.endTick_);
    if (!end.ok()) return end.error();
    out.endTick_ = end.value();
    return out;
}

Result<Composition> timeCopy(const Composition& song) {
    Composition out = song;
    for (auto& track : out.tracks) {
        std::vector<Note> notes;
        notes.reserve(track.notes.size());
        for (Note n : track.notes) {
            if (n.duration <= 0 || n.start < 0 || n.start > roll::kMaxTick - n.duration) continue;
            Tick begin = n.start, end = n.end();
            if (auto st = toPlaces(song.timeMap, begin, end); !st.ok()) return st.error();
            n.start = begin;
            n.duration = end - begin;
            notes.push_back(std::move(n));
        }
        track.notes = std::move(notes);
    }
    return out;
}

}  // namespace mg::tl
