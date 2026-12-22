// Selective acceptance (MG-508). Contract: specs/508-mg-508-selective-acceptance/contracts/selective-acceptance.md.
#include "midigenesis/orchestration/selective_acceptance.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {
namespace {

std::string selectionText(const AcceptanceSelection& s) {
    std::string t = s.fromBar > 0 ? "bars " + std::to_string(s.fromBar) + "-" + std::to_string(s.toBar) : std::string("whole song");
    if (s.tracks.empty()) {
        t += ", every track";
    } else {
        t += ", tracks";
        for (StableId id : s.tracks) t += " " + std::to_string(id);
    }
    if (s.chords) t += ", chords";
    if (s.sections) t += ", sections";
    return t;
}

struct NoteAt {
    Note note;
    StableId track = 0;
};
std::map<StableId, NoteAt> notesOf(const Composition& c) {
    std::map<StableId, NoteAt> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[n.id] = NoteAt{n, t.id};
    return out;
}

}  // namespace

std::string_view dependencyKindName(DependencyKind k) {
    switch (k) {
        case DependencyKind::Conflict: return "conflict";
        case DependencyKind::MovedOutside: return "moved_outside";
        case DependencyKind::ChordDependency: return "chord_dependency";
        case DependencyKind::Nothing: return "nothing";
        case DependencyKind::HeldNote: return "held_note";
    }
    return "conflict";
}

std::string SelectivePreview::summary() const {
    std::string s = "Taking " + std::to_string(staged.merge.applied.size()) + " change(s) from candidate " + staged.candidate.str() + " (" +
                    selectionText(selection) + ") into " + target + ". Result: " + diff.summary();
    for (const HeldNote& h : held)
        if (!h.taken)
            s += " Not taken: note " + std::to_string(h.note) + ", held from bar " + std::to_string(h.fromBar) + " into bar " +
                 std::to_string(h.toBar) + ".";
    if (problems.empty()) return s + " Safe to accept.";
    s += " Not safe to accept:";
    for (const auto& p : problems) s += " [" + std::string(dependencyKindName(p.kind)) + " " + p.identity + "] " + p.reason;
    return s;
}

namespace {
// MG-3559: a candidate that is taken in part is no parent of the song. The song remembers it, also when no number changed, so that its
// new tracks and notes are known when more of it is taken later.
void rememberCandidate(ws::StagedMerge& merge) {
    const auto common = notesOf(merge.base.score);
    bool hasNewItems = false;
    for (const Track& t : merge.incoming.score.tracks) {
        hasNewItems = hasNewItems || std::none_of(merge.base.score.tracks.begin(), merge.base.score.tracks.end(), [&](const Track& b) { return b.id == t.id; });
        for (const Note& n : t.notes) hasNewItems = hasNewItems || !common.count(n.id);
    }
    if (!hasNewItems || merge.applied.empty()) return;
    auto numbers = ws::rememberedNumbers(merge.proposed.score);
    numbers.emplace(merge.numbersOf, ws::ItemNumbers{});
    ws::rememberNumbers(merge.proposed.score, numbers);
}

// MG-2802: what a selection of bars does to notes that are held over its first or last bar line.
void addHeldNotes(SelectivePreview& out, Tick begin, Tick end) {
    const ws::StagedMerge& m = out.staged.merge;
    const auto base = notesOf(m.base.score), incoming = notesOf(m.incoming.score), current = notesOf(m.current.score),
               result = notesOf(m.proposed.score);
    std::set<StableId> taken;
    for (const auto& a : m.applied)
        if (a.rfind("note:", 0) == 0) taken.insert(static_cast<StableId>(std::stoull(a.substr(5))));
    const auto selected = [&](StableId track) {
        return m.scope.tracks.empty() || std::find(m.scope.tracks.begin(), m.scope.tracks.end(), track) != m.scope.tracks.end();
    };
    const auto crosses = [&](const Note& n) { return (n.start < begin && n.end() > begin) || (n.start < end && n.end() > end); };
    const auto find = [](const std::map<StableId, NoteAt>& notes, StableId id) {
        const auto it = notes.find(id);
        return it == notes.end() ? nullptr : &it->second;
    };
    std::set<StableId> ids;
    for (const auto& [id, n] : base) ids.insert(id);
    for (const auto& [id, n] : incoming) ids.insert(id);
    for (const StableId id : ids) {
        const NoteAt* before = find(base, id);
        const NoteAt* after = find(incoming, id);
        if (before && after && before->track == after->track && before->note == after->note) continue;
        const NoteAt* held = after && crosses(after->note) ? after : before && crosses(before->note) ? before : nullptr;
        if (!held || !selected(held->track)) continue;
        const TimeMap& bars = (held == after ? m.incoming : m.base).score.timeMap;
        out.held.push_back({id, held->track, bars.tickToBar(held->note.start).bar + 1, bars.tickToBar(held->note.end() - 1).bar + 1,
                            taken.count(id) > 0});
    }
    // Two notes of one pitch that sound together on one track, although neither the song nor the candidate has that.
    const auto together = [&](const std::map<StableId, NoteAt>& notes, StableId a, StableId b) {
        const NoteAt* x = find(notes, a);
        const NoteAt* y = find(notes, b);
        return x && y && x->track == y->track && x->note.pitch == y->note.pitch && x->note.start < y->note.end() && y->note.start < x->note.end();
    };
    for (const StableId id : taken) {
        for (const auto& [other, n] : result) {
            if (other == id || (taken.count(other) && other < id)) continue;
            if (!together(result, id, other) || together(current, id, other) || together(incoming, id, other)) continue;
            const TimeMap& bars = m.proposed.score.timeMap;
            out.problems.push_back({DependencyKind::HeldNote, "note:" + std::to_string(id),
                                    "this note would sound together with note " + std::to_string(other) + " of the same pitch, held from bar " +
                                        std::to_string(bars.tickToBar(n.note.start).bar + 1) + " into bar " +
                                        std::to_string(bars.tickToBar(n.note.end() - 1).bar + 1) + "; widen the selection"});
        }
    }
}
}  // namespace

Result<SelectivePreview> previewSelection(ws::WorkspaceService& service, std::string_view target, std::string_view candidate,
                                          std::string_view candidateHash, const AcceptanceSelection& sel) {
    using R = Result<SelectivePreview>;
    const bool whole = sel.fromBar == 0 && sel.toBar == 0;
    if (!whole && (sel.fromBar < 1 || sel.toBar < sel.fromBar))
        return R::fail("cand.partial.selection", "choose bars from 1 upwards, the first not after the last");
    auto cand = ws::verifyCandidate(service, candidate, candidateHash);
    if (!cand.ok()) return cand.error();
    const Composition& cs = cand->envelope.score;
    for (StableId id : sel.tracks)
        if (std::none_of(cs.tracks.begin(), cs.tracks.end(), [&](const Track& t) { return t.id == id; })) return R::fail("cand.partial.selection", "track " + std::to_string(id) + " is not in the candidate");
    ws::MergeScope scope;
    scope.tracks = sel.tracks;
    if (!whole) {
        scope.begin = cs.timeMap.barToTick(sel.fromBar - 1);
        scope.end = cs.timeMap.barToTick(sel.toBar);
    }
    scope.chords = sel.chords;
    scope.sections = sel.sections;

    SelectivePreview out;
    out.target = std::string(target);
    out.selection = sel;
    auto staged = ws::stagePromotion(service, target, candidate, candidateHash, scope);
    if (!staged.ok()) {
        if (staged.error().code != "ws.merge.nothing") return staged.error();
        // Nothing of the candidate is new to the target: a preview with one problem (never an empty acceptance).
        auto head = service.snapshot(target);
        if (!head.ok()) return head.error();
        out.staged.candidate = cand->revision.id;
        out.staged.candidateHash = cand->revision.envelopeHash;
        out.staged.author = cand->revision.author;
        out.staged.merge.target = head->branch;
        out.staged.merge.currentRevision = head->revision.id;
        out.staged.merge.currentToken = head->token.str();
        out.staged.merge.current = head->envelope;
        out.staged.merge.proposed = head->envelope;
        out.staged.merge.scope = scope;
        out.previewHash = head->revision.envelopeHash;
        out.problems.push_back({DependencyKind::Nothing, "selection", "the target already contains everything the candidate changed"});
        return out;
    }
    out.staged = std::move(staged).take();
    rememberCandidate(out.staged.merge);
    const ws::StagedMerge& m = out.staged.merge;
    for (const auto& c : m.conflicts)
        out.problems.push_back({DependencyKind::Conflict, std::string(ws::mergeItemKindName(c.kind)) + ":" + c.identity,
                                "the candidate and the target disagree here (" + c.reason + ")"});
    if (m.applied.empty() && m.conflicts.empty())
        out.problems.push_back({DependencyKind::Nothing, "selection", "the selection contains no change of the candidate"});

    // Dependencies of the taken notes.
    auto base = service.snapshotAt(m.baseRevision.str());
    if (!base.ok()) return base.error();
    const auto inNotes = notesOf(m.incoming.score);  // with the numbers of the merged song (MG-3559)
    auto inRegion = [&](Tick t) { return !scope.begin || (t >= *scope.begin && t < *scope.end); };
    auto trackSelected = [&](StableId id) { return m.scope.tracks.empty() || std::find(m.scope.tracks.begin(), m.scope.tracks.end(), id) != m.scope.tracks.end(); };
    std::size_t takenNotes = 0;
    for (const auto& a : m.applied) {
        if (a.rfind("note:", 0) != 0) continue;
        ++takenNotes;
        const StableId id = static_cast<StableId>(std::stoull(a.substr(5)));
        auto it = inNotes.find(id);
        if (it == inNotes.end()) continue;  // a removal: nothing lands outside the selection
        if (!inRegion(it->second.note.start) || !trackSelected(it->second.track))
            out.problems.push_back({DependencyKind::MovedOutside, "note:" + std::to_string(id),
                                    "the candidate moves this note outside the selected bars or tracks; widen the selection"});
    }
    if (!sel.chords && takenNotes > 0) {
        const auto d = ws::diffEnvelopes(base->envelope, cand->envelope);
        for (const auto& ch : d.chords) {
            if (!inRegion(ch.start)) continue;
            out.problems.push_back({DependencyKind::ChordDependency, "chord:" + std::to_string(ch.start),
                                    "the candidate's notes were written against a chord it changed in these bars; include chords"});
        }
    }
    if (!whole) addHeldNotes(out, *scope.begin, *scope.end);
    out.previewHash = ws::envelopeHash(m.proposed);
    out.diff = ws::diffEnvelopes(m.current, m.proposed);
    return out;
}

Result<ws::CommitResult> acceptSelection(ws::DocumentBridge& person, const SelectivePreview& preview, std::string_view confirmedHash,
                                         std::string label) {
    if (!preview.safe())
        return Error{"cand.partial.unsafe", std::to_string(preview.problems.size()) + " problem(s) make this partial acceptance unsafe: " +
                                                preview.problems.front().reason};
    if (confirmedHash != preview.previewHash || ws::envelopeHash(preview.staged.merge.proposed) != preview.previewHash)
        return Error{"cand.partial.preview", "the result to accept is not the one that was previewed; preview again"};
    return person.acceptPartial(preview.staged.merge.proposed, preview.staged.merge.currentToken, preview.staged.candidate,
                                preview.staged.candidateHash, selectionText(preview.selection) + "; preview " + preview.previewHash,
                                std::move(label), preview.staged.merge.target.id, preview.staged.provider);
}

Result<ws::SavedCandidate> proposeSelection(ws::WorkspaceService& service, const SelectivePreview& preview, std::string agentRole,
                                            std::string reason, std::optional<ws::ProviderRef> provider) {
    if (!preview.safe())
        return Error{"cand.partial.unsafe", std::to_string(preview.problems.size()) + " problem(s) make this partial proposal unsafe: " +
                                                preview.problems.front().reason};
    if (ws::envelopeHash(preview.staged.merge.proposed) != preview.previewHash)
        return Error{"cand.partial.preview", "the result to propose is not the one that was previewed; preview again"};
    auto head = service.snapshot(preview.target);
    if (!head.ok()) return head.error();
    if (head->token.str() != preview.staged.merge.currentToken)
        return Error{"ws.service.stale", "the branch " + preview.target + " changed since the preview; preview again on " + head->token.str()};
    if (head->revision.envelopeHash == preview.previewHash)  // nothing to propose: refuse before any branch is made
        return Error{"ws.service.noop", "the selection changes nothing on " + preview.target};
    const std::string selection = selectionText(preview.selection);
    std::string text = "partial proposal of " + preview.staged.candidate.str() + " (" + preview.staged.candidateHash + "): " + selection +
                       "; preview " + preview.previewHash;
    if (!reason.empty()) text += ": " + reason;
    if (text.size() > ws::kMaxReasonBytes) {  // clip on a UTF-8 character boundary
        std::size_t n = ws::kMaxReasonBytes;
        while (n > 0 && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;
        text.resize(n);
    }
    return ws::saveCandidate(service, head.value(), "partial", preview.staged.merge.proposed, agentRole, text, selection, provider);
}

}  // namespace mg::orch
