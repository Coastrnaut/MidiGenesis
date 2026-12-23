# Contract: note difference after reject or undo (MG-3494)

- `Result<RestoreDifference> undoDifference(ws::WorkspaceService&, std::string_view revision, RestoreAction action)`;
  errors ws.service.*, orch.restore_diff.parent, pianoroll.proposal_*.
- `Result<RestoreDifference> rejectDifference(const edit::ProposalSet&, edit::ProposalId)`; errors
  orch.restore_diff.unknown, orch.restore_diff.state, pianoroll.proposal_*.
- Read-only; no provider; nothing stored.

| Test | Program | Planted |
|------|---------|---------|
| backlog.mg3494.ac01 | mg_core_tests restore_difference_check ac01 | planted-nonempty-empty |
| backlog.mg3494.ac02 | mg_core_tests restore_difference_check ac02 | planted-missing-change |
