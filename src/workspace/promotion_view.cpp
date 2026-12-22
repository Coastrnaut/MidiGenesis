// Promotion preview and note lineage (MG-2481). See include/midigenesis/workspace/promotion_view.h.
#include "midigenesis/workspace/promotion_view.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/json.h"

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

Result<PromotionPreview> previewPromotion(WorkspaceService& service, const PromotionRequest& request, const std::optional<std::string>& targetBranch) {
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
    }
    const VersionDiff d = diffEnvelopes(base.value().envelope, cand.value().envelope);
    out.notes = d.notes;
    out.otherChanges = nonNoteChanges(d);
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
