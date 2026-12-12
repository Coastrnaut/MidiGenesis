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

#include "studio_core.h"

namespace mg::studio {

inline constexpr const char* kProposalSchema = "mg.studio.proposal/1";
inline constexpr const char* kProposalStagedEvent = "studio.proposal.staged";
inline constexpr const char* kProposalAcceptedEvent = "studio.proposal.accepted";
inline constexpr const char* kProposalRejectedEvent = "studio.proposal.rejected";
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
};

Json proposalJson(const ProposalRecord& r);

// Appends one proposal event in its own transaction (ids and clock of the invocation). Error: the store's.
Status appendProposalEvent(Invocation& inv, const char* kind, ProposalRecord r);

// Every proposal of the song in staging order with its latest state.
Result<std::vector<ProposalRecord>> loadProposals(ws::WorkspaceService& service);

}  // namespace mg::studio
