# Contract: scoped edit report (MG-3022)

```text
struct ScopedEditReport { bool committed; std::optional<CommitResult> result; std::optional<Error> refusal;
  std::vector<StableId> added, removed, altered, outside, actual; bool agree;
  RevisionId beforeRevision, afterRevision; std::string beforeHash, afterHash; std::optional<bool> priorKept; };
ScopedEditReport acceptScopedProposalReported(WorkspaceService&, const edit::ScopedProposal&, std::string_view branch, const Actor&);
ScopedEditReport acceptFromSetReported(WorkspaceService&, edit::ProposalSet&, edit::ProposalId, std::string_view branch, const Actor&);
Json scopedEditReportJson(const ScopedEditReport&);   // schema "mg.ws.scoped_edit_report/1"
```

The commit, its refusals (ws.service.stale with the regenerate hint, ws.service.out_of_scope, lock refusals,
regen.proposal_*) and `acceptScopedProposal` / `acceptFromSet` results are unchanged. Nothing is stored.
