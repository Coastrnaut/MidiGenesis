# Contract: proposal set and study eligibility (MG-1060)

## edit.h (namespace mg::edit)
- `enum class ProposalState { Pending, Rejected, Accepted, Stale };` `const char* proposalStateName(ProposalState)`.
- `class ProposalSet { ProposalId add(ScopedProposal); const ScopedProposal* get(ProposalId) const;
  std::optional<ProposalState> state(ProposalId) const; Status reject(ProposalId); std::size_t rejectAll();
  Status markAccepted(ProposalId); std::size_t size() const; }` - reject of a non-pending member:
  `regen.proposal_state`; unknown id: `regen.proposal_unknown`.

## scoped_accept.h (namespace mg::ws)
- `Result<CommitResult> acceptFromSet(WorkspaceService&, edit::ProposalSet&, edit::ProposalId, std::string_view branch,
  const Actor&)` - rejected: `regen.proposal_rejected`; stale or accepted: `ws.service.stale` (with the regenerate
  hint); otherwise MG-1059 `acceptScopedProposal`, then `markAccepted`. Nothing stored on any error.

## core/provenance_rights.h (namespace mg)
- `inline constexpr const char* kSourceRightsKey = "source.rights";` `kOwnedShareable = "owned-shareable"`.
- `struct StudyEligibility { bool eligible; std::string reason; }; StudyEligibility studyEligibility(const Composition&);`
