#pragma once
// Proposal records of the role and proposals commands (MG-688, R6-065). Contract:
// specs/688-mg-688-role-task-and-proposal-commands/contracts/studio-roles.md and data-model.md.
// A proposal is a candidate a role run staged on a draft branch (song.propose). Its record lives in the song workspace as
// events `studio.proposal.staged|accepted|rejected` (payload schema mg.studio.proposal/1, subject the candidate revision
// id); the latest event per id is the proposal's state. Records hold role, task text, tool name, revision ids, hashes and
// times only: never provider transcripts, prompts beyond the task, or credentials. Qt-free, network-free.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/workspace/storage_budget.h"
#include "studio_core.h"

namespace mg::studio {

inline constexpr const char* kProposalSchema = "mg.studio.proposal/1";
inline constexpr const char* kProposalStagedEvent = "studio.proposal.staged";
inline constexpr const char* kProposalAcceptedEvent = "studio.proposal.accepted";
inline constexpr const char* kProposalRejectedEvent = ws::kStudioProposalRejectedEvent;
// MG-1260: an accept refused as stale (ws.service.stale) or locked (ws.merge.locked); MG-2169: with --merge-stale any refusal
// of the merge (also ws.merge.conflicts, ws.proposal.context_stale, ws.proposal.semantic). The proposal stays staged (the
// state reader ignores this kind); budget show lists the spend of proposals whose latest decision is a refusal.
inline constexpr const char* kProposalRefusedEvent = "studio.proposal.refused";
inline constexpr std::size_t kMaxTaskBytes = 2000;
inline constexpr std::size_t kMaxReasonBytes = 500;

struct ProposalRecord {
    std::string id;  // candidate revision id (rev_...)
    std::string role;
    std::string task;
    std::string baseRevision;  // main head revision id the role run started from
    std::string candidateBranch;
    std::string candidateHash;
    std::string tool;               // MCP name of the propose tool
    std::string state = "staged";   // staged | accepted | rejected
    std::string at;                 // UTC time of the latest event
    std::string reason;             // reject reason (optional)
    std::string acceptedRevision;   // main revision the accept committed
    // MG-1260: the budget session the staging run was charged to and its ledger attempt ids (empty when uncharged;
    // written only when set, so uncharged records are unchanged).
    std::string budgetSession;
    std::vector<std::string> providerAttempts;
    std::string refusal;      // refusal events only: the refusal code (kProposalRefusedEvent)
    std::string refusedBase;  // refusal events only: the --base given
};

Json proposalJson(const ProposalRecord& r);

// Appends one proposal event in its own transaction (ids and clock of the invocation). MG-4888: a rejection is stored
// together with the window's rejection record (candidate.rejected, MG-509), both or neither. Error: the store's.
Status appendProposalEvent(Invocation& inv, const char* kind, ProposalRecord r);

// Every proposal of the song in staging order with its latest state. MG-4888: the window's rejection (candidate.rejected)
// rejects a staged proposal too, and candidate.reinstated makes a rejected one staged again; accepted is final.
// MG-2901: when the song can't say which proposals it holds or which were rejected (a damaged record), they are listed by their own
// records, and `checked` gets the error.
Result<std::vector<ProposalRecord>> loadProposals(ws::WorkspaceService& service, Status* checked = nullptr);

// MG-1260: the proposals whose latest decision event (refused, accepted or rejected, after staging) is a refusal, with
// the latest refusal code and the number of refusals. `record` is the staged record (budget session and attempts).
struct RefusedProposal {
    ProposalRecord record;
    std::string refusal;
    int refusals = 0;
};
Result<std::vector<RefusedProposal>> loadRefusedProposals(ws::WorkspaceService& service);

}  // namespace mg::studio
