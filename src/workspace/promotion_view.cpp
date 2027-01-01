// Promotion preview and note lineage (MG-2481). See include/midigenesis/workspace/promotion_view.h.
#include "midigenesis/workspace/promotion_view.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxWalk = 100000;

std::string lowerAscii(std::string s) {
    for (auto& ch : s)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return s;
}

// The branch id an MG-388 candidate.promoted record names for this version, if any.
Result<std::optional<std::string>> promotedBranch(WorkspaceService& s, const RevisionId& candidate) {
    auto rd = s.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->eventsFor(candidate.str());
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.kind != kCandidatePromotedEvent) continue;
        auto j = Json::parse(e.payload);
        if (j.ok() && j.value()["branch"].isString()) return std::optional<std::string>(j.value()["branch"].asString());
    }
    return std::optional<std::string>();
}

std::size_t nonNoteChanges(const VersionDiff& d) {
    return d.tracks.size() + d.chords.size() + d.sections.size() + d.constraints.size() + d.locks.size() + (d.plan ? 1 : 0) + d.song.size();
}

// MG-3025: what one side of a merge did to a note since the common version.
NoteChange changeOf(const MergeValue& before, const MergeValue& after) {
    NoteChange c;
    c.before = before.note;
    c.after = after.note;
    c.note = before.note ? before.note->id : after.note ? after.note->id : 0;
    if (before.note) c.fromTrack = before.noteTrack;
    if (after.note) c.toTrack = after.noteTrack;
    if (!before.note) c.kind = DiffKind::Added;
    else if (!after.note) c.kind = DiffKind::Removed;
    else {
        c.fields = changedNoteFields(*before.note, before.noteTrack, *after.note, after.noteTrack);
        c.kind = before.note->start != after.note->start || before.noteTrack != after.noteTrack ? DiffKind::Moved : DiffKind::Modified;
    }
    return c;
}

std::string sideText(const NoteChange& c) {
    if (c.kind == DiffKind::Added || c.kind == DiffKind::Removed) return std::string(diffKindName(c.kind));
    std::string t;
    for (const auto& f : c.fields) t += (t.empty() ? "" : ", ") + f;
    return t.empty() ? "no field" : t;
}

std::string spanText(const std::optional<NoteSpan>& s) {
    return s ? formatPosition(s->position) + " len " + std::to_string(s->length) : "-";
}

// The conflicts of staging itself: a rule of the preview's own could promise what the promotion then refuses.
void compareWithTarget(WorkspaceService& service, const PromotionRequest& request, PromotionPreview& out) {
    auto staged = stagePromotion(service, *out.targetBranch, request.candidate, request.candidateHash, {}, {.checkHarmony = false});
    if (!staged.ok()) {
        if (staged.error().code == "ws.merge.nothing") out.targetCompared = true;
        else out.conflictsUnknown = staged.error().code;
        return;
    }
    const StagedMerge& merge = staged.value().merge;
    if (merge.currentRevision != *out.targetHead) {  // another writer stored a version since the head was read
        out.conflictsUnknown = "ws.service.stale";
        return;
    }
    out.targetCompared = true;
    out.mayBeIncomplete = !merge.earlierPartial.empty() || !merge.unclear.empty();
    for (const MergeConflict& c : merge.conflicts) {
        ConflictingEdit e{c.kind, c.identity, c.reason, std::nullopt, std::nullopt};
        if (c.kind == MergeItemKind::Note) {
            e.target = changeOf(c.base, c.current);
            e.candidate = changeOf(c.base, c.incoming);
        }
        out.conflicts.push_back(std::move(e));
    }
}

}  // namespace

std::string_view promotionStateName(PromotionState s) {
    switch (s) {
        case PromotionState::Ready: return "ready";
        case PromotionState::Stale: return "stale";
        case PromotionState::NotCandidate: return "not_candidate";
        case PromotionState::NameTaken: return "name_taken";
        case PromotionState::AlreadyPromoted: return "already_promoted";
    }
    return "stale";
}

std::string_view noteOriginName(NoteOrigin o) {
    switch (o) {
        case NoteOrigin::Base: return "base";
        case NoteOrigin::Candidate: return "candidate";
        case NoteOrigin::Later: return "later";
    }
    return "base";
}

std::size_t PromotionPreview::count(DiffKind k) const {
    return static_cast<std::size_t>(std::count_if(notes.begin(), notes.end(), [k](const NoteChange& c) { return c.kind == k; }));
}

std::string PromotionPreview::text() const {
    std::string t;
    switch (state) {
        case PromotionState::Ready: t = "Ready to promote; nothing changes until you promote it."; break;
        case PromotionState::Stale: t = "Stale: the stored content differs from the one you chose; refresh the candidate list."; break;
        case PromotionState::NotCandidate: t = "Not a candidate: this version was not proposed by an assistant."; break;
        case PromotionState::NameTaken: t = "Name taken: choose another name for the alternative."; break;
        case PromotionState::AlreadyPromoted: t = "Already promoted" + (promotedTo ? " as branch " + *promotedTo : std::string()) + "."; break;
    }
    t += " Candidate " + candidate.str() + (role.empty() ? std::string() : " by " + role) + " against version " + base.str() + ": " +
         std::to_string(count(DiffKind::Added)) + " added, " + std::to_string(count(DiffKind::Removed)) + " removed, " +
         std::to_string(count(DiffKind::Modified)) + " modified, " + std::to_string(count(DiffKind::Moved)) + " moved notes";
    if (otherChanges) t += "; " + std::to_string(otherChanges) + " other changes";
    t += deltaCurrent ? "." : " (not the content you chose).";
    if (targetHead) t += " Target " + *targetBranch + " is at version " + targetHead->str() + ".";
    return t;
}

std::string PromotionPreview::detailText() const {
    std::string t;
    const auto add = [&](const std::string& l) { t += (t.empty() ? "" : "\n") + l; };
    for (std::size_t i = 0; i < timing.size(); ++i) {
        const NoteTiming& n = timing[i];
        std::string l = "note " + std::to_string(n.note) + ": " + spanText(n.before) + " -> " + spanText(n.after);
        const auto& fields = notes[i].fields;
        if (n.before && n.after && n.before->position != n.after->position && std::find(fields.begin(), fields.end(), "start") == fields.end())
            l += " (same place; the bar count changed)";
        add(l);
    }
    for (const ConflictingEdit& c : conflicts) {
        std::string l = "conflict " + std::string(mergeItemKindName(c.kind)) + " " + c.identity + " (" + c.reason + ")";
        if (c.target && c.candidate) l += ": target " + sideText(*c.target) + "; candidate " + sideText(*c.candidate);
        add(l);
    }
    if (!conflictsUnknown.empty()) add("conflicts could not be checked (" + conflictsUnknown + ")");
    else if (!targetCompared) add("no target compared");
    else if (conflicts.empty()) add("no conflicting edits");
    return t;
}

namespace {
Result<PromotionPreview> preview(WorkspaceService& service, const PromotionRequest& request, const std::optional<std::string>& targetBranch,
                                 bool sinceSplit) {
    auto cand = service.snapshotAt(request.candidate);
    if (!cand.ok()) return cand.error();
    const RevisionRecord& c = cand.value().revision;
    PromotionPreview out;
    out.candidate = c.id;
    out.candidateHash = c.envelopeHash;
    out.chosenHash = request.candidateHash;
    out.author = c.author;
    if (c.author.rfind("agent:", 0) == 0) out.role = c.author.substr(6);
    auto base = c.parents.empty() ? cand : service.snapshotAt(c.parents.front().str());
    if (!base.ok()) return base.error();
    out.base = base.value().revision.id;
    out.baseHash = base.value().revision.envelopeHash;
    if (targetBranch) {
        auto th = service.snapshot(*targetBranch);
        if (!th.ok()) return th.error();
        out.targetBranch = *targetBranch;
        out.targetHead = th.value().revision.id;
        out.targetHash = th.value().revision.envelopeHash;
        if (sinceSplit) {  // MG-5379
            auto graph = service.graph();
            if (!graph.ok()) return graph.error();
            const auto shared = graph.value().nearestCommonAncestor(*out.targetHead, c.id);
            if (shared && *shared != c.id && *shared != out.base) {
                base = service.snapshotAt(shared->str());
                if (!base.ok()) return base.error();
                out.base = *shared;
                out.baseHash = base.value().revision.envelopeHash;
            }
        }
    }
    const VersionDiff d = diffEnvelopes(base.value().envelope, cand.value().envelope);
    out.notes = d.notes;
    out.otherChanges = nonNoteChanges(d);
    const auto span = [](const Snapshot& version, const std::optional<Note>& n) -> std::optional<NoteSpan> {
        if (!n) return std::nullopt;
        return NoteSpan{version.envelope.score.timeMap.positionAt(n->start), n->duration};
    };
    for (const NoteChange& n : out.notes) out.timing.push_back({n.note, span(base.value(), n.before), span(cand.value(), n.after)});
    if (targetBranch) compareWithTarget(service, request, out);
    auto promoted = promotedBranch(service, c.id);
    if (!promoted.ok()) return promoted.error();
    bool nameTaken = false;
    if (!request.alternativeName.empty()) {
        auto all = service.branches();
        if (!all.ok()) return all.error();
        const std::string key = lowerAscii(request.alternativeName);
        for (const auto& b : all.value()) nameTaken = nameTaken || lowerAscii(b.name) == key;
    }
    if (out.role.empty()) out.state = PromotionState::NotCandidate;
    else if (c.envelopeHash != request.candidateHash) out.state = PromotionState::Stale;
    else if (promoted.value()) out.state = PromotionState::AlreadyPromoted;
    else if (nameTaken) out.state = PromotionState::NameTaken;
    else out.state = PromotionState::Ready;
    out.deltaCurrent = out.state != PromotionState::Stale;
    if (out.state == PromotionState::AlreadyPromoted) out.promotedTo = promoted.value();
    return out;
}

}  // namespace

Result<PromotionPreview> previewPromotion(WorkspaceService& service, const PromotionRequest& request, const std::optional<std::string>& targetBranch) {
    return preview(service, request, targetBranch, false);
}

Result<PromotionPreview> previewWholeDraft(WorkspaceService& service, const PromotionRequest& request, const std::string& targetBranch) {
    return preview(service, request, targetBranch, true);
}

Result<PromotionLineage> promotionLineage(WorkspaceService& service, std::string_view alternativeBranch) {
    using R = Result<PromotionLineage>;
    auto head = service.snapshot(alternativeBranch);
    if (!head.ok()) return head.error();
    const BranchRecord& br = head.value().branch;
    if (br.kind != BranchKind::Alternative || !br.forkedFrom) return R::fail("ws.promote.lineage", "branch " + br.name + " is not a promoted alternative");
    auto promoted = promotedBranch(service, *br.forkedFrom);
    if (!promoted.ok()) return promoted.error();
    if (!promoted.value() || *promoted.value() != br.id.str())
        return R::fail("ws.promote.lineage", "branch " + br.name + " was not made by promoting a candidate");
    auto cand = service.snapshotAt(br.forkedFrom->str());
    if (!cand.ok()) return cand.error();
    const RevisionRecord& c = cand.value().revision;
    auto base = c.parents.empty() ? cand : service.snapshotAt(c.parents.front().str());
    if (!base.ok()) return base.error();
    PromotionLineage out;
    out.branch = br.name;
    out.candidate = c.id;
    out.base = base.value().revision.id;
    out.head = head.value().revision.id;
    std::map<StableId, NoteChange> byCandidate;
    for (const auto& n : diffEnvelopes(base.value().envelope, cand.value().envelope).notes) {
        if (n.kind == DiffKind::Removed) out.removed.push_back(n.note);
        else byCandidate[n.note] = n;
    }
    std::sort(out.removed.begin(), out.removed.end());
    // Later edits: the alternative's first-parent line from its head back to the candidate (exclusive), newest first.
    std::map<StableId, std::pair<RevisionId, std::vector<std::string>>> later;
    Snapshot cur = head.value();
    for (std::size_t n = 0; cur.revision.id != c.id && n < kMaxWalk; ++n) {
        if (cur.revision.parents.empty()) break;
        auto parent = service.snapshotAt(cur.revision.parents.front().str());
        if (!parent.ok()) return parent.error();
        for (const auto& ch : diffEnvelopes(parent.value().envelope, cur.envelope).notes)
            if (!later.count(ch.note)) later[ch.note] = {cur.revision.id, ch.fields};
        cur = std::move(parent).take();
    }
    for (const auto& t : head.value().envelope.score.tracks)
        for (const auto& note : t.notes) {
            LineageEntry e;
            e.note = note.id;
            e.track = t.id;
            const auto cd = byCandidate.find(note.id);
            if (auto l = later.find(note.id); l != later.end()) {
                e.origin = NoteOrigin::Later;
                e.revision = l->second.first;
                e.fields = l->second.second;
                e.alsoCandidate = cd != byCandidate.end();
            } else if (cd != byCandidate.end()) {
                e.origin = NoteOrigin::Candidate;
                e.revision = c.id;
                e.fields = cd->second.fields;
            } else {
                e.origin = NoteOrigin::Base;
                e.revision = out.base;
            }
            out.entries.push_back(std::move(e));
        }
    std::sort(out.entries.begin(), out.entries.end(), [](const LineageEntry& a, const LineageEntry& b) { return a.note < b.note; });
    return out;
}

}  // namespace mg::ws
