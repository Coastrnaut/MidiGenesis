// MG-655 (R6-029) shared note-level lock and scope check (see include/midigenesis/workspace/scope_check.h). Qt-free.
#include "midigenesis/workspace/scope_check.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/core/owned_bars.h"

namespace mg::ws {

namespace {

struct Located {
    const Note* note = nullptr;
    StableId track = 0;
};
using NoteMap = std::map<StableId, Located>;

NoteMap notesOf(const Composition& c) {
    NoteMap out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.emplace(n.id, Located{&n, t.id});
    return out;
}

bool hasTrack(const Composition& c, StableId id) {
    return std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; });
}

// `bars`: the range of `s` in the version that holds the note.
bool inScope(const DeclaredScope& s, const OwnedBars& bars, const Located& v) {
    if (!v.note) return false;
    if (!s.tracks.empty() && std::find(s.tracks.begin(), s.tracks.end(), v.track) == s.tracks.end()) return false;
    return !s.begin || bars.contains(*v.note);
}

// Each changed note with its before and after versions (either may be absent).
template <typename F>
void forEachChange(const NoteMap& b, const NoteMap& a, F&& f) {
    std::set<StableId> ids;
    for (const auto& [id, v] : b) ids.insert(id);
    for (const auto& [id, v] : a) ids.insert(id);
    for (StableId id : ids) {
        auto bi = b.find(id);
        auto ai = a.find(id);
        const Located before = bi == b.end() ? Located{} : bi->second;
        const Located after = ai == a.end() ? Located{} : ai->second;
        if (before.note && after.note && before.track == after.track && *before.note == *after.note) continue;
        f(id, before, after);
    }
}

}  // namespace

Status validateDeclaredScope(const DeclaredScope& s, const Composition& before, const Composition& after) {
    if (s.tracks.size() > kMaxDeclaredScopeTracks)
        return Status::fail("ws.service.scope", "a declared scope lists at most 256 tracks");
    if (s.begin.has_value() != s.end.has_value())
        return Status::fail("ws.service.scope", "a declared scope range needs both a start and an end");
    if (s.begin && (*s.begin < 0 || *s.end <= *s.begin))
        return Status::fail("ws.service.scope", "a declared scope range must be a non-empty tick range starting at 0 or later");
    std::set<StableId> seen;
    for (StableId id : s.tracks) {
        if (!seen.insert(id).second)
            return Status::fail("ws.service.scope", "track " + std::to_string(id) + " is listed twice in the declared scope");
        if (!hasTrack(before, id) && !hasTrack(after, id))
            return Status::fail("ws.service.scope", "the declared scope names track " + std::to_string(id) + ", which is in neither version");
    }
    return okStatus();
}

std::vector<StableId> changedNoteIds(const Composition& before, const Composition& after) {
    std::vector<StableId> out;
    forEachChange(notesOf(before), notesOf(after), [&](StableId id, const Located&, const Located&) { out.push_back(id); });
    return out;
}

std::vector<StableId> outOfScopeNoteIds(const Composition& before, const Composition& after, const DeclaredScope& s) {
    std::vector<StableId> out;
    const auto barsIn = [&](const Composition& c) { return s.begin ? ownedBars(c, *s.begin, *s.end, s.earlyNotes) : OwnedBars{}; };
    const OwnedBars was = barsIn(before), now = barsIn(after);
    forEachChange(notesOf(before), notesOf(after), [&](StableId id, const Located& b, const Located& a) {
        if (!inScope(s, was, b) && !inScope(s, now, a)) out.push_back(id);
    });
    return out;
}

std::vector<std::pair<std::string, std::vector<StableId>>> lockedSectionNoteChanges(const Composition& before, const Composition& after) {
    std::vector<std::pair<std::string, std::vector<StableId>>> out;
    const auto spans = lockedSectionRegions(before);
    if (spans.empty()) return out;
    const NoteMap b = notesOf(before), a = notesOf(after);
    for (const auto& span : spans) {
        std::vector<StableId> ids;
        forEachChange(b, a, [&](StableId id, const Located& bv, const Located& av) {
            if ((bv.note && noteSoundsIn(*bv.note, span)) || (av.note && noteSoundsIn(*av.note, span))) ids.push_back(id);
        });
        if (ids.empty()) continue;
        auto it = std::find_if(out.begin(), out.end(), [&](const auto& e) { return e.first == span.reason; });
        if (it == out.end()) {
            out.emplace_back(span.reason, std::move(ids));
        } else {  // two locked sections with one label: one entry
            it->second.insert(it->second.end(), ids.begin(), ids.end());
            std::sort(it->second.begin(), it->second.end());
            it->second.erase(std::unique(it->second.begin(), it->second.end()), it->second.end());
        }
    }
    return out;
}

bool noteInLockedSection(const std::vector<RegionLock>& sections, const Note& n) {
    return std::any_of(sections.begin(), sections.end(), [&](const RegionLock& l) { return noteSoundsIn(n, l); });
}

std::string describeNoteIds(const std::vector<StableId>& ids) {
    std::string out;
    const std::size_t shown = std::min(ids.size(), kMaxListedNoteIds);
    for (std::size_t i = 0; i < shown; ++i) {
        if (i) out += ", ";
        out += std::to_string(ids[i]);
    }
    if (ids.size() > shown) out += " (+" + std::to_string(ids.size() - shown) + " more)";
    return out;
}

}  // namespace mg::ws
