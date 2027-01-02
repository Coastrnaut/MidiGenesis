#pragma once
// MG-1238: the context a scoped proposal read (base revision, scope and read set) and the check of that context
// against the branch head. A proposal whose chords, key, meter or tempo, form, own tracks or other read tracks changed
// inside its bars since its base revision is context-stale; acceptance refuses it with ws.proposal.context_stale and
// names the changed bars. Track names and section labels are not part of the read set. Qt-free.
// MG-4967: another section in the part's bars (swapped, moved, put in front) is a form change; another label alone is not.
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
    int earlyNotes = 0;                 // MG-5404: the proposal's rule for early first notes; 0 = start tick
    bool operator==(const ProposalContext&) const = default;
};

enum class ContextKind { Chords, Key, Meter, Form, Scope, Track };
const char* contextKindName(ContextKind k);  // chords | key | meter | form | scope | track

struct ContextFinding {
    ContextKind kind = ContextKind::Chords;
    std::vector<int> bars;           // 1-based, ascending, unique
    std::vector<StableId> tracks;    // scope / track kinds: the one track
    std::vector<std::string> moved;  // MG-4967, form kind: "sections bars 9-12: was C, is B"
    bool onlyMoved = false;          // the section borders are as before; `bars` are the bars of `moved`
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

// ---------------- MG-1239 acceptance when disjoint ----------------
// An option beside the whole-head refusal: a proposal whose head moved is placed onto the head and committed only when
// its context is unchanged (above) and the MG-745 semantic check adds no finding on the placed version.
struct SemanticCheck {
    std::string status = "not_needed";  // passed | not_needed
    std::size_t findings = 0;           // findings the placement added (0 when accepted)
    std::string rules = "merge_semantic";
    std::string baseRevision, headRevision;
};
struct DisjointAccept {
    CommitResult commit;
    SemanticCheck check;
    bool placed = false;
};

// `head` with the scope tracks' notes in [begin, end), by the proposal's own rule for early first notes (MG-5404), replaced by the proposal result's; ids kept unless the
// head uses them (then allocated). A scope track missing on the head -> ws.proposal.context_stale.
Result<Composition> placeOnHead(const Composition& head, const edit::ScopedProposal& proposal);

// Context token not the proposal's -> ws.proposal.base; unmoved head -> acceptScopedProposal (check not_needed);
// context findings -> ws.proposal.context_stale; findings the placement adds -> ws.proposal.semantic; otherwise one
// manual_edit commit against the checked head token with the proposal's declared scope (a head that moved again stays
// ws.service.stale). Nothing stored on any refusal.
Result<DisjointAccept> acceptIfDisjoint(WorkspaceService& service, const edit::ScopedProposal& proposal,
                                        const ProposalContext& context, std::string_view branch, const Actor& caller);

// {"status", "findings", "rules", "base_revision", "head_revision"}
Json semanticCheckJson(const SemanticCheck& check);

}  // namespace mg::ws
