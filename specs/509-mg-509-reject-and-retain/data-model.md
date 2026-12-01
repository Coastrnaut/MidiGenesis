# Data model: MG-509

No schema change. Records are workspace events (append-only, <= 16 KiB JSON).

| Entity | Fields | Rules |
|---|---|---|
| `candidate.rejected` | subject = candidate version id; payload schema mg.rejection/1: candidate, candidate_hash, record (optional), actor, rationale | appended only when the fold says open |
| `candidate.reinstated` | same payload (record omitted) | appended only when the fold says rejected and the material loads |
| CandidateDisposition | candidate, candidateHash, rejected, history[kind, event, actor, rationale, at] | fold of the two record kinds in event order |
| RejectionOptions | canReinstate, materialRetained, cleanupEligible, cleanupReasons, cleanupPreview (MG-389 plan) | reads only |

State: open --reject--> rejected --restore--> open (repeatable). Cleanup (MG-389) removes material; the records remain.
