// Candidate branch promotion (MG-507). Contract: specs/507-mg-507-candidate-branch-promotion/contracts/candidate-branch.md.
#include "midigenesis/orchestration/candidate_branch.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"

namespace mg::orch {
namespace {

std::string lowerAscii(std::string s) {
    for (auto& ch : s)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return s;
}

bool isRecordHash(std::string_view s) {
    if (s.size() != 64) return false;
    return std::all_of(s.begin(), s.end(), [](char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); });
}

// Newest MG-363 record (hash) whose candidate.stored event names `revision`; empty when none.
Result<std::string> recordHashFor(ws::WorkspaceService& service, const ws::RevisionId& revision) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxCandidateEventsScanned);  // newest first
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.kind != kCandidateStoredEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j->isObject()) continue;
        if (j.value()["candidateRevision"].asString() == revision.str()) return j.value()["record"].asString();
    }
    return std::string();
}

Result<std::string> branchNameOf(ws::WorkspaceService& service, const ws::BranchId& id) {
    auto bs = service.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value())
        if (b.id == id) return b.name;
    return std::string();
}

bool sameBranch(const ws::BranchRecord& a, const ws::BranchRecord& b) {
    return a.id == b.id && a.name == b.name && a.kind == b.kind && a.head == b.head && a.forkedFrom == b.forkedFrom && a.archived == b.archived;
}

struct PromotedEvent {
    ws::RevisionId candidate;
    std::string candidateHash, candidateAuthor, branch, decision, actor, record, versionName;
    ws::UtcTime at;
};

// Every alternative-mode candidate.promoted record, oldest first.
Result<std::vector<PromotedEvent>> promotedEvents(ws::WorkspaceService& service) {
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxCandidateEventsScanned);  // newest first
    if (!evs.ok()) return evs.error();
    std::vector<PromotedEvent> out;
    for (auto it = evs.value().rbegin(); it != evs.value().rend(); ++it) {
        if (it->kind != ws::kCandidatePromotedEvent) continue;
        auto j = Json::parse(it->payload);
        if (!j.ok() || !j->isObject()) continue;
        const Json& p = j.value();
        if (p["schema"].asString() != ws::kPromotionSchema || p["mode"].asString() != "alternative") continue;
        auto rev = ws::RevisionId::parse(p["candidate"].asString());
        if (!rev.ok()) continue;
        PromotedEvent e{rev.value(), p["candidate_hash"].asString(), p["candidate_author"].asString(), p["branch"].asString(),
                        p["decision"].asString(), p["actor"].asString(), p.contains("record") ? p["record"].asString() : std::string(),
                        p.contains("version_name") ? p["version_name"].asString() : std::string(), it->createdAt};
        out.push_back(std::move(e));
    }
    return out;
}

Result<AlternativeOrigin> originOf(ws::WorkspaceService& service, const PromotedEvent& e, const ws::BranchRecord& branch) {
    AlternativeOrigin o;
    o.branch = branch.id;
    o.branchName = branch.name;
    o.candidate = e.candidate;
    o.candidateHash = e.candidateHash;
    o.author = e.candidateAuthor;
    o.role = e.candidateAuthor.rfind("agent:", 0) == 0 ? e.candidateAuthor.substr(6) : std::string();
    o.decision = e.decision;
    o.actor = e.actor;
    o.promotedAt = e.at;
    o.versionName = e.versionName;
    o.recordHash = e.record;
    if (auto meta = service.revisionMetadata(e.candidate.str()); meta.ok()) o.provider = meta->provider;
    // Re-verify the candidate's content against the recorded identity (never report an unverifiable origin as verified).
    auto snap = service.snapshotAt(e.candidate.str());
    if (!snap.ok()) {
        o.verifyError = snap.error().code;
    } else if (snap->revision.envelopeHash != e.candidateHash) {
        o.verifyError = "ws.promote.hash";
    } else {
        o.verified = true;
    }
    if (!e.record.empty()) {
        auto loaded = loadCandidate(service, e.record);
        if (loaded.ok()) {
            o.record = loaded->record;
        } else if (o.verified) {
            o.verified = false;
            o.verifyError = loaded.error().code;
        }
    }
    return o;
}

}  // namespace

Result<SelectedCandidate> resolveSelection(ws::WorkspaceService& service, const CandidateSelection& sel) {
    using R = Result<SelectedCandidate>;
    if (sel.candidate.empty()) return R::fail("cand.select", "no candidate is selected");
    if (sel.expectedHash.empty()) return R::fail("cand.select", "the content identity the person saw is required");
    SelectedCandidate out;
    std::optional<LoadedCandidate> loaded;
    std::string revisionText;
    if (sel.candidate.rfind("rev_", 0) == 0) {
        revisionText = sel.candidate;
    } else if (isRecordHash(sel.candidate)) {
        auto l = loadCandidate(service, sel.candidate);
        if (!l.ok()) {
            if (l.error().code.rfind("cand.", 0) == 0) return l.error();
            return R::fail("cand.record", "the candidate record cannot be read (" + l.error().code + ")");
        }
        if (l->record.candidateHash != sel.expectedHash)
            return R::fail("cand.integrity", "the candidate record names other content than the one selected");
        out.recordHash = sel.candidate;
        revisionText = l->record.candidateRevision.str();
        loaded = std::move(l).take();
    } else {
        return R::fail("cand.select", "a selection is a version id or a candidate record hash");
    }
    auto snap = ws::verifyCandidate(service, revisionText, sel.expectedHash);
    if (!snap.ok()) {
        if (snap.error().code.rfind("ws.id.", 0) == 0) return R::fail("ws.service.revision", "malformed version id");
        return snap.error();
    }
    out.revision = snap->revision.id;
    out.hash = snap->revision.envelopeHash;
    out.author = snap->revision.author;
    out.role = out.author.substr(6);
    auto bn = branchNameOf(service, snap->revision.branch);
    if (!bn.ok()) return bn.error();
    out.branch = bn.value();
    if (auto meta = service.revisionMetadata(out.revision.str()); meta.ok()) out.provider = meta->provider;
    if (!loaded) {
        auto rh = recordHashFor(service, out.revision);
        if (!rh.ok()) return rh.error();
        if (!rh.value().empty()) {
            auto l = loadCandidate(service, rh.value());
            if (l.ok() && l->record.candidateHash == out.hash) {
                out.recordHash = rh.value();
                loaded = std::move(l).take();
            }
        }
    }
    if (loaded) out.record = loaded->record;
    return out;
}

Result<std::string> suggestAlternativeName(ws::WorkspaceService& service, const SelectedCandidate& selected) {
    auto bs = service.branches();
    if (!bs.ok()) return bs.error();
    std::set<std::string> taken;
    for (const auto& b : bs.value()) taken.insert(lowerAscii(b.name));
    std::string stem = (selected.role.empty() ? std::string("candidate") : selected.role) + " alternative";
    if (stem.size() > ws::kMaxBranchNameBytes - 8) stem.resize(ws::kMaxBranchNameBytes - 8);
    if (!taken.count(lowerAscii(stem))) return stem;
    for (int n = 2;; ++n) {
        std::string name = stem + " " + std::to_string(n);
        if (!taken.count(lowerAscii(name))) return name;
    }
}

Result<BranchPromotionReceipt> keepAsAlternative(ws::WorkspaceService& service, const CandidateSelection& selection, std::string name,
                                                 std::string versionName, std::string rationale, const ws::Actor& caller) {
    auto selected = resolveSelection(service, selection);
    if (!selected.ok()) return selected.error();
    auto beforeBranches = service.branches();
    if (!beforeBranches.ok()) return beforeBranches.error();
    auto mainBefore = service.snapshot("main");
    if (!mainBefore.ok()) return mainBefore.error();
    auto earlier = alternativesOfCandidate(service, selected->revision);
    if (!earlier.ok()) return earlier.error();

    ws::PromotionRequest req;
    req.candidate = selected->revision.str();
    req.candidateHash = selected->hash;
    req.alternativeName = std::move(name);
    req.versionName = std::move(versionName);
    req.rationale = std::move(rationale);
    if (!selected->recordHash.empty()) req.recordHash = selected->recordHash;
    auto promoted = service.promoteCandidate(req, caller);
    if (!promoted.ok()) return promoted.error();

    BranchPromotionReceipt out;
    out.promotion = std::move(promoted).take();
    out.candidate = std::move(selected).take();
    out.mainTokenBefore = mainBefore->token.str();
    for (const auto& e : earlier.value()) out.earlierAlternatives.push_back(e.branchName);
    auto mainAfter = service.snapshot("main");
    if (!mainAfter.ok()) return mainAfter.error();
    out.mainTokenAfter = mainAfter->token.str();
    auto afterBranches = service.branches();
    if (!afterBranches.ok()) return afterBranches.error();
    for (const auto& b : beforeBranches.value()) {
        auto it = std::find_if(afterBranches->begin(), afterBranches->end(), [&](const ws::BranchRecord& a) { return a.id == b.id; });
        if (it != afterBranches->end() && sameBranch(*it, b))
            out.unchangedBranches.push_back(b.name);
        else
            out.changedBranches.push_back(b.name);
    }
    return out;
}

Result<std::optional<AlternativeOrigin>> alternativeOrigin(ws::WorkspaceService& service, std::string_view branch) {
    using R = Result<std::optional<AlternativeOrigin>>;
    auto bs = service.branches();
    if (!bs.ok()) return bs.error();
    const ws::BranchRecord* found = nullptr;
    for (const auto& b : bs.value())
        if (b.name == branch || b.id.str() == branch) found = &b;
    if (!found) return R::fail("ws.service.branch", "no branch named '" + std::string(branch) + "'");
    auto evs = promotedEvents(service);
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.branch != found->id.str()) continue;
        auto o = originOf(service, e, *found);
        if (!o.ok()) return o.error();
        return std::optional<AlternativeOrigin>(std::move(o).take());
    }
    return std::optional<AlternativeOrigin>();
}

Result<std::vector<AlternativeOrigin>> alternativesOfCandidate(ws::WorkspaceService& service, const ws::RevisionId& candidate) {
    auto bs = service.branches();
    if (!bs.ok()) return bs.error();
    auto evs = promotedEvents(service);
    if (!evs.ok()) return evs.error();
    std::vector<AlternativeOrigin> out;
    for (const auto& e : evs.value()) {
        if (e.candidate != candidate) continue;
        auto it = std::find_if(bs->begin(), bs->end(), [&](const ws::BranchRecord& b) { return b.id.str() == e.branch; });
        if (it == bs->end()) continue;
        auto o = originOf(service, e, *it);
        if (!o.ok()) return o.error();
        out.push_back(std::move(o).take());
    }
    return out;
}

}  // namespace mg::orch
