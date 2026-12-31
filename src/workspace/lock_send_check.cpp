// MG-4740: locks are looked at before a request to an AI is paid for. See include/midigenesis/workspace/lock_send_check.h.
#include "midigenesis/workspace/lock_send_check.h"

#include <algorithm>
#include <initializer_list>
#include <set>
#include <tuple>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/lock_rule.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxNamedLocks = 400;  // characters

bool allowed(const Composition& before, const Composition& after, LockStep step) {
    return checkLockRule(before, after, lockDelta(before, after), step).ok();
}

// Tries small changes on a copy that holds one note at a time, which is all the rule needs to judge that change.
class Trials {
public:
    Trials(const Composition& song, const SendReach& reach) : song_(song), reach_(reach), bare_(song) {
        for (Track& t : bare_.tracks) t.notes.clear();
        // Between two of these places nothing changes for a lock.
        std::set<Tick> places{reach.begin, reach.end};
        std::vector<RegionLock> spans = lockedSectionRegions(song);
        if (const auto regions = regionLocksOf(song); regions.ok()) {
            regions_ = regions.value();
            (void)setRegionLocks(bare_, {});  // locksNear() puts back the ones that a trial can touch
            spans.insert(spans.end(), regions_.begin(), regions_.end());
        }
        for (const RegionLock& l : spans) places.insert({l.start, l.end});
        places_.assign(places.begin(), places.end());
    }

    bool any() const { return any_; }

    // True at the first change on this track that the rule lets through.
    bool passes(std::size_t track) {
        std::vector<Tick> freeAt;  // places where a note may stand
        for (const Tick at : places_) {
            if (at < reach_.begin || at >= reach_.end) continue;
            if (controllerPasses(track, at)) return true;
            if ((reach_.add || reach_.timing) && notePasses(track, at)) freeAt.push_back(at);
        }
        if (reach_.add) {
            any_ = true;
            if (!freeAt.empty()) return true;
        }
        std::set<std::tuple<std::size_t, bool, std::size_t, bool, bool, bool>> seen;
        for (const Note& n : song_.tracks[track].notes) {
            if (n.start >= reach_.end || std::max(n.end(), n.start + 1) <= reach_.begin) continue;
            if (!reach_.notes.empty() && std::find(reach_.notes.begin(), reach_.notes.end(), n.id) == reach_.notes.end()) continue;
            const auto from = place(n.start), to = place(n.end());
            // Notes that begin and end between the same places meet the same locks: one of them is enough.
            if (seen.insert({from.first, from.second, to.first, to.second, n.duration <= 1, n.locked}).second && changePasses(track, n, freeAt)) return true;
        }
        return false;
    }

private:
    // Which piece of the time line a tick lies in, and whether it stands exactly on a place.
    std::pair<std::size_t, bool> place(Tick at) const {
        const auto it = std::lower_bound(places_.begin(), places_.end(), at);
        return {static_cast<std::size_t>(it - places_.begin()), it != places_.end() && *it == at};
    }

    using Span = std::pair<Tick, Tick>;  // [first, second)

    // The song without its notes, with the region locks that meet one of these spans. The other region locks hold nothing that a
    // trial inside the spans changes, and a song may have 256 of them.
    Composition locksNear(std::initializer_list<Span> where) const {
        Composition c = bare_;
        std::vector<RegionLock> kept;
        for (const RegionLock& l : regions_)
            if (std::any_of(where.begin(), where.end(), [&](const Span& s) { return l.start < s.second && l.end > s.first; })) kept.push_back(l);
        if (!kept.empty()) (void)setRegionLocks(c, std::move(kept));
        return c;
    }

    bool controllerPasses(std::size_t track, Tick at) {
        if (!reach_.controllers) return false;
        any_ = true;
        const Composition before = locksNear({{at, at + 1}});
        Composition after = before;
        after.tracks[track].controls.push_back(ControlEvent{at, ControlType::ControlChange, 1, 64});
        // An answer may set the value back before locked bars begin; one event cannot show that. GoingBack leaves out how
        // locked bars are heard, so this trial refuses no more than the commit would.
        return allowed(before, after, LockStep::GoingBack);
    }

    bool notePasses(std::size_t track, Tick at) const {
        const Composition before = locksNear({{at, at + 1}});
        Composition after = before;
        Note n;
        n.id = after.allocateId();
        n.start = at;
        n.duration = 1;
        after.tracks[track].notes.push_back(n);
        return allowed(before, after, LockStep::Edit);
    }

    bool changePasses(std::size_t track, const Note& note, const std::vector<Tick>& freeAt) {
        const Span here{note.start - 1, std::max(note.end(), note.start + 1) + 1};
        Composition before = locksNear({here});
        before.tracks[track].notes = {note};
        const auto becomes = [&](std::vector<Note> notes) {
            any_ = true;
            Composition after = before;
            after.tracks[track].notes = std::move(notes);
            return allowed(before, after, LockStep::Edit);
        };
        const auto changed = [&](auto edit) {
            Note n = note;
            edit(n);
            return becomes({n});
        };
        if (reach_.remove && becomes({})) return true;
        if (reach_.pitch && changed([](Note& n) { n.pitch += n.pitch < 127 ? 1 : -1; })) return true;
        if (reach_.velocity && changed([](Note& n) { n.velocity += n.velocity < 127 ? 1 : -1; })) return true;
        if (reach_.length && changed([](Note& n) { ++n.duration; })) return true;
        if (reach_.length && note.duration > 1 && changed([](Note& n) { --n.duration; })) return true;
        if (reach_.timing) {
            if (note.start + 1 < reach_.end && changed([](Note& n) { ++n.start; })) return true;
            if (note.start > reach_.begin && changed([](Note& n) { --n.start; })) return true;
            for (const Tick at : freeAt) {
                if (at == note.start) continue;
                before = locksNear({here, {at, at + std::max(note.duration, Tick{1})}});
                before.tracks[track].notes = {note};
                if (changed([at](Note& n) { n.start = at; })) return true;
            }
        }
        return false;
    }

    const Composition& song_;
    const SendReach& reach_;
    Composition bare_;  // the song without its notes and, when they can be read, without its region locks
    std::vector<RegionLock> regions_;
    std::vector<Tick> places_;
    bool any_ = false;
};

bool holds(const std::vector<StableId>& ids, StableId id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

// MG-5098: they refuse every change, and nobody can unlock them.
std::string unreadableLocks() { return std::string(kRegionLocksUnreadable) + ". " + regionLocksWayOut("ask again"); }

// The song with only the locks that touch the reach, for their names.
Composition withLocksInReach(Composition c, const SendReach& reach) {
    const auto overlaps = [&](Tick start, Tick end) { return start < reach.end && end > reach.begin; };
    for (Track& t : c.tracks) {
        const bool in = holds(reach.tracks, t.id);
        t.locked = t.locked && in;
        for (Note& n : t.notes) n.locked = n.locked && in && overlaps(n.start, std::max(n.end(), n.start + 1)) && (reach.notes.empty() || holds(reach.notes, n.id));
    }
    for (ChordEvent& chord : c.chords) chord.locked = false;
    for (Section& s : c.sections)
        s.locked = s.locked && overlaps(c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars));
    if (auto regions = regionLocksOf(c); regions.ok()) {
        std::vector<RegionLock> kept;
        for (const RegionLock& l : regions.value()) {
            const bool onTrack = l.tracks.empty() || std::any_of(l.tracks.begin(), l.tracks.end(), [&](StableId id) { return holds(reach.tracks, id); });
            if (onTrack && overlaps(l.start, l.end) && (l.kinds & (kRegionNotes | (reach.controllers ? kRegionControls : 0)))) kept.push_back(l);
        }
        (void)setRegionLocks(c, std::move(kept));
    }
    return c;
}

}  // namespace

std::string lockInTheWayOfSend(const Composition& song, const SendReach& reach) {
    if (reach.wholeSong) {
        if (allowed(song, Composition{}, LockStep::Edit)) return {};
        if (!regionLocksOf(song).ok()) return unreadableLocks();
        return "a new song cannot take the place of this one, because this song holds locked music: " + orch::lockedMusicText(song, kMaxNamedLocks) +
               ". Unlock it and ask again, or make the new song in a song folder of its own";
    }
    if (lockDelta(song, song).before.empty() || reach.begin >= reach.end) return {};
    Trials trials(song, reach);
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (holds(reach.tracks, song.tracks[i].id) && trials.passes(i)) return {};
    if (!trials.any()) return {};
    if (!regionLocksOf(song).ok()) return unreadableLocks();
    return "everything this request may change is locked: " + orch::lockedMusicText(withLocksInReach(song, reach), kMaxNamedLocks) +
           ". Unlock it and ask again, or choose other tracks or bars";
}

}  // namespace mg::ws
