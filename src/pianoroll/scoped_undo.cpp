// MG-1576 passage and track undo (see include/midigenesis/pianoroll/scoped_undo.h). Qt-free.
#include "midigenesis/pianoroll/scoped_undo.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::roll {

namespace {

const Track* findTrack(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

Track settingsOf(const Track& t) {  // every track field except its notes and controller events
    Track s = t;
    s.notes.clear();
    s.controls.clear();
    return s;
}

std::map<StableId, Note> notesById(const Track& t) {
    std::map<StableId, Note> m;
    for (const auto& n : t.notes) m[n.id] = n;
    return m;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

bool inRange(const Composition& c, const UndoScope& s, Tick start) {
    if (!s.bars) return true;
    const int b = barOf(c, start);
    return b >= s.bars->first && b <= s.bars->second;
}

struct Change {
    std::optional<Note> before, after;
};

// The step's note changes inside the scope on one track.
std::vector<Change> stepChanges(const Composition& before, const Composition& after, const Track& tb, const Track& ta,
                                const UndoScope& s) {
    const auto mb = notesById(tb), ma = notesById(ta);
    std::set<StableId> ids;
    for (const auto& [id, n] : mb) ids.insert(id);
    for (const auto& [id, n] : ma) ids.insert(id);
    std::vector<Change> out;
    for (StableId id : ids) {
        Change ch;
        if (auto it = mb.find(id); it != mb.end()) ch.before = it->second;
        if (auto it = ma.find(id); it != ma.end()) ch.after = it->second;
        if (ch.before == ch.after) continue;
        const bool hit = (ch.before && inRange(before, s, ch.before->start)) || (ch.after && inRange(after, s, ch.after->start));
        if (hit) out.push_back(ch);
    }
    return out;
}

Status badScope(const UndoScope& s) {
    if (s.tracks.empty()) return Status::fail("pianoroll.undo_bad_scope", "Choose at least one track to undo in.");
    if (s.bars && (s.bars->first < 1 || s.bars->second < s.bars->first))
        return Status::fail("pianoroll.undo_bad_scope", "The bar range to undo in is not valid.");
    return okStatus();
}

std::string itemText(const Composition& c, const Track& t, const Note& n) {
    return t.name + " bar " + std::to_string(barOf(c, n.start)) + " pitch " + std::to_string(n.pitch);
}

}  // namespace

bool touchesScope(const Composition& before, const Composition& after, const UndoScope& scope) {
    if (!badScope(scope)) return false;
    for (StableId id : scope.tracks) {
        const Track* tb = findTrack(before, id);
        const Track* ta = findTrack(after, id);
        if (!tb || !ta) continue;
        if (!stepChanges(before, after, *tb, *ta, scope).empty()) return true;
        if (!scope.bars && !(settingsOf(*tb) == settingsOf(*ta))) return true;
    }
    return false;
}

Result<ScopedUndoResult> scopedUndo(const Composition& before, const Composition& after, const Composition& current,
                                    const UndoScope& scope, const std::string& stepLabel) {
    if (auto st = badScope(scope); !st) return st.error();
    ScopedUndoResult r;
    r.song = current;
    std::vector<std::string> conflicts;
    std::string names;
    for (StableId id : scope.tracks) {
        const Track* tb = findTrack(before, id);
        const Track* ta = findTrack(after, id);
        Track* tc = nullptr;
        for (auto& t : r.song.tracks)
            if (t.id == id) tc = &t;
        if (!tb || !ta || !tc)
            return Error{"pianoroll.undo_track_missing", "Track " + std::to_string(id) + " is not in the song or that change."};
        names += (names.empty() ? "" : ", ") + tc->name;
        const auto changes = stepChanges(before, after, *tb, *ta, scope);
        const auto mc = notesById(*tc);
        // Every note the step changed must still be as the step left it.
        for (const auto& ch : changes) {
            const StableId nid = ch.after ? ch.after->id : ch.before->id;
            auto it = mc.find(nid);
            const std::optional<Note> now = it == mc.end() ? std::nullopt : std::optional<Note>(it->second);
            if (now != ch.after) conflicts.push_back(itemText(current, *tc, ch.after ? *ch.after : *ch.before));
            if (now && now->locked) return Error{"pianoroll.note_locked", "Locked note on " + tc->name + " at bar " + std::to_string(barOf(current, now->start)) + "."};
        }
        if (!changes.empty() && tc->locked) return Error{"pianoroll.track_locked", "Track " + tc->name + " is locked."};
        const bool settings = !scope.bars && !(settingsOf(*tb) == settingsOf(*ta));
        if (settings && !(settingsOf(*tc) == settingsOf(*ta))) conflicts.push_back(tc->name + " settings");
        if (!conflicts.empty()) continue;
        // Revert: drop the step's versions, put the earlier ones back unless they collide with later notes.
        std::set<StableId> drop;
        for (const auto& ch : changes)
            if (ch.after) drop.insert(ch.after->id);
        std::erase_if(tc->notes, [&](const Note& n) { return drop.count(n.id) > 0; });
        for (const auto& ch : changes) {
            if (!ch.before) {
                ++r.removed;
                continue;
            }
            const Note& b = *ch.before;
            for (const auto& n : tc->notes)
                if (n.pitch == b.pitch && n.start < b.end() && b.start < n.end())
                    conflicts.push_back(itemText(current, *tc, n) + " (overlaps a restored note)");
            tc->notes.push_back(b);
            ++r.restored;
        }
        tc->sortEvents();
        if (settings) {
            Track restored = settingsOf(*tb);
            restored.notes = std::move(tc->notes);
            restored.controls = std::move(tc->controls);
            *tc = std::move(restored);
            ++r.settingsRestored;
        }
    }
    if (!conflicts.empty()) {
        std::string msg = "Later changes touch the same material; nothing was undone: ";
        for (std::size_t i = 0; i < conflicts.size() && i < 20; ++i) msg += (i ? "; " : "") + conflicts[i];
        if (conflicts.size() > 20) msg += "; and " + std::to_string(conflicts.size() - 20) + " more";
        return Error{"pianoroll.undo_conflict", msg + "."};
    }
    if (r.restored == 0 && r.removed == 0 && r.settingsRestored == 0)
        return Error{"pianoroll.undo_nothing_in_scope", "That change did not touch " + names + (scope.bars ? " in those bars" : "") + "."};
    r.label = "Undo " + stepLabel + " in " + names;
    if (scope.bars) r.label += ", bars " + std::to_string(scope.bars->first) + "-" + std::to_string(scope.bars->second);
    return r;
}

}  // namespace mg::roll
