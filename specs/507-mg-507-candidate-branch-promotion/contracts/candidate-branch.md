# Contract: candidate branch promotion (MG-507)

Header `include/midigenesis/orchestration/candidate_branch.h`, namespace `mg::orch`, mg_core (no Qt, no network).

| Function | Reads/Writes | Errors |
|---|---|---|
| `resolveSelection(service, selection)` | reads | cand.select, cand.record, cand.integrity, ws.service.revision, ws.promote.candidate, ws.promote.hash, ws.blob.*, ws.store.* |
| `suggestAlternativeName(service, selected)` | reads | ws.store.* |
| `keepAsAlternative(service, selection, name, versionName, rationale, actor)` | one MG-388 save | resolveSelection errors, every promoteCandidate error |
| `alternativeOrigin(service, branch)` | reads; `nullopt` when the branch was not made from a candidate | ws.service.branch, ws.store.* |
| `alternativesOfCandidate(service, revision)` | reads | ws.store.* |

Guarantees: refusals store nothing; on success main's token and every pre-existing branch record are unchanged
(`receipt.mainUnchanged()`), the new branch head and fork point equal the candidate version, and the origin's
candidateHash equals the selected hash and still verifies after reopening.
