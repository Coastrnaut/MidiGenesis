# Contract: reject and retain (MG-509)

Header `include/midigenesis/orchestration/candidate_rejection.h` (mg::orch); MG-389 additions in
`include/midigenesis/workspace/storage_budget.h` (mg::ws). mg_core.

| Function | Reads/Writes | Errors |
|---|---|---|
| `rejectCandidate(service, ids, selection, rationale, caller, at)` | one event | MG-507 selection errors, cand.reject.already, cand.reject.text, ws.service.read_only, ws.service.not_permitted, ws.store.* |
| `reinstateCandidate(service, ids, revision, rationale, caller, at)` | one event | cand.reject.not_rejected, ws.service.revision, cand.reject.text, ws.service.read_only, ws.service.not_permitted, ws.store.* |
| `candidateDisposition(service, revision)` | reads | ws.store.* |
| `rejectedCandidates(service)` | reads | ws.store.* |
| `rejectionOptions(service, revision)` | reads | ws.store.* |
| `ws::currentlyRejectedCandidates(reader)` | reads | ws.store.* |

Guarantees: no version, branch, name or content changes on reject/restore; the disposition survives reopening; cleanup is
only the existing confirmed MG-389 operation and leaves the records.
