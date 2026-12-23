// History storage budget (MG-389). Contract: specs/389-mg-389-history-storage-budget/contracts/storage-budget.md.
#include "midigenesis/workspace/storage_budget.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/revision_graph.h"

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
Result<std::map<std::string, BlobInfo>> blobInfos(StoreReader& rd) {
    auto inv = rd.inventory();
    if (!inv.ok()) return inv.error();
    std::map<std::string, BlobInfo> out;
    for (const auto& h : inv.value().blobHashes) {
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
    std::set<RevisionId> modeRejected;
    std::set<BranchId> checkpointed;
};

Result<Facts> facts(StoreReader& rd) {
    Facts f;
    auto b = rd.branches();
    if (!b.ok()) return b.error();
    f.branches = std::move(b).take();
    auto g = RevisionGraph::load(rd);
    if (!g.ok()) return g.error();
    f.revisions = g.value().records();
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
    // Guided-mode patch rejections name an MG-363 candidate record; the record names the candidate version.
    auto all = rd.events(kAllEvents);
    if (!all.ok()) return all.error();
    for (const auto& e : all.value()) {
        if (e.kind != "mode.decision") continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject() || j.value()["choice"].asString() != "reject" || !j.value()["candidate"].isString()) continue;
        auto rec = rd.blobs().get(j.value()["candidate"].asString(), BlobKind::Candidate);
        if (!rec.ok()) continue;
        auto rj = Json::parse(rec.value());
        if (!rj.ok() || !rj->isObject()) continue;
        if (auto rev = RevisionId::parse(rj.value()["candidateRevision"].asString()); rev.ok()) f.modeRejected.insert(rev.value());
    }
    // MG-509 reject-and-retain records: the newest record per candidate decides (marks only; eligibility unchanged).
    auto kept = currentlyRejectedCandidates(rd);
    if (!kept.ok()) return kept.error();
    for (const auto& r : kept.value()) f.modeRejected.insert(r);
    for (const auto& br : f.branches) {
        auto c = rd.latestCheckpoint(br.id);
        if (!c.ok()) return c.error();
        if (c.value()) f.checkpointed.insert(br.id);
    }
    return f;
}

std::vector<CleanupCandidate> evaluate(const Facts& f) {
    std::map<RevisionId, const RevisionRecord*> byId;
    for (const auto& r : f.revisions) byId[r.id] = &r;
    std::uint64_t newest = 0;
    for (const auto& r : f.revisions) newest = std::max(newest, r.sequence);
    // MG-4263 (FR-013): versions that a merge limited to tracks or bars took in part. Such a version, and every later
    // version of its draft, still holds changes that were not merged, so the cleanup never offers it.
    std::set<std::string> takenInPart;
    const std::string partial = kPartialMergeScope;
    for (const auto& r : f.revisions)
        if (r.scope.compare(0, partial.size(), partial) == 0) {
            const std::string rest = r.scope.substr(partial.size());
            takenInPart.insert(rest.substr(0, rest.find(' ')));
        }
    const auto hasRest = [&](const RevisionRecord& head) {
        std::vector<RevisionId> todo{head.id};
        std::set<RevisionId> seen;
        while (!todo.empty()) {
            const RevisionId id = todo.back();
            todo.pop_back();
            if (!seen.insert(id).second) continue;
            if (takenInPart.count(id.str())) return true;
            auto at = byId.find(id);
            if (at == byId.end() || at->second->branch != head.branch) continue;  // only the draft's own versions
            for (const auto& p : at->second->parents) todo.push_back(p);
        }
        return false;
    };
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
        if (f.modeRejected.count(v.id)) c.rejected = true;
        if (f.named.count(v.id)) reasons.insert("named");
        if (f.checkpointed.count(b.id)) reasons.insert("checkpoint");
        if (!takenInPart.empty() && hasRest(v)) reasons.insert("rest_not_merged");
        // The newest version keeps the workspace sequence counter (sequences are never reused).
        if (v.sequence == newest) reasons.insert("newest_version");
        c.reasons.assign(reasons.begin(), reasons.end());
        c.eligible = c.reasons.empty();
        out.push_back(std::move(c));
    }
    std::sort(out.begin(), out.end(), [&](const CleanupCandidate& a, const CleanupCandidate& b) {
        return byId.at(a.revision)->sequence > byId.at(b.revision)->sequence;
    });
    return out;
}

}  // namespace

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
    const auto candidates = evaluate(f.value());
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

Result<std::vector<RevisionId>> currentlyRejectedCandidates(StoreReader& rd) {
    auto all = rd.events(kAllEvents);  // newest first
    if (!all.ok()) return all.error();
    std::set<std::string> decided;
    std::vector<RevisionId> out;
    for (const auto& e : all.value()) {
        const bool rejected = e.kind == kCandidateRejectedEvent;
        if ((!rejected && e.kind != kCandidateReinstatedEvent) || !e.subject) continue;
        if (!decided.insert(*e.subject).second) continue;  // an older record of a candidate already decided
        if (!rejected) continue;
        if (auto rev = RevisionId::parse(*e.subject); rev.ok()) out.push_back(rev.value());
    }
    return out;
}

Result<std::vector<CleanupCandidate>> cleanupCandidates(StoreReader& rd) {
    auto f = facts(rd);
    if (!f.ok()) return f.error();
    return evaluate(f.value());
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
    j["revisions"] = revisions;
    j["schema"] = Json(kCleanupSchema);
    return j.dump();
}

Result<CleanupPlan> previewCleanup(StoreReader& rd, const std::vector<RevisionId>& revisions) {
    using R = Result<CleanupPlan>;
    std::set<RevisionId> wanted(revisions.begin(), revisions.end());
    if (wanted.empty()) return R::fail("ws.cleanup.empty", "choose at least one candidate to remove");
    if (wanted.size() > kMaxCleanupCandidates)
        return R::fail("ws.cleanup.too_many", "remove at most " + std::to_string(kMaxCleanupCandidates) + " candidates at a time");
    auto f = facts(rd);
    if (!f.ok()) return f.error();
    const auto candidates = evaluate(f.value());
    CleanupPlan plan;
    for (const auto& id : wanted) {
        auto it = std::find_if(candidates.begin(), candidates.end(), [&](const CleanupCandidate& c) { return c.revision == id; });
        if (it == candidates.end()) return R::fail("ws.cleanup.ineligible", id.str() + " is not an assistant candidate that can be removed");
        if (!it->eligible) return R::fail("ws.cleanup.ineligible", id.str() + " is still used (" + it->reasons.front() + ")");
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
