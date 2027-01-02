// The lock check before saving (MG-3558).
#include "midigenesis/orchestration/lock_check.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/theory/theory.h"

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

// The key in force at a tick: the latest key change at or before it, otherwise the key of the song.
KeySignature keyInForce(const Composition& c, Tick tick) {
    const KeyChange* latest = nullptr;
    for (const auto& k : c.keyChanges)
        if (c.timeMap.barToTick(k.bar) <= tick && (!latest || k.bar >= latest->bar)) latest = &k;
    return latest ? latest->key : c.key;
}

// Which of tempo, metre and key differ at a tick.
struct TimingDifference {
    bool tempo = false, metre = false, key = false;
    bool any() const { return tempo || metre || key; }
};

TimingDifference timingAt(const Composition& before, const Composition& after, Tick at) {
    const BarPosition was = before.timeMap.tickToBar(at), now = after.timeMap.tickToBar(at);
    const MeterChange wasMeter = before.timeMap.meterAtBar(was.bar), nowMeter = after.timeMap.meterAtBar(now.bar);
    TimingDifference d;
    d.tempo = before.timeMap.microsAt(at) != after.timeMap.microsAt(at) || before.timeMap.ppq() != after.timeMap.ppq();
    d.metre = wasMeter.numerator != nowMeter.numerator || wasMeter.denominator != nowMeter.denominator || was.tickInBar != now.tickInBar;
    d.key = keyInForce(before, at) != keyInForce(after, at);
    return d;
}

bool timingDiffersAt(const Composition& before, const Composition& after, Tick at) { return timingAt(before, after, at).any(); }

// "its tempo and key would change from bar 9" when the tempo, the metre or the key heard in [lock.start, lock.end) differs,
// otherwise empty. Compared is what is in force at the start and at every change in between. So a change that lies before the
// locked bars and still holds in them counts, and one that is taken back before them does not.
std::string timingChange(const Composition& before, const Composition& after, const RegionLock& lock) {
    std::set<Tick> places{lock.start};
    for (const Composition* c : {&before, &after}) {
        for (const auto& t : c->timeMap.tempos()) places.insert(t.tick);
        for (const auto& m : c->timeMap.meters()) places.insert(c->timeMap.barToTick(m.bar));
        for (const auto& k : c->keyChanges) places.insert(c->timeMap.barToTick(k.bar));
    }
    Tick first = lock.end;
    bool tempo = false, metre = false, key = false;
    for (auto at = places.lower_bound(lock.start); at != places.end() && *at < lock.end; ++at) {
        const TimingDifference d = timingAt(before, after, *at);
        if (d.any()) first = std::min(first, *at);
        tempo = tempo || d.tempo;
        metre = metre || d.metre;
        key = key || d.key;
    }
    std::vector<std::string> names;
    if (tempo) names.push_back("tempo");
    if (metre) names.push_back("metre");
    if (key) names.push_back("key");
    if (names.empty()) return {};
    std::string out = "its " + names[0];
    for (std::size_t i = 1; i < names.size(); ++i) out += (i + 1 == names.size() ? " and " : ", ") + names[i];
    return out + " would change from bar " + std::to_string(before.timeMap.tickToBar(first).bar + 1);
}

// What a controller has when nothing in the song sets it: the General MIDI start values. Others have none that is agreed.
std::optional<int> startValue(ControlType type, int controller) {
    if (type != ControlType::ControlChange) return 0;  // bend and pressure
    if (controller == 7) return 100;
    if (controller == 10) return 64;
    if (controller == 11) return 127;
    if (controller == 1 || (controller >= 64 && controller <= 69)) return 0;
    return std::nullopt;
}

using Controller = std::pair<ControlType, int>;  // the number is 0 for a program change, a bend and channel pressure

Controller controllerOf(const ControlEvent& e) {
    return {e.type, e.type == ControlType::ControlChange || e.type == ControlType::PolyPressure ? e.a : 0};
}

// The last value that each controller of the track was given at or before `tick`.
std::map<Controller, int> valuesInForce(const Track& t, Tick tick) {
    std::map<Controller, std::pair<Tick, int>> latest;
    for (const auto& e : t.controls) {
        if (e.tick > tick) continue;
        if (e.type == ControlType::ControlChange && (e.a == 120 || e.a == 123)) continue;  // "all sound off", "all notes off": over at once
        const int value = e.type == ControlType::ProgramChange ? e.a : e.b;
        const auto [at, isNew] = latest.try_emplace(controllerOf(e), e.tick, value);
        if (!isNew && e.tick >= at->second.first) at->second = {e.tick, value};
    }
    std::map<Controller, int> out;
    for (const auto& [which, value] : latest) out[which] = value.second;
    return out;
}

std::string controllerName(const Controller& c) {
    switch (c.first) {
        case ControlType::ProgramChange: return "instrument";
        case ControlType::PitchBend: return "pitch bend";
        case ControlType::ChannelPressure: return "channel pressure";
        case ControlType::PolyPressure: return "pressure of key " + std::to_string(c.second);
        case ControlType::ControlChange: break;
    }
    return c.second == 64 ? "sustain pedal" : "controller " + std::to_string(c.second);
}

// "track 'Lead' would enter bar 5 with another sustain pedal" for every track that
// sounds in the locked bars and has another controller value, bend or program in force when they begin. A change that lies
// before them and still holds there counts, one that is taken back before them does not: the rule for the tempo, below.
// A controller with an event exactly where the locked bars begin is left to the comparison of their material: that event
// decides what is heard, whatever came before it.
std::vector<std::string> enteringChanges(const Composition& before, const Composition& after, const RegionLock& lock) {
    std::vector<std::string> out;
    if (!(lock.kinds & kRegionControls)) return out;
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        const Track& was = before.tracks[i];
        const Track* now = sameTrack(before, i, after);
        if (!now || !regionLockCovers(lock, was.id)) continue;  // a lost track is found by its notes
        if (std::none_of(was.notes.begin(), was.notes.end(), [&](const Note& n) { return noteSoundsIn(n, lock); })) continue;
        const auto old = valuesInForce(was, lock.start), fresh = valuesInForce(*now, lock.start);
        std::set<Controller> set;
        for (const auto& [which, value] : old) set.insert(which);
        for (const auto& [which, value] : fresh) set.insert(which);
        for (const Track* t : {&was, now})
            for (const auto& e : t->controls)
                if (e.tick == lock.start) set.erase(controllerOf(e));
        std::string names;
        for (const auto& which : set) {
            auto valueIn = [&](const std::map<Controller, int>& values, const Track& t) -> std::optional<int> {
                if (const auto it = values.find(which); it != values.end()) return it->second;
                return which.first == ControlType::ProgramChange ? t.program : startValue(which.first, which.second);
            };
            if (valueIn(old, was) != valueIn(fresh, *now)) names += (names.empty() ? "" : ", ") + controllerName(which);
        }
        if (!names.empty())
            out.push_back("track '" + was.name + "' would enter bar " + std::to_string(before.timeMap.tickToBar(lock.start).bar + 1) + " with another " + names);
    }
    return out;
}

// "track 'Bass' would change in bars 9, 11-12 and track 'Lead' would change in bar 9", "its chords would change",
// "its tempo would change from bar 9" or (none of them) "its own entry would change".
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
    for (auto& entering : enteringChanges(before, after, lock)) parts.push_back(std::move(entering));
    if (const std::string timing = timingChange(before, after, lock); !timing.empty()) parts.push_back(timing);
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
        return "track " + laneLabel(before, i) + " is locked (" + change + ")";  // MG-3580: the ID when the name is shared
    }
    return key + " is locked";
}

// MG-4820: " (it would move to track 'Bass')" when `after` holds the locked note `n` of track `from` in another track only.
std::string movedNote(const Composition& before, std::size_t from, const Note& n, const Composition& after) {
    const Track* own = sameTrack(before, from, after);
    std::size_t to = after.tracks.size();
    for (std::size_t i = 0; i < after.tracks.size(); ++i)
        for (const auto& x : after.tracks[i].notes) {
            if (x.id != n.id) continue;
            if (&after.tracks[i] == own) return {};
            if (to == after.tracks.size()) to = i;
        }
    return to == after.tracks.size() ? std::string() : " (it would move to track " + laneLabel(after, to) + ")";
}

std::string notePart(const Composition& before, const Composition& after, const std::string& key) {
    for (std::size_t i = 0; i < before.tracks.size(); ++i)
        for (const auto& n : before.tracks[i].notes)
            if (n.locked && "note:" + std::to_string(n.id) == key)
                return "note " + std::to_string(n.id) + " of track " + laneLabel(before, i) + " in " + barsOf(before.timeMap, n.start, soundEnd(n)) + " is locked" +
                       movedNote(before, i, n, after);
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

// Locked bars that keep their own notes, events and chords but are heard with another controller, tempo, metre or key.
bool heardOtherwise(const Composition& before, const Composition& after, const RegionLock& lock) {
    return !enteringChanges(before, after, lock).empty() || !timingChange(before, after, lock).empty();
}

// The bars of every locked section and region lock, under the name that lockViolations uses for it. Stored region locks that
// cannot be read protect the whole song.
std::vector<std::pair<std::string, RegionLock>> lockedBars(const Composition& c) {
    std::vector<std::pair<std::string, RegionLock>> out;
    for (auto& section : lockedSectionRegions(c)) {
        std::string key = "section:" + section.reason;
        out.emplace_back(std::move(key), std::move(section));
    }
    const auto locks = regionLocksOf(c);
    if (!locks.ok()) out.emplace_back("region:malformed", wholeSong());
    else
        for (const auto& l : locks.value()) out.emplace_back("region:" + l.id, l);
    return out;
}

// What to do about a refused change. Stands before the list of locks, because the MCP tools cut a long text at its end.
// `again` adds that the material can be locked again afterwards, which only the song workspace says.
std::string advice(const Composition& before, const Composition& after, ControllerSource controllers, bool again = false) {
    bool entering = false, inside = false;  // controllers set before locked bars, and in them
    for (auto& [key, lock] : lockedBars(before)) {
        entering = entering || !enteringChanges(before, after, lock).empty();
        lock.kinds &= kRegionControls;
        inside = inside || (lock.kinds != 0 && regionMaterialChanged(before, after, lock));
    }
    if (controllers == ControllerSource::PlanOnly && (entering || inside))
        return "It has controllers, and compiling a plan keeps none but those that a PATCH in the plan writes. Unlock it, or change the song with a patch instead: ";
    if (again) {
        bool earlier = entering;  // the change begins before the locked bars, so the old value can be set where they begin
        for (const auto& [key, lock] : lockedBars(before)) earlier = earlier || timingDiffersAt(before, after, lock.start);
        return std::string("Unlock it first, change it and lock it again, or leave it out of the change") +
               (earlier ? ", or set the old value again where the locked bars begin: " : ": ");
    }
    if (entering) return "Unlock it first, leave it out of the change, or set the value back before the locked bars: ";
    return "Unlock it first, or leave it out of the change: ";
}

std::string sectionPart(const Composition& before, const Composition& after, const std::string& label) {
    // Two locked sections may have one name: each that would change is named with its bars.
    std::string out;
    for (const auto& r : lockedSectionRegions(before)) {
        if (r.reason != label) continue;
        const bool entryKept = std::any_of(before.sections.begin(), before.sections.end(), [&](const Section& s) {
            return s.locked && s.label == label && before.timeMap.barToTick(s.startBar) == r.start &&
                   std::find(after.sections.begin(), after.sections.end(), s) != after.sections.end();
        });
        if (entryKept && !regionMaterialChanged(before, after, r) && !heardOtherwise(before, after, r)) continue;
        out += (out.empty() ? "" : "; ") + ("section '" + label + "' (" + barsOf(before.timeMap, r.start, r.end) + ") is locked (" + whatChanges(before, after, r) + ")");
    }
    return out.empty() ? "section '" + label + "' is locked" : out;
}

std::string regionName(const Composition& before, const RegionLock& l) {
    return "region lock " + l.id + " (" + barsOf(before.timeMap, l.start, l.end) + ", reason: " + l.reason + ")";
}

std::string songKeyText(const Composition& c) {
    return theory::spellPitchClass(c.key.tonic, theory::keyPrefersFlats(c.key.tonic, c.key.scale)) + " " + c.key.scale;
}

// The music that keeps its pitch, for the refusal of another tuning: "track 'Lead' and section 'B' are locked".
std::string pitchLocksText(const Composition& song) {
    std::vector<std::string> names;
    for (const auto& key : pitchLocks(song)) {
        std::string name;
        if (key.rfind("track:", 0) == 0) {
            for (std::size_t i = 0; i < song.tracks.size(); ++i)
                if (trackLockKey(song, i) == key) name = "track " + laneLabel(song, i);
        } else if (key.rfind("note:", 0) == 0) {
            for (std::size_t i = 0; i < song.tracks.size(); ++i)
                for (const auto& n : song.tracks[i].notes)
                    if (n.locked && "note:" + std::to_string(n.id) == key) name = "a note of track " + laneLabel(song, i);
        } else if (key.rfind("section:", 0) == 0) {
            name = "section '" + key.substr(8) + "'";
        } else {
            name = key == "region:malformed" ? "the whole song (its region locks cannot be read)" : "region lock " + key.substr(7);
        }
        if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(std::move(name));
    }
    std::string out;
    const std::size_t shown = std::min<std::size_t>(names.size(), 3), left = names.size() - shown;
    for (std::size_t i = 0; i < shown; ++i) out += (i == 0 ? "" : i + 1 == shown && left == 0 ? " and " : ", ") + names[i];
    if (left > 0) out += " and " + std::to_string(left) + " more";
    return out + (names.size() == 1 ? " is locked" : " are locked");
}

std::string partOf(const Composition& before, const Composition& after, const std::string& key) {
    if (key == kTuningLockKey) return tuningChangeText(before, after);
    if (key.rfind("track:", 0) == 0) return trackPart(before, after, key);
    if (key.rfind("note:", 0) == 0) return notePart(before, after, key);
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

Status refusal(const std::string& whatToDo, const std::vector<std::string>& parts) {
    std::string text = "the change touches locked material, so nothing was saved. " + whatToDo;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i == kMaxParts) {
            text += " and " + std::to_string(parts.size() - i) + " more";
            break;
        }
        if (i > 0) text += "; ";
        text += parts[i];
    }
    return Status::fail("locks.refused", text + ".");
}

// "bars 5-8 of track 'Bass' (notes)" of one region lock, without the reason that the person wrote.
std::string regionPlace(const Composition& c, const RegionLock& l) {
    std::string out = barsOf(c.timeMap, l.start, l.end);
    if (l.tracks.empty()) out += " of all tracks";
    else {
        std::string names;
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (c.tracks[i].id != 0 && regionLockCovers(l, c.tracks[i].id)) names += (names.empty() ? "" : ", ") + laneLabel(c, i);
        out += names.empty() ? std::string(" of a track that is gone") : " of " + names;
    }
    const std::string aspect = regionAspectText(l);
    return out + " (" + regionKindsText(l.kinds) + (aspect.empty() ? "" : ", " + aspect) + ")";
}

// What is locked, one entry each: tracks, sections, regions, chords, then the single notes of each unlocked track.
std::vector<std::string> lockedMusic(const Composition& c) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].locked) out.push_back("track " + laneLabel(c, i));
    for (const auto& s : lockedSectionRegions(c)) out.push_back("section '" + s.reason + "' (" + barsOf(c.timeMap, s.start, s.end) + ")");
    const auto regions = regionLocksOf(c);
    if (!regions.ok()) out.push_back("the whole song (its region locks cannot be read)");
    else
        for (const auto& l : regions.value()) out.push_back("region " + l.id + ", " + regionPlace(c, l));
    for (const auto& ch : c.chords)
        if (ch.locked) out.push_back("chord " + ch.symbol + " in " + barsOf(c.timeMap, ch.start, ch.start + std::max<Tick>(ch.duration, 1)));
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (c.tracks[i].locked) continue;
        std::size_t count = 0;
        BarRanges bars;
        for (const auto& n : c.tracks[i].notes)
            if (n.locked) {
                ++count;
                addBars(bars, c.timeMap, n.start, soundEnd(n));
            }
        if (count > 0) out.push_back(std::to_string(count) + (count == 1 ? " single note" : " single notes") + " of track " + laneLabel(c, i) + " in " + barsText(bars));
    }
    return out;
}

}  // namespace

std::string tuningChangeText(const Composition& before, const Composition& after) {
    if (midi::sameTuning(before, after)) return {};
    const std::string was = midi::tuningName(before), now = midi::tuningName(after);
    const bool otherKey = before.key != after.key;
    std::string out = otherKey ? "the key would change from " + songKeyText(before) + " to " + songKeyText(after) + " and " : std::string();
    if (was != now) out += "the song's tuning" + std::string(otherKey ? "" : " would change") + " from " + was + " to " + now;
    else out += otherKey ? "with it the pitches of the song's tuning " + was : "the song's tuning " + was + " would get other pitches";
    const std::string locked = pitchLocks(before).empty() ? std::string() : ", and " + pitchLocksText(before);
    return out + locked;
}

std::string lockKeyInWords(const Composition& before, const Composition& after, const std::string& key) {
    if (key == kTuningLockKey) return tuningChangeText(before, after);
    if (key.rfind("note:", 0) == 0)
        for (std::size_t i = 0; i < before.tracks.size(); ++i)
            for (const auto& n : before.tracks[i].notes)
                if (n.locked && "note:" + std::to_string(n.id) == key && !movedNote(before, i, n, after).empty()) return notePart(before, after, key);
    return key;
}

std::string lockedMusicText(const Composition& song, std::size_t maxChars) {
    const auto parts = lockedMusic(song);
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::string next = (i == 0 ? "" : "; ") + parts[i];
        const std::string left = " and " + std::to_string(parts.size() - i) + " more";
        const std::size_t room = i + 1 == parts.size() ? 0 : left.size();  // for the ending, should the next one not fit
        if (out.size() + next.size() + room > maxChars) return i == 0 ? std::to_string(parts.size()) + " locked parts" : out + left;
        out += next;
    }
    return out;
}

std::vector<std::string> brokenLocks(const Composition& before, const Composition& after) {
    std::vector<std::string> parts;
    std::set<std::string> seen;
    for (const auto& key : lockViolations(before, after))
        if (seen.insert(key).second) parts.push_back(partOf(before, after, key));
    // Locked bars that only sound otherwise, through a controller, the tempo, the metre or the key: the rule above does not
    // look at these.
    for (const auto& [key, lock] : lockedBars(before))
        if (!seen.count(key) && heardOtherwise(before, after, lock) && seen.insert(key).second) parts.push_back(partOf(before, after, key));
    for (auto& lost : lostRegionLocks(before, after)) parts.push_back(std::move(lost));
    return parts;
}

Status checkLocksBeforeSaving(const Composition& before, const Composition& after, ControllerSource controllers) {
    const auto parts = brokenLocks(before, after);
    if (parts.empty()) return okStatus();
    return refusal(advice(before, after, controllers), parts);
}

std::vector<std::string> heardOtherwiseKeys(const Composition& before, const Composition& after) {
    std::vector<std::string> out;
    for (const auto& [key, lock] : lockedBars(before))
        if (std::find(out.begin(), out.end(), key) == out.end() && heardOtherwise(before, after, lock)) out.push_back(key);
    return out;
}

Status checkHeardAsBefore(const Composition& before, const Composition& after, ControllerSource controllers) {
    std::vector<std::string> parts;
    for (const auto& key : heardOtherwiseKeys(before, after)) parts.push_back(partOf(before, after, key));
    if (parts.empty()) return okStatus();
    return refusal(advice(before, after, controllers, true), parts);
}

bool trackHeardOtherwise(const Composition& current, const Track& incoming) {
    const auto locked = lockedBars(current);
    if (locked.empty()) return false;
    Composition merged = current;
    Track* at = merged.findTrack(incoming.id);
    if (!at) return false;  // a new track has no part in what is locked
    Track changed = incoming;
    changed.notes = at->notes;
    *at = std::move(changed);
    for (auto [key, lock] : locked) {
        if (!enteringChanges(current, merged, lock).empty()) return true;
        lock.kinds &= kRegionControls;
        if (lock.kinds != 0 && regionMaterialChanged(current, merged, lock)) return true;
    }
    return false;
}


namespace {

// What differs inside [start, end) by the timing rule; first is the first changing tick (end when nothing changes).
struct RangeTiming {
    bool tempo = false, metre = false, key = false;
    Tick first = 0;
    bool any() const { return tempo || metre || key; }
};
RangeTiming rangeTiming(const Composition& before, const Composition& after, Tick start, Tick end) {
    std::set<Tick> places{start};
    for (const Composition* c : {&before, &after}) {
        for (const auto& t : c->timeMap.tempos()) places.insert(t.tick);
        for (const auto& m : c->timeMap.meters()) places.insert(c->timeMap.barToTick(m.bar));
        for (const auto& k : c->keyChanges) places.insert(c->timeMap.barToTick(k.bar));
    }
    RangeTiming r;
    r.first = end;
    for (auto at = places.lower_bound(start); at != places.end() && *at < end; ++at) {
        const TimingDifference d = timingAt(before, after, *at);
        if (d.any()) r.first = std::min(r.first, *at);
        r.tempo = r.tempo || d.tempo;
        r.metre = r.metre || d.metre;
        r.key = r.key || d.key;
    }
    return r;
}

std::string warningLine(const LockWarningItem& i) {
    std::vector<std::string> names;
    if (i.tempo) names.push_back("tempo");
    if (i.metre) names.push_back("metre");
    if (i.key) names.push_back("key");
    std::string what = names.empty() ? std::string() : names[0];
    for (std::size_t k = 1; k < names.size(); ++k) what += (k + 1 == names.size() ? " and " : ", ") + names[k];
    std::string line = "- " + i.kind + " \"" + i.name + "\" (bars " + std::to_string(i.firstBar) + "-" + std::to_string(i.lastBar);
    if (!i.reason.empty()) line += ", reason \"" + i.reason + "\"";
    return line + "): its " + what + " would change from bar " + std::to_string(i.fromBar);
}

}  // namespace

LockWarning tempoKeyLockWarning(const Composition& before, const Composition& after) {
    LockWarning w;
    auto add = [&](std::string kind, std::string name, std::string reason, Tick start, Tick end) {
        if (end <= start) return;
        const RangeTiming t = rangeTiming(before, after, start, end);
        if (!t.any()) return;
        LockWarningItem i;
        i.kind = std::move(kind);
        i.name = std::move(name);
        i.reason = std::move(reason);
        i.firstBar = before.timeMap.tickToBar(start).bar + 1;
        i.lastBar = before.timeMap.tickToBar(end - 1).bar + 1;
        i.tempo = t.tempo;
        i.metre = t.metre;
        i.key = t.key;
        i.fromBar = before.timeMap.tickToBar(t.first).bar + 1;
        w.items.push_back(std::move(i));
    };
    std::vector<const Section*> sections;
    for (const auto& s : before.sections)
        if (s.locked && s.bars > 0) sections.push_back(&s);
    std::stable_sort(sections.begin(), sections.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    for (const Section* s : sections)
        add("section", s->label, "", before.timeMap.barToTick(s->startBar), before.timeMap.barToTick(s->startBar + s->bars));
    auto locks = regionLocksOf(before);
    if (!locks.ok()) {
        // MG-4077: their place is unknown, so they are named when the timing or the key differs anywhere, and not otherwise.
        w.malformed = rangeTiming(before, after, 0, std::numeric_limits<Tick>::max()).any();
    } else {
        for (const auto& l : locks.value()) add("region", l.id, l.reason, l.start, l.end);
    }
    for (const auto& t : before.tracks) {
        if (!t.locked || t.notes.empty()) continue;
        Tick start = t.notes.front().start, end = 0;
        for (const auto& n : t.notes) {
            start = std::min(start, n.start);
            end = std::max(end, n.start + std::max<Tick>(n.duration, 1));
        }
        add("track", t.name, "", start, end);
    }
    if (!w.empty()) {
        w.text = "This change reaches locked material:";
        for (const auto& i : w.items) w.text += "\n" + warningLine(i);
        if (w.malformed) w.text += "\n- stored region locks (unreadable): they may be affected";
    }
    return w;
}

}  // namespace mg::orch
