// Arrangement timeline hierarchy (MG-432). See include/midigenesis/timeline/hierarchy.h.
#include "midigenesis/timeline/hierarchy.h"

#include <algorithm>
#include <climits>
#include <numeric>
#include <unordered_set>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/workbench.h"

namespace mg::tl {

namespace {

bool validNote(const Note& n) {
    return n.duration > 0 && n.pitch >= roll::kMinPitch && n.pitch <= roll::kMaxPitch && n.start >= 0 &&
           n.start <= roll::kMaxTick - n.duration;
}

// Smallest bar boundary tick >= t (t >= 0, t <= kMaxTick); bar index of that boundary in *bar.
Tick roundUpToBar(const TimeMap& tm, Tick t, int* bar) {
    BarPosition p = tm.tickToBar(t);
    if (p.tickInBar == 0) {
        *bar = p.bar;
        return t;
    }
    *bar = p.bar + 1;
    return tm.barToTick(p.bar + 1);
}

}  // namespace

std::string_view planStatusName(PlanStatus s) {
    switch (s) {
        case PlanStatus::None: return "none";
        case PlanStatus::Matched: return "matched";
        case PlanStatus::Detached: return "detached";
        case PlanStatus::Unloadable: return "unloadable";
    }
    return "none";
}

std::string_view sectionSourceName(SectionSource s) { return s == SectionSource::Plan ? "plan" : "score"; }

std::string songFingerprint(const Composition& song) { return sha256Hex(toJson(song).dump()); }

std::string sectionKey(std::size_t index, const Section& s) {
    return "sec1/" + std::to_string(index) + "/" + std::to_string(s.startBar) + "/" + s.label;
}

Result<Timeline> Timeline::build(const Composition& song, std::size_t maxNotes) {
    Timeline tl;
    tl.timeMap_ = song.timeMap;
    const TimeMap& tm = tl.timeMap_;

    // Tracks: unique IDs.
    {
        std::unordered_set<StableId> ids;
        for (const auto& t : song.tracks)
            if (!ids.insert(t.id).second)
                return Result<Timeline>::fail("timeline.duplicate_track_id", "track ID " + std::to_string(t.id) + " is used twice");
    }

    // Sections: exact bar ticks. A bar index above this bound could overflow int or the tick domain.
    Tick end = 0;
    for (std::size_t i = 0; i < song.sections.size(); ++i) {
        const Section& s = song.sections[i];
        const std::int64_t endBar = std::int64_t(s.startBar) + s.bars;
        if (s.bars <= 0 || s.startBar < 0 || endBar > INT_MAX)
            return Result<Timeline>::fail("timeline.section_range", "section " + std::to_string(i) + " (" + s.label + ") has an invalid bar range");
        SectionEntry e;
        e.index = i;
        e.key = sectionKey(i, s);
        e.label = s.label;
        e.type = s.type;
        e.startBar = s.startBar;
        e.bars = s.bars;
        e.locked = s.locked;
        // barToTick multiplies ticks-per-bar (<= 4 * ppq * 64 for valid meters) by a bar count < 2^31: < 2^63.
        e.begin = tm.barToTick(s.startBar);
        e.end = tm.barToTick(static_cast<int>(endBar));
        if (e.end > roll::kMaxTick || e.end <= e.begin)
            return Result<Timeline>::fail("timeline.section_range", "section " + std::to_string(i) + " (" + s.label + ") ends beyond the supported tick range");
        end = std::max(end, e.end);
        tl.sections_.push_back(std::move(e));
    }
    for (std::size_t i = 0; i < tl.sections_.size(); ++i)
        for (std::size_t j = i + 1; j < tl.sections_.size(); ++j) {
            auto& a = tl.sections_[i];
            auto& b = tl.sections_[j];
            if (a.begin < b.end && b.begin < a.end) {
                a.overlaps = b.overlaps = true;
                tl.overlaps_ = true;
            }
        }

    // Notes: validity like the MG-407 scene; the end tick covers every valid note.
    std::size_t valid = 0;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) {
            if (!validNote(n)) { ++tl.rejected_; continue; }
            if (++valid > maxNotes)
                return Result<Timeline>::fail("timeline.too_many_notes", "the song has more than " + std::to_string(maxNotes) + " notes");
            end = std::max(end, n.end());
        }
    tl.noteCount_ = valid;
    tl.endTick_ = end > 0 ? roundUpToBar(tm, end, &tl.endBar_) : 0;

    // Regions: sections by (begin, index); the earlier section owns overlaps; gaps fill the rest.
    std::vector<std::size_t> order(tl.sections_.size());
    std::iota(order.begin(), order.end(), std::size_t(0));
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return tl.sections_[a].begin < tl.sections_[b].begin; });
    auto addRegion = [&](RegionKind k, std::size_t sec, Tick b, Tick e) {
        Region r;
        r.kind = k;
        r.section = sec;
        r.begin = b;
        r.end = e;
        r.firstBar = tm.tickToBar(b).bar;
        r.endBar = tm.tickToBar(e - 1).bar + 1;
        tl.regions_.push_back(r);
    };
    Tick cursor = 0;
    for (std::size_t i : order) {
        const auto& s = tl.sections_[i];
        if (s.begin > cursor) addRegion(RegionKind::Gap, kNoSection, cursor, s.begin);
        const Tick b = std::max(cursor, s.begin);
        if (s.end > b) addRegion(RegionKind::Section, i, b, s.end);
        cursor = std::max(cursor, s.end);
    }
    if (tl.endTick_ > cursor) addRegion(RegionKind::Gap, kNoSection, cursor, tl.endTick_);

    // Lanes and clips.
    tl.lanes_.reserve(song.tracks.size());
    std::vector<Clip> scratch(tl.regions_.size());
    for (const auto& t : song.tracks) {
        TrackLane lane;
        lane.trackId = t.id;
        lane.name = t.name;
        lane.role = t.role;
        lane.muted = t.muted;
        lane.solo = t.solo;
        lane.locked = t.locked;
        std::fill(scratch.begin(), scratch.end(), Clip{});
        for (const auto& n : t.notes) {
            if (!validNote(n)) continue;
            ++lane.noteCount;
            const std::size_t r = tl.regionAt(n.start);
            Clip& c = scratch[r];
            if (c.noteCount == 0) { c.firstStart = n.start; c.lastEnd = n.end(); }
            ++c.noteCount;
            if (n.locked || t.locked) ++c.lockedNotes;
            c.firstStart = std::min(c.firstStart, n.start);
            c.lastEnd = std::max(c.lastEnd, n.end());
        }
        for (std::size_t r = 0; r < scratch.size(); ++r) {
            if (scratch[r].noteCount == 0) continue;
            Clip c = scratch[r];
            c.trackId = t.id;
            c.region = r;
            c.begin = tl.regions_[r].begin;
            c.end = tl.regions_[r].end;
            lane.clips.push_back(c);
        }
        tl.lanes_.push_back(std::move(lane));
    }

    // Plan provenance: the stored MGL plan annotates sections; the score stays authoritative.
    const auto ps = orch::wb::planState(song);
    if (!ps.hasPlan) {
        tl.planStatus_ = PlanStatus::None;
    } else if (!ps.project) {
        tl.planStatus_ = PlanStatus::Unloadable;
    } else {
        const auto& planSecs = ps.project->plan.sections;
        bool all = planSecs.size() == tl.sections_.size();
        for (std::size_t i = 0; i < tl.sections_.size(); ++i) {
            const bool match = i < planSecs.size() && planSecs[i].name == tl.sections_[i].label && planSecs[i].bars == tl.sections_[i].bars;
            tl.sections_[i].source = match ? SectionSource::Plan : SectionSource::Score;
            all = all && match;
        }
        tl.planStatus_ = all ? PlanStatus::Matched : PlanStatus::Detached;
    }

    tl.fingerprint_ = songFingerprint(song);
    return tl;
}

const TrackLane* Timeline::lane(StableId trackId) const {
    for (const auto& l : lanes_)
        if (l.trackId == trackId) return &l;
    return nullptr;
}

std::size_t Timeline::regionAt(Tick t) const {
    if (t < 0 || t >= endTick_ || regions_.empty()) return kNoRegion;
    auto it = std::upper_bound(regions_.begin(), regions_.end(), t, [](Tick v, const Region& r) { return v < r.begin; });
    return static_cast<std::size_t>(std::distance(regions_.begin(), it)) - 1;
}

}  // namespace mg::tl
