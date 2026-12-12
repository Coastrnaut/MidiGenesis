# Contract: proposal context (mg::ws, stale_proposal.h)

- `ProposalContext contextOf(const Snapshot& base, const edit::ScopedProposal& p, std::vector<StableId> readTracks = {})`.
- `std::vector<ContextFinding> contextFindings(const Composition& base, const Composition& head, const ProposalContext& c)`:
  pure; sorted by kind order (chords, key, meter, form, scope, track), then first bar. Track names and section labels
  are ignored.
- `Result<std::vector<ContextFinding>> checkProposalContext(WorkspaceService&, const ProposalContext&, std::string_view branch)`:
  reads the base revision (`ws.proposal.base` when missing or its token differs) and the branch head; head unmoved ->
  no findings.
- `Result<CommitResult> acceptWithContext(WorkspaceService&, const edit::ScopedProposal&, const ProposalContext&,
  std::string_view branch, const Actor&)`: findings -> `ws.proposal.context_stale` ("context changed since <rev>:
  chords bars 9-12; ..."), nothing stored; otherwise `acceptScopedProposal` (MG-1239 adds the moved-head path).
- `std::string describeFindings(const std::vector<ContextFinding>&)`: "chords bars 9-12; key bars 1".
