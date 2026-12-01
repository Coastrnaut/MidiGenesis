# Contract: inline correction (`midigenesis/orchestration/inline_correction.h`, namespace `mg::orch`)

- `requestCorrection(song, ids, parentRecordHash, instruction, actor, at)` — orch.correction.not_permitted,
  orch.correction.instruction, cand.*, ws.service.read_only, ws.store.*.
- `correctionRequests(song, task)` — oldest first.
- `nativeCorrectionPatch(parentMusic, instruction, correction)` — orch.correction.instruction, orch.correction.amount.
- `storeCorrectionCandidate(song, ids, requestId, correction, provenance, at)` — orch.correction.unknown_request,
  orch.correction.noop, orch.correction.scope, orch.correction.locked, orch.correction.task_scope, cand.provenance
  (role differs from the parent's), cand.*, ws.service.read_only, ws.store.*.
- `candidateLineage(song, task)`, `lineageChain(song, task, recordHash)` (orch.correction.lineage on a cycle).
