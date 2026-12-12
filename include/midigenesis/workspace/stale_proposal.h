#pragma once
// MG-1238: the context a scoped proposal read (base revision, scope and read set) and the check of that context
// against the branch head. A proposal whose chords, key, meter or tempo, form, own tracks or other read tracks changed
// inside its bars since its base revision is context-stale; acceptance refuses it with ws.proposal.context_stale and
// names the changed bars. Track names and section labels are not part of the read set. Qt-free.
// Contract: specs/1238-mg-1238-proposals-record-the-base-revision-of-their-context/contracts/proposal-context.md.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct ProposalContext {
    RevisionId baseRevision;          // the version the proposal read
    std::string baseToken;            // its revision token (equals the proposal's base token)
    std::vector<StableId> scopeTracks;  // ascending
    Tick begin = 0, end = 0;          // [begin, end)
    std::vector<StableId> readTracks;   // other tracks the proposal read; ascending
    bool operator==(const ProposalContext&) const = default;
};

enum class ContextKind { Chords, Key, Meter, Form, Scope, Track };
const char* contextKindName(ContextKind k);  // chords | key | meter | form | scope | track

struct ContextFinding {
    ContextKind kind = ContextKind::Chords;
    std::vector<int> bars;           // 1-based, ascending, unique
    std::vector<StableId> tracks;    // scope / track kinds: the one track
    bool operator==(const ContextFinding&) const = default;
};

ProposalContext contextOf(const Snapshot& base, const edit::ScopedProposal& proposal,
                          std::vector<StableId> readTracks = {});

// Pure: the read-set changes between `base` and `head`, sorted by kind then first bar then track.
std::vector<ContextFinding> contextFindings(const Composition& base, const Composition& head, const ProposalContext& c);

// "chords bars 9-12; scope T3 bars 9, 11-12"; empty for no findings.
std::string describeFindings(const std::vector<ContextFinding>& findings);

// Reads the base revision (ws.proposal.base when missing or its token differs from the context's) and the branch head;
// an unmoved head gives no findings.
Result<std::vector<ContextFinding>> checkProposalContext(WorkspaceService& service, const ProposalContext& context,
                                                         std::string_view branch);

// Findings -> ws.proposal.context_stale ("context changed since <revision>: ..."), nothing stored; a context whose token
// is not the proposal's -> ws.proposal.base. Otherwise acceptScopedProposal (a moved head stays ws.service.stale).
Result<CommitResult> acceptWithContext(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                       const ProposalContext& context, std::string_view branch, const Actor& caller);

}  // namespace mg::ws
