# Contract: canonical revision envelope (namespace `mg::ws`, Qt-free)

Headers: `include/midigenesis/workspace/content_hash.h`, `include/midigenesis/workspace/envelope.h` (authoritative
signatures and comments). Summary:

| Function | Behaviour | Errors |
|---|---|---|
| `contentHash(kind, bytes)` | SHA-256 hex of `"mgblob1 <kind> <size>\0" + bytes` | - |
| `envelopeFromScore(score, constraints)` | plan state none; constraints sorted; locks derived | ws.envelope.* |
| `envelopeFromProject(project, constraints)` | plan state attached | ws.envelope.* |
| `validateEnvelope(e)` | all invariants | plan_state, detach_reason, constraints, locks, score, ids |
| `encodeEnvelope(e)` | component blobs + envelope blob; deterministic | as validate |
| `decodeEnvelope(bytes, lookup)` | verify hashes, reload via validated loaders, re-encode fixpoint | format, missing, corrupt, plan, locks, constraints, noncanonical |
| `RevisionToken::str/parse`, `tokenFor` | `w1-<seq>-<hash>`, seq >= 1, no leading zero | ws.token.format |
| `applyManualEdit(base, edited, reason)` | exact score; attached -> detached(reason); no compile | ws.envelope.locked + invariants |
| `attachPlan(base, compiledProject)` | explicit attach with caller-compiled score | invariants |
| `withConstraints(base, cs)` | replace constraints | invariants |

Envelope bytes (sorted keys, no whitespace):
`{"constraints":H,"detach_reason":S,"locks":H,"plan":H|null,"plan_state":"none|attached|detached","schema":"mg.revision.envelope/1","score":H}`.

Component bytes: score `toJson(Composition).dump()`; plan `mgl::toJson(Document).dump()`; constraints JSON array of
`orch::constraintToJson` in id order; locks `orch::lockSummaryToJson(orch::lockSummaryOf(score)).dump()`.

Columns of MG-319 `revisions`: envelope_hash, score_hash, plan_state, plan_hash, constraint_hash, lock_hash map 1:1.
