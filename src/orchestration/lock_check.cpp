// The lock check before saving (MG-3558).
#include "midigenesis/orchestration/lock_check.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

namespace {

constexpr std::size_t kMaxParts = 8;       // locks named in one refusal
constexpr std::size_t kMaxBarRanges = 6;   // bar ranges named per track
constexpr std::size_t kMaxTracks = 6;      // tracks named per lock

using BarRanges = std::map<int, int>;  // first bar -> last bar, counted from 1

// Adds the bars that [start, end) touches.
void addBars(BarRanges& bars, const TimeMap& time, Tick start, Tick end) {
    const int first = time.tickToBar(std::max<Tick>(start, 0)).bar + 1;
    const int last = time.tickToBar(std::max<Tick>(std::max(end - 1, start), 0)).bar + 1;
    int& known = bars[first];
    known = std::max(known, last);
}

// "bar 5", "bars 5-8", "bars 1, 3-4"; neighbours are joined.
std::string barsText(const BarRanges& bars) {
    std::vector<std::pair<int, int>> joined;
    for (const auto& [first, last] : bars) {
        if (!joined.empty() && first <= joined.back().second + 1) joined.back().second = std::max(joined.back().second, last);
        else joined.emplace_back(first, last);
    }
    if (joined.empty()) return {};
    std::string out = joined.size() == 1 && joined[0].first == joined[0].second ? "bar " : "bars ";
    for (std::size_t i = 0; i < joined.size(); ++i) {
        if (i == kMaxBarRanges) return out + " and more";
        if (i > 0) out += ", ";
        out += std::to_string(joined[i].first);
        if (joined[i].second != joined[i].first) out += "-" + std::to_string(joined[i].second);
    }
    return out;
}

std::string barsOf(const TimeMap& time, Tick start, Tick end) {
    BarRanges bars;
    addBars(bars, time, start, end);
    return barsText(bars);
}

Tick soundEnd(const Note& n) { return n.start + std::max<Tick>(n.duration, 1); }

using NoteKey = std::tuple<StableId, Tick, Tick, int, int, int, bool, std::string>;
using ControlKey = std::tuple<Tick, int, int, int>;
NoteKey keyOf(const Note& n) {
    return {n.id, n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation), n.locked, n.motifId};
}
ControlKey keyOf(const ControlEvent& e) { return {e.tick, static_cast<int>(e.type), e.a, e.b}; }

// Adds the bars in which the notes and controller events of one track differ, looking only at what `lock` protects.
void addChangedBars(BarRanges& bars, const TimeMap& time, const Track* before, const Track* after, const RegionLock& lock) {
    std::map<NoteKey, int> notes;  // how often before minus how often after
    std::map<ControlKey, int> controls;
    for (const auto& [track, count] : {std::pair<const Track*, int>{before, 1}, std::pair<const Track*, int>{after, -1}}) {
        if (!track) continue;
        if (lock.kinds & kRegionNotes)
            for (const auto& n : track->notes)
                if (noteSoundsIn(n, lock)) notes[keyOf(n)] += count;
        if (lock.kinds & kRegionControls)
            for (const auto& e : track->controls)
                if (e.tick >= lock.start && e.tick < lock.end) controls[keyOf(e)] += count;
    }
    for (const auto& [key, count] : notes)
        if (count != 0) {
            const Tick start = std::get<1>(key), end = start + std::max<Tick>(std::get<2>(key), 1);
            addBars(bars, time, std::max(start, lock.start), std::min(end, lock.end));
        }
    for (const auto& [key, count] : controls)
        if (count != 0) addBars(bars, time, std::get<0>(key), std::get<0>(key) + 1);
}

std::size_t countId(const Composition& c, StableId id) {
    return static_cast<std::size_t>(std::count_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; }));
}

// The same track in the other version: by its number when that is unique, otherwise by place and name.
const Track* sameTrack(const Composition& from, std::size_t index, const Composition& other) {
    const Track& t = from.tracks[index];
    if (t.id != 0 && countId(from, t.id) == 1 && countId(other, t.id) <= 1) {
        for (const auto& x : other.tracks)
            if (x.id == t.id) return &x;
        return nullptr;
    }
    if (index < other.tracks.size() && other.tracks[index].name == t.name) return &other.tracks[index];
    return nullptr;
}

// Everything in the song: the range used for a locked track.
RegionLock wholeSong() {
    RegionLock l;
    l.start = 0;
    l.end = kMaxRegionLockTick;
    return l;
}

// "track 'Bass' would change in bars 9, 11-12 and track 'Lead' would change in bar 9", "its chords would change" or
// (neither) "its own entry would change".
std::string whatChanges(const Composition& before, const Composition& after, const RegionLock& lock) {
    std::vector<std::string> parts;
    auto add = [&](const Track& named, const BarRanges& bars) {
        if (!bars.empty()) parts.push_back("track '" + named.name + "' would change in " + barsText(bars));
    };
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        if (!regionLockCovers(lock, before.tracks[i].id)) continue;
        BarRanges bars;
        addChangedBars(bars, before.timeMap, &before.tracks[i], sameTrack(before, i, after), lock);
        add(before.tracks[i], bars);
    }
    for (std::size_t i = 0; i < after.tracks.size(); ++i) {  // tracks that are new
        if (!regionLockCovers(lock, after.tracks[i].id) || sameTrack(after, i, before)) continue;
        BarRanges bars;
        addChangedBars(bars, before.timeMap, nullptr, &after.tracks[i], lock);
        add(after.tracks[i], bars);
    }
    RegionLock chords = lock;
    chords.kinds = lock.kinds & kRegionChords;
    if (chords.kinds != 0 && regionMaterialChanged(before, after, chords)) parts.push_back("its chords would change");
    if (parts.empty()) return "its own entry would change";
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i == kMaxTracks) return out + " and " + std::to_string(parts.size() - i) + " more";
        if (i > 0) out += i + 1 == parts.size() ? " and " : ", ";
        out += parts[i];
    }
    return out;
}

std::string trackPart(const Composition& before, const Composition& after, const std::string& key) {
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        const Track& t = before.tracks[i];
        if (!t.locked || trackLockKey(before, i) != key) continue;
        const Track* now = sameTrack(before, i, after);
        BarRanges bars;
        addChangedBars(bars, before.timeMap, &t, now, wholeSong());
        std::string change = "its settings would change";
        if (!now) change = "it would be gone";
        else if (!bars.empty()) change = barsText(bars) + " would change";
        return "track '" + t.name + "' is locked (" + change + ")";
    }
    return key + " is locked";
}

std::string notePart(const Composition& before, const std::string& key) {
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes)
            if (n.locked && "note:" + std::to_string(n.id) == key)
                return "note " + std::to_string(n.id) + " of track '" + t.name + "' in " + barsOf(before.timeMap, n.start, soundEnd(n)) + " is locked";
    return key + " is locked";
}

std::string chordPart(const Composition& before, const std::string& key) {
    for (std::size_t i = 0; i < before.chords.size(); ++i)
        if ("chord:" + std::to_string(i) == key) {
            const ChordEvent& ch = before.chords[i];
            return "the chord " + ch.symbol + " in " + barsOf(before.timeMap, ch.start, ch.start + std::max<Tick>(ch.duration, 1)) + " is locked";
        }
    return key + " is locked";
}

std::string sectionPart(const Composition& before, const Composition& after, const std::string& label) {
    // Two locked sections may have one name; the first whose material differs is named, otherwise the first.
    const auto regions = lockedSectionRegions(before);
    const RegionLock* found = nullptr;
    for (const auto& r : regions) {
        if (r.reason != label) continue;
        if (!found) found = &r;
        if (regionMaterialChanged(before, after, r)) {
            found = &r;
            break;
        }
    }
    if (!found) return "section '" + label + "' is locked";
    return "section '" + label + "' (" + barsOf(before.timeMap, found->start, found->end) + ") is locked (" + whatChanges(before, after, *found) + ")";
}

std::string regionName(const Composition& before, const RegionLock& l) {
    return "region lock " + l.id + " (" + barsOf(before.timeMap, l.start, l.end) + ", reason: " + l.reason + ")";
}

std::string partOf(const Composition& before, const Composition& after, const std::string& key) {
    if (key.rfind("track:", 0) == 0) return trackPart(before, after, key);
    if (key.rfind("note:", 0) == 0) return notePart(before, key);
    if (key.rfind("chord:", 0) == 0) return chordPart(before, key);
    if (key.rfind("section:", 0) == 0) return sectionPart(before, after, key.substr(8));
    if (key == "region:malformed") return "the region locks stored in the song cannot be read, so nothing in it may change";
    if (auto locks = regionLocksOf(before); locks.ok())
        for (const auto& l : locks.value())
            if ("region:" + l.id == key) return regionName(before, l) + " is set (" + whatChanges(before, after, l) + ")";
    return key + " is locked";
}

// Region locks that `after` no longer holds as they were. When the stored locks cannot be read, they must stay as stored.
std::vector<std::string> lostRegionLocks(const Composition& before, const Composition& after) {
    std::vector<std::string> out;
    const auto kept = regionLockSummaryKeys(after);
    auto isKept = [&](const std::string& key) { return std::find(kept.begin(), kept.end(), key) != kept.end(); };
    const auto locks = regionLocksOf(before);
    if (!locks.ok()) {
        for (const auto& key : regionLockSummaryKeys(before))
            if (!isKept(key)) out.push_back("the region locks stored in the song cannot be read and would be lost");
        return out;
    }
    for (const auto& l : locks.value())
        if (!isKept(l.id + "#" + regionLockDigest(l))) out.push_back(regionName(before, l) + " would be lost");
    return out;
}

}  // namespace

Status checkLocksBeforeSaving(const Composition& before, const Composition& after) {
    std::vector<std::string> parts;
    std::set<std::string> seen;
    for (const auto& key : lockViolations(before, after))
        if (seen.insert(key).second) parts.push_back(partOf(before, after, key));
    for (auto& lost : lostRegionLocks(before, after)) parts.push_back(std::move(lost));
    if (parts.empty()) return okStatus();
    std::string text = "the change touches locked material, so nothing was saved: ";
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i == kMaxParts) {
            text += " and " + std::to_string(parts.size() - i) + " more";
            break;
        }
        if (i > 0) text += "; ";
        text += parts[i];
    }
    return Status::fail("locks.refused", text + ". Unlock it first, or leave it out of the change.");
}

}  // namespace mg::orch
