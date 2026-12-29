// Layered piano roll edit scope and note edits (MG-413, MG-414). Qt-free.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/pianoroll/edit.h"

#include "midigenesis/core/region_locks.h"

#include <algorithm>
#include <map>
#include <set>
#include <vector>

#include "midigenesis/core/provenance_rights.h"

namespace mg::roll {

namespace {

Status fail(const char* code, std::string msg) { return Status::fail(code, std::move(msg)); }

std::string id(StableId v) { return std::to_string(v); }

const Track* trackOf(const Composition& song, StableId trackId) {
    for (const auto& t : song.tracks)
        if (t.id == trackId) return &t;
    return nullptr;
}

}  // namespace

bool EditScope::contains(StableId trackId) const { return std::binary_search(tracks.begin(), tracks.end(), trackId); }

std::string EditScope::token() const {
    std::string s = mode == EditMode::Focus ? "focus:" : "multi:";
    for (std::size_t i = 0; i < tracks.size(); ++i) s += (i ? "," : "") + id(tracks[i]);
    return s;
}

EditScope focusScope(const Composition& song, const LayerOrder& order) {
    EditScope s;
    s.mode = EditMode::Focus;
    if (order.active == 0) {
        s.excluded.push_back({0, "no_active"});
        return s;
    }
    const LayerView* lv = order.find(order.active);
    const Track* t = trackOf(song, order.active);
    if (!lv || !t) s.excluded.push_back({order.active, "unknown_track"});
    else if (!lv->visible) s.excluded.push_back({order.active, "hidden"});
    else if (!lv->editable) s.excluded.push_back({order.active, "not_editable"});
    else if (t->locked) s.excluded.push_back({order.active, "track_locked"});
    else s.tracks.push_back(order.active);
    return s;
}

std::size_t NoteEdit::trackCount() const {
    std::set<StableId> t;
    for (const auto& x : targets) t.insert(x.trackId);
    for (const auto& x : creations) t.insert(x.trackId);
    return t.size();
}

std::string NoteEdit::label() const {
    if (kind == EditKind::Timing) return "Quantize " + id(targets.size()) + (targets.size() == 1 ? " note" : " notes");
    if (kind == EditKind::ArticulationSet) {
        const std::size_t n = targets.size(), k = trackCount();
        return "Set articulation of " + id(n) + (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
    }
    if (kind == EditKind::VelocityValues) {
        const std::size_t n = targets.size(), k = trackCount();
        return "Set velocity of " + id(n) + (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
    }
    if (kind == EditKind::PasteReplace || kind == EditKind::PasteInsert) {  // MG-3777
        std::set<StableId> tr;
        for (const auto& c : creations) tr.insert(c.trackId);
        const std::size_t n = creations.size(), k = tr.size();
        std::string s = std::string(kind == EditKind::PasteReplace ? "Paste (replace) " : "Paste (insert) ") + id(n) +
                        (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
        if (kind == EditKind::PasteReplace) s += ", " + id(targets.size()) + " removed";
        else s += ", " + id(targets.size()) + " moved later";
        return s;
    }
    if (kind == EditKind::Create) {
        const std::size_t n = creations.size(), k = trackCount();
        return "Create " + id(n) + (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
    }
    const char* verb = kind == EditKind::Move ? "Move" : kind == EditKind::Resize ? "Resize" : kind == EditKind::Delete ? "Delete"
                     : kind == EditKind::ResizeStart ? "Resize start of" : "Change velocity of";
    const std::size_t n = targets.size(), k = trackCount();
    return std::string(verb) + " " + id(n) + (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
}

namespace {
// MG-420: validation of a Create edit (new notes; no existing targets).
Status validateCreate(const Composition& song, const NoteEdit& e, const EditScope& scope) {
    if (e.creations.empty() || (e.kind == EditKind::Create && !e.targets.empty()))
        return fail("pianoroll.edit_empty", "the creation names no new notes");
    if (e.creations.size() > kMaxEditTargets) return fail("pianoroll.edit_too_large", "too many new notes");
    if (e.scopeToken != scope.token())
        return fail("pianoroll.scope_changed", "the edit was made in scope '" + e.scopeToken + "' but the scope is now '" + scope.token() + "'");
    for (const NewNote& n : e.creations) {
        const Track* t = nullptr;
        for (const auto& tr : song.tracks)
            if (tr.id == n.trackId) t = &tr;
        if (!t) return fail("pianoroll.track_missing", "track " + id(n.trackId) + " does not exist");
        // MG-5334: the lock before the scope: a locked track is never in the scope, and the lock is what the person can remove.
        if (t->locked) return fail("pianoroll.track_locked", "track " + id(n.trackId) + " is locked");
        if (!scope.contains(n.trackId)) return fail("pianoroll.out_of_scope", "track " + id(n.trackId) + " is not in the edit scope");
        if (n.start < 0 || n.duration < 1 || n.start + n.duration > kMaxTick || n.pitch < kMinPitch || n.pitch > kMaxPitch ||
            n.velocity < 1 || n.velocity > 127 || n.releaseVelocity < 0 || n.releaseVelocity > 127)
            return fail("pianoroll.create_out_of_range", "the new note leaves the valid tick, pitch, length or velocity range");
    }
    return okStatus();
}
}  // namespace

Status validateEdit(const Composition& song, const NoteEdit& e, const EditScope& scope) {
    if (e.kind == EditKind::Create) return validateCreate(song, e, scope);
    const bool paste = e.kind == EditKind::PasteReplace || e.kind == EditKind::PasteInsert;  // MG-3777
    if (paste) {
        if (Status c = validateCreate(song, e, scope); !c.ok()) return c;
        if (e.kind == EditKind::PasteInsert && e.deltaTick <= 0)
            return fail("pianoroll.edit_out_of_range", "an insert paste must move later notes forward");
        if (e.targets.empty()) return okStatus();
    }
    if (e.targets.empty()) return fail("pianoroll.edit_empty", "the edit names no notes");
    if (e.targets.size() > kMaxEditTargets) return fail("pianoroll.edit_too_large", "too many target notes");
    if (e.scopeToken != scope.token())
        return fail("pianoroll.scope_changed", "the edit was made in scope '" + e.scopeToken + "' but the scope is now '" + scope.token() + "'");
    const bool noop = (e.kind == EditKind::Move && e.deltaTick == 0 && e.deltaPitch == 0) ||
                      (e.kind == EditKind::Resize && e.deltaDuration == 0) || (e.kind == EditKind::Velocity && e.deltaVelocity == 0) ||
                      (e.kind == EditKind::ResizeStart && e.deltaTick == 0);
    if (noop) return fail("pianoroll.edit_noop", "the edit changes nothing");
    if (e.kind == EditKind::VelocityValues) {  // MG-423
        if (e.velocities.size() != e.targets.size())
            return fail("pianoroll.edit_velocity_mismatch", "the velocity edit names " + id(e.velocities.size()) + " values for " + id(e.targets.size()) + " notes");
        for (std::size_t i = 0; i < e.targets.size(); ++i) {
            if (e.velocities[i].noteId != e.targets[i].noteId)
                return fail("pianoroll.edit_velocity_mismatch", "value " + id(i) + " is for note " + id(e.velocities[i].noteId) + ", not " + id(e.targets[i].noteId));
            if (e.velocities[i].velocity < 1 || e.velocities[i].velocity > 127)
                return fail("pianoroll.velocity_out_of_range", "note " + id(e.targets[i].noteId) + " would get velocity " +
                            std::to_string(e.velocities[i].velocity) + "; velocities are 1..127");
        }
    }
    if (e.kind == EditKind::Timing) {
        if (e.timings.size() != e.targets.size())
            return fail("pianoroll.edit_timing_mismatch", "the timing edit names " + id(e.timings.size()) + " timings for " + id(e.targets.size()) + " notes");
        for (std::size_t i = 0; i < e.targets.size(); ++i)
            if (e.timings[i].noteId != e.targets[i].noteId)
                return fail("pianoroll.edit_timing_mismatch", "timing " + id(i) + " is for note " + id(e.timings[i].noteId) + ", not " + id(e.targets[i].noteId));
    }
    // Locate the targets in one pass: note id -> (track, note), only for the named notes (MG-547: indexing every note of
    // a 100,000-note song cost about 20 ms per call on the drag-release path; the scan is unchanged, the map is small).
    std::map<StableId, std::pair<const Track*, const Note*>> where;
    {
        std::vector<StableId> wanted;
        wanted.reserve(e.targets.size());
        for (const auto& tg : e.targets) wanted.push_back(tg.noteId);
        std::sort(wanted.begin(), wanted.end());
        for (const auto& t : song.tracks)
            for (const auto& n : t.notes)
                if (std::binary_search(wanted.begin(), wanted.end(), n.id)) where.emplace(n.id, std::make_pair(&t, &n));
    }
    std::set<StableId> seen;
    bool anyTimingChange = false;
    for (const auto& tg : e.targets) {
        if (!seen.insert(tg.noteId).second) return fail("pianoroll.edit_duplicate_target", "note " + id(tg.noteId) + " is named twice");
        if (!scope.contains(tg.trackId)) {
            if (const Track* out = trackOf(song, tg.trackId); out && out->locked)  // MG-5334
                return fail("pianoroll.track_locked", "track " + id(tg.trackId) + " is locked");
            return fail("pianoroll.out_of_scope", "note " + id(tg.noteId) + " is in track " + id(tg.trackId) + ", which is not in the edit scope");
        }
        auto it = where.find(tg.noteId);
        if (it == where.end()) return fail("pianoroll.note_missing", "note " + id(tg.noteId) + " no longer exists");
        const Track& t = *it->second.first;
        const Note& n = *it->second.second;
        if (t.id != tg.trackId)
            return fail("pianoroll.note_track_mismatch", "note " + id(tg.noteId) + " now belongs to track " + id(t.id) + ", not " + id(tg.trackId));
        if (t.locked) return fail("pianoroll.track_locked", "track " + id(t.id) + " is locked");
        if (n.locked) return fail("pianoroll.note_locked", "note " + id(n.id) + " is locked");
        bool ok = true;
        switch (e.kind) {
            case EditKind::Move:
                ok = n.start + e.deltaTick >= 0 && n.start + e.deltaTick + n.duration <= kMaxTick && n.pitch + e.deltaPitch >= kMinPitch &&
                     n.pitch + e.deltaPitch <= kMaxPitch;
                break;
            case EditKind::Resize:
                if (n.duration + e.deltaDuration < 1)  // MG-421: its own code, checked before the generic range
                    return fail("pianoroll.edit_nonpositive_length", "note " + id(n.id) + " would be " +
                                std::to_string(n.duration + e.deltaDuration) + " ticks long; a note is at least 1 tick long");
                ok = n.start + n.duration + e.deltaDuration <= kMaxTick;
                break;
            case EditKind::ResizeStart:
                if (n.duration - e.deltaTick < 1)
                    return fail("pianoroll.edit_nonpositive_length", "note " + id(n.id) + " would be " +
                                std::to_string(n.duration - e.deltaTick) + " ticks long; a note is at least 1 tick long");
                ok = n.start + e.deltaTick >= 0;
                break;
            case EditKind::Velocity: ok = n.velocity + e.deltaVelocity >= 1 && n.velocity + e.deltaVelocity <= 127; break;
            case EditKind::PasteInsert: ok = n.start + e.deltaTick + n.duration <= kMaxTick; break;
            case EditKind::PasteReplace:
            case EditKind::Delete:
            case EditKind::Create: break;
            case EditKind::VelocityValues:
                if (e.velocities[std::size_t(&tg - e.targets.data())].velocity != n.velocity) anyTimingChange = true;
                break;
            case EditKind::ArticulationSet:
                if (n.articulation != e.articulation) anyTimingChange = true;
                break;
            case EditKind::Timing: {
                const NoteTiming& tm = e.timings[std::size_t(&tg - e.targets.data())];
                ok = tm.start >= 0 && tm.duration >= 1 && tm.start + tm.duration <= kMaxTick;
                if (tm.start != n.start || tm.duration != n.duration) anyTimingChange = true;
                break;
            }
        }
        if (!ok) return fail("pianoroll.edit_out_of_range", "note " + id(n.id) + " would leave the valid tick, pitch, length or velocity range");
    }
    if ((e.kind == EditKind::Timing || e.kind == EditKind::VelocityValues || e.kind == EditKind::ArticulationSet) && !anyTimingChange)
        return fail("pianoroll.edit_noop", "the edit changes nothing");
    return okStatus();
}

namespace {
void addCreations(Composition& song, const NoteEdit& e);
}  // namespace

namespace {
Status applyValidated(Composition& song, const NoteEdit& e, const EditScope& scope);
}  // namespace

// Region locks (MG-443, MG-1559) hold on every roll edit, also in a classic song with no workspace service to refuse it:
// the edit is made on a copy, and a copy that changes protected material is refused with the locks named.
Status applyEdit(Composition& song, const NoteEdit& e, const EditScope& scope) {
    if (Status v = validateEdit(song, e, scope); !v.ok()) return v;
    Composition next = song;
    if (Status st = applyValidated(next, e, scope); !st.ok()) return st;
    if (const auto v = regionLockViolations(song, next); !v.empty())
        return fail("pianoroll.region_locked", "the edit would change locked material: " + describeLockViolations(song, v) + "; nothing was changed");
    if (e.isPrivate) {  // MG-4340: each track that got notes, from the first to the end of the last
        std::map<StableId, std::pair<Tick, Tick>> places;
        for (const auto& n : e.creations) {
            auto [it, first] = places.try_emplace(n.trackId, n.start, n.start + n.duration);
            if (!first) it->second = {std::min(it->second.first, n.start), std::max(it->second.second, n.start + n.duration)};
        }
        for (const auto& [track, place] : places) markPrivatePlace(next, track, place.first, place.second);
    }
    song = std::move(next);
    return okStatus();
}

namespace {
Status applyValidated(Composition& song, const NoteEdit& e, const EditScope&) {
    if (e.kind == EditKind::PasteReplace || e.kind == EditKind::PasteInsert) {  // MG-3777: targets first, then the new notes
        std::set<StableId> ids;
        for (const auto& tg : e.targets) ids.insert(tg.noteId);
        for (auto& t : song.tracks) {
            if (e.kind == EditKind::PasteReplace) std::erase_if(t.notes, [&](const Note& n) { return ids.count(n.id) != 0; });
            else
                for (auto& n : t.notes)
                    if (ids.count(n.id)) n.start += e.deltaTick;
        }
        addCreations(song, e);
        return okStatus();
    }
    if (e.kind == EditKind::Create) {
        addCreations(song, e);
        return okStatus();
    }
    std::set<StableId> ids;
    for (const auto& tg : e.targets) ids.insert(tg.noteId);
    std::set<StableId> touched;
    for (const auto& tg : e.targets) touched.insert(tg.trackId);
    std::map<StableId, const NoteTiming*> timing;
    for (const auto& tm : e.timings) timing.emplace(tm.noteId, &tm);
    std::map<StableId, int> velocity;
    for (const auto& nv : e.velocities) velocity.emplace(nv.noteId, nv.velocity);
    for (auto& t : song.tracks) {
        if (!touched.count(t.id)) continue;
        if (e.kind == EditKind::Delete) {
            std::erase_if(t.notes, [&](const Note& n) { return ids.count(n.id) != 0; });
            continue;
        }
        for (auto& n : t.notes) {
            if (!ids.count(n.id)) continue;
            switch (e.kind) {
                case EditKind::Move: n.start += e.deltaTick; n.pitch += e.deltaPitch; break;
                case EditKind::Resize: n.duration += e.deltaDuration; break;
                case EditKind::ResizeStart: n.start += e.deltaTick; n.duration -= e.deltaTick; break;
                case EditKind::VelocityValues: n.velocity = velocity.at(n.id); break;
                case EditKind::ArticulationSet: n.articulation = e.articulation; break;
                case EditKind::Velocity: n.velocity += e.deltaVelocity; break;
                case EditKind::Timing: n.start = timing.at(n.id)->start; n.duration = timing.at(n.id)->duration; break;
                case EditKind::Delete:
                case EditKind::Create:
                case EditKind::PasteReplace:
                case EditKind::PasteInsert: break;
            }
        }
        // Keep the canonical note order (start, pitch, id); controls are not touched.
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) {
            if (a.start != b.start) return a.start < b.start;
            if (a.pitch != b.pitch) return a.pitch < b.pitch;
            return a.id < b.id;
        });
    }
    return okStatus();
}
}  // namespace

namespace {
void addCreations(Composition& song, const NoteEdit& e) {
    if (e.source) song.metadata.try_emplace(kSourceKey, *e.source);  // MG-4036: a song with imported notes is asked about
    for (const NewNote& nn : e.creations) {
        Note n;
        n.id = song.allocateId();
        n.start = nn.start;
        n.duration = nn.duration;
        n.pitch = nn.pitch;
        n.velocity = nn.velocity;
        n.articulation = nn.articulation;
        n.releaseVelocity = nn.releaseVelocity;
        for (auto& tr : song.tracks)
            if (tr.id == nn.trackId) {
                tr.notes.push_back(n);
                std::stable_sort(tr.notes.begin(), tr.notes.end(), [](const Note& a, const Note& b) {
                    if (a.start != b.start) return a.start < b.start;
                    if (a.pitch != b.pitch) return a.pitch < b.pitch;
                    return a.id < b.id;
                });
            }
    }
}
}  // namespace

EditScope multiTrackScope(const Composition& song, const LayerOrder& order, const std::vector<StableId>& chosen) {
    EditScope s;
    s.mode = EditMode::MultiTrack;
    std::set<StableId> want(chosen.begin(), chosen.end());
    for (const auto& t : song.tracks) {
        const LayerView* lv = order.find(t.id);
        if (!want.count(t.id)) s.excluded.push_back({t.id, "not_chosen"});
        else if (!lv) s.excluded.push_back({t.id, "unknown_track"});
        else if (!lv->visible) s.excluded.push_back({t.id, "hidden"});
        else if (!lv->editable) s.excluded.push_back({t.id, "not_editable"});
        else if (t.locked) s.excluded.push_back({t.id, "track_locked"});
        else s.tracks.push_back(t.id);
        want.erase(t.id);
    }
    for (StableId missing : want) s.excluded.push_back({missing, "unknown_track"});
    std::sort(s.tracks.begin(), s.tracks.end());
    return s;
}

namespace {
std::string reasonText(const std::string& r) {
    if (r == "not_chosen") return "not chosen";
    if (r == "hidden") return "hidden";
    if (r == "not_editable") return "not editable";
    if (r == "track_locked") return "track locked";
    if (r == "unknown_track") return "unknown track";
    if (r == "no_active") return "no active track";
    return r;
}
std::string trackText(const Composition& song, StableId id) {
    const Track* t = trackOf(song, id);
    return t && !t->name.empty() ? std::to_string(id) + " " + t->name : std::to_string(id);
}
}  // namespace

std::string describeScope(const Composition& song, const EditScope& scope) {
    std::string s;
    if (scope.empty()) {
        s = "Nothing can be edited.";
    } else if (scope.mode == EditMode::Focus) {
        s = "Focus edit: track " + trackText(song, scope.tracks.front()) + ".";
    } else {
        s = "Multi-track edit: " + std::to_string(scope.tracks.size()) + (scope.tracks.size() == 1 ? " track: " : " tracks: ");
        for (std::size_t i = 0; i < scope.tracks.size(); ++i) s += (i ? ", " : "") + trackText(song, scope.tracks[i]);
        s += ".";
    }
    if (!scope.excluded.empty() && (scope.empty() || scope.mode == EditMode::MultiTrack)) {
        s += " Not included: ";
        for (std::size_t i = 0; i < scope.excluded.size(); ++i) {
            const auto& e = scope.excluded[i];
            s += i ? ", " : "";
            s += e.trackId ? trackText(song, e.trackId) + " (" + reasonText(e.reason) + ")" : reasonText(e.reason);
        }
        s += ".";
    }
    return s;
}

std::string describeEdit(const Composition& song, const NoteEdit& edit) {
    std::map<StableId, std::size_t> perTrack;
    for (const auto& t : edit.targets) ++perTrack[t.trackId];
    std::string s = edit.label() + ":";
    bool first = true;
    for (const auto& [track, n] : perTrack) {
        s += (first ? " " : ", ") + std::to_string(n) + " in track " + trackText(song, track);
        first = false;
    }
    return s;
}

Status checkBulkConfirmation(const NoteEdit& edit, const EditScope& scope, std::string_view confirmedToken) {
    if (scope.mode != EditMode::MultiTrack || edit.trackCount() <= 1 || confirmedToken == scope.token()) return okStatus();
    return fail("pianoroll.scope_unconfirmed", "This edit changes " + std::to_string(edit.trackCount()) +
                                                   " tracks. Confirm the multi-track scope first.");
}

}  // namespace mg::roll
