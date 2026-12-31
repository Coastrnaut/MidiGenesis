// History storage budget (MG-389). Contract: specs/389-mg-389-history-storage-budget/contracts/storage-budget.md.
#include "midigenesis/workspace/storage_budget.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/session_record.h"

namespace mg::ws {
namespace {

constexpr std::size_t kAllEvents = 1000000;
const BlobKind kAllKinds[] = {BlobKind::Score, BlobKind::Plan,      BlobKind::Constraints, BlobKind::Locks,
                              BlobKind::Envelope, BlobKind::Patch, BlobKind::Candidate,   BlobKind::Brief,
                              BlobKind::Diagnostic, BlobKind::Response, BlobKind::Draft};

std::string lowerAscii(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::vector<std::string> componentHashes(const RevisionRecord& r) {
    std::vector<std::string> h{r.envelopeHash, r.scoreHash, r.constraintHash, r.lockHash};
    if (r.planHash) h.push_back(*r.planHash);
    std::sort(h.begin(), h.end());
    h.erase(std::unique(h.begin(), h.end()), h.end());
    return h;
}

// Size and kind of every stored blob (kind recovered from the content hash, which names kind and bytes).
struct BlobInfo {
    std::uint64_t size = 0;
    std::string kind;
};
Result<std::map<std::string, BlobInfo>> blobInfos(StoreReader& rd, const std::set<std::string>& leaveOut = {}) {
    auto inv = rd.inventory();
    if (!inv.ok()) return inv.error();
    std::map<std::string, BlobInfo> out;
    for (const auto& h : inv.value().blobHashes) {
        if (leaveOut.count(h)) continue;
        auto bytes = rd.blobs().get(h);
        if (!bytes.ok()) return bytes.error();
        BlobInfo info{bytes.value().size(), "unknown"};
        for (auto k : kAllKinds)
            if (contentHash(k, bytes.value()) == h) {
                info.kind = std::string(blobKindName(k));
                break;
            }
        out.emplace(h, std::move(info));
    }
    return out;
}

// Everything eligibility depends on, read from one snapshot.
struct Facts {
    std::vector<BranchRecord> branches;
    std::vector<RevisionRecord> revisions;  // ascending sequence
    std::vector<DecisionRecord> decisions;
    std::set<RevisionId> named;
    std::set<RevisionId> rejected;
    std::set<BranchId> checkpointed;
    std::optional<RevisionGraph> graph;  // set by facts()
};

Result<Facts> facts(StoreReader& rd) {
    Facts f;
    auto b = rd.branches();
    if (!b.ok()) return b.error();
    f.branches = std::move(b).take();
    auto g = RevisionGraph::load(rd);
    if (!g.ok()) return g.error();
    f.revisions = g.value().records();
    f.graph = std::move(g).take();
    auto d = rd.decisions(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!d.ok()) return d.error();
    f.decisions = std::move(d).take();
    auto ws = rd.workspace();
    if (!ws.ok()) return ws.error();
    if (ws.value()) {
        auto events = rd.eventsFor(ws.value()->id.str());
        if (!events.ok()) return events.error();
        std::map<std::string, RevisionId> names;  // folded naming events (lower-case name -> version)
        for (const auto& e : events.value()) {
            if (e.kind != "version.named" && e.kind != "version.unnamed") continue;
            auto j = Json::parse(e.payload);
            if (!j.ok() || !j->isObject()) continue;
            const std::string key = lowerAscii(j.value()["name"].asString());
            if (e.kind == "version.unnamed") {
                names.erase(key);
                continue;
            }
            if (auto rev = RevisionId::parse(j.value()["revision"].asString()); rev.ok()) names[key] = rev.value();
        }
        for (const auto& [k, r] : names) f.named.insert(r);
    }
    // Rejections of every place, unless withdrawn (marks only; eligibility unchanged).
    auto rejected = currentlyRejectedCandidates(rd);
    if (!rejected.ok()) return rejected.error();
    for (const auto& r : rejected.value()) f.rejected.insert(r);
    for (const auto& br : f.branches) {
        auto c = rd.latestCheckpoint(br.id);
        if (!c.ok()) return c.error();
        if (c.value()) f.checkpointed.insert(br.id);
    }
    return f;
}

// MG-4263 (FR-013): the draft version that a merge, a promotion or an acceptance of one part names in its record: "" for
// any other record. "partial-merge <version> ..." is a merge or promotion limited to tracks or bars, "partial <version> ..."
// the acceptance of selected bars or tracks (MG-508). Both have one parent, so nothing else names the draft.
std::string takenInPartBy(const RevisionRecord& record) {
    for (const std::string& prefix : {std::string(kPartialMergeScope), std::string("partial ")})
        if (record.scope.compare(0, prefix.size(), prefix) == 0) {
            const std::string rest = record.scope.substr(prefix.size());
            return rest.substr(0, rest.find(' '));
        }
    return {};
}

// What a draft that was taken only in part still holds (FR-013). Every record on another branch that took this draft, in part
// or, by an older program that recorded every limited merge as complete, with the draft as a merge parent, is followed to
// the newest version of its branch, and the draft is compared with that one. Nothing left over in one of them: nothing can
// be lost. nullopt: never taken, or nothing left over.
std::optional<LeftOver> leftOverOf(StoreReader& rd, const Facts& f, const RevisionRecord& draft) {
    std::set<RevisionId> own;  // the draft's own versions, up to this one
    std::map<RevisionId, const RevisionRecord*> byId;
    for (const auto& r : f.revisions) {
        byId[r.id] = &r;
        if (r.branch == draft.branch && f.graph->isAncestor(r.id, draft.id)) own.insert(r.id);
    }
    std::map<RevisionId, std::string> into;  // version to compare with -> its branch name
    for (const auto& r : f.revisions) {
        if (r.branch == draft.branch) continue;
        const auto part = RevisionId::parse(takenInPartBy(r));
        bool took = part.ok() && own.count(part.value()) > 0;
        for (std::size_t i = 1; i < r.parents.size(); ++i) {
            if (!own.count(r.parents[i])) continue;
            const auto merged = byId.find(r.parents[i]);
            // The same notes and settings: that merge took everything (no need to compare).
            took = took || merged == byId.end() || merged->second->scoreHash != r.scoreHash;
        }
        if (!took) continue;
        RevisionId newest = r.id;
        std::string name;
        for (const auto& b : f.branches)
            if (b.id == r.branch) {
                name = b.name;
                if (b.head && f.graph->isAncestor(r.id, *b.head)) newest = *b.head;
            }
        into[newest] = name;
    }
    std::optional<LeftOver> out;
    for (const auto& [version, name] : into) {
        DraftRest rest = draftRest(rd, *f.graph, version, draft.id);
        if (rest.empty()) return std::nullopt;
        const bool better = !out || (!out->rest.unknown.empty() && rest.unknown.empty()) ||
                            (out->rest.unknown.empty() == rest.unknown.empty() && rest.items.size() < out->rest.items.size());
        if (better) out = LeftOver{name, std::move(rest)};
    }
    return out;
}

// `compare`: also look for left-over changes, which reads and compares versions; without it no reason is given for them.
std::vector<CleanupCandidate> evaluate(StoreReader& rd, const Facts& f, bool compare) {
    std::map<RevisionId, const RevisionRecord*> byId;
    for (const auto& r : f.revisions) byId[r.id] = &r;
    std::uint64_t newest = 0;
    for (const auto& r : f.revisions) newest = std::max(newest, r.sequence);
    std::vector<CleanupCandidate> out;
    for (const auto& b : f.branches) {
        if (b.kind == BranchKind::Main || !b.head) continue;
        auto it = byId.find(*b.head);
        if (it == byId.end()) continue;
        const RevisionRecord& v = *it->second;
        if (v.author.rfind("agent:", 0) != 0 || v.branch != b.id) continue;
        CleanupCandidate c;
        c.revision = v.id;
        c.branch = b.id;
        c.branchName = b.name;
        c.role = v.author.substr(6);
        c.hash = v.envelopeHash;
        std::set<std::string> reasons;
        for (const auto& r : f.revisions) {
            if (r.id == v.id) continue;
            if (r.branch == b.id) reasons.insert("not_alone");
            for (std::size_t i = 0; i < r.parents.size(); ++i)
                if (r.parents[i] == v.id) reasons.insert(i == 0 ? "base_of_other_work" : "merge_parent");
            if (r.envelopeHash == v.envelopeHash) reasons.insert("content_kept_elsewhere");
        }
        for (const auto& o : f.branches)
            if (o.id != b.id && (o.head == v.id || o.forkedFrom == v.id)) reasons.insert("branch_head_elsewhere");
        for (const auto& d : f.decisions) {
            if (d.baseRevision == v.id || d.resultRevision == v.id) reasons.insert("decision");
            if (d.kind == DecisionKind::Reject && d.baseRevision == v.id) c.rejected = true;
        }
        if (f.rejected.count(v.id)) c.rejected = true;
        if (f.named.count(v.id)) reasons.insert("named");
        if (f.checkpointed.count(b.id)) reasons.insert("checkpoint");
        if (compare) c.leftOver = leftOverOf(rd, f, v);
        if (c.leftOver) reasons.insert(c.leftOver->rest.unknown.empty() ? kReasonRestNotMerged : kReasonRestUnknown);
        // The newest version keeps the workspace sequence counter (sequences are never reused).
        if (v.sequence == newest) reasons.insert("newest_version");
        c.reasons.assign(reasons.begin(), reasons.end());
        c.eligible = c.reasons.empty();
        c.onlyLeftOver = c.leftOver && c.reasons.size() == 1;
        out.push_back(std::move(c));
    }
    std::sort(out.begin(), out.end(), [&](const CleanupCandidate& a, const CleanupCandidate& b) {
        return byId.at(a.revision)->sequence > byId.at(b.revision)->sequence;
    });
    return out;
}

}  // namespace

Result<std::map<std::string, KindTotal>> storedKinds(StoreReader& rd, const std::set<std::string>& leaveOut) {
    auto infos = blobInfos(rd, leaveOut);
    if (!infos.ok()) return infos.error();
    std::map<std::string, KindTotal> out;
    for (const auto& [h, info] : infos.value()) {
        ++out[info.kind].count;
        out[info.kind].bytes += info.size;
    }
    return out;
}

Result<StorageReport> measureStorage(StoreReader& rd) {
    auto infos = blobInfos(rd);
    if (!infos.ok()) return infos.error();
    auto f = facts(rd);
    if (!f.ok()) return f.error();
    StorageReport r;
    for (const auto& [h, info] : infos.value()) {
        auto& k = r.kinds[info.kind];
        ++k.count;
        k.bytes += info.size;
        ++r.totalBlobs;
        r.totalBytes += info.size;
    }
    auto sizeOf = [&](const std::string& h) -> std::uint64_t {
        auto it = infos.value().find(h);
        return it == infos.value().end() ? 0 : it->second.size;
    };
    const auto candidates = evaluate(rd, f.value(), false);
    std::set<RevisionId> candidateSet;
    for (const auto& c : candidates) candidateSet.insert(c.revision);
    std::set<std::string> seen;
    std::map<std::string, bool> usedByNonCandidate;
    for (const auto& rec : f.value().revisions) {
        VersionGrowth g{rec.sequence, rec.id, 0};
        // Every component reference counts (a version referring to the same blob twice counts twice).
        std::vector<std::string> refs{rec.envelopeHash, rec.scoreHash, rec.constraintHash, rec.lockHash};
        if (rec.planHash) refs.push_back(*rec.planHash);
        for (const auto& h : refs) r.referencedBytes += sizeOf(h);
        for (const auto& h : componentHashes(rec)) {
            if (seen.insert(h).second) {
                g.addedBytes += sizeOf(h);
                r.storedVersionBytes += sizeOf(h);
            }
            bool& used = usedByNonCandidate[h];
            used = used || !candidateSet.count(rec.id);
        }
        r.growth.push_back(g);
    }
    r.versions = f.value().revisions.size();
    r.sharedBytes = r.referencedBytes - r.storedVersionBytes;
    r.candidates = candidates.size();
    for (const auto& [h, used] : usedByNonCandidate)
        if (!used) r.candidateOnlyBytes += sizeOf(h);
    if (auto it = r.kinds.find("draft"); it != r.kinds.end()) r.draftBytes = it->second.bytes;
    return r;
}

std::vector<StorageConsumer> storageConsumers(const StorageReport& report) {
    static const std::map<std::string, std::string> names{
        {"score", "Notes and tracks"},   {"plan", "Song plans"},          {"constraints", "Musical constraints"},
        {"locks", "Locks"},              {"envelope", "Version records"}, {"patch", "Proposed changes"},
        {"candidate", "Assistant candidate records"}, {"brief", "Briefs"}, {"diagnostic", "Check results"},
        {"response", "Assistant answers"}, {"draft", "Unsaved drafts"}};
    std::vector<StorageConsumer> out;
    for (const auto& [kind, total] : report.kinds) {
        const auto it = names.find(kind);
        out.push_back({kind, it == names.end() ? "Other content" : it->second, total.bytes, total.count});
    }
    std::sort(out.begin(), out.end(), [](const StorageConsumer& a, const StorageConsumer& b) {
        return a.bytes != b.bytes ? a.bytes > b.bytes : a.kind < b.kind;
    });
    return out;
}

std::vector<VersionGrowth> largestVersions(const StorageReport& report, std::size_t limit) {
    std::vector<VersionGrowth> out;
    for (const auto& g : report.growth)
        if (g.addedBytes > 0) out.push_back(g);
    std::sort(out.begin(), out.end(), [](const VersionGrowth& a, const VersionGrowth& b) {
        return a.addedBytes != b.addedBytes ? a.addedBytes > b.addedBytes : a.sequence > b.sequence;
    });
    if (out.size() > limit) out.resize(limit);
    return out;
}

Result<StorageBudget> currentBudget(StoreReader& rd, const WorkspaceId& workspace) {
    auto events = rd.eventsFor(workspace.str());
    if (!events.ok()) return events.error();
    StorageBudget out;
    for (const auto& e : events.value()) {  // oldest first: the newest valid record wins
        if (e.kind != kStorageBudgetEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) continue;
        const auto limit = j.value()["limit_bytes"].asInt();
        const auto pct = j.value()["warn_percent"].asInt();
        if (limit < static_cast<std::int64_t>(kMinBudgetBytes) || limit > static_cast<std::int64_t>(kMaxBudgetBytes) || pct < 1 || pct > 99)
            continue;
        out = StorageBudget{static_cast<std::uint64_t>(limit), static_cast<int>(pct), j.value()["actor"].asString(), e.createdAt};
    }
    return out;
}

Result<StorageBudget> setStorageBudget(WorkspaceService& service, std::uint64_t limitBytes, int warnPercent, const Actor& caller) {
    using R = Result<StorageBudget>;
    if (service.readOnly()) return R::fail("ws.service.read_only", "workspace is open read-only");
    if (caller.kind != ActorKind::User) return R::fail("ws.service.not_permitted", "only the person sets the storage budget");
    if (limitBytes < kMinBudgetBytes || limitBytes > kMaxBudgetBytes || warnPercent < 1 || warnPercent > 99)
        return R::fail("ws.storage.quota", "a storage budget is 1 MiB..1 TiB with a warning at 1..99 percent");
    auto id = processIdGenerator().next<IdKind::Event>();
    if (!id.ok()) return id.error();
    StorageBudget out{limitBytes, warnPercent, caller.label(), utcNow()};
    Json j = Json::object();
    j["actor"] = Json(out.setBy);
    j["limit_bytes"] = Json(static_cast<std::int64_t>(limitBytes));
    j["warn_percent"] = Json(warnPercent);
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(EventRecord{id.value(), kStorageBudgetEvent, service.info().id.str(), j.dump(), out.setAt}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return out;
}

std::string_view budgetLevelName(BudgetLevel l) {
    switch (l) {
        case BudgetLevel::Ok: return "ok";
        case BudgetLevel::Approaching: return "approaching";
        case BudgetLevel::Over: return "over";
    }
    return "ok";
}

BudgetLevel budgetLevel(const StorageReport& report, const StorageBudget& budget) {
    if (report.totalBytes > budget.limitBytes) return BudgetLevel::Over;
    if (report.totalBytes * 100 >= budget.limitBytes * static_cast<std::uint64_t>(budget.warnPercent)) return BudgetLevel::Approaching;
    return BudgetLevel::Ok;
}

namespace {
// The object in a record, or an empty one when it is damaged or has another schema.
Json recordOf(const std::string& payload, const char* schema) {
    auto j = Json::parse(payload);
    return j.ok() && j->isObject() && j.value()["schema"].asString() == schema ? j.value() : Json::object();
}

// MG-2900: the version that an inbox decision rejects. The decision names a candidate record, the record names the version.
std::optional<RevisionId> rejectedInInbox(StoreReader& rd, const Json& decision) {
    if (decision["choice"].asString() != "reject" || !decision["candidate"].isString()) return std::nullopt;
    auto text = rd.blobs().get(decision["candidate"].asString(), BlobKind::Candidate);
    if (!text.ok()) return std::nullopt;
    auto record = Json::parse(text.value(), Json::ownTextLimits(kMaxBlobBytes));  // MG-4922
    if (!record.ok() || !record->isObject()) return std::nullopt;
    auto version = RevisionId::parse(record.value()["candidateRevision"].asString());
    return version.ok() ? std::optional<RevisionId>(version.value()) : std::nullopt;
}

// The newest typed text of a branch that can be read, as storedDrafts finds it (MG-4387 FR-012), from a reader that is open already.
struct TypedTextAt {
    DraftBundle bundle;
    UtcTime at{};
};
Result<std::optional<TypedTextAt>> newestTypedText(StoreReader& rd, const BranchId& branch) {
    std::set<std::string> looked;
    std::size_t next = 0;
    for (std::size_t limit = 64;; limit *= 8) {
        auto records = rd.draftCheckpoints(branch, limit);
        if (!records.ok()) return records.error();
        for (; next < records->size(); ++next) {
            const CheckpointRecord& r = records.value()[next];
            if (!looked.insert(*r.draftHash).second) continue;
            if (looked.size() > kTextRowLimit) return std::optional<TypedTextAt>{};
            auto draft = rd.blobs().get(*r.draftHash, BlobKind::Draft);
            auto bundle = draft.ok() ? DraftBundle::parse(draft.value()) : Result<DraftBundle>(draft.error());
            if (bundle.ok() && typedText(bundle.value())) return std::optional<TypedTextAt>(TypedTextAt{std::move(bundle).take(), r.createdAt});
        }
        if (records->size() < limit) return std::optional<TypedTextAt>{};
    }
}

// MG-2900: programs before MG-2900 kept a rejection in the composer session only in its saved state.
Status addSavedSessionRejections(StoreReader& rd, std::map<RevisionId, std::vector<RejectionStep>>& steps) {
    auto branches = rd.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& branch : branches.value()) {
        auto saved = newestTypedText(rd, branch.id);
        if (!saved.ok()) return saved.error();
        if (!saved.value()) continue;
        const auto text = saved.value()->bundle.get(kSessionDraftKey);
        if (!text) continue;
        auto session = parseSessionRecord(*text);
        if (!session.ok()) continue;
        for (const auto& p : session->proposals) {
            if (p.status != "rejected" || !p.candidateRevision) continue;
            auto& list = steps[*p.candidateRevision];  // the saved state has no time of its own: it is the oldest step
            if (list.empty() || !list.front().rejected)
                list.insert(list.begin(), RejectionStep{true, EventId{}, p.candidateHash, "user", {}, saved.value()->at, 0});
        }
    }
    return okStatus();
}
}  // namespace

Result<std::map<RevisionId, std::vector<RejectionStep>>> rejectionSteps(StoreReader& rd) {
    auto all = rd.events(kAllEvents);  // newest first
    if (!all.ok()) return all.error();
    std::map<RevisionId, std::vector<RejectionStep>> steps;
    std::size_t order = 0;
    for (auto e = all.value().rbegin(); e != all.value().rend(); ++e) {  // oldest first
        ++order;
        const bool shared = e->kind == kCandidateRejectedEvent, command = e->kind == kStudioProposalRejectedEvent;
        const bool inbox = e->kind == "mode.decision", withdrawn = e->kind == kCandidateReinstatedEvent;
        if (!shared && !command && !inbox && !withdrawn) continue;
        const Json j = recordOf(e->payload, inbox ? "mg.mode.decision/1" : command ? "mg.studio.proposal/1" : kRejectionSchema);
        if (withdrawn && j["schema"].isNull()) continue;  // a damaged withdrawal opens nothing
        std::optional<RevisionId> version;
        if (inbox) {
            version = rejectedInInbox(rd, j);
        } else if (e->subject) {
            if (auto id = RevisionId::parse(*e->subject); id.ok()) version = id.value();
        }
        if (!version) continue;
        auto& list = steps[*version];
        // The command line's and the inbox's own record beside the shared record of the same decision is no second step.
        if ((command || inbox) && !list.empty() && list.back().rejected) continue;
        const std::string actor = command ? std::string("user") : j["actor"].asString();
        list.push_back(RejectionStep{!withdrawn, e->id, j["candidate_hash"].asString(), actor, j[command ? "reason" : "rationale"].asString(), e->createdAt, order});
    }
    if (auto s = addSavedSessionRejections(rd, steps); !s.ok()) return s.error();
    return steps;
}

Result<std::vector<RevisionId>> currentlyRejectedCandidates(StoreReader& rd) {
    auto steps = rejectionSteps(rd);
    if (!steps.ok()) return steps.error();
    std::vector<std::pair<std::size_t, RevisionId>> found;
    for (const auto& [version, list] : steps.value())
        if (list.back().rejected) found.emplace_back(list.back().order, version);
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<RevisionId> out;
    for (const auto& f : found) out.push_back(f.second);
    return out;
}

Result<std::set<RevisionId>> RejectedVersions::now(StoreReader& rd) {
    auto last = rd.events(1);
    if (!last.ok()) return last.error();
    const std::string newest = last->empty() ? std::string() : last->front().id.str();
    if (newest_.empty() || newest != newest_) {
        newest_.clear();
        ++reads_;
        auto steps = rejectionSteps(rd);
        if (!steps.ok()) return steps.error();
        versions_.clear();
        for (const auto& [version, list] : steps.value())
            if (list.back().rejected) versions_.insert(version);
        if (rd.whole().ok()) newest_ = newest;  // MG-5313: a list that broke off is not kept
    }
    return versions_;
}

Status refuseRejectedCandidate(StoreReader& rd, const RevisionId& candidate) {
    auto steps = rejectionSteps(rd);
    if (!steps.ok()) return steps.error();
    if (auto it = steps->find(candidate); it != steps->end() && it->second.back().rejected)
        return Status::fail("ws.promote.rejected", "version " + candidate.str() + " was rejected; reinstate it before promoting it");
    if (rd.whole().ok()) return okStatus();
    // MG-5313: the song's list of events broke off. The version's own records are found by its id and can lie behind the damage.
    auto own = rd.eventsFor(candidate.str());  // oldest first
    if (!own.ok()) return own.error();
    bool rejected = false;
    for (const auto& e : own.value()) {
        if (e.kind == kCandidateRejectedEvent || e.kind == kStudioProposalRejectedEvent) rejected = true;
        else if (e.kind == kCandidateReinstatedEvent && !recordOf(e.payload, kRejectionSchema)["schema"].isNull()) rejected = false;
    }
    if (rejected)
        return Status::fail("ws.promote.rejected", "version " + candidate.str() + " was rejected; reinstate it before promoting it");
    return okStatus();
}

Result<std::vector<CleanupCandidate>> cleanupCandidates(StoreReader& rd) {
    auto f = facts(rd);
    if (!f.ok()) return f.error();
    return evaluate(rd, f.value(), true);
}

std::string leftOverText(const LeftOver& leftOver) {
    const std::string into = leftOver.into.empty() ? std::string("the song") : leftOver.into;
    if (!leftOver.rest.unknown.empty())
        return "it cannot be told whether it holds changes that are not in " + into + " (" + leftOver.rest.unknown + ")";
    std::string parts;
    for (const RestPart& p : leftOver.rest.parts) parts += (parts.empty() ? "" : "; ") + restPartText(p);
    return "it still holds changes that are not in " + into + ": " + parts;
}

std::string cleanupPlanJson(const CleanupPlan& plan) {
    Json j = Json::object();
    Json blobs = Json::array(), branches = Json::array(), revisions = Json::array();
    for (const auto& h : plan.blobs) blobs.push(Json(h));
    for (const auto& b : plan.branches) branches.push(Json(b.str()));
    for (const auto& r : plan.revisions) revisions.push(Json(r.str()));
    j["blobs"] = blobs;
    j["branches"] = branches;
    j["freed_bytes"] = Json(static_cast<std::int64_t>(plan.freedBytes));
    if (!plan.losses.empty()) {  // MG-4263; a plan without losses keeps its code
        Json losses = Json::array();
        for (const CleanupLoss& l : plan.losses) {
            Json items = Json::array();
            for (const std::string& item : l.leftOver.rest.items) items.push(Json(item));
            Json o = Json::object();
            o["into"] = Json(l.leftOver.into);
            o["items"] = items;
            o["revision"] = Json(l.revision.str());
            o["unknown"] = Json(l.leftOver.rest.unknown);
            losses.push(std::move(o));
        }
        j["losses"] = losses;
    }
    j["revisions"] = revisions;
    j["schema"] = Json(kCleanupSchema);
    return j.dump();
}

Result<CleanupPlan> previewCleanup(StoreReader& rd, const std::vector<RevisionId>& revisions, bool loseLeftOver) {
    using R = Result<CleanupPlan>;
    std::set<RevisionId> wanted(revisions.begin(), revisions.end());
    if (wanted.empty()) return R::fail("ws.cleanup.empty", "choose at least one candidate to remove");
    if (wanted.size() > kMaxCleanupCandidates)
        return R::fail("ws.cleanup.too_many", "remove at most " + std::to_string(kMaxCleanupCandidates) + " candidates at a time");
    auto f = facts(rd);
    if (!f.ok()) return f.error();
    const auto candidates = evaluate(rd, f.value(), true);
    CleanupPlan plan;
    for (const auto& id : wanted) {
        auto it = std::find_if(candidates.begin(), candidates.end(), [&](const CleanupCandidate& c) { return c.revision == id; });
        if (it == candidates.end()) return R::fail("ws.cleanup.ineligible", id.str() + " is not an assistant candidate that can be removed");
        if (it->onlyLeftOver && !loseLeftOver)
            return R::fail("ws.cleanup.left_over", id.str() + " on " + it->branchName + ": " + leftOverText(*it->leftOver) +
                                                       "; removing it needs its own yes, what only it holds is lost for good; nothing was removed");
        if (!it->eligible && !it->onlyLeftOver) return R::fail("ws.cleanup.ineligible", id.str() + " is still used (" + it->reasons.front() + ")");
        if (it->onlyLeftOver) plan.losses.push_back({id, it->branchName, *it->leftOver});
        plan.revisions.push_back(id);
        plan.branches.push_back(it->branch);
        plan.branchNames.push_back(it->branchName);
    }
    std::sort(plan.branches.begin(), plan.branches.end());
    // Content only the removed versions use.
    std::set<std::string> removed, kept;
    for (const auto& r : f.value().revisions)
        for (const auto& h : componentHashes(r)) (wanted.count(r.id) ? removed : kept).insert(h);
    // Sizes are read blob by blob (a write transaction offers no inventory listing).
    for (const auto& h : removed)
        if (!kept.count(h)) {
            auto bytes = rd.blobs().get(h);
            if (!bytes.ok()) return bytes.error();
            plan.blobs.push_back(h);
            plan.freedBytes += bytes.value().size();
        }
    plan.code = sha256Hex(cleanupPlanJson(plan));
    return plan;
}

}  // namespace mg::ws
