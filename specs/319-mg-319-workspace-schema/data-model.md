# Data Model: MG-319 Workspace schema (v1)

Authoritative DDL: src/workspace/schema/0001_initial.sql. ID columns: MG-318 typed IDs (40 chars, prefix checked).
Hash columns: 64 lowercase hex naming a `blobs` row. Timestamps: 24-char UTC text. All FKs ON DELETE RESTRICT + index.

| Table | Key | Main columns | References | Notes |
|---|---|---|---|---|
| schema_migrations | version | name, sha256, applied_at | - | one row per applied migration |
| workspace | singleton = 1 | uuid (wsp_), schema_version, title <= 256 B, created_at, app_version | - | exactly one row |
| blobs | hash | kind (11 values), size 0..64 MiB, data (length = size), created_at | - | content-addressed (MG-321) |
| branches | id (brn_) | name unique <= 128 B, kind main/draft/alternative, archived 0/1 | head_revision, forked_from -> revisions (deferred) | |
| revisions | id (rev_) | sequence unique >= 1, plan_state none/attached/detached, author, reason/scope <= 2000 B | branch_id -> branches (deferred); envelope/score/plan/constraint/lock hash -> blobs | plan_hash null iff none (MG-320) |
| revision_parents | (revision_id, ordinal 0..7) | parent_id unique per revision, no self parent | both -> revisions | DAG edges, merges up to 8 parents |
| sessions | id (ses_) | mode guided/collaborative/autonomous, policy <= 16 KiB, status | branch_id -> branches; brief_hash -> blobs | brief text stored as a blob |
| tasks | id (tsk_) | role <= 32, scope <= 4000 B, read/write sets <= 16 KiB, provider_profile <= 64 (opaque), seed, call_budget, status (10 values), reason | session_id, base_revision | |
| task_dependencies | (task_id, depends_on) | no self dependency | both -> tasks | DAG edges |
| attempts | id (att_) | dispatch_state (6 values), reserved_budget_micros, usage_known, input/output tokens, cost_micros | task_id; response_hash -> blobs | unknown usage carries no numbers |
| candidates | id (cnd_) | validation valid/invalid, metrics <= 64 KiB, provenance <= 4000 B | task, attempt, base_revision; result/patch hash -> blobs | |
| proposals | id (prp_) | status pending/approved/rejected/stale/superseded | candidate_id | |
| decisions | id (dec_) | kind (8 values), actor, rationale <= 2000 B | proposal_id, base_revision, result_revision | |
| events | seq (rowid) | id (evt_) unique, kind <= 64, subject (any typed id), payload <= 16 KiB | - | append-only log |
| checkpoints | id (chk_) | reason timer/stage/close/manual | branch, revision, session; draft_hash -> blobs | unsaved drafts as blobs |
| audit | seq | actor, action <= 64, subject, detail <= 4000 B | - | |
| view_preferences | (scope, key) | value <= 4096 B | - | |

Migration planning: current 0 -> [1]; 1 -> []; > 1 -> ws.schema.newer; < 0 -> ws.schema.version; pin mismatch ->
ws.schema.pin. Validator issue codes: ws.schema.missing_table, not_strict, unbounded, fk_target, fk_index, pragma.
