// Layered piano roll copy, paste and duplicate (MG-422). Qt-free.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/pianoroll/clipboard.h"

#include <algorithm>
#include <set>
#include <tuple>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/provenance_rights.h"

namespace mg::roll {

namespace {
std::string id(StableId v) { return std::to_string(v); }
Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }
}  // namespace

std::string NoteClipboard::describe() const {
    if (notes.empty()) return "Clipboard empty";
    const std::size_t k = sourceTracks.size();
    std::string s = id(notes.size()) + (notes.size() == 1 ? " note" : " notes") + " from " + id(k) + (k == 1 ? " track" : " tracks");
    if (firstBar == lastBar) s += ", bar " + std::to_string(firstBar + 1);
    else s += ", bars " + std::to_string(firstBar + 1) + "-" + std::to_string(lastBar + 1);
    return s;
}

Result<NoteClipboard> copyNotes(const Composition& song, const std::vector<NoteTarget>& selection, const PrivateMarks& present) {
    if (selection.empty()) return err("pianoroll.empty_selection", "Nothing is selected.");
    struct Src {
        const Note* note;
        StableId track;
    };
    std::vector<Src> src;
    for (const auto& t : selection) {
        const Note* found = nullptr;
        StableId track = 0;
        for (const auto& tr : song.tracks)
            for (const auto& n : tr.notes)
                if (n.id == t.noteId) {
                    found = &n;
                    track = tr.id;
                }
        if (!found) return err("pianoroll.note_missing", "Note " + id(t.noteId) + " no longer exists.");
        src.push_back({found, track});
    }
    std::sort(src.begin(), src.end(), [](const Src& a, const Src& b) {
        return std::tie(a.note->start, a.note->pitch, a.track, a.note->id) < std::tie(b.note->start, b.note->pitch, b.track, b.note->id);
    });
    NoteClipboard c;
    const Tick earliest = src.front().note->start;
    Tick latestEnd = 0;
    std::set<StableId> tracks;
    const PrivateMarks own = privateMarksOf(song);
    for (const auto* marks : {&own, &present})
        c.fromClosedSong = c.fromClosedSong || marks->state == PrivateState::Unreadable || marks->state == PrivateState::Unsettled;
    const PrivateMarks ownPlaces{PrivateState::Some, own.marks}, presentPlaces{PrivateState::Some, present.marks};  // the marked places only, also of a closed song
    for (const auto& s : src) {
        c.isPrivate = c.isPrivate || isPrivatePlace(ownPlaces, s.track, s.note->start, s.note->end()) ||
                      isPrivatePlace(presentPlaces, s.track, s.note->start, s.note->end());
        c.notes.push_back({s.track, s.note->start - earliest, s.note->duration, s.note->pitch, s.note->velocity, s.note->articulation,
                           s.note->releaseVelocity});
        latestEnd = std::max(latestEnd, s.note->end());
        tracks.insert(s.track);
    }
    const BarPosition first = song.timeMap.tickToBar(earliest);
    c.firstBar = first.bar;
    c.inBarOffset = earliest - song.timeMap.barToTick(first.bar);
    c.lastBar = song.timeMap.tickToBar(std::max(earliest, latestEnd - 1)).bar;
    c.sourceTracks.assign(tracks.begin(), tracks.end());
    if (const auto from = song.metadata.find(kSourceKey); from != song.metadata.end()) c.source = from->second;  // MG-4036
    return c;
}

std::optional<StableId> TrackMapping::target(StableId sourceTrack) const {
    switch (mode) {
        case MappingMode::SameTracks: return sourceTrack;
        case MappingMode::ActiveTrack:
            if (activeTrack) return activeTrack;
            return std::nullopt;
        case MappingMode::Explicit: {
            auto it = pairs.find(sourceTrack);
            if (it == pairs.end()) return std::nullopt;
            return it->second;
        }
    }
    return std::nullopt;
}

std::string TrackMapping::describe() const {
    switch (mode) {
        case MappingMode::SameTracks: return "same tracks";
        case MappingMode::ActiveTrack: return "into track " + id(activeTrack);
        case MappingMode::Explicit: {
            std::string s = "mapped:";
            bool first = true;
            for (const auto& [from, to] : pairs) {
                s += (first ? " " : ", ") + id(from) + "->" + id(to);
                first = false;
            }
            return s;
        }
    }
    return {};
}

Result<NoteEdit> pasteEdit(const Composition& song, const NoteClipboard& clip, int bar, const TrackMapping& mapping,
                           const EditScope& scope) {
    if (clip.empty()) return err("pianoroll.clipboard_empty", "Nothing has been copied.");
    if (bar < 0) return err("pianoroll.paste_out_of_range", "Bar " + std::to_string(bar + 1) + " is before the start of the song.");
    // Bar positions are summed in 64-bit ticks (no int bar overflow for short meters); the range check is on ticks.
    const Tick base = song.timeMap.barToTick(bar) + clip.inBarOffset;
    if (base > kMaxTick) return err("pianoroll.paste_out_of_range", "Bar " + std::to_string(bar + 1) + " is past the end of the song range.");
    NoteEdit e;
    e.kind = EditKind::Create;
    e.scopeToken = scope.token();
    e.isPrivate = clip.isPrivate || clip.fromClosedSong;
    e.source = clip.source;
    for (const ClipNote& n : clip.notes) {
        const std::optional<StableId> t = mapping.target(n.sourceTrack);
        if (!t) return err("pianoroll.paste_unmapped_track", "Notes from track " + id(n.sourceTrack) + " have no target track; choose a mapping.");
        const bool exists = std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& tr) { return tr.id == *t; });
        if (!exists) return err("pianoroll.paste_unmapped_track", "Notes from track " + id(n.sourceTrack) + " would go to track " + id(*t) + ", which does not exist; choose a mapping.");
        // As clicks and keys do (MG-5334): a chosen track that is locked is told as such; its code gives the step that unlocks it.
        if (std::any_of(scope.excluded.begin(), scope.excluded.end(), [&](const ScopeExclusion& ex) { return ex.trackId == *t && ex.reason == "track_locked"; }))
            return err("pianoroll.track_locked", "Track " + id(*t) + " is locked.");
        if (!scope.contains(*t))
            return err("pianoroll.paste_unmapped_track", "Notes from track " + id(n.sourceTrack) + " would go to track " + id(*t) + ", which is not in the edit scope; choose a mapping.");
        const Tick start = base + n.offset;
        if (start < 0 || start + n.duration > kMaxTick)
            return err("pianoroll.paste_out_of_range", "The pasted notes would end past the end of the song range.");
        e.creations.push_back({*t, start, n.duration, n.pitch, n.velocity, n.articulation, n.releaseVelocity});
    }
    return e;
}

std::string_view pasteModeName(PasteMode mode) {
    switch (mode) {
        case PasteMode::Merge: return "merge";
        case PasteMode::Replace: return "replace";
        case PasteMode::Insert: return "insert";
    }
    return "merge";
}

PasteMode nextPasteMode(PasteMode mode) {
    switch (mode) {
        case PasteMode::Merge: return PasteMode::Replace;
        case PasteMode::Replace: return PasteMode::Insert;
        case PasteMode::Insert: return PasteMode::Merge;
    }
    return PasteMode::Merge;
}

Result<NoteEdit> pasteEdit(const Composition& song, const NoteClipboard& clip, int bar, const TrackMapping& mapping,
                           const EditScope& scope, PasteMode mode) {
    auto merged = pasteEdit(song, clip, bar, mapping, scope);
    if (!merged.ok() || mode == PasteMode::Merge) return merged;
    NoteEdit e = std::move(merged).take();
    const Tick begin = song.timeMap.barToTick(bar);
    const Tick end = song.timeMap.barToTick(bar + (clip.lastBar - clip.firstBar + 1));
    const OwnedBars bars = ownedBars(song, begin, end);  // MG-5404: an early first note goes with its own bar
    std::set<StableId> targets;
    for (const auto& c : e.creations) targets.insert(c.trackId);
    e.kind = mode == PasteMode::Replace ? EditKind::PasteReplace : EditKind::PasteInsert;
    if (mode == PasteMode::Insert) e.deltaTick = end - begin;
    for (const auto& tr : song.tracks) {
        if (!targets.count(tr.id)) continue;
        for (const auto& n : tr.notes) {
            const bool take = mode == PasteMode::Replace ? bars.contains(n) : (n.start >= begin || bars.earlyForFirst(n));
            if (take) e.targets.push_back({n.id, tr.id});
            else if (mode == PasteMode::Replace && bars.earlyForNext(n))  // a pasted note ends where the kept first note of the next bar starts
                for (auto& c : e.creations)
                    if (c.trackId == tr.id && c.pitch == n.pitch && c.start < n.start && c.start + c.duration > n.start) c.duration = n.start - c.start;
        }
    }
    return e;
}

Result<NoteEdit> duplicateEdit(const Composition& song, const std::vector<NoteTarget>& selection, const EditScope& scope) {
    auto clip = copyNotes(song, selection);
    if (!clip.ok()) return clip.error();
    return pasteEdit(song, clip.value(), clip.value().lastBar + 1, TrackMapping{}, scope);
}

std::vector<StableId> newNotesAfter(const Composition& before, const Composition& after) {
    std::set<StableId> old;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) old.insert(n.id);
    std::vector<StableId> out;
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes)
            if (!old.count(n.id)) out.push_back(n.id);
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace mg::roll
