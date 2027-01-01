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
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/merge_record.h"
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

// The value of an item ("<kind>:<identity>") of one side; nullopt for a key that is no track, note, chord, section or constraint.
std::optional<MergeValue> valueIn(const Side& side, const std::string& item) {
    const auto colon = item.find(':');
    if (colon == std::string::npos) return std::nullopt;
    const std::string kind = item.substr(0, colon), id = item.substr(colon + 1);
    if (kind == "constraint") return constraintValue(side, id);
    if (id.empty() || id.size() > 18 || id.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    if (kind == "note") return noteValue(side, std::stoull(id));
    if (kind == "track") return trackValue(side, std::stoull(id));
    if (kind == "chord") return chordValue(side, static_cast<Tick>(std::stoll(id)));
    if (kind == "section") return sectionValue(side, static_cast<int>(std::stoll(id)));
    return std::nullopt;
}

MergeValue withoutLock(MergeValue v) {
    if (v.note) v.note->locked = false;
    if (v.track) v.track->locked = false;
    if (v.chord) v.chord->locked = false;
    if (v.section) v.section->locked = false;
    return v;
}
// MG-4263 (AC-3): a merge never brings a lock flag along (MG-4155), so a different flag alone is no change of the music.
bool sameButLock(const MergeValue& a, const MergeValue& b) { return a == b || withoutLock(a) == withoutLock(b); }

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
// MG-1626: starts before the region and still sounds (or lasts) into it; such an item is not taken, it is named.
bool overlapsRegion(const MergeScope& sc, Tick start, Tick length) {
    return sc.begin && start < *sc.begin && start + std::max<Tick>(length, 1) > *sc.begin;
}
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

// MG-2232: the engine that was asked for each bar of the merged track, from the version whose notes are in the bar. Empty optional: the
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

namespace {

// MG-4263: items whose common version is not the one of the history (merge_record.h).
struct CommonValues {
    std::set<std::string> items;   // their value in StagedMerge::base was set from their own common version
    std::set<std::string> unsure;  // several common versions disagree, or one can't be read: a difference is asked, never taken
};
// Sets those values in `base` of a merge whose three versions already have the same numbers.
using CommonOf = std::function<CommonValues(StagedMerge&)>;

// MG-4263: what says nothing new about an item with its own common version. A track that came with an earlier merge may have got
// another channel here (separateChannels), and a merge never brings a lock flag (keepLocksOfCommon).
void alignChannels(StagedMerge& out, const CommonValues& own, const std::map<StableId, int>& channelsThere) {
    for (Track& t : out.incoming.score.tracks) {
        if (!own.items.count("track:" + std::to_string(t.id))) continue;
        Track* before = out.base.score.findTrack(t.id);
        if (!before) continue;
        t.channel = channelsThere.at(t.id);
        if (t.channel != before->channel) continue;  // the other version changed it
        if (const Track* here = trackOf(out.current.score, t.id)) t.channel = before->channel = here->channel;
    }
}
void alignLocks(StagedMerge& out, const CommonValues& own) {
    if (own.items.empty()) return;
    const Side here = sideOf(out.current);
    const auto mine = [&](const std::string& item) { return own.items.count(item) > 0; };
    for (Track& t : out.base.score.tracks) {
        if (const auto* c = find(here.tracks, t.id); c && mine("track:" + std::to_string(t.id))) t.locked = c->locked;
        for (Note& n : t.notes)
            if (const auto* c = find(here.notes, n.id); c && mine("note:" + std::to_string(n.id))) n.locked = c->first.locked;
    }
    for (ChordEvent& x : out.base.score.chords)
        if (const auto* c = find(here.chords, x.start); c && mine("chord:" + std::to_string(x.start))) x.locked = c->locked;
    for (Section& x : out.base.score.sections)
        if (const auto* c = find(here.sections, x.startBar); c && mine("section:" + std::to_string(x.startBar))) x.locked = c->locked;
}

Result<StagedMerge> mergeWith(const RevisionEnvelope* common, const RevisionEnvelope& current, const RevisionEnvelope& theirs,
                              const MergeScope& chosen, const KnownNumbers& known, const CommonOf& commonOf) {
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
    for (const auto& [from, to] : out.numbers) out.numbersThere[to] = from;
    std::map<StableId, int> channelsThere;
    for (const Track& t : out.incoming.score.tracks) channelsThere[t.id] = t.channel;
    const Composition ofHistory = out.base.score;
    const CommonValues own = commonOf ? commonOf(out) : CommonValues{};  // MG-4263
    separateChannels(ofHistory, current.score, out.incoming.score);
    alignChannels(out, own, channelsThere);
    keepLocksOfCommon(out);  // MG-4155: before any decision; needs out.current
    alignLocks(out, own);    // after it: a lock that an earlier merge named is not named again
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
        const std::string item = std::string(mergeItemKindName(kind)) + ":" + id;
        if (c == i) {  // already identical
            if (!(i == b)) out.settled.push_back(item);
            return okStatus();
        }
        if (own.unsure.count(item)) {  // MG-4263: nobody can tell which side changed it
            out.conflicts.push_back(MergeConflict{kind, id, lockedInCurrent ? "locked" : reasonFor(b, c, i), b, c, i});
            return okStatus();
        }
        if (sameButLock(i, b)) return okStatus();  // nothing new from incoming
        if (c == b) {
            if (lockedInCurrent) {
                out.conflicts.push_back(MergeConflict{kind, id, "locked", b, c, i});
                return okStatus();
            }
            if (auto s = applyMergeValue(R, kind, id, i); !s.ok()) {
                out.conflicts.push_back(MergeConflict{kind, id, "missing_track", b, c, i});
                return okStatus();
            }
            out.applied.push_back(item);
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
            (changedSinceBase(id, c.track ? C : I, c.track.has_value()) || (c.track && lockedMusicInTheWay(id)) ||
             own.unsure.count("track:" + std::to_string(id)) > 0)) {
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
        if (!in && !leftRemovedTrack) {
            // MG-1626: a changed note that starts before the region and sounds into it is named, never cut or taken.
            if (!(i == c)) {
                bool partial = false;
                for (const MergeValue* v : {&b, &c, &i})
                    if (v->note && trackInScope(scope, v->noteTrack) && overlapsRegion(scope, v->note->start, v->note->duration)) partial = true;
                if (partial) out.leftOut.push_back({"note:" + std::to_string(id), "partial_overlap"});
            }
            continue;
        }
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
                bool partial = false;  // MG-1626: a chord in scope that starts before the region and lasts into it
                if (scope.chords && !(i == c))
                    for (const MergeValue* v : {&b, &c, &i})
                        if (v->chord && overlapsRegion(scope, v->chord->start, v->chord->duration)) partial = true;
                if (partial) out.leftOut.push_back({"chord:" + std::to_string(t), "partial_overlap"});
                else outsideScope(MergeItemKind::Chord, std::to_string(t), b, c, i);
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
                bool partial = false;  // MG-1626: a section in scope that starts before the region and lasts into it
                if (scope.sections && !(i == c))
                    for (const MergeValue* v : {&b, &c, &i})
                        if (v->section) {
                            const Tick from = current.score.timeMap.barToTick(v->section->startBar);
                            const Tick to = current.score.timeMap.barToTick(v->section->startBar + v->section->bars);
                            if (overlapsRegion(scope, from, to - from)) partial = true;
                        }
                if (partial) out.leftOut.push_back({"section:" + std::to_string(bar), "partial_overlap"});
                else outsideScope(MergeItemKind::Section, std::to_string(bar), b, c, i);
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
            if (i == c && !(i == b)) out.settled.push_back("motif:" + id);
            const int how = own.unsure.count("motif:" + id) && !(i == c) ? 2 : change(i == b, i == c, c == b);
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
                   k != kPrivateMarksKey &&  // MG-4303: the marks of both sides hold; the song folder joins them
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
    // MG-3552, MG-2232: whether a sound is only for listening, and which engine was asked for which bars. A track with an open conflict has the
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
    // MG-4303: private marks of the other version hold too, whatever the merge takes. The report names them.
    if (hasPrivateMarks(incoming.score)) {
        KeepPrivateMarks options;
        options.missingIsGone = true;
        options.usedNumbers = highestPrivateMarkNumber(privateMarksOf(current.score).marks);
        keepPrivateMarks(incoming.score, R.score, options);
        const auto had = privateMarksOf(current.score).marks;
        for (const PrivateMark& m : privateMarksOf(R.score).marks)
            if (std::none_of(had.begin(), had.end(), [&](const PrivateMark& k) { return k.id == m.id; }))
                out.applied.push_back("private_mark:" + m.id);
    }
    // 4. The plan is never merged. MG-4112: a side's plan is compared by the plan itself ("none" or its hash); attached or
    // detached does not count, so a version whose music changed (its plan detached, MG-328/MG-4053) asks no plan question.
    // The values shown in the conflict keep the state. A song from a project file has its plan only as text in the song until its
    // music changes; that text is the same plan as the stored one it becomes then (envelopeWithScore), so it is compared too.
    auto planOf = [](const RevisionEnvelope& e, std::string* key) {
        MergeValue v;
        *key = mergePlanKey(e);
        v.planHash = std::string(planStateName(e.planState)) + ":" + (*key == "none" ? std::string() : *key);
        return v;
    };
    std::string kb, kc, ki;
    const MergeValue pb = planOf(*common, &kb), pc = planOf(current, &kc), pi = planOf(theirs, &ki);
    if (ki != kb && ki != kc) out.conflicts.push_back(MergeConflict{MergeItemKind::Plan, "plan", "plan_not_merged", pb, pc, pi});
    rememberNumbers(R.score, numbersAfterMerge(current.score, incoming.score, out.numbers, out.numbersOf));
    out.renumbered = newNumbersIn(R.score, out);
    // 5. Envelope: the merged music on top of the current version (an attached plan is detached when the music changed;
    // MG-328 rules); constraints as merged. Region-lock violations that remain are reported as lock conflicts.
    if (!out.applied.empty()) keepImportOrigin(R.score, incoming.score);  // MG-4036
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
        return Error{"ws.merge.locked", "the merge would change locked material: " + orch::lockKeyInWords(current.score, out.proposed.score, v.front())};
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
    std::sort(out.settled.begin(), out.settled.end());
    sortConflicts(out.conflicts);
    std::sort(out.leftOut.begin(), out.leftOut.end(), [](const MergeLeftOut& a, const MergeLeftOut& b) { return a.part < b.part; });
    return out;
}

}  // namespace

Result<StagedMerge> mergeEnvelopes(const RevisionEnvelope* common, const RevisionEnvelope& current, const RevisionEnvelope& theirs,
                                   const MergeScope& chosen, const KnownNumbers& known) {
    return mergeWith(common, current, theirs, chosen, known, {});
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
// item at its value before the merge that left it out (D9 for older workspaces: what M took counts as merged). Its tracks and notes
// have the draft's numbers: a draft that took the song before can have other numbers for the same notes than the common version.
struct OlderPartial {
    std::string merge;                       // the newest M
    std::optional<Snapshot> base0;           // empty: a version could not be read (the item "version:<M>" is unclear)
    std::optional<RevisionRecord> numbersOf;  // the draft's version whose numbers `base0` has
    std::set<std::string> rest, decided, unclear;    // in the numbering of the draft
    std::map<std::string, MergeConflict> decidedAs;  // the decision's conflict (P1's and N's values)
    std::map<std::string, std::string> restFrom;     // item -> the merge that left it out
};
std::string renamed(const std::string& item, const ItemNumbers& numbers);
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
std::optional<MergeValue> itemValue(const RevisionEnvelope& e, const std::string& key) { return valueIn(sideOf(e), key); }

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
    } else if (key.rfind("motif:", 0) == 0) {
        const std::string id = key.substr(6);
        std::erase_if(to.score.motifs, [&](const MotifDef& m) { return m.id == id; });
        if (const auto motif = motifOf(from.score, id)) to.score.motifs.push_back(*motif);
    }
}

bool sameItem(const RevisionEnvelope& a, const RevisionEnvelope& b, const std::string& key) {
    const auto x = itemValue(a, key), y = itemValue(b, key);
    if (x && y) return sameButLock(*x, *y);  // a lock flag is no music and never merged (AC-3)
    if (key == "tempo") return sameTempo(a.score, b.score);
    if (key == "key") return sameKey(a.score, b.score);
    if (key == "metre") return sameMetre(a.score, b.score);
    if (key == "title") return a.score.title == b.score.title;
    if (key.rfind("setting:", 0) == 0) {
        const auto fa = a.score.metadata.find(key.substr(8)), fb = b.score.metadata.find(key.substr(8));
        return (fa == a.score.metadata.end()) == (fb == b.score.metadata.end()) && (fa == a.score.metadata.end() || fa->second == fb->second);
    }
    if (key.rfind("motif:", 0) == 0) return motifOf(a.score, key.substr(6)) == motifOf(b.score, key.substr(6));
    return true;  // a part this check does not read (a region lock) counts as carried, as the older program did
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
        if (sameButLock(want, *here)) return true;
        // Not under the remembered number (a merge that renumbered without remembering): the same item under any number.
        const Side side = sideOf(merged);
        if (there->track) {
            for (const auto& [tid, t] : side.tracks) {
                Track same = *there->track;
                same.id = tid;
                same.locked = t.locked;
                if (newTrack) same.channel = t.channel;
                if (same == t) return true;
            }
        } else if (there->note) {
            for (const auto& [nid, held] : side.notes) {
                mg::Note same = *there->note;
                same.id = nid;
                same.locked = held.first.locked;
                if (same == held.first) return true;
            }
        }
        return false;
    }
    return sameItem(merged, n, key);
}

// Whether a merge with two parents was recorded as complete by this program (rememberMerge), or by one before the records: that one
// wrote its answers about the merged version only when it had also asked about everything an older merge had left behind.
bool isComplete(const Composition& merged, const RevisionRecord& merge) {
    const MergeRecord own{merge.parents[0].str(), merge.parents[1].str(), {}, {}, {}};
    if (keptWithoutRecord(merged).count(own.from)) return true;
    const auto records = mergeRecords(merged);
    return std::any_of(records.begin(), records.end(), [&](const MergeRecord& r) { return r.complete && r.sameMerge(own); });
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
        auto n = read(m.parents[1].str());
        auto merged = read(m.id.str());
        // This program says of its own complete merges that they are complete, wherever the notes alone could look otherwise (an
        // answer with the common or a typed value, a later change of the song that stood). Nothing of that version is left then.
        if (merged.ok() && n.ok() && isComplete(merged->envelope.score, m)) {
            if (!out) continue;
            out->rest.clear();
            std::erase_if(out->unclear, [](const std::string& k) { return k.rfind("version:", 0) != 0; });
            out->decided.clear();
            out->decidedAs.clear();
            if (out->base0) {
                moved = n->envelope;
                out->numbersOf = n->revision;
            }
            continue;
        }
        if (!out) out = OlderPartial{};
        out->merge = m.id.str();
        auto base0 = read(base0Id->str());
        auto p1 = read(m.parents[0].str());
        if (!base0.ok() || !p1.ok() || !n.ok() || !merged.ok()) {
            out->unclear.insert("version:" + m.id.str());  // unreadable: asked through the report
            continue;
        }
        MergeScope whole;
        whole.chords = whole.sections = true;
        KnownNumbers known;  // as in the merge itself: the same note can have another number in each of the three versions
        known.incomingVersion = n->revision.id.str();
        known.inCurrent = knownFrom(rememberedNumbers(p1->envelope.score), graph, base0.value());
        known.inIncoming = knownFrom(rememberedNumbers(n->envelope.score), graph, base0.value());
        known.takenBefore = takenInPart(read, graph, base0.value(), p1.value(), n.value());
        const RevisionEnvelope common = withNumbers(base0->envelope, known.inIncoming);
        auto s0 = mergeEnvelopes(&base0->envelope, p1->envelope, n->envelope, whole, known);  // base0 -> P1 and N
        if (!s0.ok()) {
            out->unclear.insert("version:" + m.id.str() + " (" + s0.error().code + ")");
            continue;
        }
        if (!moved || !out->base0) {
            out->base0 = base0.value();
            moved = common;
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
        const auto stays = [&](const std::string& k) { return !changed.count(k) && !carries(merged->envelope, n->envelope, common, k, toMerged); };
        std::erase_if(out->rest, [&](const std::string& k) { return !stays(k); });
        std::erase_if(out->unclear, [&](const std::string& k) { return k.rfind("version:", 0) != 0 && !stays(k); });
        for (const std::string& k : changed) {
            out->decided.erase(k);
            out->decidedAs.erase(k);
        }
        // Each item the draft changed: M carries the draft's value (taken), or keeps P1's (left out where P1 had the
        // common value; decided where P1 had its own), or holds a value of neither side (unclear).
        for (const std::string& k : changed) {
            if (carries(merged->envelope, n->envelope, common, k, toMerged)) continue;
            const bool keptP1 = sameItem(merged->envelope, p1->envelope, renamed(k, s0->numbers));
            if (keptP1 && s0Conflicts.count(k) && s0Conflicts.at(k).reason != "locked") {  // kept because of a lock: no decision
                out->decided.insert(k);
                out->decidedAs.emplace(k, s0Conflicts.at(k));
            } else if (keptP1) {
                out->rest.insert(k);
                out->restFrom[k] = m.id.str();
            } else {
                out->unclear.insert(k);
            }
        }
        // What this program recorded as settled is not left: by M itself, or by a limited merge before M when the draft did not change
        // the item again.
        const auto settledBy = [&](const MergeRecord& r, bool byM) {
            std::set<std::string> items = r.items;
            for (const std::string& k : r.gone) items.insert(inIncoming(s0.value(), k));
            for (const std::string& k : items) {
                if (!byM && changed.count(k)) continue;
                out->rest.erase(k);
                out->unclear.erase(k);
            }
        };
        const auto before = mergeRecords(p1->envelope.score), ofMerge = mergeRecords(merged->envelope.score);
        for (const MergeRecord& r : before)
            if (const auto from = RevisionId::parse(r.from); from.ok() && graph.isAncestor(from.value(), m.parents[1])) settledBy(r, false);
        for (const MergeRecord& r : ofMerge)
            if (r.into == m.parents[0].str() && r.from == m.parents[1].str()) settledBy(r, true);
        // The common value moves to N, except the items still left out, which keep the value they had before.
        RevisionEnvelope next = n->envelope;
        for (const std::string& k : out->rest) copyItem(next, *moved, k);
        for (const std::string& k : out->unclear) copyItem(next, *moved, k);
        moved = std::move(next);
        out->numbersOf = n->revision;
    }
    if (out && out->base0 && moved) out->base0->envelope = *moved;
    return out;  // O(merges x versions) per stage; bounded by the history length
}
}  // namespace

namespace {
constexpr const char* kWholeSong = "whole song";
}

std::string mergePlanKey(const RevisionEnvelope& e) {
    if (const auto text = e.score.metadata.find(kPlanMirrorKey); e.planState == PlanState::None && text != e.score.metadata.end()) {
        const auto read = orch::wb::planState(e.score);
        return read.project ? contentHash(BlobKind::Plan, mgl::toJson(read.project->plan).dump()) : "unread-" + sha256Hex(text->second);
    }
    const auto enc = encodeEnvelope(e);
    return enc.ok() && enc->plan && !enc->plan->hash.empty() ? enc->plan->hash : std::string("none");
}

std::string partialScopeText(const MergeScope& scope) {
    std::string what;
    if (!scope.tracks.empty()) {
        what = "tracks";
        for (StableId t : scope.tracks) what += " " + std::to_string(t);
    }
    if (scope.begin && scope.end)
        what += (what.empty() ? "" : "; ") + std::string("ticks ") + std::to_string(*scope.begin) + "-" + std::to_string(*scope.end);
    if (what.empty()) what = kWholeSong;  // a merge of the whole song that a lock kept something out of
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
        } else if (part == kWholeSong) {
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

namespace {

// An item with its number changed (tracks and notes; every other item keeps its name).
std::string renamed(const std::string& item, const ItemNumbers& numbers) {
    const bool note = item.rfind("note:", 0) == 0, track = item.rfind("track:", 0) == 0;
    if ((!note && !track) || numbers.empty()) return item;
    const std::string kind = note ? "note:" : "track:", id = item.substr(kind.size());
    if (id.empty() || id.size() > 18 || id.find_first_not_of("0123456789") != std::string::npos) return item;
    return kind + std::to_string(numberIn(numbers, std::stoull(id)));
}

// MG-4263: the record of a merge that settled `items` (names as in `staged`).
MergeRecord recordOf(const StagedMerge& staged, const std::set<std::string>& items, const std::string& into, const std::string& from) {
    MergeRecord record{into, from, {}, {}, {}};
    const Side there = sideOf(staged.incoming);
    for (const std::string& item : items) {
        const auto value = valueIn(there, item);
        if (value && !value->present()) record.gone.insert(item);
        else record.items.insert(renamed(item, staged.numbersThere));
    }
    return record;
}

// MG-4263: what a song says about the limited merges in it.
struct SongRecords {
    std::vector<MergeRecord> records;
    std::vector<std::string> unreadable;  // limited merges without a record whose versions can't be read
};

// The versions on the line of `version` that made the song what it is, newest first. An undo or a restore puts a stored version back
// exactly, so everything between the two is left out.
std::vector<const RevisionRecord*> versionsInForce(const RevisionGraph& graph, const RevisionId& version) {
    std::vector<const RevisionRecord*> line;
    for (const RevisionRecord* r = graph.node(version); r && line.size() < graph.size(); r = r->parents.empty() ? nullptr : graph.node(r->parents[0]))
        line.push_back(r);
    std::map<std::string, std::size_t> oldest;  // content -> the first version with it
    for (std::size_t k = 0; k < line.size(); ++k) oldest[line[k]->envelopeHash] = k;
    std::vector<const RevisionRecord*> out;
    for (std::size_t k = 0; k < line.size(); ++k) {
        k = oldest.at(line[k]->envelopeHash);
        out.push_back(line[k]);
    }
    return out;
}

// The records of a version. A limited merge can be without one: a program before these records wrote it, or the song went through a
// project file since, which leaves the records out. Then there is its scope text ("partial-merge <version> tracks ...", with the numbers
// of the song), the numbers of the other version and perhaps the questions answered with "keep current". Its record is worked out again
// from the versions of that merge: what it took, what was the same already, and every question it asked, because a merge is only
// written when all are answered.
SongRecords recordsIn(const VersionReader& read, const RevisionGraph& graph, const Snapshot& version) {
    SongRecords out;
    const Composition& song = version.envelope.score;
    out.records = mergeRecords(song);
    const RememberedNumbers remembered = rememberedNumbers(song);
    const auto kept = keptWithoutRecord(song);
    if (remembered.empty()) return out;
    for (const RevisionRecord* merge : versionsInForce(graph, version.revision.id)) {
        if (merge->parents.empty()) continue;
        const std::string into = merge->parents[0].str();
        const auto part = parsePartialRecord(merge->scope);
        if (!part || !remembered.count(part->first)) continue;
        const std::string from = part->first;
        const auto other = RevisionId::parse(from);
        const MergeRecord key{into, from, {}, {}, {}};
        if (!other.ok() || !graph.node(other.value()) || graph.isAncestor(other.value(), version.revision.id) ||
            std::any_of(out.records.begin(), out.records.end(), [&](const MergeRecord& r) { return r.sameMerge(key); }))
            continue;
        const auto before = read(into), there = read(from);
        const auto commonId = graph.nearestCommonAncestor(merge->parents[0], other.value());
        const auto common = commonId ? read(commonId->str()) : Result<Snapshot>(Error{"ws.merge.no_ancestor", ""});
        if (!before.ok() || !there.ok() || !common.ok()) {
            out.unreadable.push_back(merge->id.str());
            continue;
        }
        MergeScope scope = part->second;
        ItemNumbers toThere;
        for (const auto& [number, here] : remembered.at(from)) toThere[here] = number;
        for (StableId& track : scope.tracks) track = numberIn(toThere, track);
        KnownNumbers known;
        known.incomingVersion = from;
        known.inCurrent = knownFrom(rememberedNumbers(before->envelope.score), graph, common.value());
        known.inIncoming = knownFrom(rememberedNumbers(there->envelope.score), graph, common.value());
        known.takenBefore = takenInPart(read, graph, common.value(), before.value(), there.value());
        const auto again = mergeEnvelopes(&common->envelope, before->envelope, there->envelope, scope, known);
        if (!again.ok()) {
            out.unreadable.push_back(merge->id.str());
            continue;
        }
        std::set<std::string> items(again->applied.begin(), again->applied.end());
        items.insert(again->settled.begin(), again->settled.end());
        for (const MergeConflict& c : again->conflicts)
            if (c.kind != MergeItemKind::Plan && c.reason != "locked") items.insert(itemKey(c));
        const auto answers = kept.find(from);
        if (answers != kept.end()) items.insert(answers->second.begin(), answers->second.end());
        MergeRecord record = recordOf(again.value(), items, into, from);
        if (answers != kept.end()) record.answered = answers->second;
        out.records.push_back(std::move(record));
    }
    return out;
}

// The numbers that the items of version `from` have in the current song, if the song knows that version: it is part of its history or
// was merged into it in part.
std::optional<ItemNumbers> numbersHere(const VersionReader& read, const RevisionGraph& graph, const Snapshot& song, const RememberedNumbers& remembered,
                                       const std::string& from) {
    const auto id = RevisionId::parse(from);
    if (!id.ok()) return std::nullopt;
    const bool known = graph.isAncestor(id.value(), song.revision.id) ||
                       std::any_of(remembered.begin(), remembered.end(), [&](const auto& entry) {
                           const auto version = RevisionId::parse(entry.first);
                           return version.ok() && graph.isAncestor(id.value(), version.value());
                       });
    if (!known) return std::nullopt;
    const auto there = read(from);
    if (there.ok()) return knownFrom(remembered, graph, there.value());
    const auto stored = remembered.find(from);
    return stored == remembered.end() ? ItemNumbers{} : stored->second;
}

// MG-4263: the common version of each item, from the records of both songs (merge_record.h).
class CommonVersions {
public:
    // `older`: the newest merge by an older program that is worked out by olderPartial, into the current song (`olderHere`) or into the
    // other one. Its result has the records before it already.
    CommonVersions(VersionReader read, const RevisionGraph& graph, const Snapshot& current, const Snapshot& other, std::optional<RevisionId> older,
                   bool olderHere)
        : read_(std::move(read)), graph_(graph), current_(current), other_(other), older_(older), olderHere_(olderHere),
          numbers_(rememberedNumbers(current.envelope.score)) {}

    CommonValues apply(StagedMerge& out) {
        const auto here = named(recordsOf(current_), current_, {});
        const auto there = named(recordsOf(other_), other_, out.numbers);
        for (const auto* side : {&here, &there})
            for (const KnownRecord& r : *side) {
                const auto from = RevisionId::parse(r.record.from);
                // After an older program's limited merge the history has the other version, but not all that was taken from it.
                const bool complete = !(olderHere_ && isInForce(r));
                out.records.push_back({r, side == &there, complete && from.ok() && graph_.isAncestor(from.value(), current_.revision.id),
                                       from.ok() && graph_.isAncestor(from.value(), other_.revision.id)});
            }
        const auto recordsAt = [&](const RevisionId& version) {
            const auto& at = snapshot(version);
            if (!at.ok()) return std::vector<KnownRecord>{};
            return inForce(named(recordsOf(at.value()), at.value(), knownFrom(numbers_, graph_, at.value())));
        };
        const auto groups = commonOfItems(graph_, current_.revision.id, other_.revision.id, inForce(here), inForce(there), recordsAt);
        return setValues(out, groups);
    }
    const std::set<std::string>& unreadable() const { return unreadable_; }

private:
    const Result<Snapshot>& snapshot(const RevisionId& version) {
        const auto known = snapshots_.find(version);
        if (known != snapshots_.end()) return known->second;
        return snapshots_.emplace(version, read_(version.str())).first->second;
    }
    const std::vector<MergeRecord>& recordsOf(const Snapshot& song) {
        const auto known = records_.find(song.revision.id);
        if (known != records_.end()) return known->second;
        SongRecords found = recordsIn(read_, graph_, song);
        unreadable_.insert(found.unreadable.begin(), found.unreadable.end());
        return records_.emplace(song.revision.id, std::move(found.records)).first->second;
    }
    // The records of `song` with the names their items have in this merge. `toMerge`: number in `song` -> number in the merge.
    std::vector<KnownRecord> named(const std::vector<MergeRecord>& records, const Snapshot& song, const ItemNumbers& toMerge) {
        std::vector<KnownRecord> out;
        const RememberedNumbers inSong = rememberedNumbers(song.envelope.score);
        for (const MergeRecord& record : records) {
            KnownRecord known{record, {}};
            // The current song's own memory first: it also has the numbers of items that the other song has lost since.
            const auto direct = numbersHere(read_, graph_, current_, numbers_, record.from);
            const auto through = direct ? std::nullopt : numbersHere(read_, graph_, song, inSong, record.from);
            for (const std::string& item : record.items)
                known.items.emplace(direct ? renamed(item, *direct) : renamed(renamed(item, through.value_or(ItemNumbers{})), toMerge), item);
            for (const std::string& item : record.gone) known.items.emplace(renamed(item, toMerge), item);
            out.push_back(std::move(known));
        }
        return out;
    }
    bool isInForce(const KnownRecord& r) const {
        if (!older_) return true;
        const auto into = RevisionId::parse(r.record.into);
        return into.ok() && graph_.isAncestor(*older_, into.value());
    }
    std::vector<KnownRecord> inForce(std::vector<KnownRecord> records) const {
        std::erase_if(records, [&](const KnownRecord& r) { return !isInForce(r); });
        return records;
    }
    // The music of a version with the numbers of the merge.
    std::optional<RevisionEnvelope> valuesAt(const RevisionId& version) {
        const auto& at = snapshot(version);
        if (!at.ok()) return std::nullopt;
        return withNumbers(at->envelope, knownFrom(numbers_, graph_, at.value()));
    }
    CommonValues setValues(StagedMerge& out, const std::vector<CommonOfItems>& groups) {
        CommonValues own;
        const Side before = sideOf(out.base), here = sideOf(out.current), there = sideOf(out.incoming);
        std::map<std::string, MergeValue> values;
        // 0: nothing new from the other version, 1: only that one changed it, 2: both did.
        const auto outcome = [&](const MergeValue& common, const MergeValue& ours, const MergeValue& theirs) {
            return sameButLock(theirs, common) || sameButLock(theirs, ours) ? 0 : sameButLock(ours, common) ? 1 : 2;
        };
        for (const CommonOfItems& group : groups) {
            const auto common = valuesAt(group.version);
            if (!common) {
                own.unsure.insert(group.items.begin(), group.items.end());
                continue;
            }
            const Side commonSide = sideOf(*common);
            std::vector<std::optional<RevisionEnvelope>> others;
            std::vector<Side> otherSides;
            for (const RevisionId& version : group.others) {
                others.push_back(valuesAt(version));
                otherSides.push_back(others.back() ? sideOf(*others.back()) : Side{});
            }
            for (const std::string& item : group.items) {
                const auto value = valueIn(commonSide, item);
                if (!value) {  // a motif: no note, track, chord, section or constraint
                    for (const auto& other : others)
                        if (!other || !sameItem(*other, *common, item)) own.unsure.insert(item);
                    if (!sameItem(out.base, *common, item)) out.ownRecord = true;
                    copyItem(out.base, *common, item);
                    own.items.insert(item);
                    continue;
                }
                const auto ours = valueIn(here, item), theirs = valueIn(there, item), was = valueIn(before, item);
                for (std::size_t k = 0; k < others.size(); ++k)
                    if (!others[k] || outcome(*valueIn(otherSides[k], item), *ours, *theirs) != outcome(*value, *ours, *theirs)) own.unsure.insert(item);
                if (!sameButLock(*value, *was)) out.ownRecord = true;
                own.items.insert(item);
                if (!(*value == *was)) values.emplace(item, *value);
            }
        }
        if (!own.unsure.empty()) out.ownRecord = true;
        // Tracks first, so that every note finds its track; tracks that go last, with the notes in them.
        const auto set = [&](const std::string& item, const MergeValue& value) {
            const auto colon = item.find(':');
            if (!applyMergeValue(out.base, *itemKindOf(std::string_view(item).substr(0, colon)), item.substr(colon + 1), value).ok()) own.unsure.insert(item);
        };
        const auto isTrack = [](const std::string& item) { return item.rfind("track:", 0) == 0; };
        for (const auto& [item, value] : values)
            if (isTrack(item) && value.track) set(item, value);
        for (const auto& [item, value] : values)
            if (!isTrack(item)) set(item, value);
        for (const auto& [item, value] : values)
            if (isTrack(item) && !value.track) set(item, value);
        return own;
    }

    VersionReader read_;
    const RevisionGraph& graph_;
    const Snapshot &current_, &other_;
    std::optional<RevisionId> older_;
    bool olderHere_;
    RememberedNumbers numbers_;  // of the current song
    std::map<RevisionId, Result<Snapshot>> snapshots_;
    std::map<RevisionId, std::vector<MergeRecord>> records_;
    std::set<std::string> unreadable_;
};

}  // namespace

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
    KnownNumbers known;
    known.incomingVersion = i.str();
    if (base) {
        Snapshot numbered = *base;
        if (const auto& earlier = older ? older : behind; earlier && earlier->base0 && earlier->numbersOf) numbered.revision = *earlier->numbersOf;
        known.inCurrent = knownFrom(rememberedNumbers(cur.envelope.score), graph, numbered);
        known.inIncoming = knownFrom(rememberedNumbers(inc.envelope.score), graph, numbered);
        known.takenBefore = takenInPart(read, graph, *base, cur, inc);
    }
    // MG-4263: what an earlier limited merge settled has a newer common version than the rest: the other version at that merge. So a
    // later change here stands, a later change there is taken, and both are a question, whatever the answer was then.
    std::optional<RevisionId> olderMerge;
    if (older || behind)
        if (const auto id = RevisionId::parse(older ? older->merge : behind->merge); id.ok()) olderMerge = id.value();
    CommonVersions versions(read, graph, cur, inc, olderMerge, older.has_value());
    const CommonOf commonOf = [&](StagedMerge& staged) { return versions.apply(staged); };
    auto merged = mergeWith(base ? &base->envelope : nullptr, cur.envelope, inc.envelope, scope, known, commonOf);
    if (!merged.ok()) return merged.error();
    StagedMerge out = std::move(merged).take();
    out.ownRecord = out.ownRecord || older.has_value() || behind.has_value();
    for (const std::string& version : versions.unreadable()) {  // a limited merge that can't be worked out: said, never guessed
        out.unclear.push_back({"version:" + version, "unreadable", version});
        out.leftOut.push_back({"version:" + version, "unclear"});
    }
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
            if (!unreadable && !appliedAs.count(k)) {
                // Nothing to ask when both sides are the same by now, or the draft went back to the common value.
                const std::string item = renamed(k, out.numbers);
                const auto bv = itemValue(out.base, item), cv = itemValue(out.current, item), iv = itemValue(out.incoming, item);
                if (bv && cv && iv && (sameButLock(*iv, *cv) || sameButLock(*iv, *bv))) continue;
                here = item;
            }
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
    // MG-4263 (FR-006): the questions of earlier merges that were answered with something else than the draft's value, while the draft
    // still has that value: named, not asked again.
    {
        const Side common = sideOf(out.base), theirs = sideOf(out.incoming);
        const std::set<std::string> taken(out.applied.begin(), out.applied.end());
        for (const StagedMerge::HeldRecord& h : out.records) {
            if (h.fromOther || h.inCurrentHistory) continue;
            for (const std::string& item : h.known.record.answered) {
                const auto was = valueIn(common, item), is = valueIn(theirs, item);
                const bool asked = std::any_of(out.conflicts.begin(), out.conflicts.end(), [&](const MergeConflict& cf) { return itemKey(cf) == item; });
                if (!was || !is || !sameButLock(*was, *is) || asked || taken.count(item) || named(out.decidedEarlier, item)) continue;
                out.decidedEarlier.push_back({item, "decided_earlier", h.known.record.from});
            }
        }
    }
    const auto olderDecided = [&](const StagedMerge& m, const MergeConflict& cf) {
        if (!older) return false;
        auto d = older->decidedAs.find(inIncoming(m, itemKey(cf)));
        return d != older->decidedAs.end() && cf.current == d->second.current && cf.incoming == d->second.incoming;
    };
    std::sort(out.decidedEarlier.begin(), out.decidedEarlier.end(),
              [](const StagedMerge::EarlierItem& a, const StagedMerge::EarlierItem& b) { return a.item < b.item; });
    // MG-4263: a merge limited to tracks or bars is compared with a whole-song merge of the same versions. What that one
    // takes or asks and this one does not is the rest: it is named, and the merge is recorded with one parent so the rest
    // stays mergeable. A whole-song merge that cannot be prepared counts as a rest (the draft is never lost by guessing).
    if (!scope.tracks.empty() || scope.begin || scope.end) {
        MergeScope whole;
        whole.chords = whole.sections = true;
        whole.constraints = scope.constraints;
        auto all = mergeWith(base ? &base->envelope : nullptr, cur.envelope, inc.envelope, whole, known, commonOf);
        if (all.ok()) std::erase_if(all->conflicts, [&](const MergeConflict& cf) { return olderDecided(all.value(), cf); });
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
    // What only a lock of this song keeps out stays in the other version too, so it can be merged after unlocking (FR-010).
    {
        std::set<std::string> rest(out.rest.begin(), out.rest.end());
        for (const MergeLeftOut& l : out.leftOut)
            if (l.reason == "locked") rest.insert(l.part);
        out.rest.assign(rest.begin(), rest.end());
    }
    // The draft was merged before and everything that merge left behind is decided: nothing is left. An item that is only named
    // (left out, unclear) is no decision and keeps the report.
    if (graph.isAncestor(i, c) && older && !out.partial() && out.applied.empty() && out.conflicts.empty() &&
        std::all_of(out.unclear.begin(), out.unclear.end(), [&](const StagedMerge::EarlierItem& u) { return named(out.decidedEarlier, u.item); }) &&
        std::none_of(out.leftOut.begin(), out.leftOut.end(), [&](const MergeLeftOut& l) { return older->rest.count(inIncoming(out, l.part)) > 0; }))
        return Error{"ws.merge.nothing", "the chosen version is already part of branch '" + tb.name + "'"};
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

std::string restPartText(const RestPart& p) {
    std::string text;
    if (p.track) {
        text = "track " + std::to_string(p.track) + (p.trackName.empty() ? std::string() : " (" + p.trackName + ")");
        text += p.fromBar == p.toBar ? " bar " + std::to_string(p.fromBar) : " bars " + std::to_string(p.fromBar) + "-" + std::to_string(p.toBar);
    } else {
        text = "tracks, chords, sections or settings";
    }
    return text + ", " + std::to_string(p.changes) + (p.changes == 1 ? " change" : " changes");
}

namespace {
std::vector<std::string> placeTexts(const StagedMerge& staged, const std::vector<std::string>& items) {
    std::vector<std::string> texts;
    for (const RestPart& part : restParts(staged, items))
        if (part.track) texts.push_back(restPartText(part));
    const auto barOf = [&](Tick tick) { return std::to_string(staged.incoming.score.timeMap.tickToBar(tick).bar + 1); };
    const auto nameOf = [&](StableId id) {
        const Track* track = trackOf(staged.incoming.score, id);
        if (!track) track = trackOf(staged.current.score, id);
        return "track " + std::to_string(id) + (track && !track->name.empty() ? " (" + track->name + ")" : std::string());
    };
    for (const std::string& item : items) {
        const bool lock = item.rfind("lock:", 0) == 0;
        const std::string key = lock ? item.substr(5) : item, before = lock ? "the lock of " : "";
        const auto colon = key.find(':');
        const std::string kind = key.substr(0, colon), id = colon == std::string::npos ? std::string() : key.substr(colon + 1);
        const bool number = !id.empty() && id.size() <= 18 && id.find_first_not_of("0123456789") == std::string::npos;
        if (kind == "note" && number) {
            if (lock)
                for (const RestPart& part : restParts(staged, {key}))
                    texts.push_back(part.track ? before + "a note, " + nameOf(part.track) + " bar " + std::to_string(part.fromBar) : before + "a note");
            continue;  // the notes themselves are above
        }
        if (kind == "track" && number) texts.push_back(before + nameOf(std::stoull(id)));
        else if (kind == "chord" && number) texts.push_back(before + "the chord in bar " + barOf(static_cast<Tick>(std::stoll(id))));
        else if (kind == "section" && number) texts.push_back(before + "the section at bar " + std::to_string(std::stoll(id) + 1));
        else if (kind == "version") texts.push_back("an earlier merge whose versions cannot be read");
        else texts.push_back(item);
    }
    return texts;
}
}  // namespace

std::string changesText(const StagedMerge& staged, const std::vector<std::string>& items) {
    std::string out;
    for (const std::string& text : placeTexts(staged, items)) out += (out.empty() ? "" : "; ") + text;
    return out;
}

std::vector<std::string> changedPlaces(const RevisionEnvelope& seen, const RevisionEnvelope& now) {
    const VersionDiff diff = diffEnvelopes(seen, now);
    if (!diff.fromHash.empty() && diff.fromHash == diff.toHash) return {};
    StagedMerge two;  // only the two songs, for the names and bars
    two.current = seen;
    two.incoming = now;
    std::vector<std::string> notes;
    for (const NoteChange& n : diff.notes) notes.push_back("note:" + std::to_string(n.note));
    std::vector<std::string> out = placeTexts(two, notes);
    for (const TrackChange& t : diff.tracks)
        for (const std::string& name : placeTexts(two, {"track:" + std::to_string(t.track)}))
            out.push_back(name + (t.kind == DiffKind::Added ? ": added" : t.kind == DiffKind::Removed ? ": removed" : ": its settings"));
    std::vector<std::string> items;
    for (const ChordChange& c : diff.chords) items.push_back("chord:" + std::to_string(c.start));
    for (const SectionChange& s : diff.sections) items.push_back("section:" + std::to_string(s.startBar));
    std::set<std::string> song;
    for (const LockChange& l : diff.locks) {
        if (l.subject == LockSubject::Region) song.insert("a locked region");
        else items.push_back("lock:" + std::string(lockSubjectName(l.subject)) + ":" + l.identity);
    }
    for (std::string& text : placeTexts(two, items)) out.push_back(std::move(text));
    if (diff.plan) song.insert("the plan");
    if (!diff.constraints.empty()) song.insert("the song's rules");
    for (const std::string& s : diff.song)
        song.insert(s == "title" ? "the title" : s == "key" || s == "key_changes" ? "the key" : s == "tempos" ? "the tempo" : s == "meters" ? "the metre" : "other song settings");
    out.insert(out.end(), song.begin(), song.end());
    if (out.empty()) out.push_back("other details of the song");
    return out;
}

std::string newNumbersText(const StagedMerge& staged) {
    constexpr std::size_t kPairs = 5;
    std::map<StableId, StableId> oldNumber;
    for (const auto& [from, to] : staged.renumbered) oldNumber.emplace(to, from);
    std::string out;
    const auto add = [&out](const std::string& text) { out += (out.empty() ? "" : "; ") + text; };
    const Composition& song = staged.proposed.score;
    for (const Track& t : song.tracks) {
        const std::string name = t.name.empty() ? std::string() : " (" + t.name + ")", number = "track " + std::to_string(t.id);
        if (const auto old = oldNumber.find(t.id); old != oldNumber.end()) add("track " + std::to_string(old->second) + name + " is now " + number);
        std::size_t count = 0;
        int fromBar = 0, toBar = 0;
        std::string pairs;
        for (const Note& n : t.notes) {
            const auto old = oldNumber.find(n.id);
            if (old == oldNumber.end()) continue;
            const int bar = song.timeMap.tickToBar(n.start).bar + 1;
            fromBar = count ? std::min(fromBar, bar) : bar;
            toBar = count ? std::max(toBar, bar) : bar;
            if (count++ < kPairs) pairs += (pairs.empty() ? "" : ", ") + std::to_string(old->second) + " is now " + std::to_string(n.id);
        }
        if (!count) continue;
        if (count > kPairs) pairs += ", and " + std::to_string(count - kPairs) + " more";
        add(std::to_string(count) + (count == 1 ? " note in " : " notes in ") + number + name +
            (fromBar == toBar ? ", bar " + std::to_string(fromBar) : ", bars " + std::to_string(fromBar) + "-" + std::to_string(toBar)) + ": " + pairs);
    }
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

void rememberMerge(Composition& song, const StagedMerge& staged) {
    const bool complete = !staged.partial();
    std::set<std::string> items(staged.applied.begin(), staged.applied.end());
    items.insert(staged.settled.begin(), staged.settled.end());
    std::vector<MergeRecord> records;
    const auto add = [&](MergeRecord record) {
        for (MergeRecord& r : records)
            if (r.sameMerge(record)) {
                r.items.insert(record.items.begin(), record.items.end());
                r.gone.insert(record.gone.begin(), record.gone.end());
                r.answered.insert(record.answered.begin(), record.answered.end());
                return;
            }
        records.push_back(std::move(record));
    };
    for (const StagedMerge::HeldRecord& held : staged.records) {
        // A version that is part of the history needs no record any more; a complete merge makes the other version's history part of it.
        if (held.inCurrentHistory || (complete && held.inOtherHistory)) continue;
        if (!held.fromOther) {
            add(held.known.record);
            continue;
        }
        MergeRecord carried{held.known.record.into, held.known.record.from, {}, {}, {}};  // the other song knew it: so does this one now
        for (const auto& [item, stored] : held.known.items) {
            if (!complete && !items.count(item)) continue;
            if (held.known.record.items.count(stored)) carried.items.insert(stored);
            else carried.gone.insert(item);
        }
        for (const std::string& stored : held.known.record.answered)
            if (const std::string item = renamed(stored, staged.numbers); complete || items.count(item)) carried.answered.insert(item);
        if (complete || !carried.items.empty() || !carried.gone.empty()) add(std::move(carried));
    }
    const std::string into = staged.currentRevision.str(), from = staged.incomingRevision.str();
    if (!complete) {
        MergeRecord own = recordOf(staged, items, into, from);
        own.answered.insert(staged.answered.begin(), staged.answered.end());
        add(std::move(own));
        auto numbers = rememberedNumbers(song);  // MG-3559: also when no number changed, so its items are known when the rest comes
        numbers.emplace(from, ItemNumbers{});
        rememberNumbers(song, numbers);
    } else if (staged.ownRecord) {
        add(MergeRecord{into, from, {}, {}, {}, true});  // whatever its notes look like, this merge was complete (isComplete)
    }
    setMergeRecords(song, records);
}

namespace {
// MG-1621: `prefix` followed by the findings' keys joined by ", ", at most `limit` bytes. When every key fits the text is
// exactly prefix + all keys; otherwise only whole keys are kept and " +<m> more" names the number of keys left out.
std::string joinKeysWithin(std::string prefix, const std::vector<SemanticFinding>& findings, std::size_t limit) {
    std::string all = prefix;
    for (std::size_t i = 0; i < findings.size(); ++i) all += (i ? ", " : "") + findings[i].key;
    if (all.size() <= limit) return all;
    const std::size_t reserve = (" +" + std::to_string(findings.size()) + " more").size();
    std::string out = std::move(prefix);
    std::size_t listed = 0;
    for (const auto& f : findings) {
        const std::size_t next = out.size() + (listed ? 2 : 0) + f.key.size();
        if (next + reserve > limit) break;
        out += (listed ? ", " : "") + f.key;
        ++listed;
    }
    return out + " +" + std::to_string(findings.size() - listed) + " more";
}
}  // namespace

Result<CommitResult> commitMerge(DocumentBridge& person, const StagedMerge& staged, std::string label, const MergeCommitOptions& options) {
    if (!staged.clean())
        return Error{"ws.merge.conflicts", std::to_string(staged.conflicts.size()) + " conflict(s) must be resolved before merging"};
    // MG-745: semantic findings hold the merge unless the caller approves them explicitly (never prompted).
    const auto findings = semanticFindings(staged);
    // MG-1621: whole keys only, then " +<m> more", so a long list is never cut in the middle of a key.
    if (!findings.empty() && !options.acceptSemantic)
        return Error{"ws.merge.semantic",
                     joinKeysWithin(std::to_string(findings.size()) + " semantic finding(s) need explicit approval (accept_semantic): ", findings,
                                    kMaxReasonBytes)};
    const std::string approved = "merge; accept_semantic=" + std::to_string(findings.size()) + ": ";
    if (staged.partial()) {
        // MG-4263: one parent, and the song remembers what this merge settled, so the rest is known when it is merged later.
        RevisionEnvelope proposed = staged.proposed;
        rememberMerge(proposed.score, staged);
        std::string what = partialScopeText(staged.scope);
        if (!findings.empty()) what = joinKeysWithin(what + "; " + approved, findings, DocumentBridge::partialMergeRoom(staged.incomingRevision, label));
        return person.partialMerge(std::move(proposed), staged.currentToken, staged.incomingRevision, what, std::move(label), staged.target.id,
                                   options.promoteRationale, options.alsoInTransaction);
    }
    RevisionEnvelope proposed = staged.proposed;
    rememberMerge(proposed.score, staged);
    return person.merge(proposed, staged.currentToken, {staged.incomingRevision}, std::move(label), staged.target.id,
                        findings.empty() ? std::string("merge") : joinKeysWithin(approved, findings, kMaxScopeBytes),
                        options.promoteRationale, options.alsoInTransaction);
}

}  // namespace mg::ws
