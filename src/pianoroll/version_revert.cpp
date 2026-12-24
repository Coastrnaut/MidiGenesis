// MG-1640 revert of one older version of a workspace song (see include/midigenesis/pianoroll/version_revert.h). Qt-free.
#include "midigenesis/pianoroll/version_revert.h"

#include <map>
#include <set>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/pianoroll/scoped_undo.h"

namespace mg::ws {
namespace {

Error refusal(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool lockFlagsDiffer(const Composition& a, const Composition& b) {
    std::map<StableId, bool> tracks, notes;
    for (const auto& t : a.tracks) {
        tracks[t.id] = t.locked;
        for (const auto& n : t.notes) notes[n.id] = n.locked;
    }
    std::set<StableId> seenTracks, seenNotes;
    for (const auto& t : b.tracks) {
        seenTracks.insert(t.id);
        if (auto it = tracks.find(t.id); (it == tracks.end() ? false : it->second) != t.locked) return true;
        for (const auto& n : t.notes) {
            seenNotes.insert(n.id);
            if (auto it = notes.find(n.id); (it == notes.end() ? false : it->second) != n.locked) return true;
        }
    }
    // A locked track or note that the version removed is a lock change too.
    for (const auto& [id, locked] : tracks)
        if (locked && !seenTracks.count(id)) return true;
    for (const auto& [id, locked] : notes)
        if (locked && !seenNotes.count(id)) return true;
    const auto regions = [](const Composition& c) {
        auto it = c.metadata.find(kRegionLocksKey);
        return it == c.metadata.end() ? std::string() : it->second;
    };
    return regions(a) != regions(b);
}

std::set<StableId> trackIds(const Composition& c) {
    std::set<StableId> out;
    for (const auto& t : c.tracks) out.insert(t.id);
    return out;
}

// The first song part (research R2 order) that differs between the parent and the version, or "" when only track notes
// and track settings changed.
std::string unsupportedPart(const Composition& before, const Composition& after) {
    if (lockFlagsDiffer(before, after)) return "locks";
    if (before.title != after.title) return "title";
    const Json jb = toJson(before), ja = toJson(after);
    if (!(jb["time"] == ja["time"])) return "tempo or meter";
    if (!(before.key == after.key) || before.keyChanges != after.keyChanges) return "key";
    if (before.keyDeclared != after.keyDeclared || before.tempoDeclared != after.tempoDeclared) return "declared key or tempo";
    if (before.sections != after.sections) return "sections";
    if (before.chords != after.chords) return "chords";
    if (before.motifs != after.motifs) return "motifs";
    if (before.seed != after.seed) return "seed";
    if (before.metadata != after.metadata) return "song notes or metadata";
    if (trackIds(before) != trackIds(after)) return "track added or removed";
    return {};
}

}  // namespace

Result<RevertResult> revertVersion(DocumentBridge& bridge, std::string_view baseToken, std::string_view version, const Actor& caller) {
    using R = Result<RevertResult>;
    if (caller.kind != ActorKind::User) return refusal("ws.service.not_permitted", "only the person reverts a version");
    if (baseToken != bridge.token())
        return refusal("ws.service.stale", "the song changed since it was read; read it again before reverting");
    WorkspaceService& service = bridge.service();
    auto shown = service.snapshotAt(version);
    if (!shown.ok()) {
        const std::string& code = shown.error().code;
        if (code == "ws.service.revision" || code.rfind("ws.id.", 0) == 0)
            return refusal(kRevertVersionError, "there is no version " + std::string(version));
        return shown.error();
    }
    const RevisionRecord& rec = shown->revision;
    if (rec.parents.empty()) return refusal(kRevertVersionError, "version " + std::to_string(rec.sequence) + " is the first one; nothing is before it");
    if (rec.parents.size() != 1)
        return refusal(kRevertVersionError, "version " + std::to_string(rec.sequence) + " is a merge; only a version with one parent can be reverted");
    // On this branch's first-parent line (paged by 1000).
    {
        const std::string branch = bridge.branchId().str();
        std::string from;
        bool found = false;
        for (;;) {
            auto page = from.empty() ? service.history(branch, 1000) : service.historyFrom(branch, from, 1000);
            if (!page.ok()) return page.error();
            bool progressed = false;
            for (const auto& e : page.value()) {
                if (e.record.id.str() == from) continue;
                progressed = true;
                if (e.record.id == rec.id) found = true;
            }
            if (found || !progressed || page->size() < 1000) break;
            from = page->back().record.id.str();
        }
        if (!found)
            return refusal(kRevertVersionError, "version " + rec.id.str() + " is not on the line of branch '" + bridge.branch() + "'");
    }
    auto parent = service.snapshotAt(rec.parents.front().str());
    if (!parent.ok()) return parent.error();
    const Composition& before = parent->envelope.score;
    const Composition& after = shown->envelope.score;
    if (auto part = unsupportedPart(before, after); !part.empty())
        return refusal(kRevertUnsupportedPartError,
                       "the version changed the " + part + "; only track notes and track settings can be reverted");
    roll::UndoScope scope;
    for (const auto& t : after.tracks) scope.tracks.push_back(t.id);  // the same ids as the parent (checked above)
    const std::string label = "Revert version " + std::to_string(rec.sequence);
    if (scope.tracks.empty()) return refusal(kRevertNothingError, "version " + std::to_string(rec.sequence) + " changed nothing in the tracks");
    auto undone = roll::scopedUndo(before, after, bridge.score(), scope, label);
    if (!undone.ok()) {
        const std::string& code = undone.error().code;
        if (code == "pianoroll.undo_conflict") return refusal(kRevertConflictError, undone.error().message);
        if (code == "pianoroll.undo_nothing_in_scope")
            return refusal(kRevertNothingError, "version " + std::to_string(rec.sequence) + " changed nothing in the tracks");
        if (code == "pianoroll.track_locked" || code == "pianoroll.note_locked") return refusal("ws.service.locked", undone.error().message);
        return undone.error();
    }
    // The service does not check region locks for a person's edit (the editing tools do), so the revert checks them
    // itself against the current song: material inside a region lock is never changed (spec Edge Cases and the locked refusal of the FRs).
    if (const auto hit = regionLockViolations(bridge.score(), undone->song); !hit.empty())
        return refusal("ws.service.locked", "the revert would change material inside " + hit.front());
    auto committed = bridge.edit(std::move(undone->song), label + " (" + rec.id.str() + ")");
    if (!committed.ok()) return committed.error();
    RevertResult out;
    out.commit = committed.value();
    out.restored = undone->restored;
    out.removed = undone->removed;
    out.settingsRestored = undone->settingsRestored;
    out.label = label;
    return R(std::move(out));
}

}  // namespace mg::ws
