// Selective acceptance (MG-508). Contract: specs/508-mg-508-selective-acceptance/contracts/selective-acceptance.md.
#include "midigenesis/orchestration/selective_acceptance.h"

#include <algorithm>
#include <limits>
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
        case DependencyKind::Overlap: return "overlap";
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

// ---- MG-3359: parts of several candidates accepted together ----

namespace {

struct Span {
    int from = 1, to = std::numeric_limits<int>::max();  // 1-based bars, both included
};
Span spanOf(const AcceptanceSelection& s) { return s.fromBar > 0 ? Span{s.fromBar, s.toBar} : Span{}; }

std::string barsText(int from, int to) {
    if (to == std::numeric_limits<int>::max()) return "bars " + std::to_string(from) + " to the end";
    return from == to ? "bar " + std::to_string(from) : "bars " + std::to_string(from) + "-" + std::to_string(to);
}

// The overlap of two parts, or "" (spec Clarifications: a shared bar on a shared track, or both chords / both sections in a
// shared bar; an empty track set means every track).
std::string overlapOf(const AcceptanceSelection& a, const AcceptanceSelection& b) {
    const Span x = spanOf(a), y = spanOf(b);
    const int from = std::max(x.from, y.from), to = std::min(x.to, y.to);
    if (from > to) return {};
    std::vector<std::string> what;
    if (a.tracks.empty() || b.tracks.empty()) {
        const auto& named = a.tracks.empty() ? b.tracks : a.tracks;
        if (named.empty()) {
            what.push_back("every track");
        } else {
            std::string t = "tracks";
            for (StableId id : named) t += " " + std::to_string(id);
            what.push_back(t);
        }
    } else {
        std::string t;
        for (StableId id : a.tracks)
            if (std::find(b.tracks.begin(), b.tracks.end(), id) != b.tracks.end()) t += " " + std::to_string(id);
        if (!t.empty()) what.push_back("tracks" + t);
    }
    if (a.chords && b.chords) what.push_back("chords");
    if (a.sections && b.sections) what.push_back("sections");
    if (what.empty()) return {};
    std::string out = barsText(from, to) + ":";
    for (std::size_t i = 0; i < what.size(); ++i) out += (i ? ", " : " ") + what[i];
    return out;
}

}  // namespace

bool CombinedPreview::safe() const {
    if (!problems.empty() || parts.empty()) return false;
    return std::all_of(parts.begin(), parts.end(), [](const SelectivePreview& p) { return p.safe(); });
}

std::string CombinedPreview::summary() const {
    std::string s = "Taking " + std::to_string(parts.size()) + " part(s) together into " + target + ":";
    for (std::size_t i = 0; i < parts.size(); ++i)
        s += " part " + std::to_string(i + 1) + " from candidate " + parts[i].staged.candidate.str() + " (" + selectionText(parts[i].selection) + ");";
    s += " Result: " + diff.summary();
    std::size_t open = problems.size();
    for (const auto& p : parts) open += p.problems.size();
    if (open == 0) return s + " Safe to accept.";
    s += " Not safe to accept:";
    for (std::size_t i = 0; i < parts.size(); ++i)
        for (const auto& p : parts[i].problems)
            s += " [part " + std::to_string(i + 1) + " " + std::string(dependencyKindName(p.kind)) + " " + p.identity + "] " + p.reason;
    for (const auto& p : problems) s += " [" + std::string(dependencyKindName(p.kind)) + " " + p.identity + "] " + p.reason;
    return s;
}

Result<CombinedPreview> previewCombined(ws::WorkspaceService& service, std::string_view target, const std::vector<AcceptancePart>& parts) {
    using R = Result<CombinedPreview>;
    if (parts.empty() || parts.size() > kMaxCombinedParts)
        return R::fail("cand.combined.parts", "a combined acceptance takes 1 to " + std::to_string(kMaxCombinedParts) + " parts");
    CombinedPreview out;
    out.target = std::string(target);
    for (const auto& p : parts) {
        auto one = previewSelection(service, target, p.candidate, p.candidateHash, p.selection);
        if (!one.ok()) return one.error();
        if (!out.parts.empty() && one->staged.merge.currentToken != out.parts.front().staged.merge.currentToken)
            return R::fail("ws.service.stale", "the branch " + out.target + " changed while the parts were previewed; preview again");
        out.parts.push_back(std::move(one).take());
    }
    const ws::StagedMerge& first = out.parts.front().staged.merge;
    out.currentToken = first.currentToken;
    out.targetId = first.target.id;
    for (std::size_t i = 0; i < parts.size(); ++i)
        for (std::size_t j = i + 1; j < parts.size(); ++j)
            if (auto shared = overlapOf(parts[i].selection, parts[j].selection); !shared.empty())
                out.problems.push_back({DependencyKind::Overlap, "parts " + std::to_string(i + 1) + "," + std::to_string(j + 1),
                                        "parts " + std::to_string(i + 1) + " and " + std::to_string(j + 1) + " both take " + shared +
                                            "; choose parts that do not overlap"});
    const ws::RevisionEnvelope& head = first.current;
    out.proposed = first.proposed;  // one part: exactly its preview (FR-006)
    for (std::size_t i = 1; i < out.parts.size(); ++i) {
        auto folded = ws::mergeEnvelopes(&head, out.proposed, out.parts[i].staged.merge.proposed, ws::MergeScope{});
        if (!folded.ok()) return folded.error();
        for (const auto& c : folded->conflicts)
            out.problems.push_back({DependencyKind::Conflict, "part " + std::to_string(i + 1) + " " + std::string(ws::mergeItemKindName(c.kind)) + ":" + c.identity,
                                    "part " + std::to_string(i + 1) + " and an earlier part disagree here (" + c.reason + ")"});
        out.proposed = std::move(folded->proposed);
    }
    out.previewHash = out.parts.size() == 1 ? out.parts.front().previewHash : ws::envelopeHash(out.proposed);
    out.diff = ws::diffEnvelopes(head, out.proposed);
    return out;
}

Result<ws::CommitResult> acceptCombined(ws::DocumentBridge& person, const CombinedPreview& preview, std::string_view confirmedHash,
                                        std::string label) {
    if (!preview.safe()) {
        std::string first = preview.problems.empty() ? std::string() : preview.problems.front().reason;
        std::size_t n = preview.problems.size();
        for (const auto& p : preview.parts) {
            n += p.problems.size();
            if (first.empty() && !p.problems.empty()) first = p.problems.front().reason;
        }
        return Error{"cand.partial.unsafe", std::to_string(n) + " problem(s) make this combined acceptance unsafe: " + first};
    }
    if (confirmedHash != preview.previewHash || ws::envelopeHash(preview.proposed) != preview.previewHash)
        return Error{"cand.partial.preview", "the result to accept is not the one that was previewed; preview again"};
    std::vector<ws::DocumentBridge::PartRecord> records;
    std::optional<ws::ProviderRef> provider = preview.parts.front().staged.provider;
    for (const auto& p : preview.parts) {
        records.push_back({p.staged.candidate, p.staged.candidateHash, selectionText(p.selection)});
        if (p.staged.provider != provider) provider.reset();  // credited only when every part has the same model label
    }
    return person.acceptCombined(preview.proposed, preview.currentToken, records, std::move(label) + "; preview " + preview.previewHash,
                                 preview.targetId, provider);
}

}  // namespace mg::orch
