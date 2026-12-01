#pragma once
// Candidate branch promotion (MG-507). Contract: specs/507-mg-507-candidate-branch-promotion/contracts/candidate-branch.md.
// The comparison step after browsing, comparing and auditioning candidates (MG-497..MG-506): the person keeps the
// SELECTED candidate as a named alternative. A selection is a candidate version id ("rev_...") or an MG-363 candidate
// record hash, plus the content identity (envelope hash) the person saw. The save is the existing MG-388
// WorkspaceService::promoteCandidate (alternative branch at the candidate, optional version name, promote decision and
// candidate.promoted record in ONE transaction); this module resolves and verifies the selection, suggests a free
// name, returns a receipt that proves main and every other branch unchanged, and derives the durable origin of every
// alternative kept from a candidate (re-verified on read). Origins carry ids, hashes and labels only - never prompts,
// transcripts, credentials or paths. Part of mg_core: no Qt, no network, no filesystem.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct CandidateSelection {
    std::string candidate;     // "rev_..." version id or 64-hex MG-363 candidate record hash
    std::string expectedHash;  // envelope content hash the person saw (required)
};

struct SelectedCandidate {
    ws::RevisionId revision;
    std::string hash;    // envelope content hash (verified)
    std::string branch;  // name of the branch the version was saved on ("" when that branch is gone)
    std::string author;  // agent:<role>
    std::string role;
    std::optional<ws::ProviderRef> provider;  // MG-378 metadata when recorded
    std::optional<CandidateRecord> record;    // MG-363 record naming this version (newest), when one exists
    std::string recordHash;
};

// Reads only. Errors: cand.select (empty, malformed, no expected hash), cand.record, cand.integrity (record names other
// content than expected), ws.service.revision, ws.promote.candidate, ws.promote.hash, ws.blob.*, ws.envelope.*, ws.store.*.
Result<SelectedCandidate> resolveSelection(ws::WorkspaceService& service, const CandidateSelection& selection);

// "<role> alternative", else the first free "<role> alternative N" (N >= 2), unique among branch names ignoring ASCII case.
Result<std::string> suggestAlternativeName(ws::WorkspaceService& service, const SelectedCandidate& selected);

struct BranchPromotionReceipt {
    ws::PromotionResult promotion;
    SelectedCandidate candidate;
    std::string mainTokenBefore, mainTokenAfter;
    std::vector<std::string> unchangedBranches;    // pre-existing branch names whose record is identical after the save
    std::vector<std::string> changedBranches;      // pre-existing branch names whose record differs (always empty)
    std::vector<std::string> earlierAlternatives;  // alternatives already kept from the same candidate before this save
    bool mainUnchanged() const { return !mainTokenBefore.empty() && mainTokenBefore == mainTokenAfter && changedBranches.empty(); }
};

// The person keeps the selection as alternative `name` (versionName optional). One MG-388 save; refusals store nothing.
// Errors: resolveSelection errors and every WorkspaceService::promoteCandidate error.
Result<BranchPromotionReceipt> keepAsAlternative(ws::WorkspaceService& service, const CandidateSelection& selection, std::string name,
                                                 std::string versionName, std::string rationale, const ws::Actor& caller);

struct AlternativeOrigin {
    ws::BranchId branch;
    std::string branchName;
    ws::RevisionId candidate;
    std::string candidateHash;
    std::string author;  // agent:<role>
    std::string role;
    std::optional<ws::ProviderRef> provider;
    std::optional<CandidateRecord> record;
    std::string recordHash;
    std::string decision;  // dec_ id
    std::string actor;     // who kept it (user)
    ws::UtcTime promotedAt;
    std::string versionName;
    bool verified = false;    // the candidate's content still loads and hashes to candidateHash
    std::string verifyError;  // error code when not verified
};

// Origin of a branch (name or id); nullopt when the branch was not kept from a candidate. Errors: ws.service.branch, ws.store.*.
Result<std::optional<AlternativeOrigin>> alternativeOrigin(ws::WorkspaceService& service, std::string_view branch);
// Every alternative kept from `candidate`, oldest first. Errors: ws.store.*.
Result<std::vector<AlternativeOrigin>> alternativesOfCandidate(ws::WorkspaceService& service, const ws::RevisionId& candidate);

}  // namespace mg::orch
