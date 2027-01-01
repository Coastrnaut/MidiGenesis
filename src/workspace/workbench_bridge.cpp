// Workbench bridge (MG-329). See include/midigenesis/workspace/workbench_bridge.h and
// specs/329-mg-329-workbench-bridge/contracts/workbench-bridge.md.
#include "midigenesis/workspace/workbench_bridge.h"

#include <set>

#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

std::string clip(std::string s, std::size_t max) {
    if (s.size() > max) s.resize(max);
    return s;
}

std::string sanitize(const std::string& s) {
    std::string out;
    for (char c : s)
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '/') out += c;
    return out.empty() ? std::string("c") : clip(out, 96);
}

// <stem>-<base sequence>, then -2, -3, ... when taken.
Result<std::string> freeBranchName(WorkspaceService& service, const std::string& stem, std::uint64_t baseSequence) {
    auto all = service.branches();
    if (!all.ok()) return all.error();
    std::set<std::string> taken;
    for (const auto& b : all.value()) taken.insert(b.name);
    const std::string base = sanitize(stem) + "-" + std::to_string(baseSequence);
    if (!taken.count(base)) return base;
    for (int n = 2; n < 10000; ++n) {
        std::string name = base + "-" + std::to_string(n);
        if (!taken.count(name)) return name;
    }
    return Result<std::string>::fail("ws.workbench.name", "too many candidates of this proposal on this version");
}

}  // namespace

std::optional<ProviderRef> makeProviderRef(std::string_view profile, std::string_view model) {
    ProviderRef p;
    for (char c : profile.substr(0, kMaxProviderProfileBytes)) {
        const bool okChar = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-';
        p.profile.push_back(okChar ? c : '-');
    }
    for (char c : model.substr(0, kMaxProviderModelBytes)) {
        const auto u = static_cast<unsigned char>(c);
        p.model.push_back(u <= 0x20 || u >= 0x7f || c == '@' || c == '\\' ? '-' : c);
    }
    if (p.model.empty()) p.model = "unreported";
    if (!validateProviderRef(p).ok()) return std::nullopt;
    return p;
}

Result<SavedCandidate> saveCandidate(WorkspaceService& service, const Snapshot& head, const std::string& stem,
                                     const RevisionEnvelope& candidate, const std::string& agentRole, const std::string& reason,
                                     const std::string& scope, const std::optional<ProviderRef>& provider,
                                     const std::optional<PersonsStep>& step) {
    const Actor agent = Actor::agent(agentRole);
    // Refuse before creating a branch what the commit would refuse anyway (MG-331: refusals leave nothing behind): an
    // invalid envelope, a lock change by an agent, or changed locked material. The commit re-checks all of it.
    auto enc = encodeEnvelope(candidate);
    if (!enc.ok()) return enc.error();
    // A candidate equal to `head` changes nothing; the commit would refuse it after the draft branch exists.
    if (enc.value().contentHash() == head.token.contentHash)
        return Result<SavedCandidate>::fail("ws.service.noop", "the change does not alter the version");
    if (orch::lockSummaryToJson(head.envelope.locks).dump() != orch::lockSummaryToJson(candidate.locks).dump())
        return Result<SavedCandidate>::fail("ws.service.not_permitted", "only the person can lock or unlock material");
    if (auto v = orch::lockViolations(head.envelope.score, candidate.score); !v.empty())
        return Result<SavedCandidate>::fail("ws.service.locked", "change alters locked material: " + orch::lockKeyInWords(head.envelope.score, candidate.score, v.front()));
    if (auto st = orch::checkHeardAsBefore(head.envelope.score, candidate.score); !st.ok())  // MG-3561
        return Result<SavedCandidate>::fail("ws.service.locked", st.error().message);
    // MG-560 (finding F3): a process that stopped between creating the draft branch and committing the candidate left an
    // empty draft of this stem forked at `head`; reuse it rather than leaving it behind and creating another.
    // MG-4378: a line that exists never gets the mark of a step, so an answer of a step always has a new line.
    std::optional<std::string> leftover;
    if (!step) {
        auto all = service.branches();
        if (!all.ok()) return all.error();
        const std::string base = sanitize(stem) + "-" + std::to_string(head.revision.sequence);
        for (const auto& b : all.value())
            if (b.kind == BranchKind::Draft && b.head && *b.head == head.revision.id && (b.name == base || b.name.rfind(base + "-", 0) == 0)) {
                leftover = b.name;
                break;
            }
    }
    std::string branchName;
    if (leftover) {
        branchName = *leftover;
    } else {
        auto name = freeBranchName(service, stem, head.revision.sequence);
        if (!name.ok()) return name.error();
        branchName = name.value();
    }
    ChangeRequest req;
    req.branch = branchName;
    req.baseToken = head.token.str();  // the new branch's head is `head`
    req.proposed = candidate;
    req.kind = ChangeKind::AgentPatch;
    req.reason = clip(reason, kMaxReasonBytes);
    req.scope = clip(scope, kMaxScopeBytes);
    req.provider = provider;  // MG-378: the software agent the role acted through (labels only)
    // MG-4109: a new draft and its first version in one transaction; a refused or failed version leaves no branch behind.
    auto c = leftover ? service.commit(req, agent)
                      : service.commitOnNewBranch(branchName, BranchKind::Draft, head.revision.id.str(), req, agent, step);
    if (!c.ok()) return c.error();
    return SavedCandidate{branchName, c->revision, c->token.contentHash, head.branch.id};
}

Result<RevisionEnvelope> loadStoredCandidate(WorkspaceService& service, const RevisionId& revision, const std::string& hash) {
    auto snap = service.snapshotAt(revision.str());
    if (!snap.ok()) return snap.error();
    if (snap->revision.envelopeHash != hash || envelopeHash(snap->envelope) != hash)
        return Result<RevisionEnvelope>::fail("ws.workbench.hash", "the stored candidate does not match the previewed one");
    return std::move(snap->envelope);
}

Result<CommitResult> acceptStoredCandidate(DocumentBridge& bridge, const RevisionId& revision, const std::string& hash,
                                           std::string_view baseToken, std::string label, const std::optional<BranchId>& origin,
                                           const TransactionHook& alsoInTransaction) {
    auto env = loadStoredCandidate(bridge.service(), revision, hash);
    if (!env.ok()) return env.error();
    std::optional<ProviderRef> provider;  // MG-378: the approval names the provider of the candidate it accepts
    if (auto meta = bridge.service().revisionMetadata(revision.str()); meta.ok()) provider = meta->provider;
    auto c = bridge.commitEnvelope(std::move(env).take(), ChangeKind::Approval, baseToken, std::move(label), origin, provider,
                                   alsoInTransaction, revision);  // MG-4147: the approval names the draft it accepts
    if (!c.ok()) return c;
    if (c->token.contentHash != hash || bridge.head().revision.envelopeHash != hash)
        return Result<CommitResult>::fail("ws.workbench.hash", "the accepted version does not match the preview");
    return c;
}

Result<RevisionEnvelope> candidateEnvelope(const RevisionEnvelope& head, const Composition& candidate, std::string reason) {
    auto st = orch::wb::planState(candidate);
    if (st.project) return compiledEnvelope(head, st.project->plan, candidate);
    return envelopeWithScore(head, candidate, std::move(reason));
}

Result<WorkbenchPreview> previewOnWorkspace(WorkspaceService& service, const Snapshot& head, const orch::wb::Proposal& proposal,
                                            PreviewOptions options) {
    using R = Result<WorkbenchPreview>;
    WorkbenchPreview out;
    out.preview = orch::wb::preview(head.envelope.score, proposal, options.withCritic);  // unchanged MG-293 semantics
    if (!out.preview.ok || !out.preview.candidate) {
        std::string msg = "the preview was refused";
        if (!out.preview.diagnostics.empty())
            msg += ": " + out.preview.diagnostics.front().code + " " + out.preview.diagnostics.front().message;
        return R::fail("ws.workbench.refused", msg);
    }
    const std::string reason = clip("workbench candidate " + proposal.id + ": " + proposal.title, kMaxReasonBytes);
    auto env = candidateEnvelope(head.envelope, *out.preview.candidate, reason);
    if (!env.ok()) return env.error();
    out.candidate = std::move(env).take();
    out.previewHash = envelopeHash(out.candidate);
    out.proposalId = proposal.id;
    out.txDigest = out.preview.txDigest;
    out.baseToken = head.token.str();
    out.baseRevision = head.revision.id;
    out.originBranch = head.branch.id;  // MG-382: accepted only on this branch
    if (!options.persist) {
        out.saveError = "not saved (preview only)";
        return out;
    }
    if (service.readOnly()) {
        out.saveError = "the workspace is open read-only";
        return out;
    }
    // Persisted before the preview is shown as available.
    auto saved = saveCandidate(service, head, std::string(kWorkbenchBranchPrefix) + proposal.id, out.candidate, kWorkbenchAgentRole,
                               reason, "proposal " + proposal.id + " role " + proposal.role,
                               ProviderRef{kOfflineProviderProfile, kWorkbenchModelLabel});
    if (!saved.ok()) {
        out.saveError = saved.error().code + ": " + saved.error().message;
        return out;
    }
    out.candidateBranch = saved->branch;
    out.candidateRevision = saved->revision;
    out.saved = true;
    return out;
}

Result<RevisionEnvelope> loadCandidate(WorkspaceService& service, const WorkbenchPreview& preview) {
    if (!preview.saved || !preview.candidateRevision)
        return Result<RevisionEnvelope>::fail("ws.workbench.not_saved",
                                              "this preview was not saved as a candidate; compare again in a writable workspace");
    return loadStoredCandidate(service, *preview.candidateRevision, preview.previewHash);
}

Result<CommitResult> acceptPreview(DocumentBridge& bridge, const WorkbenchPreview& preview, std::string label) {
    if (!preview.saved || !preview.candidateRevision)
        return Result<CommitResult>::fail("ws.workbench.not_saved",
                                          "this preview was not saved as a candidate; compare again in a writable workspace");
    return acceptStoredCandidate(bridge, *preview.candidateRevision, preview.previewHash, preview.baseToken, std::move(label),
                                 preview.originBranch);
}

}  // namespace mg::ws
