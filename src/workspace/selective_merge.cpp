// Selective merge (MG-384). See include/midigenesis/workspace/selective_merge.h.
#include "midigenesis/workspace/selective_merge.h"

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::ws {

std::string_view mergeItemKindName(MergeItemKind k) {
    switch (k) {
        case MergeItemKind::Track: return "track";
        case MergeItemKind::Note: return "note";
        case MergeItemKind::Chord: return "chord";
        case MergeItemKind::Section: return "section";
        case MergeItemKind::Constraint: return "constraint";
        case MergeItemKind::Plan: return "plan";
    }
    return "note";
}

bool MergeValue::present() const {
    return note.has_value() || track.has_value() || chord.has_value() || section.has_value() || constraint.has_value() ||
           (planHash.has_value() && !planHash->empty());
}

Status validateMergeScope(const MergeScope& s) {
    if (s.tracks.size() > kMaxMergeScopeTracks) return Status::fail("ws.merge.scope", "at most 256 tracks can be merged at once");
    if (s.begin.has_value() != s.end.has_value()) return Status::fail("ws.merge.scope", "a region needs both a start and an end");
    if (s.begin && (*s.begin < 0 || *s.end <= *s.begin)) return Status::fail("ws.merge.scope", "the region must be a non-empty tick range");
    return okStatus();
}

namespace {

Track header(const Track& t) {
    Track h = t;
    h.notes.clear();
    return h;
}

struct Side {
    std::map<StableId, Track> tracks;  // headers
    std::map<StableId, std::pair<Note, StableId>> notes;
    std::map<Tick, ChordEvent> chords;
    std::map<int, Section> sections;
    std::map<std::string, orch::IntentConstraint> constraints;
};

Side tracksOf(const Composition& song) {
    Side s;
    for (const auto& t : song.tracks) {
        s.tracks[t.id] = header(t);
        for (const auto& n : t.notes) s.notes[n.id] = {n, t.id};
    }
    return s;
}

Side sideOf(const RevisionEnvelope& e) {
    Side s = tracksOf(e.score);
    for (const auto& c : e.score.chords) s.chords[c.start] = c;
    for (const auto& x : e.score.sections) s.sections[x.startBar] = x;
    for (const auto& c : e.constraints) s.constraints[c.id] = c;
    return s;
}

template <class M, class K>
const typename M::mapped_type* find(const M& m, const K& k) {
    auto it = m.find(k);
    return it == m.end() ? nullptr : &it->second;
}

MergeValue noteValue(const Side& s, StableId id) {
    MergeValue v;
    if (auto* p = find(s.notes, id)) {
        v.note = p->first;
        v.noteTrack = p->second;
    }
    return v;
}
MergeValue trackValue(const Side& s, StableId id) {
    MergeValue v;
    if (auto* p = find(s.tracks, id)) v.track = *p;
    return v;
}
MergeValue chordValue(const Side& s, Tick t) {
    MergeValue v;
    if (auto* p = find(s.chords, t)) v.chord = *p;
    return v;
}
MergeValue sectionValue(const Side& s, int bar) {
    MergeValue v;
    if (auto* p = find(s.sections, bar)) v.section = *p;
    return v;
}
MergeValue constraintValue(const Side& s, const std::string& id) {
    MergeValue v;
    if (auto* p = find(s.constraints, id)) v.constraint = *p;
    return v;
}

std::string reasonFor(const MergeValue& b, const MergeValue& c, const MergeValue& i) {
    if (!b.present() && c.present() && i.present()) return "add_add";
    if (!c.present() || !i.present()) return "delete_modify";
    return "both_changed";
}

}  // namespace

// ---------------- applying one item value to a score (shared with MG-385 resolution) ----------------
Status applyMergeValue(RevisionEnvelope& e, MergeItemKind kind, const std::string& identity, const MergeValue& value) {
    Composition& s = e.score;
    switch (kind) {
        case MergeItemKind::Track: {
            const StableId id = std::stoull(identity);
            auto it = std::find_if(s.tracks.begin(), s.tracks.end(), [&](const Track& t) { return t.id == id; });
            if (!value.track) {
                if (it != s.tracks.end()) s.tracks.erase(it);
                return okStatus();
            }
            if (it == s.tracks.end()) {
                Track t = *value.track;
                t.notes.clear();
                s.tracks.push_back(std::move(t));
            } else {
                std::vector<Note> notes = std::move(it->notes);
                *it = *value.track;
                it->notes = std::move(notes);
            }
            return okStatus();
        }
        case MergeItemKind::Note: {
            const StableId id = std::stoull(identity);
            Track* holder = nullptr;
            std::size_t index = 0;
            for (auto& t : s.tracks)
                for (std::size_t k = 0; k < t.notes.size(); ++k)
                    if (t.notes[k].id == id) {
                        holder = &t;
                        index = k;
                    }
            if (!value.note) {
                if (holder) holder->notes.erase(holder->notes.begin() + static_cast<std::ptrdiff_t>(index));
                return okStatus();
            }
            Track* target = s.findTrack(value.noteTrack);
            if (!target) return Status::fail("ws.merge.track", "track " + std::to_string(value.noteTrack) + " of note " + identity + " is not in the result");
            if (holder == target && holder->notes[index].start == value.note->start) {
                holder->notes[index] = *value.note;
                return okStatus();
            }
            // A note that moves (to another track, or to another start in its own) is placed again in start order.
            if (holder) holder->notes.erase(holder->notes.begin() + static_cast<std::ptrdiff_t>(index));
            auto pos = std::upper_bound(target->notes.begin(), target->notes.end(), *value.note,
                                        [](const Note& a, const Note& b) { return a.start < b.start; });
            target->notes.insert(pos, *value.note);
            return okStatus();
        }
        case MergeItemKind::Chord: {
            const Tick t = std::stoll(identity);
            auto it = std::find_if(s.chords.begin(), s.chords.end(), [&](const ChordEvent& c) { return c.start == t; });
            if (!value.chord) {
                if (it != s.chords.end()) s.chords.erase(it);
            } else if (it != s.chords.end()) {
                *it = *value.chord;
            } else {
                auto pos = std::upper_bound(s.chords.begin(), s.chords.end(), *value.chord,
                                            [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
                s.chords.insert(pos, *value.chord);
            }
            return okStatus();
        }
        case MergeItemKind::Section: {
            const int bar = std::stoi(identity);
            auto it = std::find_if(s.sections.begin(), s.sections.end(), [&](const Section& x) { return x.startBar == bar; });
            if (!value.section) {
                if (it != s.sections.end()) s.sections.erase(it);
            } else if (it != s.sections.end()) {
                *it = *value.section;
            } else {
                auto pos = std::upper_bound(s.sections.begin(), s.sections.end(), *value.section,
                                            [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
                s.sections.insert(pos, *value.section);
            }
            return okStatus();
        }
        case MergeItemKind::Constraint: {
            auto it = std::find_if(e.constraints.begin(), e.constraints.end(), [&](const orch::IntentConstraint& c) { return c.id == identity; });
            if (!value.constraint) {
                if (it != e.constraints.end()) e.constraints.erase(it);
            } else if (it != e.constraints.end()) {
                *it = *value.constraint;
            } else {
                e.constraints.push_back(*value.constraint);
                std::sort(e.constraints.begin(), e.constraints.end(),
                          [](const orch::IntentConstraint& a, const orch::IntentConstraint& b) { return a.id < b.id; });
            }
            return okStatus();
        }
        case MergeItemKind::Plan: return okStatus();  // never applied from another version
    }
    return okStatus();
}

namespace {

bool inRegion(const MergeScope& sc, Tick t) { return !sc.begin || (t >= *sc.begin && t < *sc.end); }
bool trackInScope(const MergeScope& sc, StableId id) {
    return sc.tracks.empty() || std::find(sc.tracks.begin(), sc.tracks.end(), id) != sc.tracks.end();
}

// Locked material of the current version that an incoming change would touch.
struct CurrentLocks {
    const Composition* score = nullptr;
    std::vector<RegionLock> regions;
    std::vector<RegionLock> sections;  // MG-655: locked-section spans (note grain shared with the commit path)
    bool trackLocked(StableId id) const {
        for (const auto& t : score->tracks)
            if (t.id == id) return t.locked;
        return false;
    }
    bool regionCovers(StableId track, Tick t, std::uint8_t kind) const {
        for (const auto& r : regions)
            if ((r.kinds & kind) && regionLockCovers(r, track) && t >= r.start && t < r.end) return true;
        return false;
    }
    // Whether a note of this track that starts in [from, to) is locked, or the whole stretch is.
    bool barLocked(const Track* track, Tick from, Tick to) const {
        if (!track) return false;
        for (const RegionLock& r : regions)
            if ((r.kinds & kRegionNotes) && regionLockCovers(r, track->id) && r.start < to && r.end > from) return true;
        for (const RegionLock& r : sections)
            if (r.start < to && r.end > from) return true;
        return std::any_of(track->notes.begin(), track->notes.end(),
                           [&](const Note& n) { return n.start >= from && n.start < to && (n.locked || track->locked); });
    }
    bool noteLocked(const MergeValue& v) const {
        if (!v.note) return false;
        return v.note->locked || trackLocked(v.noteTrack) || regionCovers(v.noteTrack, v.note->start, kRegionNotes) ||
               noteInLockedSection(sections, *v.note);
    }
};

const Track* trackOf(const Composition& song, StableId id) {
    for (const Track& t : song.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

std::string engineInBar(const std::vector<EngineBars>& bars, int bar) {
    for (const EngineBars& b : bars)
        if (bar >= b.from && bar <= b.to) return b.engine;
    return {};
}

// The notes that start in [from, to), without their numbers: a note that gets a new number in the merge is still the same music.
std::vector<Note> notesBetween(const Track* track, Tick from, Tick to) {
    std::vector<Note> notes;
    if (track)
        for (const Note& n : track->notes)
            if (n.start >= from && n.start < to) {
                notes.push_back(n);
                notes.back().id = 0;
            }
    return notes;
}

// How many of `notes` are not in `others`; a note that is there once counts once.
std::size_t notFoundIn(const std::vector<Note>& notes, std::vector<Note> others) {
    std::size_t missing = 0;
    for (const Note& n : notes) {
        const auto same = std::find(others.begin(), others.end(), n);
        if (same == others.end()) ++missing;
        else others.erase(same);
    }
    return missing;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) { return a.size() == b.size() && notFoundIn(a, b) == 0; }

// MG-3552: the version whose mark "only for listening here" counts for a track. The person's answer to a conflict about the track
// counts first. Otherwise a change in the other version counts when the current version left the sound as it was.
MergeSide sideOfSound(const Track& track, const Composition& base, const Composition& current, const Composition& incoming,
                      const MergeScope& scope, const std::map<StableId, MergeSide>& trackAnswers) {
    if (const auto answer = trackAnswers.find(track.id); answer != trackAnswers.end()) return answer->second;
    const Track* before = trackOf(base, track.id);
    const Track* ours = trackOf(current, track.id);
    if (!trackOf(incoming, track.id) || !trackInScope(scope, track.id)) return MergeSide::Current;
    if (!ours) return MergeSide::Incoming;
    const bool soundUnchanged =
        before && before->program == ours->program && hasOnlyPreviewSound(base, *before) == hasOnlyPreviewSound(current, *ours);
    return soundUnchanged && !ours->locked ? MergeSide::Incoming : MergeSide::Current;
}

// MG-2232: the engine that wrote each bar of the merged track, from the version whose notes are in the bar. Empty optional: the
// record of the current version stays as it is.
std::optional<std::vector<EngineBars>> mergedEngineBars(const Track& track, const Composition& merged, const StagedMerge& staged,
                                                       const CurrentLocks& locks) {
    const RevisionEnvelope &base = staged.base, &current = staged.current, &incoming = staged.incoming;
    if (!base.plan || !current.plan || !incoming.plan || !trackInScope(staged.scope, track.id)) return std::nullopt;
    const Track* before = trackOf(base.score, track.id);
    const Track* ours = trackOf(current.score, track.id);
    const Track* theirs = trackOf(incoming.score, track.id);
    if ((!theirs && !before) || (ours && ours->locked)) return std::nullopt;
    const auto unknown = [](const RevisionEnvelope& version, const Track* t) { return t && mgl::planLost(*version.plan, version.score, *t); };
    if (unknown(base, before) || unknown(current, ours) || unknown(incoming, theirs)) return std::nullopt;
    std::optional<std::vector<EngineBars>> was = std::vector<EngineBars>{}, now = was, other = was;
    if (before) was = mgl::engineBars(*base.plan, base.score, *before);
    if (ours) now = mgl::engineBars(*current.plan, current.score, *ours);
    if (theirs) other = mgl::engineBars(*incoming.plan, incoming.score, *theirs);
    if (!was || !now || !other) return std::nullopt;  // a record that cannot be read

    std::vector<EngineBars> result;
    // totalBars() follows the sections when there are any; the notes may go on after the last one.
    int bars = merged.totalBars();
    if (const Tick end = merged.endTick(); end > 0) {
        const auto pos = merged.timeMap.tickToBar(end);
        bars = std::max(bars, pos.bar + (pos.tickInBar > 0 ? 1 : 0));
    }
    for (int bar = 1; bar <= bars; ++bar) {
        const Tick from = merged.timeMap.barToTick(bar - 1), to = merged.timeMap.barToTick(bar);
        const auto notes = notesBetween(&track, from, to);
        const auto baseNotes = notesBetween(before, from, to), ourNotes = notesBetween(ours, from, to), theirNotes = notesBetween(theirs, from, to);
        const std::string old = engineInBar(*was, bar), kept = engineInBar(*now, bar), fresh = engineInBar(*other, bar);
        const bool asOurs = sameNotes(notes, ourNotes), asTheirs = sameNotes(notes, theirNotes);
        std::string engine = kept;
        if (locks.barLocked(ours, from, to)) {
            // the notes of this bar stay as they are, and so does the engine
        } else if (asOurs && asTheirs) {  // the notes do not tell: a change in the other version only counts
            if (!ours || (theirs && fresh != old && kept == old && inRegion(staged.scope, from))) engine = fresh;
        } else if (asTheirs) {
            engine = fresh;
        } else if (!asOurs && sameNotes(notes, baseNotes)) {
            engine = old;
        } else if (!asOurs && notFoundIn(notes, ourNotes) > notFoundIn(notes, theirNotes)) {
            engine = fresh;  // notes of both versions, more of them from the other one
        }
        if (!engine.empty()) appendEngineBars(result, {engine, bar, bar});
    }
    if (ours && result == *now) return std::nullopt;
    return result;
}

// MG-3557: the engine record of a track that comes from one version as a whole.
void takeEngineRecord(Composition& merged, const StagedMerge& staged, const Track& track, const RevisionEnvelope& version) {
    const std::string key = engineRecordKey(track.id);
    merged.metadata.erase(key);
    const Track* there = trackOf(version.score, track.id);
    if (!there) return;
    std::optional<std::vector<EngineBars>> bars;
    const auto record = version.score.metadata.find(key);
    if (version.plan) {
        if (!mgl::planLost(*version.plan, version.score, *there)) bars = mgl::engineBars(*version.plan, version.score, *there);
    } else if (record != version.score.metadata.end()) {
        const auto read = readEngineRecord(record->second);
        if (read && !read->exceptPlan) bars = read->bars;
    }
    if (!bars) return;
    if (staged.current.plan) mgl::setEngineBars(*staged.current.plan, merged, track, *bars);
    else if (record != version.score.metadata.end()) merged.metadata[key] = engineRecordText({false, *bars});
}

void copyFact(Composition& song, const Composition& from, const std::string& key) {
    const auto found = from.metadata.find(key);
    if (found == from.metadata.end()) song.metadata.erase(key);
    else song.metadata[key] = found->second;
}

CurrentLocks locksOf(const Composition& current) {
    CurrentLocks locks;
    locks.score = &current;
    if (auto regions = regionLocksOf(current); regions.ok()) locks.regions = regions.value();
    locks.sections = lockedSectionRegions(current);
    return locks;
}

void sortConflicts(std::vector<MergeConflict>& c) {
    std::sort(c.begin(), c.end(), [](const MergeConflict& a, const MergeConflict& b) {
        if (a.kind != b.kind) return a.kind < b.kind;
        if (a.identity.size() != b.identity.size() && a.kind != MergeItemKind::Constraint) return a.identity.size() < b.identity.size();
        return a.identity < b.identity;
    });
}


// MG-3563: the song-wide parts of a version, compared as wholes.
bool sameTempo(const Composition& a, const Composition& b) {
    const auto &x = a.timeMap.tempos(), &y = b.timeMap.tempos();
    return a.tempoDeclared == b.tempoDeclared && a.timeMap.ppq() == b.timeMap.ppq() &&
           std::equal(x.begin(), x.end(), y.begin(), y.end(),
                      [](const TempoChange& p, const TempoChange& q) { return p.tick == q.tick && p.microsPerQuarter == q.microsPerQuarter; });
}
bool sameMetre(const Composition& a, const Composition& b) {
    const auto &x = a.timeMap.meters(), &y = b.timeMap.meters();
    return std::equal(x.begin(), x.end(), y.begin(), y.end(),
                      [](const MeterChange& p, const MeterChange& q) { return p.bar == q.bar && p.numerator == q.numerator && p.denominator == q.denominator; });
}
bool sameKey(const Composition& a, const Composition& b) { return a.key == b.key && a.keyDeclared == b.keyDeclared && a.keyChanges == b.keyChanges; }
// The tempo of `from` with the metre of `song`.
void takeTempo(Composition& song, const Composition& from) {
    TimeMap map(song.timeMap.ppq());
    map.setMeters(song.timeMap.meters());
    map.setTempos(from.timeMap.tempos());
    song.timeMap = std::move(map);
    song.tempoDeclared = from.tempoDeclared;
}
void takeKey(Composition& song, const Composition& from) {
    song.key = from.key;
    song.keyDeclared = from.keyDeclared;
    song.keyChanges = from.keyChanges;
}
// MG-4120: the metre of `from` with the tempo of `song` (only for a song without notes).
void takeMetre(Composition& song, const Composition& from) {
    TimeMap map(song.timeMap.ppq());
    map.setMeters(from.timeMap.meters());
    map.setTempos(song.timeMap.tempos());
    song.timeMap = std::move(map);
}
bool withoutNotes(const Composition& song) {
    return std::all_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return t.notes.empty(); });
}
std::optional<MotifDef> motifOf(const Composition& song, const std::string& id) {
    for (const auto& m : song.motifs)
        if (m.id == id) return m;
    return std::nullopt;
}
std::map<std::string, std::string> regionLocksById(const Composition& song) {
    std::map<std::string, std::string> out;
    if (auto locks = regionLocksOf(song); locks.ok()) {
        for (const auto& l : locks.value()) out[l.id] = regionLockJson(l);
    } else if (const auto raw = song.metadata.find(kRegionLocksKey); raw != song.metadata.end()) {
        out["malformed"] = raw->second;
    }
    return out;
}

}  // namespace

// Written from the beginning each time, from the three versions and the finished notes, so the same function serves before and after
// the conflicts are solved.
void setTrackFacts(Composition& merged, const StagedMerge& staged, const std::map<StableId, MergeSide>& trackAnswers) {
    const Composition &base = staged.base.score, &current = staged.current.score, &incoming = staged.incoming.score;
    for (const Composition* song : {&base, &current, &incoming})
        for (const Track& track : song->tracks) {
            merged.metadata.erase(previewSoundKey(track.id));
            if (trackOf(merged, track.id)) copyFact(merged, current, engineRecordKey(track.id));
            else merged.metadata.erase(engineRecordKey(track.id));  // a track that is gone takes its facts along
        }
    const CurrentLocks locks = locksOf(current);
    const auto addedTrack = [&](const Composition& song) {
        return std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return !trackOf(base, t.id); });
    };
    const bool bothAddedTracks = addedTrack(current) && addedTrack(incoming);  // MG-3559
    for (const Track& track : merged.tracks) {
        const MergeSide side = sideOfSound(track, base, current, incoming, staged.scope, trackAnswers);
        const RevisionEnvelope& version = side == MergeSide::Incoming ? staged.incoming : side == MergeSide::Base ? staged.base : staged.current;
        copyFact(merged, version.score, previewSoundKey(track.id));
        const bool asWhole = trackAnswers.count(track.id) != 0 && trackOf(base, track.id) && !trackOf(current, track.id) != !trackOf(incoming, track.id);
        if (asWhole && side != MergeSide::Current) takeEngineRecord(merged, staged, track, version);
        else if (asWhole) continue;  // the record of the current version, as it is
        else if (const auto bars = mergedEngineBars(track, merged, staged, locks)) mgl::setEngineBars(*staged.current.plan, merged, track, *bars);
        else if (bothAddedTracks && !trackOf(base, track.id) && !trackOf(current, track.id)) takeEngineRecord(merged, staged, track, staged.incoming);
    }
}

bool isWholeTrackConflict(const MergeConflict& conflict) {
    return conflict.kind == MergeItemKind::Track && conflict.base.track && conflict.current.track.has_value() != conflict.incoming.track.has_value();
}

WholeTrackAnswer wholeTrackAnswer(const StagedMerge& staged, StableId track, MergeSide side) {
    const RevisionEnvelope& version = side == MergeSide::Incoming ? staged.incoming : side == MergeSide::Base ? staged.base : staged.current;
    WholeTrackAnswer answer;
    answer.track = track;
    answer.side = side;
    if (const Track* there = trackOf(version.score, track)) answer.value = *there;
    return answer;
}

namespace {

// Puts one track with its notes into `song`: into the empty track with this number, or at the end. A note whose number is in use
// gets a new one, except a note that the current version left in its old track: that one moves here, unless the old track is one of
// `whole`, which keep their notes.
std::vector<std::pair<StableId, StableId>> placeTrack(Composition& song, const StagedMerge& staged, Track placed, const std::set<StableId>& whole) {
    const Side before = tracksOf(staged.base.score), now = tracksOf(song);
    const CurrentLocks locks = locksOf(staged.current.score);
    std::vector<std::pair<StableId, StableId>> renumbered;
    for (Note& n : placed.notes) {
        const MergeValue old = noteValue(before, n.id), used = noteValue(now, n.id);
        if (!used.note && !now.tracks.count(n.id)) continue;
        if (used.note && used == old && !whole.count(used.noteTrack) && !locks.noteLocked(used)) {
            Track& holder = *song.findTrack(used.noteTrack);
            std::erase_if(holder.notes, [&](const Note& other) { return other.id == n.id; });
            continue;
        }
        const StableId fresh = song.allocateId();
        renumbered.emplace_back(n.id, fresh);
        n.id = fresh;
    }
    if (Track* place = song.findTrack(placed.id)) *place = std::move(placed);
    else song.tracks.push_back(std::move(placed));
    return renumbered;
}

// The notes that the current version had in `track` follow `version` now. A note that `version` has in another track goes there.
void placeMovedNotes(RevisionEnvelope& merged, const StagedMerge& staged, StableId track, const RevisionEnvelope& version) {
    const Side base = tracksOf(staged.base.score), current = tracksOf(staged.current.score), there = tracksOf(merged.score);
    const Side chosen = tracksOf(version.score);
    for (const auto& [id, moved] : chosen.notes) {
        const MergeValue now = noteValue(current, id);
        const bool wasInTrack = base.notes.count(id) && now.note && now.noteTrack == track;
        if (!wasInTrack || there.notes.count(id) || !there.tracks.count(moved.second)) continue;
        MergeValue value;
        value.note = moved.first;
        value.noteTrack = moved.second;
        (void)applyMergeValue(merged, MergeItemKind::Note, std::to_string(id), value);
    }
}

// MG-4155: a merge never sets or clears a lock (only the person's own lock change does). Each lock flag of a track, note, chord or
// section of the other version is set here, before any decision, to the flag the item has in the current version (the common
// version's flag for an item the current version no longer has, unlocked for a new item). So the rest of the item still merges, and
// no answer to a conflict can bring a lock along or put back a lock the current version cleared. Each lock the other version changed
// since the common one is named (lock:<kind>:<identity>, lock_not_merged) unless the current version already has that flag. A lock
// is yes or no, so there is no both-changed case.
void keepLocksOfCommon(StagedMerge& out) {
    const Composition& common = out.base.score;
    const Composition& here = out.current.score;
    Composition& there = out.incoming.score;
    // `was`, `now`: the item's flag in the common and the current version, if it is there. Names a lock change of the other version
    // and returns the flag the item takes.
    auto settle = [&](const std::string& part, bool flag, std::optional<bool> was, std::optional<bool> now) {
        const bool common_ = was.value_or(false);
        if (flag != common_ && !(now && *now == flag)) out.leftOut.push_back({part, "lock_not_merged"});
        return now ? *now : common_;
    };
    auto trackIn = [](const Composition& song, StableId id) -> std::optional<bool> {
        for (const Track& t : song.tracks)
            if (t.id == id) return t.locked;
        return std::nullopt;
    };
    auto noteIn = [](const Composition& song, StableId id) -> std::optional<bool> {
        for (const Track& t : song.tracks)
            for (const Note& n : t.notes)
                if (n.id == id) return n.locked;
        return std::nullopt;
    };
    for (Track& t : there.tracks) {
        t.locked = settle("lock:track:" + std::to_string(t.id), t.locked, trackIn(common, t.id), trackIn(here, t.id));
        for (Note& n : t.notes)
            n.locked = settle("lock:note:" + std::to_string(n.id), n.locked, noteIn(common, n.id), noteIn(here, n.id));
    }
    for (ChordEvent& c : there.chords) {
        auto flagIn = [&](const Composition& song) -> std::optional<bool> {
            for (const ChordEvent& x : song.chords)
                if (x.start == c.start) return x.locked;
            return std::nullopt;
        };
        c.locked = settle("lock:chord:" + std::to_string(c.start), c.locked, flagIn(common), flagIn(here));
    }
    for (Section& x : there.sections) {
        auto flagIn = [&](const Composition& song) -> std::optional<bool> {
            for (const Section& y : song.sections)
                if (y.startBar == x.startBar) return y.locked;
            return std::nullopt;
        };
        x.locked = settle("lock:section:" + std::to_string(x.startBar), x.locked, flagIn(common), flagIn(here));
    }
    out.incoming.locks = orch::lockSummaryOf(there);
}

}  // namespace

std::vector<std::pair<StableId, StableId>> placeWholeTracks(RevisionEnvelope& merged, const StagedMerge& staged,
                                                            const std::vector<WholeTrackAnswer>& answers) {
    std::set<StableId> whole;
    for (const WholeTrackAnswer& a : answers) {
        whole.insert(a.track);
        if (Track* track = merged.score.findTrack(a.track)) track->notes.clear();  // its place is kept
    }
    std::vector<std::pair<StableId, StableId>> renumbered;
    // The tracks of the current version first, so that their notes keep their numbers.
    for (const bool ofCurrent : {true, false})
        for (const WholeTrackAnswer& a : answers) {
            if (!a.value || (a.side == MergeSide::Current) != ofCurrent) continue;
            for (const auto& pair : placeTrack(merged.score, staged, *a.value, whole)) renumbered.push_back(pair);
        }
    for (const WholeTrackAnswer& a : answers)
        if (!a.value) std::erase_if(merged.score.tracks, [&](const Track& t) { return t.id == a.track; });
    for (const WholeTrackAnswer& a : answers) {
        if (a.side == MergeSide::Current && !a.removedByHand) continue;
        placeMovedNotes(merged, staged, a.track, a.side == MergeSide::Base ? staged.base : staged.incoming);
    }
    return renumbered;
}

std::vector<std::pair<StableId, StableId>> newNumbersIn(const Composition& song, const StagedMerge& staged) {
    const Side there = tracksOf(song), common = tracksOf(staged.base.score);
    const auto in = [](const Side& s, StableId id) { return s.tracks.count(id) || s.notes.count(id); };
    std::vector<std::pair<StableId, StableId>> out;
    for (const auto& [from, to] : staged.numbers)
        if (in(there, to) && !in(common, to)) out.emplace_back(from, to);
    return out;
}

Result<StagedMerge> mergeEnvelopes(const RevisionEnvelope* common, const RevisionEnvelope& current, const RevisionEnvelope& theirs,
                                   const MergeScope& chosen, const KnownNumbers& known) {
    if (auto s = validateMergeScope(chosen); !s.ok()) return s.error();
    if (!common) return Error{"ws.merge.no_ancestor", "the common ancestor of the two versions is not available; nothing can be merged"};
    StagedMerge out;
    out.current = current;
    RevisionEnvelope R = current;
    R.score.nextId = std::max(current.score.nextId, theirs.score.nextId);
    // MG-3559: from here on, equal numbers mean the same item in all three versions.
    out.numbers = numbersForMerge(common->score, current.score, theirs.score, known, R.score.nextId);
    out.numbersOf = known.incomingVersion;
    out.base = withNumbers(*common, known.inCurrent);
    out.incoming = withNumbers(theirs, out.numbers);
    separateChannels(out.base.score, current.score, out.incoming.score);
    keepLocksOfCommon(out);  // MG-4155: before any decision; needs out.current
    out.scope = chosen;  // the chosen tracks are those of the other version
    const Side other = tracksOf(theirs.score);
    for (StableId& id : out.scope.tracks)
        if (other.tracks.count(id)) id = numberIn(out.numbers, id);
    const MergeScope& scope = out.scope;
    const RevisionEnvelope &base = out.base, &incoming = out.incoming;
    const Side B = sideOf(base), C = sideOf(current), I = sideOf(incoming);
    const CurrentLocks locks = locksOf(current.score);
    // Whether the place of a note is locked in the current version.
    auto lockedPlace = [&](const MergeValue& v) {
        return v.note && (locks.trackLocked(v.noteTrack) || locks.regionCovers(v.noteTrack, v.note->start, kRegionNotes) ||
                          noteInLockedSection(locks.sections, *v.note));
    };

    // Decides one item: apply incoming, keep, or conflict.
    auto decide = [&](MergeItemKind kind, const std::string& id, const MergeValue& b, const MergeValue& c, const MergeValue& i,
                      bool lockedInCurrent) -> Status {
        if (i == b || c == i) return okStatus();  // nothing new from incoming, or already identical
        if (c == b) {
            if (lockedInCurrent) {
                out.conflicts.push_back(MergeConflict{kind, id, "locked", b, c, i});
                return okStatus();
            }
            if (auto s = applyMergeValue(R, kind, id, i); !s.ok()) {
                out.conflicts.push_back(MergeConflict{kind, id, "missing_track", b, c, i});
                return okStatus();
            }
            out.applied.push_back(std::string(mergeItemKindName(kind)) + ":" + id);
            return okStatus();
        }
        out.conflicts.push_back(MergeConflict{kind, id, lockedInCurrent ? "locked" : reasonFor(b, c, i), b, c, i});
        return okStatus();
    };

    // 1. Track headers (additions and changes; removals after the notes).
    std::set<StableId> trackIds;
    for (const auto* side : {&B, &C, &I})
        for (const auto& [id, t] : side->tracks) trackIds.insert(id);
    // MG-3557: whether the version that still has the track changed the track itself or a note of it. If the incoming version removed
    // the track, every note counts, because all of them would go; otherwise the notes in the merged region and those that moved away.
    auto changedSinceBase = [&](StableId id, const Side& version, bool allNotes) {
        if (!(trackValue(version, id) == trackValue(B, id))) return true;
        for (const Side* side : {&version, &B})
            for (const auto& [note, place] : side->notes)
                if (place.second == id && !(noteValue(version, note) == noteValue(B, note))) {
                    const MergeValue now = noteValue(version, note);
                    const bool movedAway = now.note && now.noteTrack != id;
                    if (allNotes || movedAway || inRegion(scope, place.first.start)) return true;
                }
        return false;
    };
    // Whether the track cannot go without a change of locked music: it has some (notes, controllers or bends), or the incoming version
    // moved one of its notes there.
    auto lockedMusicInTheWay = [&](StableId id) {
        Composition without = current.score;
        std::erase_if(without.tracks, [&](const Track& t) { return t.id == id; });
        if (!orch::lockViolations(current.score, without).empty()) return true;
        for (const auto& [note, place] : B.notes)
            if (place.second == id && lockedPlace(noteValue(I, note))) return true;
        return false;
    };
    std::set<StableId> wholeTracks;  // one question each, and none about their notes
    std::vector<StableId> removeTracks;
    for (StableId id : trackIds) {
        if (!trackInScope(scope, id)) continue;
        const MergeValue b = trackValue(B, id), c = trackValue(C, id), i = trackValue(I, id);
        if (b.track && c.track.has_value() != i.track.has_value() &&
            (changedSinceBase(id, c.track ? C : I, c.track.has_value()) || (c.track && lockedMusicInTheWay(id)))) {
            wholeTracks.insert(id);
            out.conflicts.push_back(MergeConflict{MergeItemKind::Track, std::to_string(id), "delete_modify", b, c, i});
            continue;
        }
        if (b.track && c == b && !i.track) {  // incoming removed the track: only when current kept it unchanged
            removeTracks.push_back(id);
            continue;
        }
        const bool controlsLocked = c.track && i.track && !(c.track->controls == i.track->controls) &&
                                    [&] {
                                        for (const auto& r : locks.regions)
                                            if ((r.kinds & kRegionControls) && regionLockCovers(r, id)) return true;
                                        return false;
                                    }();
        // MG-3561: also a track whose settings or controllers would let locked bars be heard differently; the rest merges.
        const bool heardLocked = c.track && i.track && orch::trackHeardOtherwise(current.score, *i.track);
        if (auto s = decide(MergeItemKind::Track, std::to_string(id), b, c, i, (c.track && c.track->locked) || controlsLocked || heardLocked); !s.ok())
            return s.error();
    }
    // 2. Notes (in scope: track in scope and start inside the region on any side).
    std::set<StableId> noteIds, leftBehind;
    for (const auto* side : {&B, &C, &I})
        for (const auto& [id, n] : side->notes) noteIds.insert(id);
    for (StableId id : noteIds) {
        const MergeValue b = noteValue(B, id), c = noteValue(C, id), i = noteValue(I, id);
        bool in = false;
        for (const MergeValue* v : {&b, &c, &i})
            if (v->note && trackInScope(scope, v->noteTrack) && inRegion(scope, v->note->start)) in = true;
        // Amendment 001: a note that the incoming version moved out of a track that goes, or is gone, counts in every bar.
        const bool leftRemovedTrack = b.note && i.note && i.noteTrack != b.noteTrack &&
                                      (std::find(removeTracks.begin(), removeTracks.end(), b.noteTrack) != removeTracks.end() ||
                                       (wholeTracks.count(b.noteTrack) && !C.tracks.count(b.noteTrack)));
        if (!in && leftRemovedTrack) leftBehind.insert(id);
        if (!in && !leftRemovedTrack) continue;
        // MG-3557: a note that is in a whole track there comes with that track. Here it stays, unless it is another note with that number.
        if (i.note && wholeTracks.count(i.noteTrack)) continue;
        if (c.note && wholeTracks.count(c.noteTrack)) continue;
        // A note that went only because its whole track was removed there. If it is in another track here, it stays; if the incoming
        // version moved it to another track, it comes like a new note.
        if (b.note && wholeTracks.count(b.noteTrack)) {
            const bool removedInIncoming = !I.tracks.count(b.noteTrack);
            if (removedInIncoming && !i.note) continue;
            if (!removedInIncoming && !c.note) {
                if (auto s = decide(MergeItemKind::Note, std::to_string(id), MergeValue{}, c, i, lockedPlace(i)); !s.ok()) return s.error();
                continue;
            }
        }
        const bool locked = locks.noteLocked(c) || lockedPlace(i);
        if (auto s = decide(MergeItemKind::Note, std::to_string(id), b, c, i, locked); !s.ok()) return s.error();
    }
    // Track removals. Nothing in these tracks was changed here, and nothing is locked; otherwise there is a question.
    for (StableId id : removeTracks) {
        (void)applyMergeValue(R, MergeItemKind::Track, std::to_string(id), MergeValue{});
        out.applied.push_back("track:" + std::to_string(id));
    }
    // 3. Chords and sections in the region. MG-4159: a merge of the whole song takes them like notes; every chord, section and intent
    // constraint that the other version changed and that the scope does not take is named as left out.
    const bool wholeSong = scope.tracks.empty() && !scope.begin && !scope.end;
    auto outsideScope = [&](MergeItemKind kind, const std::string& id, const MergeValue& b, const MergeValue& c, const MergeValue& i) {
        if (!(i == b) && !(i == c)) out.leftOut.push_back({std::string(mergeItemKindName(kind)) + ":" + id, "outside_scope"});
    };
    {
        std::set<Tick> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [t, c] : side->chords) keys.insert(t);
        for (Tick t : keys) {
            const MergeValue b = chordValue(B, t), c = chordValue(C, t), i = chordValue(I, t);
            if (!(scope.chords || wholeSong) || !inRegion(scope, t)) {
                outsideScope(MergeItemKind::Chord, std::to_string(t), b, c, i);
                continue;
            }
            const bool locked = (c.chord && c.chord->locked) || locks.regionCovers(0, t, kRegionChords);
            if (auto s = decide(MergeItemKind::Chord, std::to_string(t), b, c, i, locked); !s.ok()) return s.error();
        }
    }
    {
        std::set<int> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [bar, x] : side->sections) keys.insert(bar);
        for (int bar : keys) {
            const MergeValue b = sectionValue(B, bar), c = sectionValue(C, bar), i = sectionValue(I, bar);
            if (!(scope.sections || wholeSong) || !inRegion(scope, current.score.timeMap.barToTick(bar))) {
                outsideScope(MergeItemKind::Section, std::to_string(bar), b, c, i);
                continue;
            }
            if (auto s = decide(MergeItemKind::Section, std::to_string(bar), b, c, i, c.section && c.section->locked); !s.ok()) return s.error();
        }
    }
    {
        std::set<std::string> keys;
        for (const auto* side : {&B, &C, &I})
            for (const auto& [id, x] : side->constraints) keys.insert(id);
        for (const auto& id : keys) {
            const MergeValue b = constraintValue(B, id), c = constraintValue(C, id), i = constraintValue(I, id);
            if (!scope.constraints) {
                outsideScope(MergeItemKind::Constraint, id, b, c, i);
                continue;
            }
            if (auto s = decide(MergeItemKind::Constraint, id, b, c, i, false); !s.ok()) return s.error();
        }
    }
    // MG-3563: the song-wide parts. Tempo and key come when only the other version changed them, the merge covers the whole song and
    // the locked music of the current version stays as it was; motifs when only the other version changed them; metre and region locks
    // never. Every part not taken is named. MG-4120: the title as tempo and key; the metre too when the current song has no notes.
    {
        const Composition &bs = base.score, &cs = current.score, &is = incoming.score;
        auto leave = [&](const std::string& part, const char* reason) { out.leftOut.push_back({part, reason}); };
        // 0: nothing new from the other version; 1: only the other version changed it; 2: both changed it differently.
        auto change = [](bool ib, bool ic, bool cb) { return ib || ic ? 0 : cb ? 1 : 2; };
        auto takeWhole = [&](const std::string& part, int how, const std::function<void(Composition&)>& take) {
            if (how == 0) return;
            if (how == 2) return leave(part, "both_changed");
            if (!wholeSong) return leave(part, "outside_scope");
            Composition trial = R.score;
            take(trial);
            if (!orch::lockViolations(cs, trial).empty() || !orch::checkHeardAsBefore(cs, trial).ok()) return leave(part, "locked");
            take(R.score);
            out.applied.push_back(part);
        };
        takeWhole("tempo", change(sameTempo(is, bs), sameTempo(is, cs), sameTempo(cs, bs)), [&](Composition& s) { takeTempo(s, is); });
        takeWhole("key", change(sameKey(is, bs), sameKey(is, cs), sameKey(cs, bs)), [&](Composition& s) { takeKey(s, is); });
        // MG-4120: the title follows the key's rule; the metre comes only into a song without notes (no bar lines to keep).
        takeWhole("title", change(is.title == bs.title, is.title == cs.title, cs.title == bs.title), [&](Composition& s) { s.title = is.title; });
        if (const int how = change(sameMetre(is, bs), sameMetre(is, cs), sameMetre(cs, bs)); how && withoutNotes(cs))
            takeWhole("metre", how, [&](Composition& s) { takeMetre(s, is); });
        else if (how)
            leave("metre", how == 2 ? "both_changed" : "metre_not_merged");
        std::set<std::string> motifs;
        for (const Composition* song : {&bs, &cs, &is})
            for (const auto& m : song->motifs) motifs.insert(m.id);
        for (const auto& id : motifs) {
            const auto b = motifOf(bs, id), c = motifOf(cs, id), i = motifOf(is, id);
            const int how = change(i == b, i == c, c == b);
            if (how == 2) leave("motif:" + id, "both_changed");
            if (how != 1) continue;
            std::erase_if(R.score.motifs, [&](const MotifDef& m) { return m.id == id; });
            if (i) R.score.motifs.push_back(*i);
            std::sort(R.score.motifs.begin(), R.score.motifs.end(), [](const MotifDef& x, const MotifDef& y) { return x.id < y.id; });
            out.applied.push_back("motif:" + id);
        }
        const auto lb = regionLocksById(bs), lc = regionLocksById(cs), li = regionLocksById(is);
        std::set<std::string> lockIds;
        for (const auto* side : {&lb, &lc, &li})
            for (const auto& [id, text] : *side) lockIds.insert(id);
        auto lockText = [](const std::map<std::string, std::string>& locks, const std::string& id) {
            const auto found = locks.find(id);
            return found == locks.end() ? std::optional<std::string>() : std::optional<std::string>(found->second);
        };
        for (const auto& id : lockIds) {
            const auto b = lockText(lb, id), c = lockText(lc, id), i = lockText(li, id);
            if (const int how = change(i == b, i == c, c == b)) leave("region_lock:" + id, how == 2 ? "both_changed" : "lock_not_merged");
        }
        // MG-4159: the song's settings (its other stored entries) come like tempo and key, or are named. The entries the merge keeps by
        // its own rules are not settings: each track's engine record and preview sound, the region locks, the merge's note numbers, the
        // copy of the plan (never merged) and the project id.
        auto isSetting = [](const std::string& k) {
            return k.rfind("engines.bars.", 0) != 0 && k.rfind("preview.sound.", 0) != 0 && k != kRegionLocksKey && k != kMergeNumbersKey && k != kMergeDecidedKey &&
                   k != kPlanMirrorKey && k != kProjectIdMetadataKey;
        };
        auto settingOf = [](const Composition& song, const std::string& k) {
            const auto found = song.metadata.find(k);
            return found == song.metadata.end() ? std::optional<std::string>() : std::optional<std::string>(found->second);
        };
        std::set<std::string> settings;
        for (const Composition* song : {&bs, &cs, &is})
            for (const auto& [k, v] : song->metadata)
                if (isSetting(k)) settings.insert(k);
        for (const auto& k : settings) {
            const auto b = settingOf(bs, k), c = settingOf(cs, k), i = settingOf(is, k);
            takeWhole("setting:" + k, change(i == b, i == c, c == b), [&](Composition& song) {
                if (i) song.metadata[k] = *i;
                else song.metadata.erase(k);
            });
        }
    }
    // Each answer is tried alone; one that would change locked music is not offered.
    for (MergeConflict& asked : out.conflicts) {
        if (!isWholeTrackConflict(asked)) {  // the place of the incoming value was looked at above, the one of the base was not
            if (asked.base == asked.current || asked.reason == "locked") continue;
            if (asked.kind == MergeItemKind::Note) {
                asked.baseFits = !lockedPlace(asked.base);
                continue;
            }
            RevisionEnvelope trial = R;
            if (applyMergeValue(trial, asked.kind, asked.identity, asked.base).ok())
                asked.baseFits = orch::lockViolations(current.score, trial.score).empty();
            continue;
        }
        for (const MergeSide side : {MergeSide::Incoming, MergeSide::Base}) {
            std::vector<WholeTrackAnswer> answers;
            for (const StableId id : wholeTracks)
                answers.push_back(wholeTrackAnswer(out, id, std::to_string(id) == asked.identity ? side : MergeSide::Current));
            RevisionEnvelope trial = R;
            (void)placeWholeTracks(trial, out, answers);
            const bool fits = orch::lockViolations(current.score, trial.score).empty();
            (side == MergeSide::Incoming ? asked.incomingFits : asked.baseFits) = fits;
        }
        if (!asked.incomingFits) asked.reason = "locked";
    }
    // MG-3552, MG-2232: whether a sound is only for listening, and which engine wrote which bars. A track with an open conflict has the
    // value of the current version so far, so its facts come from there too.
    std::map<StableId, MergeSide> openTracks;
    for (const MergeConflict& c : out.conflicts)
        if (c.kind == MergeItemKind::Track) openTracks[std::stoull(c.identity)] = MergeSide::Current;
    setTrackFacts(R.score, out, openTracks);
    for (const Track& track : current.score.tracks) {
        const Track* after = trackOf(R.score, track.id);
        const std::string item = "track:" + std::to_string(track.id);
        if (after && hasOnlyPreviewSound(R.score, *after) != hasOnlyPreviewSound(current.score, track) &&
            std::find(out.applied.begin(), out.applied.end(), item) == out.applied.end())
            out.applied.push_back(item);
    }
    // MG-3563: a track that came from the other version, or whose notes did, and lost its engine record there.
    {
        const std::set<std::string> taken(out.applied.begin(), out.applied.end());
        for (const Track& track : R.score.tracks) {
            const std::string key = engineRecordKey(track.id);
            if (R.score.metadata.count(key) || !incoming.score.metadata.count(key)) continue;
            bool fromThere = !trackOf(current.score, track.id) || taken.count("track:" + std::to_string(track.id));
            for (const Note& n : track.notes) fromThere = fromThere || taken.count("note:" + std::to_string(n.id));
            if (fromThere) out.leftOut.push_back({"engine_record:" + std::to_string(track.id), "engine_record_lost"});
        }
    }
    // 4. The plan is never merged.
    auto planOf = [](const RevisionEnvelope& e) {
        MergeValue v;
        auto enc = encodeEnvelope(e);
        v.planHash = std::string(planStateName(e.planState)) + ":" + (enc.ok() && enc->plan ? enc->plan->hash : std::string());
        return v;
    };
    const MergeValue pb = planOf(*common), pc = planOf(current), pi = planOf(theirs);
    if (!(pi == pb) && !(pi == pc)) out.conflicts.push_back(MergeConflict{MergeItemKind::Plan, "plan", "plan_not_merged", pb, pc, pi});
    rememberNumbers(R.score, numbersAfterMerge(current.score, incoming.score, out.numbers, out.numbersOf));
    out.renumbered = newNumbersIn(R.score, out);
    // 5. Envelope: the merged music on top of the current version (an attached plan is detached when the music changed;
    // MG-328 rules); constraints as merged. Region-lock violations that remain are reported as lock conflicts.
    auto env = envelopeWithScore(current, R.score, "merge of " + std::to_string(out.applied.size()) + " change(s)");
    if (!env.ok()) return env.error();
    if (scope.constraints) {
        auto with = withConstraints(env.value(), R.constraints);
        if (!with.ok()) return with.error();
        out.proposed = std::move(with).take();
    } else {
        out.proposed = std::move(env).take();
    }
    if (auto v = orch::lockViolations(current.score, out.proposed.score); !v.empty())
        return Error{"ws.merge.locked", "the merge would change locked material: " + v.front()};
    if (auto st = orch::checkHeardAsBefore(current.score, out.proposed.score); !st.ok())  // MG-3561: what an item can't keep out
        return Error{"ws.merge.locked", st.error().message};
    // MG-655: the merge scope is the merge's declared scope (shared check); notes of tracks the merge removed are a
    // track-level item and not counted.
    {
        auto outside = outOfScopeNoteIds(current.score, out.proposed.score, DeclaredScope{scope.tracks, scope.begin, scope.end});
        std::erase_if(outside, [&](StableId id) {
            if (leftBehind.count(id)) return true;
            for (const auto& t : current.score.tracks)
                for (const auto& n : t.notes)
                    if (n.id == id) return !out.proposed.score.findTrack(t.id);
            return false;
        });
        if (!outside.empty())
            return Error{"ws.merge.out_of_scope", "the merge would change " + std::to_string(outside.size()) +
                                                      " note(s) outside its scope: " + describeNoteIds(outside)};
    }
    for (const auto& c : out.conflicts)
        if (c.kind == MergeItemKind::Note && c.reason == "locked") out.droppedNotes.push_back(std::stoull(c.identity));
    std::sort(out.droppedNotes.begin(), out.droppedNotes.end());
    out.droppedNotes.erase(std::unique(out.droppedNotes.begin(), out.droppedNotes.end()), out.droppedNotes.end());
    std::sort(out.applied.begin(), out.applied.end());
    sortConflicts(out.conflicts);
    std::sort(out.leftOut.begin(), out.leftOut.end(), [](const MergeLeftOut& a, const MergeLeftOut& b) { return a.part < b.part; });
    return out;
}


namespace {
// MG-4263: a stored version by its id, read through the service (a merge) or on one snapshot (the draft cleanup).
using VersionReader = std::function<Result<Snapshot>(const std::string&)>;

// MG-3559: the numbers that the items of the common version have in a song, from what the song remembers. The entry of the version that
// is nearest to the common one counts, and only the items of the common version are read from it: later items of that version can have
// the same numbers as later items of another one.
ItemNumbers knownFrom(const RememberedNumbers& remembered, const RevisionGraph& graph, const Snapshot& common) {
    std::optional<RevisionId> nearest;
    for (const auto& [version, numbers] : remembered) {
        const auto id = RevisionId::parse(version);
        if (!id.ok() || !graph.isAncestor(common.revision.id, id.value())) continue;
        if (!nearest || graph.isAncestor(id.value(), *nearest)) nearest = id.value();
    }
    ItemNumbers out;
    if (!nearest) return out;
    const ItemNumbers& numbers = remembered.at(nearest->str());
    const Side items = tracksOf(common.envelope.score);
    for (const auto& [from, to] : numbers)
        if (items.tracks.count(from) || items.notes.count(from)) out[from] = to;
    return out;
}

// A version that was taken in part is no parent of the song, but the song remembers it. All its items are known in both songs: in the one
// that remembers it, and in the one that goes on from it. Result: number in the other version -> number in the current one.
ItemNumbers takenInPart(const VersionReader& read, const RevisionGraph& graph, const Snapshot& common, const Snapshot& current, const Snapshot& incoming) {
    const RememberedNumbers here = rememberedNumbers(current.envelope.score), there = rememberedNumbers(incoming.envelope.score);
    std::set<std::string> versions;
    const auto collect = [&](const RememberedNumbers& remembered, const RevisionId& line) {
        for (const auto& [version, numbers] : remembered) {
            const auto id = RevisionId::parse(version);
            if (id.ok() && graph.isAncestor(id.value(), line) && !graph.isAncestor(id.value(), common.revision.id)) versions.insert(version);
        }
    };
    collect(here, incoming.revision.id);
    collect(there, current.revision.id);
    ItemNumbers out;
    for (const std::string& version : versions) {
        const auto taken = read(version);
        if (!taken.ok()) continue;
        const ItemNumbers toCurrent = knownFrom(here, graph, taken.value()), toIncoming = knownFrom(there, graph, taken.value());
        const auto add = [&](StableId id) { out.emplace(numberIn(toIncoming, id), numberIn(toCurrent, id)); };
        for (const Track& t : taken->envelope.score.tracks) {
            add(t.id);
            for (const Note& n : t.notes) add(n.id);
        }
    }
    return out;
}

// MG-4263 (D4, D10, D11): earlier merges limited to tracks or bars that an older program recorded with the draft as a merge
// parent. Every full-parent merge M on the target's line whose merge parent N is a version of the incoming line, and that is
// not a partial-merge record, is read, oldest first; P1 is its first parent and base0 the common version of P1 and N. Item
// by item: what N changed that M kept as P1 had it, where P1 had the common value, is the rest (taken now, named first);
// where P1 had its own value too, the person decided (kept, not asked again); a merged value of neither side is unclear
// (asked). A rest of an older merge stays rest while the draft leaves the item alone and no later merge carries the draft's
// value. `base0` is the common version to merge from: the draft's version at the newest merge, with every rest and unclear
// item at its value before the merge that left it out (D9 for older workspaces: what M took counts as merged).
struct OlderPartial {
    std::string merge;                       // the newest M
    std::optional<Snapshot> base0;           // empty: a version could not be read (the item "version:<M>" is unclear)
    std::set<std::string> rest, decided, unclear;    // in the numbering of the draft
    std::map<std::string, MergeConflict> decidedAs;  // the decision's conflict (P1's and N's values)
    std::map<std::string, std::string> restFrom;     // item -> the merge that left it out
};
bool named(const std::vector<StagedMerge::EarlierItem>& v, const std::string& item) {
    return std::any_of(v.begin(), v.end(), [&](const StagedMerge::EarlierItem& e) { return e.item == item; });
}
std::string itemKey(const MergeConflict& c) { return std::string(mergeItemKindName(c.kind)) + ":" + c.identity; }

// MG-4263 fault 3 (D11): a key of a staged merge in the numbering of its other version, so stages that number new items
// differently still name the same item alike. A number of the current side that the other version also used is marked.
std::string inIncoming(const StagedMerge& s, const std::string& key) {
    const auto colon = key.find(':');
    if (colon == std::string::npos) return key;
    const std::string kind = key.substr(0, colon), idText = key.substr(colon + 1);
    if ((kind != "note" && kind != "track") || idText.empty() || idText.find_first_not_of("0123456789") != std::string::npos) return key;
    const StableId id = std::stoull(idText);
    for (const auto& [from, to] : s.numbers)
        if (to == id) return kind + ":" + std::to_string(from);
    if (s.numbers.count(id)) return key + "@current";
    return key;
}

std::optional<MergeItemKind> itemKindOf(std::string_view name) {
    for (MergeItemKind k : {MergeItemKind::Track, MergeItemKind::Note, MergeItemKind::Chord, MergeItemKind::Section, MergeItemKind::Constraint})
        if (mergeItemKindName(k) == name) return k;
    return std::nullopt;
}

// The value of an item (kind and identity as in a key) in a version; nullopt for a key that is not an item.
std::optional<MergeValue> itemValue(const RevisionEnvelope& e, const std::string& key) {
    const auto colon = key.find(':');
    if (colon == std::string::npos) return std::nullopt;
    const auto kind = itemKindOf(std::string_view(key).substr(0, colon));
    const std::string id = key.substr(colon + 1);
    if (!kind || id.empty() || id.find('@') != std::string::npos) return std::nullopt;
    const Side side = sideOf(e);
    const bool number = id.find_first_not_of("0123456789-") == std::string::npos;
    switch (*kind) {
        case MergeItemKind::Note: return number ? std::optional(noteValue(side, std::stoull(id))) : std::nullopt;
        case MergeItemKind::Track: return number ? std::optional(trackValue(side, std::stoull(id))) : std::nullopt;
        case MergeItemKind::Chord: return number ? std::optional(chordValue(side, static_cast<Tick>(std::stoll(id)))) : std::nullopt;
        case MergeItemKind::Section: return number ? std::optional(sectionValue(side, std::stoi(id))) : std::nullopt;
        case MergeItemKind::Constraint: return constraintValue(side, id);
        case MergeItemKind::Plan: break;
    }
    return std::nullopt;
}

// Sets `key` in `to` to its value in `from` (both in the same numbering).
void copyItem(RevisionEnvelope& to, const RevisionEnvelope& from, const std::string& key) {
    if (auto v = itemValue(from, key)) {
        const auto colon = key.find(':');
        (void)applyMergeValue(to, *itemKindOf(std::string_view(key).substr(0, colon)), key.substr(colon + 1), *v);
    } else if (key == "tempo") {
        takeTempo(to.score, from.score);
    } else if (key == "key") {
        takeKey(to.score, from.score);
    } else if (key == "metre") {
        takeMetre(to.score, from.score);
    } else if (key == "title") {
        to.score.title = from.score.title;
    } else if (key.rfind("setting:", 0) == 0) {
        copyFact(to.score, from.score, key.substr(8));
    }
}

bool sameItem(const RevisionEnvelope& a, const RevisionEnvelope& b, const std::string& key) {
    const auto x = itemValue(a, key), y = itemValue(b, key);
    if (x && y) return *x == *y;
    if (key == "tempo") return sameTempo(a.score, b.score);
    if (key == "key") return sameKey(a.score, b.score);
    if (key == "metre") return sameMetre(a.score, b.score);
    if (key == "title") return a.score.title == b.score.title;
    if (key.rfind("setting:", 0) == 0) {
        const auto fa = a.score.metadata.find(key.substr(8)), fb = b.score.metadata.find(key.substr(8));
        return (fa == a.score.metadata.end()) == (fb == b.score.metadata.end()) && (fa == a.score.metadata.end() || fa->second == fb->second);
    }
    return true;  // a part this check does not read (a motif, a region lock) counts as carried, as the older program did
}

// The numbers that M remembers for its merge parent N and that M holds (D11): number in N -> number in M. An item M left
// out never got its number there.
ItemNumbers numbersInMerge(const Composition& merged, const std::string& n) {
    ItemNumbers out;
    const RememberedNumbers remembered = rememberedNumbers(merged);
    const Side held = tracksOf(merged);
    if (auto it = remembered.find(n); it != remembered.end())
        for (const auto& [from, to] : it->second)
            if (held.tracks.count(to) || held.notes.count(to)) out[from] = to;
    return out;
}

// Whether M holds N's value of an item (key in N's numbering); notes and tracks are found under M's numbers.
// A track new in N may get another channel in the merge (two new tracks on one channel), so its channel is not compared.
bool carries(const RevisionEnvelope& merged, const RevisionEnvelope& n, const RevisionEnvelope& base0, const std::string& key,
             const ItemNumbers& toMerged) {
    const auto colon = key.find(':');
    const std::string kind = colon == std::string::npos ? key : key.substr(0, colon);
    if ((kind == "note" || kind == "track") && key.find('@') == std::string::npos) {
        const auto there = itemValue(n, key);
        if (!there) return false;
        const StableId id = std::stoull(key.substr(colon + 1));
        const auto here = itemValue(merged, kind + ":" + std::to_string(numberIn(toMerged, id)));
        if (!here) return false;
        MergeValue want = *there;
        if (want.note) {
            want.note->id = numberIn(toMerged, want.note->id);
            want.noteTrack = numberIn(toMerged, want.noteTrack);
        }
        const bool newTrack = want.track && !itemValue(base0, key)->track;
        if (want.track) want.track->id = numberIn(toMerged, want.track->id);
        if (newTrack && here->track) want.track->channel = here->track->channel;
        if (want == *here) return true;
        // Not under the remembered number (a merge that renumbered without remembering): the same item under any number.
        const Side side = sideOf(merged);
        if (there->track) {
            for (const auto& [tid, t] : side.tracks) {
                Track same = *there->track;
                same.id = tid;
                if (newTrack) same.channel = t.channel;
                if (same == t) return true;
            }
        } else if (there->note) {
            for (const auto& [nid, held] : side.notes) {
                mg::Note same = *there->note;
                same.id = nid;
                if (same == held.first) return true;
            }
        }
        return false;
    }
    return sameItem(merged, n, key);
}

std::optional<OlderPartial> olderPartial(const VersionReader& read, const RevisionGraph& graph, const RevisionId& current, const RevisionId& incoming) {
    std::optional<OlderPartial> out;
    std::optional<RevisionEnvelope> moved;  // the common value so far, in the draft's numbering
    for (const RevisionRecord& m : graph.records()) {  // oldest first
        if (m.parents.size() != 2 || !graph.isAncestor(m.id, current) || !graph.isAncestor(m.parents[1], incoming)) continue;
        if (m.scope.rfind(kPartialMergeScope, 0) == 0) continue;
        if (graph.isAncestor(m.id, incoming)) continue;  // that merge is part of both: the common version already has its result
        const auto base0Id = graph.nearestCommonAncestor(m.parents[0], m.parents[1]);
        if (!base0Id) continue;
        if (!out) out = OlderPartial{};
        out->merge = m.id.str();
        auto base0 = read(base0Id->str());
        auto p1 = read(m.parents[0].str());
        auto n = read(m.parents[1].str());
        auto merged = read(m.id.str());
        if (!base0.ok() || !p1.ok() || !n.ok() || !merged.ok()) {
            out->unclear.insert("version:" + m.id.str());  // unreadable: asked through the report
            continue;
        }
        MergeScope whole;
        whole.chords = whole.sections = true;
        auto s0 = mergeEnvelopes(&base0->envelope, p1->envelope, n->envelope, whole);  // base0 -> P1 and N
        if (!s0.ok()) {
            out->unclear.insert("version:" + m.id.str() + " (" + s0.error().code + ")");
            continue;
        }
        if (!moved || !out->base0) {
            out->base0 = base0.value();
            moved = base0->envelope;
        }
        // The numbers M remembers for N; where it remembers none (a path that did not), the ones this same merge of base0, P1
        // and N gives, for items M holds.
        ItemNumbers toMerged = numbersInMerge(merged->envelope.score, m.parents[1].str());
        {
            const Side held = tracksOf(merged->envelope.score);
            for (const auto& [from, to] : s0->numbers)
                if (!toMerged.count(from) && (held.tracks.count(to) || held.notes.count(to))) toMerged[from] = to;
        }
        std::set<std::string> changed;  // what the draft changed since the last merge, in its numbering
        for (const std::string& k : s0->applied) changed.insert(inIncoming(s0.value(), k));
        std::map<std::string, MergeConflict> s0Conflicts;
        for (const auto& c : s0->conflicts)
            if (c.kind != MergeItemKind::Plan) {
                const std::string k = inIncoming(s0.value(), itemKey(c));
                changed.insert(k);
                s0Conflicts.emplace(k, c);
            }
        // An older rest or unclear item stays while the draft left it alone and M does not carry the draft's value.
        const auto stays = [&](const std::string& k) { return !changed.count(k) && !carries(merged->envelope, n->envelope, base0->envelope, k, toMerged); };
        std::erase_if(out->rest, [&](const std::string& k) { return !stays(k); });
        std::erase_if(out->unclear, [&](const std::string& k) { return k.rfind("version:", 0) != 0 && !stays(k); });
        for (const std::string& k : changed) {
            out->decided.erase(k);
            out->decidedAs.erase(k);
        }
        // Each item the draft changed: M carries the draft's value (taken), or keeps P1's (left out where P1 had the
        // common value; decided where P1 had its own), or holds a value of neither side (unclear).
        for (const std::string& k : changed) {
            if (carries(merged->envelope, n->envelope, base0->envelope, k, toMerged)) continue;
            const bool keptP1 = sameItem(merged->envelope, p1->envelope, k);
            if (keptP1 && s0Conflicts.count(k)) {
                out->decided.insert(k);
                out->decidedAs.emplace(k, s0Conflicts.at(k));
            } else if (keptP1) {
                out->rest.insert(k);
                out->restFrom[k] = m.id.str();
            } else {
                out->unclear.insert(k);
            }
        }
        // The common value moves to N, except the items still left out, which keep the value they had before.
        RevisionEnvelope next = n->envelope;
        for (const std::string& k : out->rest) copyItem(next, *moved, k);
        for (const std::string& k : out->unclear) copyItem(next, *moved, k);
        moved = std::move(next);
    }
    if (out && out->base0 && moved) out->base0->envelope = *moved;
    return out;  // O(merges x versions) per stage; bounded by the history length
}
}  // namespace

std::string partialScopeText(const MergeScope& scope) {
    std::string what;
    if (!scope.tracks.empty()) {
        what = "tracks";
        for (StableId t : scope.tracks) what += " " + std::to_string(t);
    }
    if (scope.begin && scope.end)
        what += (what.empty() ? "" : "; ") + std::string("ticks ") + std::to_string(*scope.begin) + "-" + std::to_string(*scope.end);
    if (scope.chords) what += "; chords";
    if (scope.sections) what += "; sections";
    if (scope.constraints) what += "; constraints";
    return what;
}

std::optional<std::pair<std::string, MergeScope>> parsePartialRecord(std::string_view recordScope) {
    const std::string_view prefix = kPartialMergeScope;
    if (recordScope.substr(0, prefix.size()) != prefix) return std::nullopt;
    std::string_view rest = recordScope.substr(prefix.size());
    const auto space = rest.find(' ');
    std::pair<std::string, MergeScope> out{std::string(rest.substr(0, space)), MergeScope{}};
    if (space == std::string_view::npos) return std::nullopt;
    rest = rest.substr(space + 1);
    bool any = false;
    while (!rest.empty()) {
        const auto end = rest.find("; ");
        const std::string_view part = rest.substr(0, end);
        rest = end == std::string_view::npos ? std::string_view() : rest.substr(end + 2);
        if (part.substr(0, 7) == "tracks ") {
            std::string_view ids = part.substr(7);
            while (!ids.empty()) {
                const auto sp = ids.find(' ');
                const std::string id(ids.substr(0, sp));
                if (id.empty() || id.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
                out.second.tracks.push_back(static_cast<StableId>(std::stoull(id)));
                ids = sp == std::string_view::npos ? std::string_view() : ids.substr(sp + 1);
            }
            any = true;
        } else if (part.substr(0, 6) == "ticks ") {
            const std::string range(part.substr(6));
            const auto dash = range.find('-');
            if (dash == std::string::npos || dash == 0 || range.find_first_not_of("0123456789-") != std::string::npos) return std::nullopt;
            out.second.begin = static_cast<Tick>(std::stoll(range.substr(0, dash)));
            out.second.end = static_cast<Tick>(std::stoll(range.substr(dash + 1)));
            any = true;
        } else if (part == "chords") {
            out.second.chords = true;
        } else if (part == "sections") {
            out.second.sections = true;
        } else if (part == "constraints") {
            out.second.constraints = true;
        }  // other parts (the semantic note, a promotion's hash) are not part of the scope
    }
    if (!any || !validateMergeScope(out.second).ok()) return std::nullopt;
    return out;
}

std::string mergeValueFingerprint(const MergeValue& v) {
    Composition one;  // the item alone in an otherwise empty song: its stored form, position included
    if (v.note) {
        Track t;
        t.id = v.noteTrack;
        t.notes.push_back(*v.note);
        one.tracks.push_back(t);
    } else if (v.track) {
        one.tracks.push_back(*v.track);
    } else if (v.chord) {
        one.chords.push_back(*v.chord);
    } else if (v.section) {
        one.sections.push_back(*v.section);
    } else if (v.constraint || v.planHash) {
        return std::string();  // constraints and the plan are never merged in part
    } else {
        return "absent";  // MG-4263 fault 4 (D12): a removed item is a value too, so a kept removal stays decided
    }
    return sha256Hex(toJson(one).dump());
}

namespace {
// The merge of version `inc` into version `cur` of branch `tb`; `read` gives the other versions it needs. Writes nothing.
Result<StagedMerge> stageVersions(const VersionReader& read, const RevisionGraph& graph, const BranchRecord& tb, const Snapshot& cur,
                                  const Snapshot& inc, const MergeScope& scope) {
    const RevisionId& c = cur.revision.id;
    const RevisionId& i = inc.revision.id;
    // MG-4263 (D4): an older program's record of a limited merge does not hide the rest of the draft.
    std::optional<OlderPartial> older;
    if (auto o = olderPartial(read, graph, c, i); o && (!o->rest.empty() || !o->unclear.empty())) older = std::move(o);
    if (graph.isAncestor(i, c) && !older) return Error{"ws.merge.nothing", "the chosen version is already part of branch '" + tb.name + "'"};
    const auto nca = graph.nearestCommonAncestor(c, i);
    // The other direction: the song goes back into its draft (main into the draft). The draft version that merge joined
    // would be the common one, so the song's old value of a left-out item would count as a change and replace the draft's.
    std::optional<OlderPartial> behind;
    if (!older)
        if (auto o = olderPartial(read, graph, i, c); o && (!o->rest.empty() || !o->unclear.empty())) behind = std::move(o);
    std::optional<Snapshot> base;
    if (older && older->base0) {
        base = older->base0;
    } else if (behind && behind->base0) {
        base = behind->base0;
    } else if (nca) {
        auto b = read(nca->str());
        if (b.ok()) base = std::move(b).take();
    }
    // MG-4263 fault 1 (lead rule 2026-12-23): what a limited merge took counts as merged. For the parts that merge was
    // allowed to take, the common value is the draft's value at that merge (oldest merge first), so a later change or
    // deletion on main stands and a later draft change is taken or asked; the rest keeps the old common value.
    // The song itself must still remember that draft version: after an undo or a restore to before that merge it does not,
    // and nothing counts as taken.
    if (base) {
        const RememberedNumbers remembered = rememberedNumbers(cur.envelope.score);
        for (const RevisionRecord& r : graph.records()) {
            if (r.scope.rfind(kPartialMergeScope, 0) != 0 || !graph.isAncestor(r.id, c) || graph.isAncestor(r.id, i)) continue;
            const auto taken = parsePartialRecord(r.scope);
            if (!taken || !remembered.count(taken->first)) continue;
            const auto n = RevisionId::parse(taken->first);
            if (!n.ok() || !graph.isAncestor(n.value(), i) || graph.isAncestor(n.value(), base->revision.id)) continue;
            auto at = read(taken->first);
            if (!at.ok() || r.parents.empty()) continue;
            auto before = read(r.parents[0].str());
            if (!before.ok()) continue;
            // Only what that merge took moves: an item it asked about (decided, or locked) keeps the common value and is
            // remembered by its answer (merge.decided), or asked again.
            auto then = mergeEnvelopes(&base->envelope, before->envelope, at->envelope, taken->second);
            if (!then.ok()) continue;
            for (const std::string& k : then->applied) copyItem(base->envelope, at->envelope, inIncoming(then.value(), k));
        }
    }
    KnownNumbers known;
    known.incomingVersion = i.str();
    if (base) {
        known.inCurrent = knownFrom(rememberedNumbers(cur.envelope.score), graph, *base);
        known.inIncoming = knownFrom(rememberedNumbers(inc.envelope.score), graph, *base);
        known.takenBefore = takenInPart(read, graph, *base, cur, inc);
    }
    auto merged = mergeEnvelopes(base ? &base->envelope : nullptr, cur.envelope, inc.envelope, scope, known);
    if (!merged.ok()) return merged.error();
    StagedMerge out = std::move(merged).take();
    if (older) {
        // Decided items stay decided while both sides still hold the values of that decision; anything else is asked.
        std::erase_if(out.conflicts, [&](const MergeConflict& cf) {
            auto d = older->decidedAs.find(inIncoming(out, itemKey(cf)));
            if (d == older->decidedAs.end() || !(cf.current == d->second.current && cf.incoming == d->second.incoming)) return false;
            out.decidedEarlier.push_back({itemKey(cf), "decided_earlier", older->merge});  // FR-006: named
            return true;
        });
        // Only what this merge takes is named as taken now (the rest of an earlier merge outside this scope stays rest).
        std::map<std::string, std::string> appliedAs;  // draft numbering -> key here
        for (const std::string& k : out.applied) appliedAs.emplace(inIncoming(out, k), k);
        for (const std::string& k : older->rest)
            if (appliedAs.count(k)) {
                auto from = older->restFrom.find(k);
                out.earlierPartial.push_back({appliedAs.at(k), "left_out_by_earlier_merge", from != older->restFrom.end() ? from->second : older->merge});
            }
        for (const std::string& k : older->unclear) {
            const bool unreadable = k.rfind("version:", 0) == 0;
            std::string here = k;
            if (auto a = appliedAs.find(k); a != appliedAs.end()) {
                // FR-007: an unclear item is asked, never applied, also when the target holds the common value.
                here = a->second;
                const auto colon = here.find(':');
                const auto kind = itemKindOf(std::string_view(here).substr(0, colon));
                const auto bv = itemValue(out.base, here), cv = itemValue(out.current, here), iv = itemValue(out.incoming, here);
                if (kind && bv && cv && iv) {
                    (void)applyMergeValue(out.proposed, *kind, here.substr(colon + 1), *cv);
                    std::erase(out.applied, here);
                    out.conflicts.push_back(MergeConflict{*kind, here.substr(colon + 1), "unclear", *bv, *cv, *iv});
                }
            }
            out.unclear.push_back({here, unreadable ? "unreadable" : "neither_side", older->merge});
            const bool asked = std::any_of(out.conflicts.begin(), out.conflicts.end(), [&](const MergeConflict& cf) { return itemKey(cf) == here; });
            if (!asked) out.leftOut.push_back({here, "unclear"});  // named; the person decides (never guessed)
        }
        sortConflicts(out.conflicts);
    }
    // MG-4263 (FR-006): a conflict the person decided in an earlier partial merge of this draft is not asked again while the
    // draft's value is the one decided on (same fingerprint); a changed value is asked as usual.
    std::map<std::string, std::pair<std::string, std::string>> holds;  // key -> (hash, version)
    if (auto it = cur.envelope.score.metadata.find(kMergeDecidedKey); it != cur.envelope.score.metadata.end()) {
        auto decided = Json::parse(it->second);
        if (decided.ok() && decided->isObject()) {
            for (const auto& [version, items] : decided->asObject()) {
                const auto id = RevisionId::parse(version);
                if (!id.ok() || !graph.isAncestor(id.value(), i) || !items.isObject()) continue;
                for (const auto& [key, hash] : items.asObject())
                    if (hash.isString()) holds[key] = {hash.asString(), version};
            }
        }
    }
    // The same test for this merge's questions and for the whole-song comparison below (fault 5, D13): a decided item is no
    // rest, so a draft whose only left-over items are decided is merged completely.
    const auto decidedBefore = [&](const StagedMerge& m, const MergeConflict& cf) -> const std::pair<std::string, std::string>* {
        auto h = holds.find(itemKey(cf));
        if (h == holds.end() || h->second.first.empty() || h->second.first != mergeValueFingerprint(cf.incoming)) return nullptr;
        (void)m;
        return &h->second;
    };
    // MG-4263 (FR-008): an item an older program's merge left behind and the person then left out again: decided, not taken.
    const auto leaveDecided = [&](StagedMerge& m) {
        if (!older) return;
        const std::vector<std::string> taken = m.applied;
        for (const std::string& key : taken) {
            const auto h = holds.find(key);
            if (h == holds.end() || h->second.first.empty() || !older->rest.count(inIncoming(m, key))) continue;
            const auto theirs = itemValue(m.incoming, key), ours = itemValue(m.current, key);
            if (!theirs || !ours || mergeValueFingerprint(*theirs) != h->second.first) continue;
            const auto colon = key.find(':');
            if (!applyMergeValue(m.proposed, *itemKindOf(std::string_view(key).substr(0, colon)), key.substr(colon + 1), *ours).ok()) continue;
            std::erase(m.applied, key);
            std::erase_if(m.earlierPartial, [&](const StagedMerge::EarlierItem& e) { return e.item == key; });
        }
    };
    leaveDecided(out);
    const auto olderDecided = [&](const StagedMerge& m, const MergeConflict& cf) {
        if (!older) return false;
        auto d = older->decidedAs.find(inIncoming(m, itemKey(cf)));
        return d != older->decidedAs.end() && cf.current == d->second.current && cf.incoming == d->second.incoming;
    };
    std::erase_if(out.conflicts, [&](const MergeConflict& cf) {
        const auto* h = decidedBefore(out, cf);
        if (!h) return false;
        out.decidedEarlier.push_back({itemKey(cf), "decided_earlier", h->second});
        return true;
    });
    for (const auto& [key, held] : holds) {  // decided and quiet now: still named (FR-006)
        if (named(out.decidedEarlier, key) || std::find(out.applied.begin(), out.applied.end(), key) != out.applied.end()) continue;
        if (auto v = itemValue(out.incoming, key); v && !held.first.empty() && mergeValueFingerprint(*v) == held.first)
            out.decidedEarlier.push_back({key, "decided_earlier", held.second});
    }
    std::sort(out.decidedEarlier.begin(), out.decidedEarlier.end(),
              [](const StagedMerge::EarlierItem& a, const StagedMerge::EarlierItem& b) { return a.item < b.item; });
    // MG-4263: a merge limited to tracks or bars is compared with a whole-song merge of the same versions. What that one
    // takes or asks and this one does not is the rest: it is named, and the merge is recorded with one parent so the rest
    // stays mergeable. A whole-song merge that cannot be prepared counts as a rest (the draft is never lost by guessing).
    if (!scope.tracks.empty() || scope.begin || scope.end) {
        MergeScope whole;
        whole.chords = whole.sections = true;
        whole.constraints = scope.constraints;
        auto all = mergeEnvelopes(base ? &base->envelope : nullptr, cur.envelope, inc.envelope, whole, known);
        if (all.ok()) leaveDecided(all.value());
        if (all.ok())
            std::erase_if(all->conflicts, [&](const MergeConflict& cf) { return decidedBefore(all.value(), cf) || olderDecided(all.value(), cf); });
        const auto keysOf = [](const StagedMerge& m) {
            std::set<std::string> k(m.applied.begin(), m.applied.end());
            for (const auto& c : m.conflicts) k.insert(std::string(mergeItemKindName(c.kind)) + ":" + c.identity);
            return k;
        };
        std::set<std::string> rest;
        if (all.ok()) {
            const std::set<std::string> here = keysOf(out);
            for (const std::string& k : keysOf(all.value()))
                if (!here.count(k)) rest.insert(k);
        } else {
            rest.insert("rest:" + all.error().code);
        }
        out.rest.assign(rest.begin(), rest.end());
        std::set<std::string> named;
        for (const auto& l : out.leftOut) named.insert(l.part);
        for (const std::string& k : out.rest)
            if (!named.count(k)) out.leftOut.push_back({k, k.rfind("rest:", 0) == 0 ? "whole_song_merge_refused" : "outside_scope"});
        std::sort(out.leftOut.begin(), out.leftOut.end(), [](const MergeLeftOut& a, const MergeLeftOut& b) {
            return a.part != b.part ? a.part < b.part : a.reason < b.reason;
        });
    }
    // The draft was merged before and everything that merge left behind is decided: nothing is left. An item that is only named
    // (left out, unclear) is no decision and keeps the report.
    if (graph.isAncestor(i, c) && older && !out.partial() && out.applied.empty() && out.conflicts.empty() &&
        std::all_of(out.unclear.begin(), out.unclear.end(), [&](const StagedMerge::EarlierItem& u) { return named(out.decidedEarlier, u.item); }) &&
        std::none_of(out.leftOut.begin(), out.leftOut.end(), [&](const MergeLeftOut& l) { return older->rest.count(inIncoming(out, l.part)) > 0; }))
        return Error{"ws.merge.nothing", "the chosen version is already part of branch '" + tb.name + "'"};
    out.afterOlderMerge = older.has_value();
    out.target = tb;
    out.baseRevision = base->revision.id;  // set: mergeEnvelopes refuses without a base
    out.currentRevision = c;
    out.incomingRevision = i;
    out.currentToken = cur.token.str();
    return out;
}

// A version with its verified content, on the reader's snapshot.
Result<Snapshot> versionIn(StoreReader& reader, const std::string& id) {
    const auto rev = RevisionId::parse(id);
    if (!rev.ok()) return rev.error();
    auto record = reader.revision(rev.value());
    if (!record.ok()) return record.error();
    if (!record.value()) return Error{"ws.service.revision", "no revision " + id};
    auto branches = reader.branches();
    if (!branches.ok()) return branches.error();
    Snapshot out;
    out.revision = *record.value();
    out.token = RevisionToken{out.revision.sequence, out.revision.envelopeHash};
    for (const auto& b : branches.value())
        if (b.id == out.revision.branch) out.branch = b;
    const BlobStore& blobs = reader.blobs();
    auto bytes = blobs.get(out.revision.envelopeHash, BlobKind::Envelope);
    if (!bytes.ok()) return bytes.error();
    auto envelope = decodeEnvelope(bytes.value(), [&](const std::string& hash) -> std::optional<std::string> {
        auto part = blobs.get(hash);
        if (!part.ok()) return std::nullopt;
        return part.value();
    });
    if (!envelope.ok()) return envelope.error();
    out.envelope = std::move(envelope).take();
    return out;
}
}  // namespace

Result<StagedMerge> stageMerge(WorkspaceService& service, std::string_view target, std::string_view incoming, const MergeScope& scope) {
    if (auto s = validateMergeScope(scope); !s.ok()) return s.error();
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    std::optional<BranchRecord> tb;
    for (const auto& b : branches.value())
        if (b.name == target || b.id.str() == target) tb = b;
    if (!tb) return Error{"ws.merge.unknown", "no branch named '" + std::string(target.substr(0, 128)) + "'"};
    auto cur = service.snapshot(tb->id.str());
    if (!cur.ok()) return cur.error();
    auto inc = resolveVersionRef(service, incoming);
    if (!inc.ok()) {
        if (inc.error().code == "ws.diff.unknown") return Error{"ws.merge.unknown", inc.error().message};
        return inc.error();
    }
    auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    const VersionReader read = [&service](const std::string& id) { return service.snapshotAt(id); };
    return stageVersions(read, graph.value(), *tb, cur.value(), inc.value(), scope);
}

std::vector<RestPart> restParts(const StagedMerge& staged, const std::vector<std::string>& items) {
    const auto noteAt = [](const Composition& song, StableId id) -> std::optional<std::pair<const Track*, Tick>> {
        for (const Track& t : song.tracks)
            for (const Note& n : t.notes)
                if (n.id == id) return std::pair<const Track*, Tick>{&t, n.start};
        return std::nullopt;
    };
    std::map<StableId, RestPart> tracks;
    RestPart song;  // track 0: a change that is no note
    for (const std::string& k : items) {
        std::optional<std::pair<const Track*, Tick>> at;
        if (k.rfind("note:", 0) == 0 && k.size() > 5 && k.find_first_not_of("0123456789", 5) == std::string::npos) {
            const StableId id = std::stoull(k.substr(5));
            at = noteAt(staged.incoming.score, id);
            if (!at) at = noteAt(staged.current.score, id);  // a note the other version removed
        }
        if (!at) {
            ++song.changes;
            continue;
        }
        const int bar = staged.incoming.score.timeMap.tickToBar(at->second).bar + 1;
        RestPart& part = tracks.try_emplace(at->first->id, RestPart{at->first->id, at->first->name, bar, bar, 0}).first->second;
        part.fromBar = std::min(part.fromBar, bar);
        part.toBar = std::max(part.toBar, bar);
        ++part.changes;
    }
    std::vector<RestPart> out;
    for (const auto& [id, part] : tracks) out.push_back(part);
    if (song.changes) out.push_back(song);
    return out;
}

DraftRest draftRest(StoreReader& reader, const RevisionGraph& graph, const RevisionId& into, const RevisionId& version) {
    DraftRest out;
    const VersionReader read = [&reader](const std::string& id) { return versionIn(reader, id); };
    const auto cur = read(into.str());
    const auto inc = read(version.str());
    if (!cur.ok()) {
        out.unknown = cur.error().code;
        return out;
    }
    if (!inc.ok()) {
        out.unknown = inc.error().code;
        return out;
    }
    const auto staged = stageVersions(read, graph, cur->branch, cur.value(), inc.value(), MergeScope{});
    if (!staged.ok()) {
        if (staged.error().code != "ws.merge.nothing") out.unknown = staged.error().code;
        return out;
    }
    std::set<std::string> items(staged->applied.begin(), staged->applied.end());
    for (const MergeConflict& c : staged->conflicts) items.insert(itemKey(c));
    for (const MergeLeftOut& l : staged->leftOut) items.insert(l.part);
    for (const StagedMerge::EarlierItem& u : staged->unclear)
        if (u.reason == "unreadable") {  // an earlier merge whose versions cannot be read: nobody can tell what it left out
            items.erase(u.item);
            out.unknown = "ws.merge.unreadable";
        }
    out.items.assign(items.begin(), items.end());
    out.parts = restParts(staged.value(), out.items);
    return out;
}

std::vector<std::string> askLeftBehind(StagedMerge& staged) {
    std::vector<std::string> asked;
    for (const StagedMerge::EarlierItem& e : staged.earlierPartial) {
        const auto colon = e.item.find(':');
        const auto kind = itemKindOf(std::string_view(e.item).substr(0, colon));
        if (!kind || *kind == MergeItemKind::Track) continue;
        if (std::find(staged.applied.begin(), staged.applied.end(), e.item) == staged.applied.end()) continue;
        const std::string id = e.item.substr(colon + 1);
        const auto common = itemValue(staged.base, e.item), ours = itemValue(staged.current, e.item), theirs = itemValue(staged.incoming, e.item);
        if (!common || !ours || !theirs || !applyMergeValue(staged.proposed, *kind, id, *ours).ok()) continue;
        MergeConflict question{*kind, id, "left_behind_earlier", *common, *ours, *theirs};
        question.baseFits = false;  // take it or leave it
        staged.conflicts.push_back(std::move(question));
        std::erase(staged.applied, e.item);
        asked.push_back(e.item);
    }
    sortConflicts(staged.conflicts);
    return asked;
}

void rememberDecided(Composition& song, const std::string& version, const std::map<std::string, std::string>& kept) {
    if (kept.empty()) return;  // MG-4263 (FR-006): only version, item key and hash
    Json decided = Json::object();
    if (auto it = song.metadata.find(kMergeDecidedKey); it != song.metadata.end())
        if (auto old = Json::parse(it->second); old.ok() && old->isObject()) decided = std::move(old).take();
    Json items = decided[version].isObject() ? decided[version] : Json::object();
    for (const auto& [key, hash] : kept) items[key] = Json(hash);
    decided[version] = std::move(items);
    song.metadata[kMergeDecidedKey] = decided.dump();
}

Result<CommitResult> commitMerge(DocumentBridge& person, const StagedMerge& staged, std::string label, const MergeCommitOptions& options) {
    if (!staged.clean())
        return Error{"ws.merge.conflicts", std::to_string(staged.conflicts.size()) + " conflict(s) must be resolved before merging"};
    // MG-745: semantic findings hold the merge unless the caller approves them explicitly (never prompted).
    const auto findings = semanticFindings(staged);
    std::string scope = "merge";
    if (!findings.empty()) {
        std::string keys;
        for (std::size_t i = 0; i < findings.size(); ++i) keys += (i ? ", " : "") + findings[i].key;
        if (!options.acceptSemantic) {
            std::string msg = std::to_string(findings.size()) + " semantic finding(s) need explicit approval (accept_semantic): " + keys;
            if (msg.size() > kMaxReasonBytes) msg.resize(kMaxReasonBytes);
            return Error{"ws.merge.semantic", msg};
        }
        scope = "merge; accept_semantic=" + std::to_string(findings.size()) + ": " + keys;
        if (scope.size() > kMaxScopeBytes) scope.resize(kMaxScopeBytes);
    }
    if (staged.partial()) {
        // MG-4263: one parent, and the song remembers the other version (MG-3559) so its items are known when the rest is
        // merged later, also when no number changed.
        RevisionEnvelope proposed = staged.proposed;
        auto numbers = rememberedNumbers(proposed.score);
        numbers.emplace(staged.incomingRevision.str(), ItemNumbers{});
        rememberNumbers(proposed.score, numbers);
        rememberDecided(proposed.score, staged.incomingRevision.str(), staged.keptHashes);
        std::string what = partialScopeText(staged.scope);
        if (scope != "merge") what += "; " + scope;
        return person.partialMerge(std::move(proposed), staged.currentToken, staged.incomingRevision, what, std::move(label), staged.target.id);
    }
    // MG-4263 (data model): a complete merge of the draft makes its decided answers part of the history; they are dropped. Not
    // so after an older program's limited merge: its record still says that something was left out, so the answers stay.
    RevisionEnvelope proposed = staged.proposed;
    if (staged.afterOlderMerge) {
        rememberDecided(proposed.score, staged.incomingRevision.str(), staged.keptHashes);
    } else if (auto it = proposed.score.metadata.find(kMergeDecidedKey); it != proposed.score.metadata.end()) {
        auto decided = Json::parse(it->second);
        auto graph = person.service().graph();
        if (decided.ok() && decided->isObject() && graph.ok()) {
            Json kept = Json::object();
            for (const auto& [version, items] : decided->asObject()) {
                const auto id = RevisionId::parse(version);
                if (!id.ok() || !graph->isAncestor(id.value(), staged.incomingRevision)) kept[version] = items;
            }
            if (kept.asObject().empty()) proposed.score.metadata.erase(it);
            else it->second = kept.dump();
        }
    }
    return person.merge(proposed, staged.currentToken, {staged.incomingRevision}, std::move(label), staged.target.id, std::move(scope));
}

}  // namespace mg::ws
