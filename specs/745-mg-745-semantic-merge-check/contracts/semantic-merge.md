# Contract: semantic merge check (MG-745)

- `ws::semanticFindings(const StagedMerge&) -> std::vector<SemanticFinding>`: findings of the merged candidate absent
  from the target (data-model.md), sorted by tick, kind, key. Never fails; pure.
- `ws::commitMerge(person, staged, label, MergeCommitOptions{acceptSemantic})`: errors in order `ws.merge.conflicts`,
  `ws.merge.semantic` (not accepted; nothing stored), then the bridge and service errors. Accepted: stored with record
  scope `merge; accept_semantic=<n>: <keys>`.
- `runMergeAction`: request `acceptSemantic`; report adds `semantic` (array) and `accept_semantic` (bool).
- `studio branch merge ... [--accept-semantic]`: params `accept_semantic` (boolean); exit 7 with `ws.merge.semantic`
  and the report in `result` when held; exit 0 when accepted or clean. No new exit code. Approval is never prompted.
