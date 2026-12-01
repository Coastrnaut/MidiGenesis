// Workspace service (MG-322). See include/midigenesis/workspace/service.h and
// specs/322-mg-322-workspace-service-api/contracts/service-api.md.
#include "midigenesis/workspace/service.h"

#include "midigenesis/core/region_locks.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/schema.h"

#ifndef MIDIGENESIS_VERSION
#define MIDIGENESIS_VERSION "0.0.0"
#endif

namespace mg::ws {

namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

bool hasControl(std::string_view s) {
    return std::any_of(s.begin(), s.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7f; });
}

Status checkActor(const Actor& a) {
    if (a.kind == ActorKind::Agent) {
        if (a.role.empty() || a.role.size() > 24 ||
            !std::all_of(a.role.begin(), a.role.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
            }))
            return Status::fail("ws.service.text", "agent role must be 1..24 characters [a-z0-9_-]");
    }
    return okStatus();
}

bool isRestoreKind(ChangeKind k) { return k == ChangeKind::Restore || k == ChangeKind::Undo || k == ChangeKind::Redo; }

RevisionToken tokenOf(const RevisionRecord& r) { return RevisionToken{r.sequence, r.envelopeHash}; }

Result<BranchRecord> findBranch(StoreReader& rd, std::string_view nameOrId) {
    auto all = rd.branches();
    if (!all.ok()) return all.error();
    for (const auto& b : all.value())
        if (b.name == nameOrId || b.id.str() == nameOrId) return b;
    return fail<BranchRecord>("ws.service.branch", "no branch named '" + std::string(nameOrId) + "'");
}

Result<RevisionRecord> findRevision(StoreReader& rd, const RevisionId& id) {
    auto r = rd.revision(id);
    if (!r.ok()) return r.error();
    if (!r.value()) return fail<RevisionRecord>("ws.service.revision", "no revision " + id.str());
    return *r.value();
}

Result<RevisionRecord> headOf(StoreReader& rd, const BranchRecord& b) {
    if (!b.head) return fail<RevisionRecord>("ws.service.revision", "branch '" + b.name + "' has no head");
    return findRevision(rd, *b.head);
}

// Verified decode of a stored version; a damaged component is reported as the blob error that found it.
Result<RevisionEnvelope> loadEnvelope(StoreReader& rd, const RevisionRecord& r) {
    const BlobStore& blobs = rd.blobs();
    std::optional<Error> blobError;
    auto bytes = blobs.get(r.envelopeHash, BlobKind::Envelope);
    if (!bytes.ok()) return bytes.error();
    auto env = decodeEnvelope(bytes.value(), [&](const std::string& h) -> std::optional<std::string> {
        auto g = blobs.get(h);
        if (g.ok()) return g.value();
        if (!blobError) blobError = g.error();
        return std::nullopt;
    });
    if (!env.ok() && blobError) return *blobError;
    return env;
}

std::string eventPayload(const Actor& a, std::initializer_list<std::pair<const char*, Json>> fields) {
    Json j = Json::object();
    j["actor"] = a.label();
    for (const auto& [k, v] : fields) j[k] = v;
    return j.dump();
}

// Lock-item keys ("track:X", "note:N", "chord:I", "section:L") of a summary, in orch::lockViolations notation.
std::set<std::string> lockKeys(const orch::LockSummary& l) {
    std::set<std::string> out;
    for (const auto& t : l.tracks) out.insert("track:" + t);
    for (auto n : l.notes) out.insert("note:" + std::to_string(n));
    for (auto c : l.chords) out.insert("chord:" + std::to_string(c));
    for (const auto& s : l.sections) out.insert("section:" + s);
    for (const auto& r : l.regions) out.insert("region:" + r);  // MG-443
    return out;
}

Result<RevisionId> parseRevision(std::string_view text) { return RevisionId::parse(text); }

std::string_view actorKindName(ActorKind k) {
    switch (k) {
        case ActorKind::User: return "user";
        case ActorKind::Agent: return "agent";
        case ActorKind::System: return "system";
    }
    return "user";
}

bool startsWithKeyPrefix(std::string_view s) {
    return s.size() >= 3 && (s[0] == 's' || s[0] == 'S') && (s[1] == 'k' || s[1] == 'K') && s[2] == '-';
}

}  // namespace

std::string Actor::label() const {
    switch (kind) {
        case ActorKind::User: return "user";
        case ActorKind::Agent: return "agent:" + role;
        case ActorKind::System: return "system";
    }
    return "user";
}

std::string_view changeKindName(ChangeKind k) {
    switch (k) {
        case ChangeKind::ManualEdit: return "manual_edit";
        case ChangeKind::LockChange: return "lock_change";
        case ChangeKind::MglCompile: return "mgl_compile";
        case ChangeKind::Undo: return "undo";
        case ChangeKind::Redo: return "redo";
        case ChangeKind::Restore: return "restore";
        case ChangeKind::AgentPatch: return "agent_patch";
        case ChangeKind::Merge: return "merge";
        case ChangeKind::Approval: return "approval";
        case ChangeKind::Constraints: return "constraints";
    }
    return "manual_edit";
}

std::optional<ChangeKind> changeKindFromName(std::string_view name) {
    for (ChangeKind k : {ChangeKind::ManualEdit, ChangeKind::LockChange, ChangeKind::MglCompile, ChangeKind::Undo, ChangeKind::Redo,
                         ChangeKind::Restore, ChangeKind::AgentPatch, ChangeKind::Merge, ChangeKind::Approval, ChangeKind::Constraints})
        if (changeKindName(k) == name) return k;
    return std::nullopt;
}

Status validateProviderRef(const ProviderRef& p) {
    auto bad = [](std::string m) { return Status::fail("ws.service.provider", std::move(m)); };
    if (p.profile.empty() || p.profile.size() > kMaxProviderProfileBytes) return bad("provider profile must be 1..64 characters");
    for (char c : p.profile)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-'))
            return bad("provider profile allows letters, digits and . _ : - only");
    if (p.model.empty() || p.model.size() > kMaxProviderModelBytes) return bad("model label must be 1..128 characters");
    for (char c : p.model) {
        const auto u = static_cast<unsigned char>(c);
        if (u <= 0x20 || u >= 0x7f || c == '@' || c == '\\') return bad("model label allows printable ASCII without spaces, @ or backslash");
    }
    if (startsWithKeyPrefix(p.profile) || startsWithKeyPrefix(p.model)) return bad("provider labels must not look like keys");
    return okStatus();
}

struct WorkspaceService::Prepared {
    BranchRecord branch;
    RevisionRecord head;
    EncodedEnvelope encoded;
    bool noop = false;
};

UtcTime WorkspaceService::now() const { return clock_ ? clock_() : utcNow(); }

Result<WorkspaceService> WorkspaceService::create(WorkspaceStore& store, std::string title, IdGenerator& ids, Clock clock) {
    if (store.readOnly()) return fail<WorkspaceService>("ws.service.read_only", "workspace storage is read-only");
    auto identity = newProjectIdentity(ids, std::move(title));
    if (!identity.ok()) return identity.error();
    const UtcTime t = clock ? clock() : utcNow();
    WorkspaceRecord info{identity->id, identity->title, t, kSchemaVersion, MIDIGENESIS_VERSION};
    auto initial = envelopeFromScore(Composition{});
    if (!initial.ok()) return initial.error();
    auto enc = encodeEnvelope(initial.value());
    if (!enc.ok()) return enc.error();
    auto branchId = ids.next<IdKind::Branch>();
    auto revId = ids.next<IdKind::Revision>();
    auto evtId = ids.next<IdKind::Event>();
    if (!branchId.ok()) return branchId.error();
    if (!revId.ok()) return revId.error();
    if (!evtId.ok()) return evtId.error();

    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto existing = w.workspace();
    if (!existing.ok()) return existing.error();
    if (existing.value()) return fail<WorkspaceService>("ws.service.exists", "storage already holds workspace " + existing.value()->id.str());
    if (auto s = w.insertWorkspace(info); !s.ok()) return s.error();
    for (const auto& b : enc->all())
        if (auto p = w.writeBlobs().put(b.kind, b.bytes); !p.ok()) return p.error();
    BranchRecord main{branchId.value(), "main", BranchKind::Main, std::nullopt, std::nullopt, false, t};
    if (auto s = w.insertBranch(main); !s.ok()) return s.error();
    RevisionRecord root;
    root.id = revId.value();
    root.sequence = 1;
    root.branch = main.id;
    root.envelopeHash = enc->envelope.hash;
    root.scoreHash = enc->score.hash;
    root.planState = PlanState::None;
    root.constraintHash = enc->constraints.hash;
    root.lockHash = enc->locks.hash;
    root.author = Actor::system().label();
    root.reason = "workspace created";
    root.createdAt = t;
    if (auto s = w.insertRevision(root); !s.ok()) return s.error();
    if (auto s = w.setBranchHead(main.id, root.id); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "workspace.created", info.id.str(),
                   eventPayload(Actor::system(), {{"revision", Json(root.id.str())}, {"branch", Json(main.id.str())}}), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return WorkspaceService(store, ids, std::move(clock), std::move(info));
}

Result<WorkspaceService> WorkspaceService::open(WorkspaceStore& store, IdGenerator& ids, Clock clock) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto w = rd.value()->workspace();
    if (!w.ok()) return w.error();
    if (!w.value()) return fail<WorkspaceService>("ws.service.no_workspace", "storage holds no workspace");
    if (w.value()->schemaVersion > kSchemaVersion)
        return fail<WorkspaceService>("ws.schema.newer", "workspace was written by a newer MidiGenesis (schema " +
                                                             std::to_string(w.value()->schemaVersion) + ")");
    return WorkspaceService(store, ids, std::move(clock), *w.value());
}

Result<std::vector<BranchRecord>> WorkspaceService::branches() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->branches();
}

Result<Snapshot> WorkspaceService::snapshot(std::string_view branch) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    auto head = headOf(*rd.value(), b.value());
    if (!head.ok()) return head.error();
    auto env = loadEnvelope(*rd.value(), head.value());
    if (!env.ok()) return env.error();
    return Snapshot{info_.id, b.value(), head.value(), tokenOf(head.value()), std::move(env).take()};
}

Result<Snapshot> WorkspaceService::snapshotAt(std::string_view revision) {
    auto id = parseRevision(revision);
    if (!id.ok()) return id.error();
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto r = findRevision(*rd.value(), id.value());
    if (!r.ok()) return r.error();
    auto all = rd.value()->branches();
    if (!all.ok()) return all.error();
    BranchRecord owner;
    for (const auto& b : all.value())
        if (b.id == r->branch) owner = b;
    auto env = loadEnvelope(*rd.value(), r.value());
    if (!env.ok()) return env.error();
    return Snapshot{info_.id, owner, r.value(), tokenOf(r.value()), std::move(env).take()};
}

Result<WorkspaceService::Prepared> WorkspaceService::prepare(StoreReader& rd, const ChangeRequest& req, const Actor& caller) {
    using R = Result<Prepared>;
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (req.reason.size() > kMaxReasonBytes || req.scope.size() > kMaxScopeBytes)
        return R::fail("ws.service.text", "reason and scope are limited to 2000 bytes");
    const bool agent = caller.kind == ActorKind::Agent;
    if (agent != (req.kind == ChangeKind::AgentPatch))
        return R::fail("ws.service.not_permitted", agent ? "an agent may only submit agent_patch changes"
                                                         : "agent_patch changes come only from agents");
    if (req.kind == ChangeKind::Approval && caller.kind != ActorKind::User)
        return R::fail("ws.service.not_permitted", "only the person can approve");
    // MG-338: a decision recorded with the version it produced.
    if (req.decision) {
        const DecisionInput& d = *req.decision;
        if (d.kind == DecisionKind::Reject)
            return R::fail("ws.service.decision", "a rejection creates no version and is not recorded on the commit path");
        if (d.rationale.size() > kMaxReasonBytes) return R::fail("ws.service.decision", "decision rationale is limited to 2000 bytes");
        if (d.proposal && (d.kind != DecisionKind::Approve || (req.kind != ChangeKind::Approval && req.kind != ChangeKind::Merge)))
            return R::fail("ws.service.decision", "only an approve decision of an approval or merge may name a proposal");
        if ((d.kind == DecisionKind::Approve || d.kind == DecisionKind::Promote || d.kind == DecisionKind::Lock) && caller.kind != ActorKind::User)
            return R::fail("ws.service.not_permitted", "only the person can approve, promote or lock");
    }
    if (req.kind == ChangeKind::Merge) {
        if (req.mergeParents.empty() || req.mergeParents.size() > kMaxMergeParents)
            return R::fail("ws.service.merge", "a merge names 1..7 additional parents");
        std::set<RevisionId> seen(req.mergeParents.begin(), req.mergeParents.end());
        if (seen.size() != req.mergeParents.size()) return R::fail("ws.service.merge", "merge parents must be distinct");
    } else if (!req.mergeParents.empty()) {
        return R::fail("ws.service.merge", "additional parents are only allowed for kind merge");
    }
    if (req.provider) {
        if (req.kind != ChangeKind::AgentPatch && req.kind != ChangeKind::Approval)
            return R::fail("ws.service.provider", "provider details are recorded only for agent proposals and approvals");
        if (auto s = validateProviderRef(*req.provider); !s.ok()) return s.error();
    }
    if (req.restoreTarget && !isRestoreKind(req.kind))
        return R::fail("ws.service.restore", "a restored target is only recorded for restore, undo and redo");
    auto encoded = encodeEnvelope(req.proposed);  // validates the envelope invariants
    if (!encoded.ok()) return encoded.error();

    auto branch = findBranch(rd, req.branch);
    if (!branch.ok()) return branch.error();
    if (agent && branch->kind == BranchKind::Main)
        return R::fail("ws.service.not_permitted", "an agent may not change the main branch; propose on a draft branch");
    auto head = headOf(rd, branch.value());
    if (!head.ok()) return head.error();
    const std::string current = tokenOf(head.value()).str();
    if (req.baseToken != current)
        return R::fail("ws.service.stale", "change was prepared against " + req.baseToken + " but branch '" + branch->name +
                                               "' is at " + current + "; prepare it again");
    auto base = loadEnvelope(rd, head.value());
    if (!base.ok()) return base.error();
    if (req.decision && req.decision->proposal) {
        auto prop = rd.proposal(*req.decision->proposal);
        if (!prop.ok()) return prop.error();
        if (!prop.value()) return R::fail("ws.service.proposal", "no proposal " + req.decision->proposal->str());
        if (prop.value()->status != ProposalStatus::Pending)
            return R::fail("ws.service.proposal", "proposal " + prop.value()->id.str() + " is " +
                                                      std::string(proposalStatusName(prop.value()->status)) + ", not pending");
    }

    // Locks: only a person's explicit lock change (or undo/redo/restore of one) may change the lock summary; locked
    // material that stays locked must be unchanged.
    const auto before = lockKeys(base->locks);
    const auto after = lockKeys(req.proposed.locks);
    std::vector<std::string> exempt;
    if (before != after) {
        if (caller.kind != ActorKind::User)
            return R::fail("ws.service.not_permitted", "only the person can lock or unlock material");
        if (req.kind != ChangeKind::LockChange && !isRestoreKind(req.kind))
            return R::fail("ws.service.locked", "lock changes need kind lock_change");
        for (const auto& k : before)
            if (!after.count(k)) exempt.push_back(k);
    }
    if (auto v = orch::lockViolations(base->score, req.proposed.score, exempt); !v.empty()) {
        // MG-443: region locks are named with the person's reason.
        return R::fail("ws.service.locked", "change alters locked material: " + describeLockViolations(base->score, v));
    }
    for (const auto& p : req.mergeParents) {
        if (p == head->id) return R::fail("ws.service.merge", "the branch head is already the first parent");
        auto r = rd.revision(p);
        if (!r.ok()) return r.error();
        if (!r.value()) return R::fail("ws.service.merge", "merge parent " + p.str() + " does not exist");
    }
    if (req.restoreTarget) {
        auto t = rd.revision(*req.restoreTarget);
        if (!t.ok()) return t.error();
        if (!t.value()) return R::fail("ws.service.revision", "no revision " + req.restoreTarget->str());
        if (t.value()->envelopeHash != encoded->envelope.hash)
            return R::fail("ws.service.restore", "the proposed content differs from the restored version");
    }
    Prepared out{branch.value(), head.value(), std::move(encoded).take(), false};
    out.noop = out.encoded.envelope.hash == out.head.envelopeHash;
    return out;
}

Result<StagedChange> WorkspaceService::stage(const ChangeRequest& request, const Actor& caller) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto p = prepare(*rd.value(), request, caller);
    if (!p.ok()) return p.error();
    return StagedChange{p->branch, p->head.id, tokenOf(p->head), p->encoded.envelope.hash, p->noop, request.kind};
}

Result<CommitResult> WorkspaceService::commit(const ChangeRequest& request, const Actor& caller) {
    using R = Result<CommitResult>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    auto revId = ids_->next<IdKind::Revision>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!revId.ok()) return revId.error();
    if (!evtId.ok()) return evtId.error();
    std::optional<DecisionId> decId;
    if (request.decision) {
        auto d = ids_->next<IdKind::Decision>();
        if (!d.ok()) return d.error();
        decId = d.value();
    }
    auto tx = store_->write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return R::fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    auto& w = *tx.value();
    // Compare-and-commit: the head is re-read inside the single write transaction.
    auto p = prepare(w, request, caller);
    if (!p.ok()) return p.error();
    if (p->noop && !isRestoreKind(request.kind) && request.kind != ChangeKind::Merge)
        return R::fail("ws.service.noop", "the change does not alter the version");
    for (const auto& b : p->encoded.all())
        if (auto put = w.writeBlobs().put(b.kind, b.bytes); !put.ok()) return put.error();
    auto seq = w.maxSequence();
    if (!seq.ok()) return seq.error();
    const UtcTime t = now();
    RevisionRecord r;
    r.id = revId.value();
    r.sequence = seq.value() + 1;
    r.branch = p->branch.id;
    r.envelopeHash = p->encoded.envelope.hash;
    r.scoreHash = p->encoded.score.hash;
    r.planState = request.proposed.planState;
    if (p->encoded.plan) r.planHash = p->encoded.plan->hash;
    r.constraintHash = p->encoded.constraints.hash;
    r.lockHash = p->encoded.locks.hash;
    r.author = caller.label();
    r.reason = request.reason;
    r.scope = request.scope;
    r.createdAt = t;
    r.parents.push_back(p->head.id);
    for (const auto& m : request.mergeParents) r.parents.push_back(m);
    if (auto s = w.insertRevision(r); !s.ok()) return s.error();
    if (auto s = w.setBranchHead(p->branch.id, r.id); !s.ok()) return s.error();
    // MG-338: the decision and the proposal approval belong to the same transaction as the version.
    if (request.decision) {
        const DecisionInput& d = *request.decision;
        DecisionRecord rec{*decId, d.kind, d.proposal, p->head.id, r.id, caller.label(), d.rationale, t};
        if (auto s = w.insertDecision(rec); !s.ok()) return s.error();
        if (d.proposal)
            if (auto s = w.setProposalStatus(*d.proposal, ProposalStatus::Pending, ProposalStatus::Approved, t); !s.ok()) return s.error();
    }
    // MG-378 metadata, recorded with the version in the same transaction.
    Json merged = Json::array();
    for (const auto& m : request.mergeParents) merged.push(Json(m.str()));
    Json provider;
    if (request.provider) {
        provider = Json::object();
        provider["profile"] = Json(request.provider->profile);
        provider["model"] = Json(request.provider->model);
    }
    std::string payload = eventPayload(caller, {{"branch", Json(p->branch.id.str())},
                                                {"kind", Json(std::string(changeKindName(request.kind)))},
                                                {"revision", Json(r.id.str())},
                                                {"sequence", Json(r.sequence)},
                                                {"meta", Json(1)},
                                                {"author_type", Json(std::string(actorKindName(caller.kind)))},
                                                {"role", Json(caller.kind == ActorKind::Agent ? caller.role : std::string())},
                                                {"base_revision", Json(p->head.id.str())},
                                                {"base_hash", Json(p->head.envelopeHash)},
                                                {"result_hash", Json(r.envelopeHash)},
                                                {"merge_parents", merged},
                                                {"target", request.restoreTarget ? Json(request.restoreTarget->str()) : Json()},
                                                {"provider", provider}});
    if (decId) {  // only commits that carry a decision name it (existing payloads unchanged)
        Json j = Json::parse(payload).value();
        j["decision"] = decId->str();
        payload = j.dump();
    }
    EventRecord ev{evtId.value(), "revision.committed", r.id.str(), std::move(payload), t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return CommitResult{r.id, r.sequence, tokenOf(r), ev.id, decId};
}

Result<CommitResult> WorkspaceService::restore(std::string_view branch, std::string_view baseToken, std::string_view target, ChangeKind kind,
                                               std::string reason, const Actor& caller) {
    using R = Result<CommitResult>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (!isRestoreKind(kind)) return R::fail("ws.service.kind", "restore needs kind restore, undo or redo");
    auto t = snapshotAt(target);
    if (!t.ok()) return t.error();
    ChangeRequest req;
    req.branch = std::string(branch);
    req.baseToken = std::string(baseToken);
    req.proposed = t->envelope;
    req.kind = kind;
    req.reason = std::move(reason);
    req.scope = "restore " + t->revision.id.str();
    req.restoreTarget = t->revision.id;
    return commit(req, caller);
}

Result<BranchRecord> WorkspaceService::createBranch(std::string name, BranchKind kind, std::string_view from, const Actor& caller) {
    using R = Result<BranchRecord>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (auto s = checkActor(caller); !s.ok()) return s.error();
    if (kind == BranchKind::Main) return R::fail("ws.service.kind", "a workspace has exactly one main branch");
    if (name.empty() || name.size() > kMaxBranchNameBytes || hasControl(name))
        return R::fail("ws.service.name", "branch names are 1..128 bytes without control characters");
    auto id = ids_->next<IdKind::Branch>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto all = w.branches();
    if (!all.ok()) return all.error();
    for (const auto& b : all.value())
        if (b.name == name) return R::fail("ws.service.name", "a branch named '" + name + "' already exists");
    RevisionId start;
    if (from.substr(0, 4) == "rev_") {
        auto rid = parseRevision(from);
        if (!rid.ok()) return rid.error();
        auto r = findRevision(w, rid.value());
        if (!r.ok()) return r.error();
        start = r->id;
    } else {
        auto b = findBranch(w, from);
        if (!b.ok()) return b.error();
        auto h = headOf(w, b.value());
        if (!h.ok()) return h.error();
        start = h->id;
    }
    const UtcTime t = now();
    BranchRecord rec{id.value(), std::move(name), kind, start, start, false, t};
    if (auto s = w.insertBranch(rec); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "branch.created", rec.id.str(),
                   eventPayload(caller, {{"branch", Json(rec.id.str())}, {"from", Json(start.str())},
                                         {"kind", Json(std::string(branchKindName(kind)))}}),
                   t};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return rec;
}

Result<std::vector<RevisionSummary>> WorkspaceService::history(std::string_view branch, std::size_t limit) {
    using R = Result<std::vector<RevisionSummary>>;
    if (limit < 1 || limit > kMaxHistoryLimit) return R::fail("ws.service.limit", "history limit must be 1..1000");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    std::vector<RevisionSummary> out;
    std::optional<RevisionId> cur = b->head;
    while (cur && out.size() < limit) {
        auto r = findRevision(*rd.value(), *cur);
        if (!r.ok()) return r.error();
        out.push_back({r.value(), tokenOf(r.value())});
        cur = r->parents.empty() ? std::nullopt : std::optional<RevisionId>(r->parents.front());
    }
    return out;
}

Result<CheckpointRecord> WorkspaceService::checkpoint(std::string_view branch, CheckpointReason reason, std::optional<std::string> draft,
                                                      const Actor& caller) {
    using R = Result<CheckpointRecord>;
    if (store_->readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind == ActorKind::Agent) return R::fail("ws.service.not_permitted", "agents do not checkpoint the person's drafts");
    auto id = ids_->next<IdKind::Checkpoint>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!id.ok()) return id.error();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto b = findBranch(w, branch);
    if (!b.ok()) return b.error();
    auto h = headOf(w, b.value());
    if (!h.ok()) return h.error();
    CheckpointRecord rec{id.value(), b->id, h->id, std::nullopt, std::nullopt, reason, now()};
    if (draft) {
        auto put = w.writeBlobs().put(BlobKind::Draft, *draft);
        if (!put.ok()) return put.error();
        rec.draftHash = put->ref.hash;
    }
    if (auto s = w.insertCheckpoint(rec); !s.ok()) return s.error();
    EventRecord ev{evtId.value(), "checkpoint.created", rec.id.str(),
                   eventPayload(caller, {{"branch", Json(b->id.str())}, {"reason", Json(std::string(checkpointReasonName(reason)))},
                                         {"revision", Json(h->id.str())}}),
                   rec.createdAt};
    if (auto s = w.appendEvent(ev); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return rec;
}

Result<std::optional<CheckpointInfo>> WorkspaceService::latestCheckpoint(std::string_view branch) {
    using R = Result<std::optional<CheckpointInfo>>;
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto b = findBranch(*rd.value(), branch);
    if (!b.ok()) return b.error();
    auto c = rd.value()->latestCheckpoint(b->id);
    if (!c.ok()) return c.error();
    if (!c.value()) return R(std::optional<CheckpointInfo>{});
    CheckpointInfo info{*c.value(), std::nullopt};
    if (info.record.draftHash) {
        auto d = rd.value()->blobs().get(*info.record.draftHash, BlobKind::Draft);
        if (!d.ok()) return d.error();
        info.draft = d.value();
    }
    return R(std::optional<CheckpointInfo>(std::move(info)));
}

Result<RevisionGraph> WorkspaceService::graph() {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return RevisionGraph::load(*rd.value());
}

Result<GraphReport> WorkspaceService::verifyGraph(bool content) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return verifyRevisionGraph(*rd.value(), content);
}

Result<RevisionMetadata> WorkspaceService::revisionMetadata(std::string_view revision) {
    using R = Result<RevisionMetadata>;
    auto id = parseRevision(revision);
    if (!id.ok()) return R::fail("ws.service.revision", "malformed revision id");
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto& reader = *rd.value();
    auto rec = findRevision(reader, id.value());
    if (!rec.ok()) return rec.error();
    const RevisionRecord& r = rec.value();
    auto mismatch = [&](const std::string& what) { return R::fail("ws.service.metadata", "metadata of " + r.id.str() + ": " + what); };
    RevisionMetadata m;
    m.revision = r.id;
    m.sequence = r.sequence;
    m.branch = r.branch;
    m.author = r.author;
    m.rationale = r.reason;
    m.scope = r.scope;
    m.createdAt = r.createdAt;
    m.resultHash = r.envelopeHash;
    if (r.author == "user") m.authorType = ActorKind::User;
    else if (r.author == "system") m.authorType = ActorKind::System;
    else if (r.author.rfind("agent:", 0) == 0 && r.author.size() > 6) {
        m.authorType = ActorKind::Agent;
        m.role = r.author.substr(6);
    } else {
        return mismatch("unknown author '" + r.author + "'");
    }
    if (!r.parents.empty()) {
        auto base = findRevision(reader, r.parents.front());
        if (!base.ok()) return base.error();
        m.baseRevision = base->id;
        m.baseHash = base->envelopeHash;
        m.mergeParents.assign(r.parents.begin() + 1, r.parents.end());
    }
    auto events = reader.eventsFor(r.id.str());
    if (!events.ok()) return events.error();
    std::vector<const EventRecord*> commits;
    for (const auto& e : events.value())
        if (e.kind == "revision.committed") commits.push_back(&e);
    if (commits.size() > 1) return mismatch("several commit records");
    if (commits.empty()) {
        if (!r.parents.empty()) return mismatch("no commit record");
        m.operation = "create";  // the initial version is written with workspace.created
        return m;
    }
    auto j = Json::parse(commits.front()->payload);
    if (!j.ok() || !j->isObject()) return mismatch("unreadable commit record");
    const Json& p = j.value();
    m.operation = p["kind"].asString();
    if (!changeKindFromName(m.operation)) return mismatch("unknown operation '" + m.operation + "'");
    if (p["actor"].asString() != r.author) return mismatch("author differs");
    if (p.contains("branch") && p["branch"].asString() != r.branch.str()) return mismatch("branch differs");
    if (!p.contains("meta")) {
        m.recorded = false;  // saved before MG-378: derived from the record and the recorded operation
        return m;
    }
    m.recorded = true;
    if (p["author_type"].asString() != actorKindName(m.authorType) || p["role"].asString() != m.role) return mismatch("author type differs");
    if (!m.baseRevision || p["base_revision"].asString() != m.baseRevision->str()) return mismatch("base revision differs");
    if (p["base_hash"].asString() != *m.baseHash) return mismatch("base hash differs");
    if (p["result_hash"].asString() != r.envelopeHash) return mismatch("result hash differs");
    const Json& merged = p["merge_parents"];
    if (!merged.isArray() || merged.size() != m.mergeParents.size()) return mismatch("merge parents differ");
    for (std::size_t i = 0; i < m.mergeParents.size(); ++i)
        if (merged.asArray()[i].asString() != m.mergeParents[i].str()) return mismatch("merge parents differ");
    if (p["target"].isString()) {
        auto t = parseRevision(p["target"].asString());
        if (!t.ok()) return mismatch("malformed target");
        m.target = t.value();
    }
    if (p["provider"].isObject()) {
        ProviderRef pr{p["provider"]["profile"].asString(), p["provider"]["model"].asString()};
        if (!validateProviderRef(pr).ok()) return mismatch("invalid provider labels");
        m.provider = std::move(pr);
    }
    return m;
}

}  // namespace mg::ws
