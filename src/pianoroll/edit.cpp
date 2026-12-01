// Layered piano roll edit scope and note edits (MG-413, MG-414). Qt-free.
#include "midigenesis/pianoroll/edit.h"

#include <algorithm>
#include <map>
#include <set>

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
    return t.size();
}

std::string NoteEdit::label() const {
    const char* verb = kind == EditKind::Move ? "Move" : kind == EditKind::Resize ? "Resize" : kind == EditKind::Delete ? "Delete" : "Change velocity of";
    const std::size_t n = targets.size(), k = trackCount();
    return std::string(verb) + " " + id(n) + (n == 1 ? " note" : " notes") + " in " + id(k) + (k == 1 ? " track" : " tracks");
}

Status validateEdit(const Composition& song, const NoteEdit& e, const EditScope& scope) {
    if (e.targets.empty()) return fail("pianoroll.edit_empty", "the edit names no notes");
    if (e.targets.size() > kMaxEditTargets) return fail("pianoroll.edit_too_large", "too many target notes");
    if (e.scopeToken != scope.token())
        return fail("pianoroll.scope_changed", "the edit was made in scope '" + e.scopeToken + "' but the scope is now '" + scope.token() + "'");
    const bool noop = (e.kind == EditKind::Move && e.deltaTick == 0 && e.deltaPitch == 0) ||
                      (e.kind == EditKind::Resize && e.deltaDuration == 0) || (e.kind == EditKind::Velocity && e.deltaVelocity == 0);
    if (noop) return fail("pianoroll.edit_noop", "the edit changes nothing");
    // Index the song once: note id -> (track, note).
    std::map<StableId, std::pair<const Track*, const Note*>> where;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) where.emplace(n.id, std::make_pair(&t, &n));
    std::set<StableId> seen;
    for (const auto& tg : e.targets) {
        if (!seen.insert(tg.noteId).second) return fail("pianoroll.edit_duplicate_target", "note " + id(tg.noteId) + " is named twice");
        if (!scope.contains(tg.trackId))
            return fail("pianoroll.out_of_scope", "note " + id(tg.noteId) + " is in track " + id(tg.trackId) + ", which is not in the edit scope");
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
            case EditKind::Resize: ok = n.duration + e.deltaDuration >= 1 && n.start + n.duration + e.deltaDuration <= kMaxTick; break;
            case EditKind::Velocity: ok = n.velocity + e.deltaVelocity >= 1 && n.velocity + e.deltaVelocity <= 127; break;
            case EditKind::Delete: break;
        }
        if (!ok) return fail("pianoroll.edit_out_of_range", "note " + id(n.id) + " would leave the valid tick, pitch, length or velocity range");
    }
    return okStatus();
}

Status applyEdit(Composition& song, const NoteEdit& e, const EditScope& scope) {
    if (Status v = validateEdit(song, e, scope); !v.ok()) return v;
    std::set<StableId> ids;
    for (const auto& tg : e.targets) ids.insert(tg.noteId);
    std::set<StableId> touched;
    for (const auto& tg : e.targets) touched.insert(tg.trackId);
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
                case EditKind::Velocity: n.velocity += e.deltaVelocity; break;
                case EditKind::Delete: break;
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

}  // namespace mg::roll
