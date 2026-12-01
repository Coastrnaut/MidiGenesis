// Studio 2.0 context inspector (MG-398). See include/midigenesis/shell/inspector.h.
#include "midigenesis/shell/inspector.h"

#include <algorithm>
#include <set>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/pianoroll/gesture.h"

namespace mg::shell {

std::string_view inspectKindId(InspectKind k) {
    switch (k) {
        case InspectKind::Nothing: return "nothing";
        case InspectKind::Track: return "track";
        case InspectKind::Notes: return "notes";
        case InspectKind::Range: return "range";
    }
    return "nothing";
}

namespace {

struct Located {
    const Track* track = nullptr;
    const Note* note = nullptr;
};

Located locate(const Composition& c, StableId id) {
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes)
            if (n.id == id) return {&t, &n};
    return {};
}

std::vector<RegionLock> regionLocks(const Composition& c, bool* malformed) {
    auto r = regionLocksOf(c);
    if (!r.ok()) {
        if (malformed) *malformed = true;
        return {};
    }
    return r.value();
}

bool covers(const RegionLock& l, StableId track) { return regionLockCovers(l, track); }

bool regionLockedNote(const std::vector<RegionLock>& locks, StableId track, const Note& n, const RegionLock** which) {
    const Tick end = n.start + std::max<Tick>(n.duration, 1);
    for (const RegionLock& l : locks) {
        if (!(l.kinds & kRegionNotes) || !covers(l, track)) continue;
        if (n.start < l.end && end > l.start) {
            if (which) *which = &l;
            return true;
        }
    }
    return false;
}

std::string plural(std::size_t n, const char* one, const char* many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

std::string span(int lo, int hi, std::string (*name)(int)) {
    return lo == hi ? name(lo) : name(lo) + " - " + name(hi);
}
std::string num(int v) { return std::to_string(v); }

void addUnique(std::vector<std::string>& lines, std::string s) {
    if (std::find(lines.begin(), lines.end(), s) == lines.end()) lines.push_back(std::move(s));
}

void inspectTrack(const Composition& c, const Track& t, const std::vector<RegionLock>& locks, Inspection& in) {
    in.kind = InspectKind::Track;
    in.title = "Track " + t.name;
    in.rows = {
        {"name", "Name", t.name, t.locked},
        {"role", "Role", roleName(t.role), false},
        {"channel", "Channel", std::to_string(t.channel + 1), false},
        {"instrument", "Instrument", std::to_string(t.program) + " " + exporter::gmProgramName(t.program), t.locked},
        {"notes", "Notes", std::to_string(t.notes.size()), false},
        {"mute", "Mute", t.muted ? "On" : "Off", false},
        {"solo", "Solo", t.solo ? "On" : "Off", false},
        {"lock", "Lock", t.locked ? "Locked" : "Unlocked", t.locked},
    };
    if (t.locked) in.lockLines.push_back("Track " + t.name + " is locked");
    for (const RegionLock& l : locks)
        if (covers(l, t.id)) addUnique(in.lockLines, "Region lock " + l.id + ": " + l.reason);
    (void)c;
}

}  // namespace

Inspection inspect(const Composition& c, const InspectorSelection& sel) {
    Inspection in;
    bool malformed = false;
    const std::vector<RegionLock> locks = regionLocks(c, &malformed);

    const Track* active = nullptr;
    if (sel.activeTrack) {
        for (const Track& t : c.tracks)
            if (t.id == sel.activeTrack) active = &t;
    }
    if (active) {
        in.trackId = active->id;
        in.trackLocked = active->locked;
        in.canEditTrack = true;
        if (active->locked) in.trackReason = "Track " + active->name + " is locked: unlock it to rename it or change the instrument";
    } else {
        in.trackReason = "No track is selected";
    }

    // Notes (most specific).
    int lo = 128, hi = -1, vlo = 128, vhi = 0;
    Tick first = -1, last = 0;
    std::set<StableId> tracks;
    std::vector<std::string> trackLines, regionLines;
    for (StableId id : sel.notes) {
        const Located at = locate(c, id);
        if (!at.note) {
            ++in.missingNotes;
            continue;
        }
        const Note& n = *at.note;
        in.notes.push_back(id);
        tracks.insert(at.track->id);
        const RegionLock* which = nullptr;
        const bool region = regionLockedNote(locks, at.track->id, n, &which);
        if (n.locked || at.track->locked || region || malformed) ++in.lockedNotes;
        if (at.track->locked) addUnique(trackLines, "Track " + at.track->name + " is locked");
        if (region) addUnique(regionLines, "Region lock " + which->id + ": " + which->reason);
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
        vlo = std::min(vlo, n.velocity);
        vhi = std::max(vhi, n.velocity);
        first = first < 0 ? n.start : std::min(first, n.start);
        last = std::max(last, n.end());
    }
    if (!in.notes.empty()) {
        const std::size_t count = in.notes.size();
        in.kind = InspectKind::Notes;
        in.title = plural(count, "note in", "notes in") + " " + plural(tracks.size(), "track", "tracks");
        in.rows = {
            {"count", "Notes", std::to_string(count), false},
            {"tracks", "Tracks", std::to_string(tracks.size()), false},
            {"pitch", "Pitch", span(lo, hi, &roll::pitchName), false},
            {"velocity", "Velocity", span(vlo, vhi, &num), false},
            {"start", "Start", formatPosition(c.timeMap.positionAt(first)), false},
            {"end", "End", formatPosition(c.timeMap.positionAt(last)), false},
            {"locked", "Locked", std::to_string(in.lockedNotes) + " of " + std::to_string(count), in.lockedNotes > 0},
            {"missing", "No longer in the song", std::to_string(in.missingNotes), false},
        };
        if (in.lockedNotes > 0)
            in.lockLines.push_back(std::to_string(in.lockedNotes) + " of " + std::to_string(count) +
                                   (count == 1 ? " note is locked" : " notes are locked"));
        for (auto& l : trackLines) in.lockLines.push_back(std::move(l));
        for (auto& l : regionLines) in.lockLines.push_back(std::move(l));
        if (malformed) in.lockLines.push_back("Stored region locks cannot be read; editing is refused until repaired");
        in.canEditNotes = in.lockedNotes == 0;
        if (!in.canEditNotes) in.notesReason = in.lockLines.empty() ? "Locked material" : in.lockLines.front();
        if (sel.range)
            in.rangeLine = "Range: bars " + std::to_string(sel.range->firstBar + 1) + "-" + std::to_string(sel.range->endBar);
        return in;
    }
    in.notesReason = "No selected notes";

    if (sel.range) {
        const tl::RangeScope& r = *sel.range;
        in.kind = InspectKind::Range;
        const std::string bars = std::to_string(r.firstBar + 1) + "-" + std::to_string(r.endBar);
        in.title = "Bars " + bars;
        std::size_t lockedInRange = 0, existing = 0;
        for (StableId id : r.notes) {
            const Located at = locate(c, id);
            if (!at.note) continue;
            ++existing;
            if (at.note->locked || at.track->locked || regionLockedNote(locks, at.track->id, *at.note, nullptr) || malformed)
                ++lockedInRange;
        }
        std::string sections;
        for (const auto& s : r.sections) sections += (sections.empty() ? "" : ", ") + s;
        std::size_t regionCount = 0;
        for (const RegionLock& l : locks) {
            if (!(l.start < r.end && l.end > r.begin)) continue;
            bool anyTrack = l.tracks.empty() || r.tracks.empty();
            for (StableId t : r.tracks) anyTrack = anyTrack || covers(l, t);
            if (!anyTrack) continue;
            ++regionCount;
            addUnique(in.lockLines, "Region lock " + l.id + ": " + l.reason);
        }
        in.rows = {
            {"bars", "Bars", bars, false},
            {"tracks", "Tracks", std::to_string(r.tracks.size()), false},
            {"sections", "Sections", sections.empty() ? std::string("None") : sections, false},
            {"notes", "Notes", std::to_string(existing), false},
            {"locked", "Locked notes", std::to_string(lockedInRange), lockedInRange > 0},
            {"regionLocks", "Region locks", std::to_string(regionCount), regionCount > 0},
        };
        if (lockedInRange > 0)
            in.lockLines.insert(in.lockLines.begin(), std::to_string(lockedInRange) + " of " + std::to_string(existing) +
                                                          (existing == 1 ? " note is locked" : " notes are locked"));
        for (const Section& s : c.sections)
            if (s.locked && s.startBar < r.endBar && s.startBar + s.bars > r.firstBar)
                in.lockLines.push_back("Section " + s.label + " is locked");
        std::size_t chords = 0;
        for (const ChordEvent& ch : c.chords)
            if (ch.locked && ch.start < r.end && ch.start + std::max<Tick>(ch.duration, 1) > r.begin) ++chords;
        if (chords > 0) in.lockLines.push_back(plural(chords, "chord locked", "chords locked"));
        return in;
    }

    if (active) {
        inspectTrack(c, *active, locks, in);
        return in;
    }
    in.kind = InspectKind::Nothing;
    in.title = "Nothing selected";
    return in;
}

namespace {

Status fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

// Note targets: all exist; returns them in song order.
Status collect(Composition& c, const std::vector<StableId>& ids, std::vector<std::pair<Track*, Note*>>& out) {
    if (ids.empty()) return fail("inspector.empty", "no notes are selected");
    std::set<StableId> want(ids.begin(), ids.end());
    for (Track& t : c.tracks)
        for (Note& n : t.notes)
            if (want.erase(n.id)) out.emplace_back(&t, &n);
    if (!want.empty()) return fail("inspector.missing", "note " + std::to_string(*want.begin()) + " is no longer in the song");
    return okStatus();
}

}  // namespace

Status applyInspectorEdit(Composition& song, const InspectorEdit& e) {
    Composition c = song;  // all or nothing: work on a copy
    switch (e.kind) {
        case InspectorEditKind::SetVelocity:
        case InspectorEditKind::Transpose:
        case InspectorEditKind::LockNotes:
        case InspectorEditKind::UnlockNotes: {
            if (e.kind == InspectorEditKind::SetVelocity && (e.value < 1 || e.value > 127))
                return fail("inspector.range", "velocity must be 1..127");
            if (e.kind == InspectorEditKind::Transpose && (e.value == 0 || e.value < -kInspectorMaxTranspose || e.value > kInspectorMaxTranspose))
                return fail("inspector.range", "transpose by -24..+24 semitones (not 0)");
            std::vector<std::pair<Track*, Note*>> targets;
            if (auto s = collect(c, e.notes, targets); !s.ok()) return s;
            const bool lockCmd = e.kind == InspectorEditKind::LockNotes || e.kind == InspectorEditKind::UnlockNotes;
            bool changed = false;
            for (auto& [t, n] : targets) {
                if (t->locked) return fail("inspector.track_locked", "track " + t->name + " is locked");
                if (!lockCmd && n->locked) return fail("inspector.note_locked", "note " + std::to_string(n->id) + " is locked");
                switch (e.kind) {
                    case InspectorEditKind::SetVelocity:
                        changed |= n->velocity != e.value;
                        n->velocity = e.value;
                        break;
                    case InspectorEditKind::Transpose:
                        if (n->pitch + e.value < 0 || n->pitch + e.value > 127)
                            return fail("inspector.range", "a note would leave the MIDI pitch range 0..127");
                        n->pitch += e.value;
                        changed = true;
                        break;
                    case InspectorEditKind::LockNotes:
                        changed |= !n->locked;
                        n->locked = true;
                        break;
                    default:
                        changed |= n->locked;
                        n->locked = false;
                        break;
                }
            }
            if (!changed) return fail("inspector.no_change", "the selected notes already have this value");
            break;
        }
        case InspectorEditKind::RenameTrack:
        case InspectorEditKind::SetInstrument:
        case InspectorEditKind::LockTrack:
        case InspectorEditKind::UnlockTrack: {
            Track* t = c.findTrack(e.track);
            if (!t) return fail("inspector.missing", "track " + std::to_string(e.track) + " is no longer in the song");
            if (e.kind == InspectorEditKind::RenameTrack) {
                if (auto s = arrange::renameTrack(c, e.track, e.text); !s.ok()) return s;
            } else if (e.kind == InspectorEditKind::SetInstrument) {
                if (e.value < 0 || e.value > 127) return fail("inspector.range", "instrument must be a General MIDI program 0..127");
                if (auto s = arrange::setTrackInstrument(c, e.track, e.value); !s.ok()) return s;
            } else {
                const bool on = e.kind == InspectorEditKind::LockTrack;
                if (t->locked == on) return fail("inspector.no_change", on ? "the track is already locked" : "the track is already unlocked");
                t->locked = on;
                song = std::move(c);
                return okStatus();
            }
            break;
        }
    }
    if (auto v = regionLockViolations(song, c); !v.empty())
        return fail("inspector.region_locked", "change alters region-locked material: " + arrange::explainViolations(song, v));
    song = std::move(c);
    return okStatus();
}

std::string inspectorEditLabel(const InspectorEdit& e) {
    const std::string notes = plural(e.notes.size(), "note", "notes");
    switch (e.kind) {
        case InspectorEditKind::SetVelocity: return "Set velocity of " + notes + " to " + std::to_string(e.value);
        case InspectorEditKind::Transpose:
            return "Transpose " + notes + " by " + (e.value > 0 ? "+" : "") + std::to_string(e.value);
        case InspectorEditKind::LockNotes: return "Lock " + notes;
        case InspectorEditKind::UnlockNotes: return "Unlock " + notes;
        case InspectorEditKind::RenameTrack: return "Rename track to '" + e.text + "'";
        case InspectorEditKind::SetInstrument: return "Set instrument to " + std::to_string(e.value);
        case InspectorEditKind::LockTrack: return "Lock track";
        case InspectorEditKind::UnlockTrack: return "Unlock track";
    }
    return "Inspector edit";
}

}  // namespace mg::shell
