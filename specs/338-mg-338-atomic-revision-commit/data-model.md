# Data model: MG-338 Atomic revision commit

No migration. In-memory records mirror schema 0001 (constraints quoted from src/workspace/schema/0001_initial.sql).

| Record | Fields | Constraints |
|---|---|---|
| WorkspaceSessionRecord | id (ses_), branch, mode, briefHash?, policy, status, createdAt, updatedAt | mode IN ('guided','collaborative','autonomous'); status IN ('active','paused','completed','cancelled','interrupted'); policy <= 16384 bytes |
| TaskRecord | id (tsk_), session, role, scope, baseRevision, readSet, writeSet, providerProfile, seed, callBudget, status, reason, times | role 1..32; scope <= 4000; read/write set <= 16384; provider_profile 1..64; call_budget >= 0; status IN ('queued','running','waiting_review','approved','rejected','failed','interrupted','uncertain','cancelled','skipped'); reason <= 2000 |
| CandidateRecord | id (cnd_), task, attempt?, baseRevision, resultHash, patchHash?, validation, metrics, provenance, createdAt | validation IN ('valid','invalid'); metrics <= 65536; provenance <= 4000; hashes reference blobs |
| ProposalRecord | id (prp_), candidate, status, createdAt, updatedAt | status IN ('pending','approved','rejected','stale','superseded') |
| DecisionRecord | id (dec_), kind, proposal?, baseRevision, resultRevision?, actor, rationale, createdAt | kind IN ('approve','reject','revise','promote','restore','merge','lock','detach_plan'); actor 1..32; rationale <= 2000 |

Proposal transition used here: pending -> approved (inside the approving commit). `setProposalStatus` is
compare-and-set on the expected status.

Commit write set (one transaction): blobs (score, plan, constraints, locks, envelope; deduplicated), revisions,
revision_parents, branches.head_revision, decisions, proposals.status, events.
