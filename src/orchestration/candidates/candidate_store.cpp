// Candidate storage (MG-363). See include/midigenesis/orchestration/candidate_store.h.
#include "midigenesis/orchestration/candidate_store.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {

namespace {

using R = Result<StoredCandidate>;

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool lowerHex(std::string_view s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

// MG-2518.
bool validHandoffStamp(const HandoffStamp& h) {
    return h.approval.size() == 19 && h.approval.rfind("ha_", 0) == 0 && lowerHex(std::string_view(h.approval).substr(3), 16) &&
           h.assignmentVersion >= 1 && lowerHex(h.scopeSha256, 64);
}

Status checkProvenance(const CandidateProvenance& p) {
    if (p.role.empty() || p.role.size() > 32) return Status::fail("cand.provenance", "a role label has 1..32 bytes");
    if (p.providerProfile.empty() || p.providerProfile.size() > 64)
        return Status::fail("cand.provenance", "a provider profile label has 1..64 bytes");
    if (p.model.size() > kMaxCandidateModelBytes || p.servedModel.size() > kMaxCandidateModelBytes) return Status::fail("cand.provenance", "a model label has at most 128 bytes");
    if (p.handoff && !validHandoffStamp(*p.handoff))
        return Status::fail("cand.provenance", "a handoff stamp names an approval 'ha_' + 16 lowercase hex, an assignment version >= 1 and a 64 lowercase hex scope hash");
    return okStatus();
}

Json metricsJson(const std::vector<std::pair<std::string, std::optional<double>>>& m) {
    Json o = Json::object();
    for (const auto& [id, v] : m) o[id] = v ? Json(*v) : Json();
    return o;
}
std::vector<std::pair<std::string, std::optional<double>>> metricsFrom(const Json& o) {
    std::vector<std::pair<std::string, std::optional<double>>> out;
    for (const auto& [id, v] : o.asObject()) out.emplace_back(id, v.isNull() ? std::nullopt : std::optional<double>(v.asDouble()));
    return out;
}
std::vector<std::pair<std::string, std::optional<double>>> metricsOf(const Composition& c) {
    std::vector<std::pair<std::string, std::optional<double>>> out;
    for (const auto& m : analysis::computeMetrics(c)) {
        const bool known = !m.unknown && std::isfinite(m.value);
        out.emplace_back(m.id, known ? std::optional<double>(m.value) : std::nullopt);
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return out;
}

// Records of `task`, oldest first: (record hash, record).
Result<std::vector<StoredCandidate>> recordsOf(ws::StoreReader& rd, const ws::TaskId& task) {
    using L = Result<std::vector<StoredCandidate>>;
    auto events = rd.events(kMaxCandidateEventsScanned);
    if (!events.ok()) return events.error();
    std::vector<StoredCandidate> out;
    const std::string subject = task.str();
    const auto& evs = events.value();
    for (auto it = evs.rbegin(); it != evs.rend(); ++it) {
        if (it->kind != kCandidateStoredEvent || it->subject.value_or("") != subject) continue;
        auto payload = Json::parse(it->payload);
        if (!payload.ok() || !payload.value()["record"].isString()) return L::fail("cand.record", "a candidate event is malformed");
        const std::string hash = payload.value()["record"].asString();
        auto bytes = rd.blobs().get(hash, ws::BlobKind::Candidate);
        if (!bytes.ok()) return bytes.error();
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
        if (!j.ok()) return L::fail("cand.record", "a candidate record is not JSON");
        auto rec = candidateRecordFromJson(j.value());
        if (!rec.ok()) return rec.error();
        if (rec.value().task != task) return L::fail("cand.integrity", "a candidate event names another task's record");
        out.push_back(StoredCandidate{std::move(rec).take(), hash, false});
    }
    return out;
}

Result<StoredCandidate> writeRecord(ws::WorkspaceService& service, ws::IdGenerator& ids, CandidateRecord rec, const NotePatch& patch,
                                    const CandidateStoreOptions& options = {}) {
    const std::string patchBytes = notePatchToJson(patch).dump();
    rec.patchHash = ws::contentHash(ws::BlobKind::Patch, patchBytes);
    const std::string recordBytes = candidateRecordToJson(rec).dump();
    const std::string recordHash = ws::contentHash(ws::BlobKind::Candidate, recordBytes);
    Json payload = Json::object();
    payload["schema"] = Json(kCandidateEventSchema);
    payload["record"] = Json(recordHash);
    payload["candidateRevision"] = Json(rec.candidateRevision.str());
    payload["resultHash"] = Json(rec.resultHash);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    // Idempotency re-checked inside the write transaction (single writer).
    auto existing = recordsOf(*tx.value(), rec.task);
    if (!existing.ok()) return existing.error();
    for (auto& e : existing.value())
        if (e.record.baseRevision == rec.baseRevision && e.record.resultHash == rec.resultHash) return e;
    if (auto p = tx.value()->writeBlobs().put(ws::BlobKind::Patch, patchBytes); !p.ok()) return p.error();
    if (auto p = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, recordBytes); !p.ok()) return p.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kCandidateStoredEvent, rec.task.str(), payload.dump(), rec.createdAt}); !s.ok())
        return s.error();
    if (options.alsoInTransaction)
        if (auto s = options.alsoInTransaction(*tx.value(), recordHash); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return StoredCandidate{std::move(rec), recordHash, true};
}

Result<std::optional<StoredCandidate>> findExisting(ws::WorkspaceService& service, const ws::TaskId& task, const ws::RevisionId& base,
                                                    const std::string& resultHash) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto list = recordsOf(*rd.value(), task);
    if (!list.ok()) return list.error();
    for (auto& e : list.value())
        if (e.record.baseRevision == base && e.record.resultHash == resultHash) return std::optional<StoredCandidate>(std::move(e));
    return std::optional<StoredCandidate>();
}

Status checkCommon(ws::WorkspaceService& service, const ws::TaskId& task, const CandidateProvenance& provenance, const ws::Snapshot& base,
                   const CandidateStoreOptions& options) {
    if (task.isNull()) return Status::fail("cand.task", "a candidate belongs to a task");
    if (auto s = checkProvenance(provenance); !s.ok()) return s;
    if (options.requireTaskRow) {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto row = rd.value()->task(task);
        if (!row.ok()) return row.error();
        if (!row.value()) return Status::fail("cand.task", "the task has no durable record");
        if (row.value()->role != provenance.role) return Status::fail("cand.provenance", "the provenance role is not the task's role");
    }
    auto at = service.snapshotAt(base.revision.id.str());
    if (!at.ok() || at.value().token.str() != base.token.str()) return Status::fail("cand.base", "the base is not a version of this workspace");
    if (service.readOnly()) return Status::fail("ws.service.read_only", "the workspace is read-only; the candidate is not saved");
    return okStatus();
}

}  // namespace

CandidateProvenance withServedModel(CandidateProvenance p, const std::string& served) {
    std::size_t n = std::min(served.size(), kMaxCandidateModelBytes);
    while (n > 0 && n < served.size() && (static_cast<unsigned char>(served[n]) & 0xC0) == 0x80) --n;  // whole characters
    p.servedModel = served == p.model ? std::string() : served.substr(0, n);
    return p;
}

Json candidateRecordToJson(const CandidateRecord& r) {
    Json p = Json::object();
    p["role"] = Json(r.provenance.role);
    p["providerProfile"] = Json(r.provenance.providerProfile);
    p["model"] = Json(r.provenance.model);
    p["mock"] = Json(r.provenance.mock);
    if (!r.provenance.servedModel.empty()) p["servedModel"] = Json(r.provenance.servedModel);  // MG-3798: earlier records keep their bytes
    if (r.provenance.handoff) {  // MG-2518: only when set, so earlier records keep their bytes
        Json h = Json::object();
        h["approval"] = Json(r.provenance.handoff->approval);
        h["assignment_version"] = Json(static_cast<std::int64_t>(r.provenance.handoff->assignmentVersion));
        h["scope_sha256"] = Json(r.provenance.handoff->scopeSha256);
        p["handoff"] = h;
    }
    Json fp = Json::array();
    for (const auto& d : r.evaluation.footprint) fp.push(Json(d));
    Json metrics = Json::object();
    metrics["base"] = metricsJson(r.evaluation.baseMetrics);
    metrics["candidate"] = metricsJson(r.evaluation.candidateMetrics);
    Json ev = Json::object();
    ev["added"] = Json(static_cast<std::int64_t>(r.evaluation.added));
    ev["removed"] = Json(static_cast<std::int64_t>(r.evaluation.removed));
    ev["modified"] = Json(static_cast<std::int64_t>(r.evaluation.modified));
    ev["footprint"] = fp;
    ev["metricsAvailable"] = Json(r.evaluation.metricsAvailable);
    ev["metrics"] = metrics;
    Json j = Json::object();
    j["schema"] = Json(kCandidateRecordSchema);
    j["task"] = Json(r.task.str());
    j["provenance"] = p;
    j["baseRevision"] = Json(r.baseRevision.str());
    j["baseToken"] = Json(r.baseToken);
    j["candidateRevision"] = Json(r.candidateRevision.str());
    j["candidateBranch"] = Json(r.candidateBranch);
    j["candidateHash"] = Json(r.candidateHash);
    j["resultHash"] = Json(r.resultHash);
    j["patchHash"] = Json(r.patchHash);
    j["evaluation"] = ev;
    j["createdAt"] = Json(r.createdAt.ms);
    if (r.branch) j["branch"] = Json(r.branch->str());  // MG-382: only when set, so earlier records keep their bytes
    if (r.editedFrom) j["edited_from"] = Json(*r.editedFrom);  // MG-2468: only on the person's edit
    return j;
}

Result<CandidateRecord> candidateRecordFromJson(const Json& j) {
    using RR = Result<CandidateRecord>;
    auto bad = [](const char* what) { return RR::fail("cand.record", std::string("malformed candidate record: ") + what); };
    if (!j.isObject() || j["schema"].asString() != kCandidateRecordSchema) return bad("schema");
    CandidateRecord r;
    auto task = ws::TaskId::parse(j["task"].asString());
    auto base = ws::RevisionId::parse(j["baseRevision"].asString());
    auto cand = ws::RevisionId::parse(j["candidateRevision"].asString());
    if (!task.ok() || !base.ok() || !cand.ok()) return bad("ids");
    r.task = task.value();
    r.baseRevision = base.value();
    r.candidateRevision = cand.value();
    const auto& p = j["provenance"];
    if (!p.isObject() || !p["role"].isString() || !p["providerProfile"].isString() || !p["model"].isString() || !p["mock"].isBool())
        return bad("provenance");
    r.provenance = CandidateProvenance{p["role"].asString(), p["providerProfile"].asString(), p["model"].asString(), p["mock"].asBool(), p["servedModel"].asString()};
    if (p["handoff"].isObject()) {
        const auto& h = p["handoff"];
        if (!h["approval"].isString() || !h["assignment_version"].isNumber() || !h["scope_sha256"].isString()) return bad("provenance.handoff");
        const auto v = h["assignment_version"].asInt();
        if (v < 1 || v > 0xFFFFFFFFLL) return bad("provenance.handoff");
        HandoffStamp stamp{h["approval"].asString(), static_cast<std::uint32_t>(v), h["scope_sha256"].asString()};
        if (!validHandoffStamp(stamp)) return bad("provenance.handoff");
        r.provenance.handoff = stamp;
    } else if (!p["handoff"].isNull()) {
        return bad("provenance.handoff");
    }
    for (const char* k : {"baseToken", "candidateBranch", "candidateHash", "resultHash", "patchHash"})
        if (!j[k].isString() || j[k].asString().empty()) return bad(k);
    r.baseToken = j["baseToken"].asString();
    r.candidateBranch = j["candidateBranch"].asString();
    r.candidateHash = j["candidateHash"].asString();
    r.resultHash = j["resultHash"].asString();
    r.patchHash = j["patchHash"].asString();
    const auto& ev = j["evaluation"];
    if (!ev.isObject() || !ev["footprint"].isArray() || !ev["metrics"]["base"].isObject() || !ev["metrics"]["candidate"].isObject())
        return bad("evaluation");
    r.evaluation.added = static_cast<std::size_t>(ev["added"].asInt());
    r.evaluation.removed = static_cast<std::size_t>(ev["removed"].asInt());
    r.evaluation.modified = static_cast<std::size_t>(ev["modified"].asInt());
    for (const auto& d : ev["footprint"].asArray()) r.evaluation.footprint.push_back(d.asString());
    r.evaluation.metricsAvailable = ev["metricsAvailable"].asBool();
    r.evaluation.baseMetrics = metricsFrom(ev["metrics"]["base"]);
    r.evaluation.candidateMetrics = metricsFrom(ev["metrics"]["candidate"]);
    if (!j["createdAt"].isInt()) return bad("createdAt");
    r.createdAt = ws::UtcTime{j["createdAt"].asInt()};
    if (j.contains("branch")) {  // MG-382 origin branch
        auto b = ws::BranchId::parse(j["branch"].asString());
        if (!b.ok()) return bad("branch");
        r.branch = b.value();
    }
    if (j.contains("edited_from")) {  // MG-2468: the person's edit names the original record
        if (!j["edited_from"].isString() || j["edited_from"].asString().empty()) return bad("edited_from");
        r.editedFrom = j["edited_from"].asString();
    }
    if (auto s = checkProvenance(r.provenance); !s.ok()) return bad("provenance");
    return r;
}

CandidateEvaluation evaluateCandidate(const Composition& base, const Composition& candidate, const Footprint& footprint) {
    CandidateEvaluation e;
    const NotePatch p = patchBetween(base, candidate);
    e.added = p.add.size();
    e.removed = p.remove.size();
    e.modified = p.modify.size();
    e.footprint = footprint.describe();
    e.baseMetrics = metricsOf(base);
    e.candidateMetrics = metricsOf(candidate);
    e.metricsAvailable = !e.baseMetrics.empty() && e.baseMetrics.size() == e.candidateMetrics.size();
    return e;
}

bool isStoringTrouble(const Error& e) {
    for (const char* family : {"ws.store.", "ws.blob.", "ws.id."})
        if (e.code.rfind(family, 0) == 0) return true;
    return e.code == "ws.service.read_only";  // the store's own read-only refusal, as the service names it
}

Result<StoredCandidate> storeIngestedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                               const CandidateProvenance& provenance, const ws::Snapshot& base,
                                               const IngestResult& accepted, ws::UtcTime at, const CandidateStoreOptions& options) {
    if (accepted.outcome != IngestOutcome::Accepted || !accepted.candidate || accepted.resultHash != notePatchHash(accepted.patch))
        return fail("cand.not_accepted", "only an accepted ingestion result can be stored as a candidate");
    if (auto s = checkCommon(service, task, provenance, base, options); !s.ok()) return s.error();
    auto existing = findExisting(service, task, base.revision.id, accepted.resultHash);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return *existing.value();
    auto env = ws::candidateEnvelope(base.envelope, *accepted.candidate, "candidate of " + provenance.role);
    if (!env.ok()) return env.error();
    const std::string stem = std::string(kCandidateBranchStem) + provenance.role;
    // An earlier attempt may have saved the same version without its record (crash between the two transactions):
    // link that draft version instead of creating another one.
    std::optional<ws::SavedCandidate> orphan;
    if (auto branches = service.branches(); branches.ok()) {
        const std::string hash = ws::envelopeHash(env.value());
        for (const auto& b : branches.value()) {
            if (b.kind != ws::BranchKind::Draft || !b.head || b.name.rfind(stem + "-", 0) != 0) continue;
            auto snap = service.snapshotAt(b.head->str());
            if (snap.ok() && snap.value().token.contentHash == hash && !snap.value().revision.parents.empty() &&
                snap.value().revision.parents.front() == base.revision.id) {
                orphan = ws::SavedCandidate{b.name, *b.head, hash, base.branch.id};
                break;
            }
        }
    }
    auto saved = orphan ? Result<ws::SavedCandidate>(*orphan)
                        : ws::saveCandidate(service, base, stem, env.value(), provenance.role, "candidate " + accepted.resultHash.substr(0, 12),
                                            "task " + task.str(), ws::makeProviderRef(provenance.providerProfile, provenance.model), options.step);
    if (!saved.ok()) return saved.error();
    CandidateRecord rec;
    rec.task = task;
    rec.provenance = provenance;
    rec.baseRevision = base.revision.id;
    rec.baseToken = base.token.str();
    rec.candidateRevision = saved.value().revision;
    rec.candidateBranch = saved.value().branch;
    rec.branch = base.branch.id;  // MG-382: the branch this candidate was prepared for
    rec.candidateHash = saved.value().hash;
    rec.resultHash = accepted.resultHash;
    rec.evaluation = evaluateCandidate(base.envelope.score, *accepted.candidate, accepted.footprint);
    rec.createdAt = at;
    return writeRecord(service, ids, std::move(rec), accepted.patch, options);
}

Result<StoredCandidate> storeStagedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                             const CandidateProvenance& provenance, const ws::Snapshot& base,
                                             const StagedCandidateCheck& verified, ws::UtcTime at, const CandidateStoreOptions& options) {
    if (!verified.valid || verified.resultHash.empty() || verified.resultHash != notePatchHash(verified.patch))
        return fail("cand.not_accepted", "only a verified staged proposal can be stored as a candidate");
    if (auto s = checkCommon(service, task, provenance, base, options); !s.ok()) return s.error();
    if (verified.ref.baseToken != base.token.str()) return fail("cand.base", "the staged proposal was prepared against another version");
    auto rev = ws::RevisionId::parse(verified.ref.revision);
    if (!rev.ok()) return rev.error();
    auto env = ws::loadStoredCandidate(service, rev.value(), verified.ref.hash);  // hash-verified
    if (!env.ok()) return env.error();
    auto existing = findExisting(service, task, base.revision.id, verified.resultHash);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return *existing.value();
    CandidateRecord rec;
    rec.task = task;
    rec.provenance = provenance;
    rec.baseRevision = base.revision.id;
    rec.baseToken = base.token.str();
    rec.candidateRevision = rev.value();
    rec.candidateBranch = verified.ref.branch;
    rec.branch = base.branch.id;  // MG-382
    rec.candidateHash = verified.ref.hash;
    rec.resultHash = verified.resultHash;
    rec.evaluation = evaluateCandidate(base.envelope.score, env.value().score, verified.footprint);
    rec.createdAt = at;
    return writeRecord(service, ids, std::move(rec), verified.patch, options);
}

Result<StoredCandidate> storeEditedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskActor& actor,
                                             std::string_view originalRecordHash, const Composition& edited, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User)
        return fail("orch.guided.not_permitted", "only the person edits a candidate; " + actor.label() + " cannot");
    if (service.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the edit is not saved");
    auto given = loadCandidate(service, originalRecordHash);
    if (!given.ok()) return given.error();
    // An edit of an edit names the role's own candidate, so edited_from never chains.
    std::string originalHash(originalRecordHash);
    CandidateRecord original = given.value().record;
    if (original.editedFrom) {
        auto first = loadCandidate(service, *original.editedFrom);
        if (!first.ok()) return first.error();
        originalHash = *original.editedFrom;
        original = first.value().record;
    }
    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto row = rd.value()->task(original.task);
        if (!row.ok()) return row.error();
        if (!row.value()) return fail("cand.edit.not_waiting", "the candidate's task has no durable record");
        auto view = loadSessionFrom(*rd.value(), row.value()->session);
        if (!view.ok()) return view.error();
        const SessionTaskView* tv = view.value().task(original.task);
        if (!tv || tv->state != TaskState::WaitingApproval)
            return fail("cand.edit.not_waiting", "the candidate's task is not waiting for the person's approval");
    }
    auto disposition = candidateDisposition(service, original.candidateRevision);
    if (!disposition.ok()) return disposition.error();
    if (disposition.value().rejected) return fail("cand.edit.not_waiting", "the candidate was rejected; it no longer waits for a decision");
    auto base = service.snapshotAt(original.baseRevision.str());
    if (!base.ok()) return base.error();
    if (base.value().token.str() != original.baseToken) return fail("cand.base", "the candidate's base is not a version of this workspace");
    const Composition& baseScore = base.value().envelope.score;
    if (auto s = checkLocksBeforeSaving(baseScore, edited); !s.ok()) return fail("cand.edit.lock", s.error().message);
    const NotePatch patch = patchBetween(baseScore, edited);
    if (notePatchHash(patch) == original.resultHash) return StoredCandidate{original, originalHash, false};  // nothing changed
    IngestResult checked = checkNotePatch(baseScore, IngestScope::song(original.provenance.role), patch);
    if (checked.outcome != IngestOutcome::Accepted || !checked.candidate) {
        std::string why = "the edit is not a valid change";
        if (!checked.issues.empty()) why = checked.issues.front().code + " " + checked.issues.front().path + ": " + checked.issues.front().message;
        return fail("cand.edit.invalid", why);
    }
    auto existing = findExisting(service, original.task, original.baseRevision, checked.resultHash);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return *existing.value();  // the same edit was stored before
    auto head = service.snapshot(original.candidateBranch);
    if (!head.ok()) return head.error();
    auto env = ws::candidateEnvelope(head.value().envelope, *checked.candidate, "the person's edit of the candidate of " + original.provenance.role);
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = original.candidateBranch;  // the original's own draft branch: never main or the target branch
    req.baseToken = head.value().token.str();
    req.proposed = env.value();
    req.kind = ws::ChangeKind::ManualEdit;
    req.reason = "edit of candidate " + originalHash.substr(0, 12);
    req.scope = "task " + original.task.str();
    auto c = service.commit(req, ws::Actor::user());
    if (!c.ok()) return c.error();
    CandidateRecord rec = original;
    rec.candidateRevision = c.value().revision;
    rec.candidateHash = c.value().token.contentHash;
    rec.resultHash = checked.resultHash;
    rec.evaluation = evaluateCandidate(baseScore, *checked.candidate, checked.footprint);
    rec.createdAt = at;
    rec.editedFrom = originalHash;
    return writeRecord(service, ids, std::move(rec), checked.patch);
}

Result<std::vector<StoredCandidate>> listCandidates(ws::WorkspaceService& service, const ws::TaskId& task) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    return recordsOf(*rd.value(), task);
}

Result<std::vector<CandidateRead>> listCandidatesEach(ws::WorkspaceService& service, const ws::TaskId& task) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto events = rd.value()->events(kMaxCandidateEventsScanned);
    if (!events.ok()) return events.error();
    std::vector<CandidateRead> out;
    const std::string subject = task.str();
    const auto& evs = events.value();
    for (auto it = evs.rbegin(); it != evs.rend(); ++it) {  // the order of recordsOf
        if (it->kind != kCandidateStoredEvent || it->subject.value_or("") != subject) continue;
        CandidateRead one;
        auto failed = [&](Error e) {
            one.error = std::move(e);
            out.push_back(std::move(one));
        };
        auto payload = Json::parse(it->payload);
        if (!payload.ok() || !payload.value()["record"].isString()) {
            failed(Error{"cand.record", "a candidate event is malformed"});
            continue;
        }
        one.recordHash = payload.value()["record"].asString();
        auto bytes = rd.value()->blobs().get(one.recordHash, ws::BlobKind::Candidate);
        if (!bytes.ok()) {
            failed(bytes.error());
            continue;
        }
        auto j = Json::parse(bytes.value());
        if (!j.ok()) {
            failed(Error{"cand.record", "a candidate record is not JSON"});
            continue;
        }
        auto rec = candidateRecordFromJson(j.value());
        if (!rec.ok()) {
            failed(rec.error());
            continue;
        }
        if (rec.value().task != task) {
            failed(Error{"cand.integrity", "a candidate event names another task's record"});
            continue;
        }
        one.candidate = StoredCandidate{std::move(rec).take(), one.recordHash, false};
        out.push_back(std::move(one));
    }
    return out;
}

Result<LoadedCandidate> loadCandidate(ws::WorkspaceService& service, std::string_view recordHash) {
    using L = Result<LoadedCandidate>;
    std::optional<CandidateRecord> rec;
    std::optional<NotePatch> patch;
    {
        // The reader is released before the candidate version is loaded (an adapter allows one open transaction).
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto bytes = rd.value()->blobs().get(recordHash, ws::BlobKind::Candidate);
        if (!bytes.ok()) return bytes.error();
        auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
        if (!j.ok()) return L::fail("cand.record", "the candidate record is not JSON");
        auto r = candidateRecordFromJson(j.value());
        if (!r.ok()) return r.error();
        auto patchBytes = rd.value()->blobs().get(r.value().patchHash, ws::BlobKind::Patch);
        if (!patchBytes.ok()) return patchBytes.error();
        auto pj = Json::parse(patchBytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
        if (!pj.ok()) return L::fail("cand.integrity", "the stored patch is not JSON");
        auto p = notePatchFromJson(pj.value());
        if (!p.ok() || notePatchHash(p.value()) != r.value().resultHash)
            return L::fail("cand.integrity", "the stored patch does not match the result hash");
        rec = std::move(r).take();
        patch = std::move(p).take();
    }
    auto env = ws::loadStoredCandidate(service, rec->candidateRevision, rec->candidateHash);
    if (!env.ok()) return env.error();
    return LoadedCandidate{std::move(*rec), std::string(recordHash), std::move(*patch), std::move(env).take()};
}

Result<ws::CommitResult> approveCandidate(ws::DocumentBridge& person, const CandidateRecord& record, std::string label,
                                          const ws::TransactionHook& alsoInTransaction) {
    return ws::acceptStoredCandidate(person, record.candidateRevision, record.candidateHash, record.baseToken, std::move(label), record.branch,
                                     alsoInTransaction);
}

// MG-1072 distinctness key (contracts/distinctness-and-reject-all.md).
std::string canonicalEventLines(const Composition& c, const std::optional<IngestScope>& scope, TrackKeying keying) {
    std::vector<std::string> lines;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        if (scope && !scope->tracks.empty() && std::find(scope->tracks.begin(), scope->tracks.end(), t.name) == scope->tracks.end()) continue;
        const std::string key = keying == TrackKeying::StableId ? std::to_string(t.id) : std::to_string(i);
        for (const auto& n : t.notes) {
            if (scope && !scope->wholeSong) {
                const int bar = c.timeMap.tickToBar(n.start).bar + 1;
                if (bar < scope->fromBar || bar > scope->toBar) continue;
            }
            lines.push_back("n|" + key + "|" + std::to_string(t.channel) + "|" + std::to_string(n.start) + "|" + std::to_string(n.duration) + "|" +
                            std::to_string(n.pitch) + "|" + std::to_string(n.velocity));
        }
    }
    for (const auto& x : c.timeMap.tempos()) lines.push_back("t|" + std::to_string(x.tick) + "|" + std::to_string(x.microsPerQuarter));
    for (const auto& m : c.timeMap.meters())
        lines.push_back("m|" + std::to_string(m.bar) + "|" + std::to_string(m.numerator) + "/" + std::to_string(m.denominator));
    std::sort(lines.begin(), lines.end());
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) out += '\n';
        out += lines[i];
    }
    return out;
}

std::string distinctKey(const Composition& c, const std::optional<IngestScope>& scope, TrackKeying keying) {
    return std::string(kDistinctKeyPrefix) + sha256Hex(canonicalEventLines(c, scope, keying));
}

}  // namespace mg::orch
