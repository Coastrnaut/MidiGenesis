// Proposal review guard (MG-1581). See include/midigenesis/orchestration/proposal_review.h.
#include "midigenesis/orchestration/proposal_review.h"

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/state.h"

namespace mg::orch {

namespace {

int barOfTick(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

const Note* noteById(const Composition& c, StableId id, const Track** track = nullptr) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) {
                if (track) *track = &t;
                return &n;
            }
    return nullptr;
}

std::string barsList(const std::vector<int>& bars) {
    std::string s = bars.size() == 1 ? "bar " : "bars ";
    for (std::size_t i = 0; i < bars.size(); ++i) s += (i ? ", " : "") + std::to_string(bars[i]);
    return s;
}

std::string reasonsText(const std::vector<ConflictReason>& rs) {
    std::string s;
    for (const auto& r : rs) s += (s.empty() ? "" : ", ") + r.kind + " " + r.detail;
    return s;
}

std::string actorName(const ws::Actor& a) { return a.kind == ws::ActorKind::User ? "user" : a.kind == ws::ActorKind::Agent ? "agent:" + a.role : "system"; }

// The proposal applied alone to `base` and checked against `head` (MG-365): empty = usable.
std::vector<ConflictReason> replay(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& head, const NotePatch& op) {
    const IngestResult onBase = checkNotePatch(base.score, IngestScope::song("review"), op);
    if (!onBase.ok() || !onBase.candidate) return {ConflictReason{"recheck", onBase.issues.empty() ? "ingest" : onBase.issues.front().code}};
    ws::RevisionEnvelope cand = base;
    cand.score = *onBase.candidate;
    auto reasons = conflictsBetween(base, cand, ReadSet{}, head);
    if (!reasons.empty()) return reasons;
    const IngestResult onHead = checkNotePatch(head.score, IngestScope::song("review"), op);
    if (!onHead.ok()) return {ConflictReason{"recheck", onHead.issues.empty() ? "ingest" : onHead.issues.front().code}};
    return {};
}

// Commits `patch` on the branch head as `caller`, with `record` written in the same transaction.
Result<ws::CommitResult> commitPatch(ws::WorkspaceService& service, ws::IdGenerator& ids, std::string_view branch, const NotePatch& patch,
                                     const ws::Actor& caller, std::string reason, const char* kind, const Json& record, ws::UtcTime at) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    const IngestResult check = checkNotePatch(head.value().envelope.score, IngestScope::song("review"), patch);
    if (!check.ok() || !check.candidate) {
        const std::string first = check.issues.empty() ? "the change is not valid" : check.issues.front().code + " " + check.issues.front().message;
        return Result<ws::CommitResult>::fail("review.revalidate", "the change does not pass the checks on the current version: " + first);
    }
    auto eventId = ids.next<ws::IdKind::Event>();
    if (!eventId.ok()) return eventId.error();
    ws::ChangeRequest r;
    r.branch = std::string(branch);
    r.baseToken = head.value().token.str();
    r.proposed = head.value().envelope;
    r.proposed.score = *check.candidate;
    r.proposed.locks = lockSummaryOf(r.proposed.score);
    r.kind = ws::ChangeKind::ManualEdit;
    if (reason.size() > 2000) reason.resize(2000);
    r.reason = std::move(reason);
    const std::string subject = service.info().id.str();
    const std::string payload = record.dump();
    const ws::EventId id = eventId.value();
    r.alsoInTransaction = [id, kind, subject, payload, at](ws::StoreTransaction& tx, const ws::RevisionId& revision) {
        Json p = Json::parse(payload).value();
        p["revision"] = Json(revision.str());
        return tx.appendEvent(ws::EventRecord{id, kind, subject, p.dump(), at});
    };
    return service.commit(r, caller);
}

}  // namespace

ClashSplit splitClashingProposal(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& head, const NotePatch& proposal) {
    ClashSplit out;
    out.sourceHash = notePatchHash(proposal);
    std::set<int> bars;
    auto handle = [&](const NotePatch& op, const std::string& what, std::vector<int> opBars, auto keep) {
        const auto reasons = replay(base, head, op);
        if (reasons.empty()) {
            keep(out.usable);
            return;
        }
        keep(out.clashing);
        for (int b : opBars) bars.insert(b);
        out.reasons.push_back(what + ": " + reasonsText(reasons));
    };
    for (const auto& a : proposal.add) {
        NotePatch op;
        op.add = {a};
        const int bar = barOfTick(base.score, a.start);
        handle(op, "add " + a.track + " bar " + std::to_string(bar), {bar}, [&](NotePatch& p) { p.add.push_back(a); });
    }
    for (StableId id : proposal.remove) {
        NotePatch op;
        op.remove = {id};
        const Track* t = nullptr;
        const Note* n = noteById(base.score, id, &t);
        std::vector<int> b;
        if (n) b.push_back(barOfTick(base.score, n->start));
        handle(op, "remove note " + std::to_string(id) + (t ? " on " + t->name : ""), b, [&](NotePatch& p) { p.remove.push_back(id); });
    }
    for (const auto& m : proposal.modify) {
        NotePatch op;
        op.modify = {m};
        const Track* t = nullptr;
        const Note* n = noteById(base.score, m.id, &t);
        std::vector<int> b;
        if (n) b.push_back(barOfTick(base.score, n->start));
        if (m.start) b.push_back(barOfTick(base.score, *m.start));
        handle(op, "change note " + std::to_string(m.id) + (t ? " on " + t->name : ""), b, [&](NotePatch& p) { p.modify.push_back(m); });
    }
    out.clashBars.assign(bars.begin(), bars.end());
    if (!out.clashing.empty())
        out.message = barsList(out.clashBars) + (out.clashBars.size() == 1 ? " clashes" : " clash") +
                      " with changes made since the proposal; " + std::to_string(out.clashing.size()) + " part(s) stay pending";
    return out;
}

Result<PartialAccept> acceptNonClashingParts(ws::WorkspaceService& service, ws::IdGenerator& ids, std::string_view branch,
                                             const ws::RevisionEnvelope& base, const NotePatch& proposal, const ws::Actor& caller,
                                             ws::UtcTime at) {
    using R = Result<PartialAccept>;
    if (proposal.empty()) return R::fail("review.empty", "the proposal changes nothing");
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    PartialAccept out;
    out.split = splitClashingProposal(base, head.value().envelope, proposal);
    if (out.split.usable.empty()) return R::fail("review.all_clash", "nothing was applied: " + out.split.message);
    out.appliedHash = notePatchHash(out.split.usable);
    Json rec = Json::object();
    rec["schema"] = Json(kProposalPartialSchema);
    rec["source"] = Json(out.split.sourceHash);
    rec["applied"] = Json(out.appliedHash);
    rec["pending"] = notePatchToJson(out.split.clashing);
    JsonArray bars;
    for (int b : out.split.clashBars) bars.emplace_back(static_cast<std::int64_t>(b));
    rec["clashBars"] = Json(std::move(bars));
    rec["actor"] = Json(actorName(caller));
    std::string reason = "accepted " + std::to_string(out.split.usable.size()) + " of " + std::to_string(proposal.size()) + " proposal parts";
    if (!out.split.message.empty()) reason += "; " + out.split.message;
    auto c = commitPatch(service, ids, branch, out.split.usable, caller, reason, kProposalPartialEvent, rec, at);
    if (!c.ok()) return c.error();
    out.commit = c.value();
    return out;
}

std::vector<CellConflict> roleEditConflicts(const ws::RevisionEnvelope& base, const std::vector<ConcurrentProposal>& proposals,
                                            const IngestScope& scope) {
    std::vector<CellConflict> out;
    for (const auto& d : mergeWithReads(base, proposals, scope))
        if (!d.kept && !d.conflictsWith.empty()) out.push_back(CellConflict{d.conflictsWith, d.id, d.reasons});
    return out;
}

Result<RoleEditChoice> chooseRoleEdit(ws::WorkspaceService& service, ws::IdGenerator& ids, std::string_view branch,
                                      const CellConflict& conflict, const std::vector<ConcurrentProposal>& proposals,
                                      std::string_view chosen, const ws::Actor& caller, ws::UtcTime at) {
    using R = Result<RoleEditChoice>;
    if (chosen != conflict.first && chosen != conflict.second)
        return R::fail("review.unknown_edit", "'" + std::string(chosen) + "' is not one of the conflicting edits (" + conflict.first + ", " + conflict.second + ")");
    const std::string declined = chosen == conflict.first ? conflict.second : conflict.first;
    auto find = [&](const std::string& id) -> const ConcurrentProposal* {
        for (const auto& p : proposals)
            if (p.id == id) return &p;
        return nullptr;
    };
    const ConcurrentProposal* win = find(std::string(chosen));
    const ConcurrentProposal* lose = find(declined);
    if (!win || !lose) return R::fail("review.unknown_edit", "the conflicting edits are not among the proposals");
    RoleEditChoice out;
    out.chosen = win->id;
    out.declined = lose->id;
    out.declinedHash = notePatchHash(lose->patch);
    Json rec = Json::object();
    rec["schema"] = Json(kProposalDeclinedSchema);
    rec["chosen"] = Json(out.chosen);
    rec["chosenHash"] = Json(notePatchHash(win->patch));
    rec["declined"] = Json(out.declined);
    rec["declinedHash"] = Json(out.declinedHash);
    JsonArray reasons;
    for (const auto& r : conflict.reasons) reasons.emplace_back(r.kind + " " + r.detail);
    rec["reasons"] = Json(std::move(reasons));
    rec["actor"] = Json(actorName(caller));
    auto c = commitPatch(service, ids, branch, win->patch, caller, "chose " + out.chosen + " over " + out.declined + " (" + reasonsText(conflict.reasons) + ")",
                         kProposalDeclinedEvent, rec, at);
    if (!c.ok()) return c.error();
    out.commit = c.value();
    return out;
}

}  // namespace mg::orch
