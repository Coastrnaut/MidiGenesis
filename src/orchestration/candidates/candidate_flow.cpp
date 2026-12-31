// MG-3590: candidate flow over the MG-3578 store and the song workspace (see candidate_flow.h).
#include "midigenesis/orchestration/candidate_flow.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <map>
#include <memory>
#include <set>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/workbench.h"  // kPlanMetadataKey
#include "midigenesis/pianoroll/authorship.h"     // changedNotes
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::orch {

namespace {

Error refusal(std::string code, const std::string& what) { return Error{std::move(code), what + "; nothing was changed"}; }

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Parameters are labels for the record. A name or value that looks like a credential, a prompt or a transcript is refused.
Status checkParameters(const std::map<std::string, std::string>& p) {
    static const char* const kNames[] = {"key", "token", "secret", "password", "credential", "prompt", "transcript", "authorization"};
    for (const auto& [k, v] : p) {
        const std::string n = lower(k);
        for (const char* bad : kNames)
            if (n.find(bad) != std::string::npos)
                return Status::fail("candidate.parameters", "parameter '" + k + "' looks like a credential, prompt or transcript; it is never kept");
        const std::string lv = lower(v);
        if (lv.rfind("sk-", 0) == 0 || lv.rfind("bearer ", 0) == 0)
            return Status::fail("candidate.parameters", "the value of parameter '" + k + "' looks like a credential; it is never kept");
        if (v.size() > 512) return Status::fail("candidate.parameters", "parameter '" + k + "' is longer than 512 bytes (prompts are never kept)");
    }
    return okStatus();
}

Json idsJson(const std::vector<StableId>& ids) {
    Json a = Json::array();
    for (StableId id : ids) a.push(Json(std::to_string(id)));
    return a;
}

Result<std::vector<StableId>> idsFrom(const Json& a) {
    std::vector<StableId> out;
    if (!a.isArray()) return Result<std::vector<StableId>>::fail("candidate.record", "malformed id list");
    for (const auto& v : a.asArray()) {
        if (!v.isString()) return Result<std::vector<StableId>>::fail("candidate.record", "malformed id");
        try {
            out.push_back(static_cast<StableId>(std::stoull(v.asString())));
        } catch (...) {
            return Result<std::vector<StableId>>::fail("candidate.record", "malformed id");
        }
    }
    return out;
}

}  // namespace

const char* candidateSourceName(CandidateSource s) {
    switch (s) {
        case CandidateSource::AiVerb: return "ai_verb";
        case CandidateSource::Variant: return "variant";
        case CandidateSource::Tool: return "tool";
        case CandidateSource::Autonomy: return "autonomy";
    }
    return "tool";
}

std::optional<CandidateSource> candidateSourceFromName(std::string_view name) {
    for (CandidateSource s : {CandidateSource::AiVerb, CandidateSource::Variant, CandidateSource::Tool, CandidateSource::Autonomy})
        if (name == candidateSourceName(s)) return s;
    return std::nullopt;
}

const char* candidateStateName(CandidateState s) {
    switch (s) {
        case CandidateState::Open: return "open";
        case CandidateState::Reserved: return "reserved";
        case CandidateState::Approved: return "approved";
        case CandidateState::Orphan: return "orphan";
        case CandidateState::Legacy: return "legacy";
    }
    return "open";
}

std::string candidateChangeLabel(const std::string& label, const std::string& id) { return label + " [candidate " + id + "]"; }

std::optional<std::string> candidateModel(const FlowCandidate& c) {  // MG-4146
    if (c.edit) return c.edit->model;  // MG-4428
    const auto& p = c.record.details.parameters;
    const auto it = p.find("provider");
    const bool named = it != p.end() && !it->second.empty();
    if (!named && c.source != CandidateSource::AiVerb) return std::nullopt;
    return ws::modelLabel(named ? std::string_view(it->second) : std::string_view());
}

ws::ApprovalAuthorLookup approvalAuthorLookup(ws::WorkspaceService& service) {  // MG-4146 (AC-5)
    struct Flows {
        std::map<std::string, std::shared_ptr<CandidateFlow>> byBranch;  // null: the branch's candidates cannot be read
    };
    auto flows = std::make_shared<Flows>();
    ws::WorkspaceService* svc = &service;
    return [svc, flows](const ws::RevisionMetadata& m) -> std::optional<ws::ApprovalAuthor> {
        const bool edited = m.provider && m.provider->profile == ws::kEditedCandidateProfile;  // MG-4428
        if (m.operation != "approval" || (m.provider && !edited) || m.authorType != ws::ActorKind::User) return std::nullopt;
        static const std::string kTag = " [candidate ";
        const std::string& why = m.rationale;
        const auto at = why.rfind(kTag);
        if (at == std::string::npos || why.empty() || why.back() != ']') return std::nullopt;
        const std::string id = why.substr(at + kTag.size(), why.size() - 1 - at - kTag.size());
        if (id.empty()) return std::nullopt;
        const std::string branch = m.branch.str();
        auto found = flows->byBranch.find(branch);
        if (found == flows->byBranch.end()) {
            auto opened = CandidateFlow::open(*svc, branch);
            found = flows->byBranch.emplace(branch, opened.ok() ? std::make_shared<CandidateFlow>(std::move(opened).take()) : nullptr).first;
        }
        if (const CandidateEdit* e = found->second ? found->second->editOf(id) : nullptr)  // MG-4428
            return ws::ApprovalAuthor{ws::StoredAuthor::Model, e->model, e->personNotes};
        if (edited) return ws::ApprovalAuthor{ws::StoredAuthor::Unknown, {}};
        const FlowCandidate* c = found->second ? found->second->find(id) : nullptr;
        if (!c) return ws::ApprovalAuthor{ws::StoredAuthor::Unknown, {}};
        if (auto model = candidateModel(*c)) return ws::ApprovalAuthor{ws::StoredAuthor::Model, *model};
        return ws::ApprovalAuthor{ws::StoredAuthor::Person, {}};
    };
}

Json flowCandidateToJson(const FlowCandidate& c, const Composition& base, const Composition& result) {
    const auto& r = c.record;
    Json j = Json::object();
    j["schema"] = Json(kCandidateRecordSchemaV2);
    j["id"] = Json(r.id);
    Json parents = Json::array();
    for (const auto& p : r.details.parentIds) parents.push(Json(p));
    j["parentIds"] = parents;
    j["tool"] = Json(r.details.tool);
    j["toolVersion"] = Json(static_cast<std::int64_t>(r.details.toolVersion));
    Json params = Json::object();
    for (const auto& [k, v] : r.details.parameters) params[k] = Json(v);
    j["parameters"] = params;
    j["seed"] = Json(std::to_string(r.details.seed));
    j["baseToken"] = Json(r.baseToken);
    j["baseHash"] = Json(r.baseHash);
    j["resultHash"] = Json(r.resultHash);
    if (!r.resultContent.empty()) j["resultContent"] = Json(r.resultContent);  // MG-4133: absent in older records
    Json scope = Json::object();
    scope["tracks"] = idsJson(r.scope.tracks);
    scope["begin"] = Json(static_cast<std::int64_t>(r.scope.begin));
    scope["end"] = Json(static_cast<std::int64_t>(r.scope.end));
    j["scope"] = scope;
    if (r.earlyNotes) j["earlyNotes"] = Json(static_cast<std::int64_t>(r.earlyNotes));  // MG-5404: absent in older records
    j["added"] = idsJson(r.added);
    j["removed"] = idsJson(r.removed);
    j["source"] = Json(candidateSourceName(c.source));
    j["branch"] = Json(c.branch);
    j["baseRevision"] = Json(c.baseRevision);
    j["createdAt"] = Json(c.createdAt);
    j["extraProtected"] = idsJson(c.extraProtected);
    j["note"] = Json(c.note);
    if (c.edit) {  // MG-4428: absent for every other candidate
        Json e = Json::object();
        e["model"] = Json(c.edit->model);
        e["personNotes"] = idsJson(c.edit->personNotes);
        j["editedBy"] = e;
    }
    j["base"] = toJson(base);
    j["result"] = toJson(result);
    return j;
}

Result<ParsedFlowCandidate> flowCandidateFromJson(const Json& j) {
    using R = Result<ParsedFlowCandidate>;
    auto bad = [](const std::string& what) { return R::fail("candidate.record", "malformed mg.candidate/2 record: " + what); };
    if (!j.isObject() || j["schema"].asString() != kCandidateRecordSchemaV2) return bad("schema");
    ParsedFlowCandidate out;
    auto& c = out.candidate;
    auto& r = c.record;
    for (const char* k : {"id", "tool", "seed", "baseToken", "baseHash", "resultHash", "source", "branch", "baseRevision", "note"})
        if (!j[k].isString()) return bad(k);
    r.id = j["id"].asString();
    if (!j["parentIds"].isArray()) return bad("parentIds");
    for (const auto& p : j["parentIds"].asArray()) r.details.parentIds.push_back(p.asString());
    r.details.tool = j["tool"].asString();
    r.details.toolVersion = static_cast<int>(j["toolVersion"].asInt());
    if (!j["parameters"].isObject()) return bad("parameters");
    for (const auto& [k, v] : j["parameters"].asObject()) r.details.parameters[k] = v.asString();
    try {
        r.details.seed = std::stoull(j["seed"].asString());
    } catch (...) {
        return bad("seed");
    }
    r.baseToken = j["baseToken"].asString();
    r.baseHash = j["baseHash"].asString();
    r.resultHash = j["resultHash"].asString();
    if (j.contains("resultContent")) {  // MG-4133: optional; records without it read as before
        if (!j["resultContent"].isString()) return bad("resultContent");
        r.resultContent = j["resultContent"].asString();
    }
    const Json& scope = j["scope"];
    auto tracks = idsFrom(scope["tracks"]);
    if (!tracks.ok()) return bad("scope");
    r.scope.tracks = tracks.value();
    r.scope.begin = static_cast<Tick>(scope["begin"].asInt());
    r.scope.end = static_cast<Tick>(scope["end"].asInt());
    if (j.contains("earlyNotes")) {  // MG-5404: optional; records without it go by the start tick
        if (!j["earlyNotes"].isInt() || j["earlyNotes"].asInt() < 0 || j["earlyNotes"].asInt() > kEarlyNotesRule) return bad("earlyNotes");
        r.earlyNotes = static_cast<int>(j["earlyNotes"].asInt());
    }
    auto added = idsFrom(j["added"]);
    auto removed = idsFrom(j["removed"]);
    auto prot = idsFrom(j["extraProtected"]);
    if (!added.ok() || !removed.ok() || !prot.ok()) return bad("ids");
    r.added = added.value();
    r.removed = removed.value();
    c.extraProtected = prot.value();
    auto src = candidateSourceFromName(j["source"].asString());
    if (!src) return bad("source");
    c.source = *src;
    c.branch = j["branch"].asString();
    c.baseRevision = j["baseRevision"].asString();
    c.createdAt = j["createdAt"].asInt();
    c.note = j["note"].asString();
    auto base = compositionFromJson(j["base"]);
    auto result = compositionFromJson(j["result"]);
    if (!base.ok() || !result.ok()) return bad("scores");
    out.base = std::move(base).take();
    out.result = std::move(result).take();
    if (j.contains("editedBy")) {  // MG-4428: optional; records without it read as before
        const Json& e = j["editedBy"];
        if (!e.isObject() || e.asObject().size() != 2 || !e["model"].isString()) return bad("editedBy");
        auto notes = idsFrom(e["personNotes"]);
        if (!notes.ok() || ws::modelLabel(e["model"].asString()) != e["model"].asString()) return bad("editedBy");
        std::set<StableId> held;
        for (const auto& t : out.result.tracks)
            for (const auto& n : t.notes) held.insert(n.id);
        for (std::size_t i = 0; i < notes.value().size(); ++i)  // ascending, each once, each a note of the child
            if (!held.count(notes.value()[i]) || (i > 0 && notes.value()[i - 1] >= notes.value()[i])) return bad("editedBy");
        c.edit = CandidateEdit{e["model"].asString(), std::move(notes).take()};
    }
    return out;
}

Result<CandidateFlow> CandidateFlow::open(ws::WorkspaceService& service, std::string branch, ws::IdGenerator& ids, Clock clock) {
    if (!clock) clock = [] {
        return static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    };
    CandidateFlow f(service, std::move(branch), ids, std::move(clock));
    auto head = service.snapshot(f.branch_);
    if (!head.ok()) return head.error();
    f.branchId_ = head.value().branch.id.str();
    if (auto st = f.reload(); !st.ok()) return st.error();
    return f;
}

std::optional<std::string> CandidateFlow::revisionOfToken(const std::string& token) {
    auto hist = service_->history(branchId_, 1000);
    if (!hist.ok()) return std::nullopt;
    for (const auto& s : hist.value())
        if (s.token.str() == token) return s.record.id.str();
    return std::nullopt;
}

Status CandidateFlow::reload() {
    store_ = edit::CandidateStore{};
    entries_.clear();
    legacy_.clear();
    discarded_.clear();
    damaged_.clear();
    keptNumbers_.clear();
    edits_.clear();
    // MG-4186: a kept record that cannot be read or restored is set aside (named by number, code and fixed words) and the
    // reading goes on; a later readable copy of the same id, or a discard, clears it. Nothing is written.
    std::map<std::string, DamagedCandidate> damagedById;
    auto setAside = [&](const std::string& id, std::string code, const char* words) {
        damagedById[id] = DamagedCandidate{keptNumbers_.count(id) ? keptNumbers_[id] : 0, id, std::move(code), words};
    };
    struct Folded {
        ParsedFlowCandidate parsed;
        std::string blob;
        edit::CandidateApproval approval;
        bool discarded = false;
    };
    std::vector<std::string> order;
    std::map<std::string, Folded> byId;
    std::vector<std::pair<std::string, orch::CandidateRecord>> legacy;
    {
        auto rd = service_->store().read();
        if (!rd.ok()) return rd.error();
        auto evs = rd.value()->eventsFor(branchId_);
        if (!evs.ok()) return evs.error();
        for (const auto& e : evs.value()) {
            auto payload = Json::parse(e.payload);
            if (!payload.ok() || payload.value()["schema"].asString() != kCandidateFlowEventSchema) continue;
            const Json& p = payload.value();
            const std::string id = p["id"].asString();
            if (e.kind == kCandidateKeptEvent) {
                keptNumbers_.emplace(id, static_cast<int>(keptNumbers_.size()) + 1);  // MG-4186: first keep numbers it
                // A candidate kept again after it was discarded (the same proposal staged again) is listed again.
                if (byId.count(id) && !byId[id].discarded) continue;
                const std::string blob = p["record"].asString();
                auto bytes = rd.value()->blobs().get(blob, ws::BlobKind::Candidate);
                if (!bytes.ok()) {
                    setAside(id, bytes.error().code, "the saved record cannot be fetched");
                    continue;
                }
                auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
                if (!j.ok()) {
                    setAside(id, "candidate.record", "the saved record is not a readable candidate");
                    continue;
                }
                auto parsed = flowCandidateFromJson(j.value());
                if (!parsed.ok()) {
                    setAside(id, "candidate.record", "the saved record is not a readable candidate");
                    continue;
                }
                if (parsed.value().candidate.record.id != id) {
                    setAside(id, "candidate.altered", "the saved record names another candidate or no longer matches its scores");
                    continue;
                }
                damagedById.erase(id);
                if (!byId.count(id)) order.push_back(id);
                byId[id] = Folded{std::move(parsed).take(), blob, {}, false};
            } else if (e.kind == kCandidateDiscardedEvent && damagedById.erase(id) && !byId.count(id)) {
                continue;  // MG-4186: a discarded damaged record is not named
            } else if (auto it = byId.find(id); it != byId.end()) {
                if (e.kind == kCandidateApprovedEvent) it->second.approval = {true, p["approver"].asString(), p["label"].asString()};
                else if (e.kind == kCandidateUndoneEvent) it->second.approval = {};
                else if (e.kind == kCandidateDiscardedEvent) it->second.discarded = true;
            }
        }
        // MG-363 records (mg.candidate/1) of this workspace: listed read-only.
        auto all = rd.value()->events(kMaxCandidateEventsScanned);
        if (all.ok())
            for (auto it = all.value().rbegin(); it != all.value().rend(); ++it) {
                if (it->kind != kCandidateStoredEvent) continue;
                auto payload = Json::parse(it->payload);
                if (!payload.ok()) continue;
                const std::string hash = payload.value()["record"].asString();
                auto bytes = rd.value()->blobs().get(hash, ws::BlobKind::Candidate);
                if (!bytes.ok()) continue;
                auto j = Json::parse(bytes.value(), Json::ownTextLimits(ws::kMaxBlobBytes));
                if (!j.ok()) continue;
                auto rec = candidateRecordFromJson(j.value());
                if (!rec.ok()) continue;
                if (rec.value().branch && rec.value().branch->str() != branchId_) continue;
                legacy.emplace_back(hash, std::move(rec).take());
            }
    }
    auto head = service_->snapshot(branchId_);
    if (!head.ok()) return head.error();
    const std::string headHash = edit::canonicalEventHash(head.value().envelope.score);
    const std::string headReason = head.value().revision.reason;
    for (const auto& id : order) {
        Folded& f = byId[id];
        if (f.discarded) {  // MG-4428: a version made from it may still be in the history
            const auto& was = f.parsed.candidate;
            if (was.edit && edit::CandidateStore{}.restore(was.record, f.parsed.base, f.parsed.result, was.extraProtected).ok())
                edits_[id] = *was.edit;
            discarded_.push_back(was);  // MG-5284: the answer it names stays held
            continue;
        }
        FlowCandidate c = f.parsed.candidate;
        c.blobHash = f.blob;
        c.record.approval = f.approval;
        // FR-014: the stop between the commit and the confirmation.
        if (!c.record.approval.approved && c.record.resultHash == headHash &&
            headReason.find("[candidate " + id + "]") != std::string::npos)
            c.record.approval = {true, "user", headReason};
        if (auto st = store_.restore(c.record, f.parsed.base, f.parsed.result, c.extraProtected); !st.ok()) {
            // MG-4186: set aside, not a failure of the whole list.
            setAside(id, st.error().code,
                     st.error().code == "candidate.altered" ? "the saved record names another candidate or no longer matches its scores"
                                                            : "the saved record cannot be restored");
            continue;
        }
        if (c.edit) edits_[id] = *c.edit;
        c.state = c.record.approval.approved ? CandidateState::Approved : CandidateState::Open;
        if (c.baseRevision.empty() || !service_->snapshotAt(c.baseRevision).ok()) c.state = CandidateState::Orphan;
        entries_.push_back(std::move(c));
    }
    for (auto& [hash, rec] : legacy) {
        FlowCandidate c;
        c.record.id = hash;
        c.record.details.tool = "legacy:" + rec.provenance.role;
        c.record.baseToken = rec.baseToken;
        c.record.resultHash = rec.resultHash;
        c.branch = rec.branch ? rec.branch->str() : std::string();
        c.baseRevision = rec.baseRevision.str();
        c.createdAt = rec.createdAt.ms;
        c.state = CandidateState::Legacy;
        c.legacy = true;
        c.blobHash = hash;
        legacy_.push_back(std::move(c));
    }
    for (auto& [id, d] : damagedById) damaged_.push_back(std::move(d));
    std::sort(damaged_.begin(), damaged_.end(), [](const DamagedCandidate& x, const DamagedCandidate& y) { return x.number < y.number; });
    return okStatus();
}

const CandidateEdit* CandidateFlow::editOf(const std::string& id) const {
    const auto it = edits_.find(id);
    return it == edits_.end() ? nullptr : &it->second;
}

int CandidateFlow::keptNumber(const std::string& id) const {
    auto it = keptNumbers_.find(id);
    return it == keptNumbers_.end() ? 0 : it->second;
}

Result<ws::EventRecord> CandidateFlow::makeEvent(const char* kind, const std::string& id, const std::string& extra) {
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json payload = Json::object();
    payload["schema"] = Json(kCandidateFlowEventSchema);
    payload["id"] = Json(id);
    if (!extra.empty()) {
        auto x = Json::parse(extra);
        if (x.ok())
            for (const auto& [k, v] : x.value().asObject()) payload[k] = v;
    }
    return ws::EventRecord{eid.value(), kind, branchId_, payload.dump(), ws::UtcTime{clock_()}};
}

Status CandidateFlow::appendEvent(ws::StoreTransaction& tx, const char* kind, const std::string& id, const std::string& extra) {
    auto ev = makeEvent(kind, id, extra);
    if (!ev.ok()) return ev.error();
    return tx.appendEvent(ev.value());
}

Result<std::string> CandidateFlow::save(const std::string& id, CandidateSource source, std::string note, std::optional<CandidateEdit> edit) {
    const auto* rec = store_.find(id);
    FlowCandidate c;
    c.record = *rec;
    c.source = source;
    c.branch = branchId_;
    c.baseRevision = revisionOfToken(rec->baseToken).value_or("");
    c.createdAt = clock_();
    c.extraProtected = *store_.extraProtectedOf(id);
    c.note = std::move(note);
    c.edit = std::move(edit);
    const std::string bytes = flowCandidateToJson(c, *store_.baseOf(id), *store_.resultOf(id)).dump();
    Json extra = Json::object();
    extra["record"] = Json(ws::contentHash(ws::BlobKind::Candidate, bytes));
    auto ev = makeEvent(kCandidateKeptEvent, id, extra.dump());
    if (!ev.ok()) return ev.error();
    auto tx = service_->store().write();
    if (!tx.ok()) return tx.error();
    auto put = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, bytes);
    if (!put.ok()) return put.error();
    if (auto s = tx.value()->appendEvent(ev.value()); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    c.blobHash = put.value().ref.hash;
    c.state = c.baseRevision.empty() ? CandidateState::Orphan : CandidateState::Open;
    if (c.edit) edits_[id] = *c.edit;
    entries_.push_back(std::move(c));
    return id;
}

Result<std::string> CandidateFlow::keep(const edit::ScopedProposal& proposal, edit::CandidateDetails details, CandidateSource source,
                                        std::string note) {
    if (auto st = checkParameters(details.parameters); !st.ok()) return st.error();
    if (service_->readOnly()) return Result<std::string>::fail("ws.service.read_only", "the project is read-only; the candidate is not kept");
    edit::CandidateStore trial = store_;  // nothing is kept in memory unless it is saved
    auto id = trial.keep(proposal, std::move(details));
    if (!id.ok()) return id.error();
    std::swap(trial, store_);
    auto saved = save(id.value(), source, std::move(note));
    if (!saved.ok()) std::swap(trial, store_);
    return saved;
}

Result<std::string> CandidateFlow::keepEdit(const std::string& parentId, const Composition& result, edit::CandidateDetails details,
                                            CandidateSource source, std::string note) {
    if (auto st = checkParameters(details.parameters); !st.ok()) return st.error();
    if (service_->readOnly()) return Result<std::string>::fail("ws.service.read_only", "the project is read-only; the candidate is not kept");
    // MG-4145: a child with the same notes as its parent is refused (the store compares with the song only)
    if (const Composition* parent = resultOf(parentId); parent && edit::canonicalEventHash(*parent) == edit::canonicalEventHash(result))
        return Result<std::string>::fail("candidate.unchanged", "the edit changes no note of the candidate");
    edit::CandidateStore trial = store_;
    auto id = trial.edit(parentId, result, std::move(details));
    if (!id.ok()) return id.error();
    std::optional<CandidateEdit> edit;  // MG-4428: what is the person's in a model's candidate
    if (const FlowCandidate* from = find(parentId))
        if (auto model = candidateModel(*from)) {
            edit = CandidateEdit{*model, roll::changedNotes(*resultOf(parentId), result)};
            if (from->edit) {  // an edit of an edit: the earlier notes that are still there stay the person's
                std::set<StableId> persons(edit->personNotes.begin(), edit->personNotes.end());
                const std::set<StableId> earlier(from->edit->personNotes.begin(), from->edit->personNotes.end());
                for (const auto& t : result.tracks)
                    for (const auto& n : t.notes)
                        if (earlier.count(n.id)) persons.insert(n.id);
                edit->personNotes.assign(persons.begin(), persons.end());
            }
        }
    std::swap(trial, store_);
    auto saved = save(id.value(), source, std::move(note), std::move(edit));
    if (!saved.ok()) std::swap(trial, store_);
    return saved;
}

std::vector<FlowCandidate> CandidateFlow::list() const {
    std::vector<FlowCandidate> out = entries_;
    for (auto& c : out)
        if (store_.isReserved(c.record.id)) c.state = CandidateState::Reserved;
    out.insert(out.end(), legacy_.begin(), legacy_.end());
    return out;
}

const FlowCandidate* CandidateFlow::find(const std::string& id) const {
    for (const auto& c : entries_)
        if (c.record.id == id) return &c;
    for (const auto& c : legacy_)
        if (c.record.id == id) return &c;
    return nullptr;
}

const Composition* CandidateFlow::baseOf(const std::string& id) const { return store_.baseOf(id); }
const Composition* CandidateFlow::resultOf(const std::string& id) const { return store_.resultOf(id); }

Result<std::optional<Error>> CandidateFlow::flowRefusal(const std::string& id, const ws::Actor& actor) {
    using R = std::optional<Error>;
    if (actor.kind != ws::ActorKind::User) return R(refusal("candidate.person_only", "only the person applies a candidate to the song"));
    if (auto st = reload(); !st.ok()) return st.error();
    const FlowCandidate* c = find(id);
    if (!c) return R(refusal("candidate.unknown", "there is no candidate " + id));
    if (c->legacy) return R(refusal("candidate.legacy", "this is an older candidate record; it is listed only"));
    if (c->state == CandidateState::Orphan) return R(refusal("candidate.orphan", "the version this candidate was made on is gone"));
    // MG-3596 FR-009: a chart patch or repair candidate is applied only after its rechecks against the head, on every
    // surface (the kept candidates panel, the studio, chartpatch::applyPatch).
    if (chartpatch::isChartPatchCandidate(*c))
        if (auto st = chartpatch::recheckApply(*service_, *this, id); !st.ok()) return R(st.error());
    return R();
}

Result<ApplyAnswer> CandidateFlow::applyCheck(const std::string& id, const ws::Actor& actor) {
    auto no = [](const Error& e) { return ApplyAnswer{false, e.code, e.message}; };
    auto pre = flowRefusal(id, actor);
    if (!pre.ok()) return pre.error();
    if (pre.value()) return no(*pre.value());
    auto head = service_->snapshot(branchId_);
    if (!head.ok()) return head.error();
    if (auto st = store_.check(id, head.value().envelope.score, head.value().token.str()); !st.ok()) return no(st.error());
    return ApplyAnswer{true, {}, {}};
}

Result<ws::CommitResult> CandidateFlow::apply(const std::string& id, const ws::Actor& person, const std::string& label) {
    using R = Result<ws::CommitResult>;
    auto pre = flowRefusal(id, person);  // MG-3012: the same checks the proposal screen asks
    if (!pre.ok()) return pre.error();
    if (pre.value()) return *pre.value();
    const FlowCandidate* c = find(id);
    auto head = service_->snapshot(branchId_);
    if (!head.ok()) return head.error();
    const std::string token = head.value().token.str();
    auto result = store_.reserve(id, head.value().envelope.score, token, person.label(), label);
    if (!result.ok()) return result.error();
    auto env = ws::applyManualEdit(head.value().envelope, result.value(), "candidate " + id + " applied");
    if (!env.ok()) {
        (void)store_.release(id);
        return env.error();
    }
    Json extra = Json::object();
    extra["approver"] = Json(person.label());
    extra["label"] = Json(label);
    const std::string x = extra.dump();
    ws::ChangeRequest req;
    req.branch = branchId_;
    req.baseToken = token;
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::Approval;
    req.reason = candidateChangeLabel(label, id);
    req.scope = edit::regenScopeText(c->record.scope);
    req.decision = ws::DecisionInput{ws::DecisionKind::Approve, std::nullopt, "the person applied candidate " + id};
    // MG-4146: a model's work stays the person's approval and names the model (the roll and the export mark read it).
    // MG-4428: an edited one says so; the kept candidate names the person's notes.
    if (auto model = candidateModel(*c))
        req.provider = ws::ProviderRef{c->edit ? std::string(ws::kEditedCandidateProfile) : std::string("candidate.") + candidateSourceName(c->source), *model};
    req.alsoInTransaction = [this, id, x](ws::StoreTransaction& tx, const ws::RevisionId&) {
        return appendEvent(tx, kCandidateApprovedEvent, id, x);
    };
    auto done = service_->commit(req, person);
    if (!done.ok()) {
        (void)store_.release(id);
        return done.error();
    }
    (void)store_.confirm(id);
    for (auto& e : entries_)
        if (e.record.id == id) {
            if (const auto* r = store_.find(id)) e.record.approval = r->approval;
            e.state = CandidateState::Approved;
        }
    return R(done.value());
}

Status CandidateFlow::discard(const std::string& id) {
    if (auto st = reload(); !st.ok()) return st;
    const FlowCandidate* c = find(id);
    if (!c) return refusal("candidate.unknown", "there is no candidate " + id);
    if (c->legacy) return refusal("candidate.legacy", "this is an older candidate record; it is listed only");
    edit::CandidateStore trial = store_;
    if (auto st = trial.discard(id); !st.ok()) return st;
    auto ev = makeEvent(kCandidateDiscardedEvent, id, {});
    if (!ev.ok()) return ev.error();
    auto tx = service_->store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ev.value()); !s.ok()) return s;
    if (auto s = tx.value()->commit(); !s.ok()) return s;
    store_ = std::move(trial);
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const FlowCandidate& e) { return e.record.id == id; }), entries_.end());
    return okStatus();
}

Result<ws::CommitResult> CandidateFlow::undo(const std::string& id, const ws::Actor& person) {
    using R = Result<ws::CommitResult>;
    if (person.kind != ws::ActorKind::User) return refusal("candidate.person_only", "only the person undoes an applied candidate");
    if (auto st = reload(); !st.ok()) return st.error();
    const FlowCandidate* c = find(id);
    if (!c || c->legacy) return refusal("candidate.unknown", "there is no candidate " + id);
    if (c->state == CandidateState::Orphan) return refusal("candidate.orphan", "the version this candidate was made on is gone");
    auto head = service_->snapshot(branchId_);
    if (!head.ok()) return head.error();
    auto target = service_->snapshotAt(c->baseRevision);
    if (!target.ok()) return refusal("candidate.orphan", "the version this candidate was made on is gone");
    // MG-4132: Undo writes the whole base version back, so what Apply wrote besides the score (its plan and intent
    // constraints) must still be the head's; a later change there would be dropped as well.
    std::vector<std::string> beyondScore;
    // MG-4132 with MG-4053: Apply may take the plan text ("mgl.plan") out of the stored song, so the song is compared
    // without it, and the plan text on its own: unchanged when it is the candidate's or what Apply writes today (songs
    // applied by an older build keep it), otherwise named "plan".
    Composition current = head.value().envelope.score;
    if (c->record.approval.approved)
        if (const Composition* result = store_.resultOf(id)) {
            auto applied = ws::applyManualEdit(target.value().envelope, *result, "candidate " + id + " applied");
            const ws::RevisionEnvelope& was = applied.ok() ? applied.value() : target.value().envelope;
            const ws::RevisionEnvelope& now = head.value().envelope;
            const auto planText = [](const Composition& song) -> std::optional<std::string> {
                const auto it = song.metadata.find(wb::kPlanMetadataKey);
                if (it == song.metadata.end()) return std::nullopt;
                return it->second;
            };
            const auto headText = planText(current), keptText = planText(*result), wroteText = planText(was.score);
            // a removed copy is no change (Apply and later edits remove it; the plan itself is compared below)
            if (headText && headText != keptText && headText != wroteText) beyondScore.push_back("plan");
            if (keptText) current.metadata[wb::kPlanMetadataKey] = *keptText;
            else current.metadata.erase(wb::kPlanMetadataKey);
            auto planHash = [](const ws::RevisionEnvelope& e) {
                auto enc = ws::encodeEnvelope(e);
                return enc.ok() && enc.value().plan ? enc.value().plan->hash : std::string();
            };
            if ((was.planState != now.planState || was.detachReason != now.detachReason || planHash(was) != planHash(now)) &&
                beyondScore.empty())
                beyondScore.push_back("plan");
            if (was.constraints != now.constraints) beyondScore.push_back("intent constraints");
        }
    edit::CandidateStore trial = store_;
    auto base = trial.undo(id, current);
    if (!base.ok()) {
        if (base.error().code == "candidate.stale" && !beyondScore.empty()) {  // name every change, score kinds first
            if (const Composition* result = store_.resultOf(id)) {
                auto kinds = edit::songChanges(*result, current);
                if (!kinds.empty()) {
                    kinds.insert(kinds.end(), beyondScore.begin(), beyondScore.end());
                    return refusal("candidate.stale", "the song changed after Apply (" + edit::songChangeText(kinds) + ")");
                }
            }
        }
        return base.error();
    }
    if (!beyondScore.empty())
        return refusal("candidate.stale", "the song changed after Apply (" + edit::songChangeText(beyondScore) + ")");
    if (edit::canonicalEventHash(target.value().envelope.score) != c->record.baseHash)
        return refusal("candidate.altered", "the saved base version no longer matches the record");
    ws::ChangeRequest req;
    req.branch = branchId_;
    req.baseToken = head.value().token.str();
    req.proposed = target.value().envelope;
    req.kind = ws::ChangeKind::Restore;
    req.restoreTarget = target.value().revision.id;
    req.reason = "undo candidate " + id;
    req.scope = edit::regenScopeText(c->record.scope);
    req.alsoInTransaction = [this, id](ws::StoreTransaction& tx, const ws::RevisionId&) { return appendEvent(tx, kCandidateUndoneEvent, id, {}); };
    auto done = service_->commit(req, person);
    if (!done.ok()) return done.error();
    store_ = std::move(trial);
    for (auto& e : entries_)
        if (e.record.id == id) {
            e.record.approval = {};
            e.state = CandidateState::Open;
        }
    return R(done.value());
}

}  // namespace mg::orch
