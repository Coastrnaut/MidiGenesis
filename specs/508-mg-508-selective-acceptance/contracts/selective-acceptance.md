# Contract: selective acceptance (MG-508)

Header `include/midigenesis/orchestration/selective_acceptance.h` (mg::orch) and `DocumentBridge::acceptPartial`
(mg::ws), mg_core.

| Function | Reads/Writes | Errors |
|---|---|---|
| `previewSelection(service, target, candidate, candidateHash, selection)` | reads | cand.partial.selection, ws.service.revision, ws.promote.candidate, ws.promote.hash, ws.merge.scope, ws.merge.unknown, ws.merge.no_ancestor, ws.service.branch, ws.blob.*, ws.store.* (`ws.merge.nothing` becomes a `nothing` problem) |
| `acceptSelection(person, preview, confirmedHash, label)` | one version + approve decision | cand.partial.unsafe, cand.partial.preview, ws.bridge.branch, ws.bridge.token, ws.bridge.noop, ws.service.stale, ws.service.locked, ws.service.read_only |
| `DocumentBridge::acceptPartial(proposed, baseToken, candidate, candidateHash, selectionText, label, origin, provider)` | one version | ws.bridge.*, ws.service.* |

Guarantees: previews write nothing; an accepted version's envelope hash equals `previewHash`; the version has exactly one
parent; the candidate version is unchanged; unaccepted candidate changes remain stageable.
