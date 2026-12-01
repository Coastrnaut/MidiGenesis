# Data model: MG-339 Durable proposal receipt

No migration. Constraints quoted from src/workspace/schema/0001_initial.sql.

| Record | Fields | Constraints |
|---|---|---|
| AttemptRecord | id (att_), task, state, reservedBudgetMicros, usage{known, inputTokens?, outputTokens?, costMicros?}, responseHash?, createdAt, updatedAt | dispatch_state IN ('intent','dispatched','completed','failed','uncertain','cancelled'); reserved_budget_micros >= 0; usage_known = 1 OR all usage NULL; tokens/cost >= 0; response_hash references blobs |
| Candidate document blob (kind candidate) | `{"base":"rev_...","envelope":"<hash>","schema":"mg.candidate/1","task":"tsk_..."}` canonical JSON | envelope component blobs present |
| CandidateRecord | (MG-338) attempt now set | provenance <= 4000 bytes, metrics <= 65536 |

Transitions used: attempt dispatched -> completed (receipt) | failed (recordFailure) | uncertain (recover); task ->
waiting_review | failed | uncertain; proposal created pending.
