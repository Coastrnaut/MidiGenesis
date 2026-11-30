# Data Model: MG-320 Canonical revision envelope

| Entity | Fields | Rules |
|---|---|---|
| RevisionEnvelope | score: Composition; planState: none/attached/detached; plan?: mgl::Document; detachReason; constraints: IntentConstraint[]; locks: LockSummary | plan iff state != none; reason 1..2000 B iff detached; constraints sorted+unique+valid; locks == lockSummaryOf(score); score validates; note IDs non-zero, unique, < nextId; track IDs unique |
| ComponentBlob | kind (score, plan, constraints, locks, envelope), bytes, hash | hash = contentHash(kind, bytes) |
| EncodedEnvelope | score, plan?, constraints, locks, envelope blobs | contentHash() = envelope.hash = version fingerprint |
| RevisionToken | sequence >= 1, contentHash | text `w1-<sequence>-<hash>` |

State transitions:

| From | Operation | To |
|---|---|---|
| none | applyManualEdit | none (score replaced exactly) |
| attached | applyManualEdit(reason) | detached(reason), plan kept as reference |
| detached | applyManualEdit | detached (original reason kept) |
| any | attachPlan(compiled project) | attached (score = compiled score) |
| any | withConstraints | same state, constraints replaced |
