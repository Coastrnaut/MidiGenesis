-- MidiGenesis workspace schema, migration 0001 (MG-319). Contract: specs/319-mg-319-workspace-schema/contracts/schema.md.
-- Decision: docs/lab/engineering/rounds/round3/adr/0001-workspace.md. Applied inside one transaction by the workspace adapter after it has set
-- journal_mode=WAL, synchronous=FULL and foreign_keys=ON on the connection (those pragmas are connection settings and are
-- deliberately not part of this file). All tables are STRICT (SQLite >= 3.37.0). Identifiers are typed MG-318 ids
-- ("<prefix>_<uuid v7>", 40 characters); hashes are lowercase SHA-256 hex (64 characters) naming rows of blobs.
-- Payloads are bounded by CHECK constraints; history is never cascaded away (ON DELETE RESTRICT everywhere).
-- Credentials, API keys, account e-mail and personal paths are never stored: provider_profile is an opaque profile id.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in include/midigenesis/workspace/schema.h.

PRAGMA application_id = 1296520011;
PRAGMA user_version = 1;

CREATE TABLE schema_migrations (
    version     INTEGER PRIMARY KEY CHECK (version >= 1),
    name        TEXT    NOT NULL CHECK (length(name) BETWEEN 1 AND 64),
    sha256      TEXT    NOT NULL CHECK (length(sha256) = 64 AND sha256 NOT GLOB '*[^0-9a-f]*'),
    applied_at  TEXT    NOT NULL CHECK (length(applied_at) = 24)
) STRICT;

CREATE TABLE workspace (
    singleton       INTEGER PRIMARY KEY CHECK (singleton = 1),
    uuid            TEXT    NOT NULL UNIQUE CHECK (length(uuid) = 40 AND substr(uuid, 1, 4) = 'wsp_'),
    schema_version  INTEGER NOT NULL CHECK (schema_version >= 1),
    title           TEXT    NOT NULL CHECK (length(CAST(title AS BLOB)) BETWEEN 1 AND 256),
    created_at      TEXT    NOT NULL CHECK (length(created_at) = 24),
    app_version     TEXT    NOT NULL CHECK (length(app_version) BETWEEN 1 AND 32)
) STRICT;

CREATE TABLE blobs (
    hash        TEXT    PRIMARY KEY CHECK (length(hash) = 64 AND hash NOT GLOB '*[^0-9a-f]*'),
    kind        TEXT    NOT NULL CHECK (kind IN ('score', 'plan', 'constraints', 'locks', 'envelope', 'patch',
                                                 'candidate', 'brief', 'diagnostic', 'response', 'draft')),
    size        INTEGER NOT NULL CHECK (size BETWEEN 0 AND 67108864),
    data        BLOB    NOT NULL CHECK (length(data) = size),
    created_at  TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;

CREATE TABLE branches (
    id                TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'brn_'),
    name              TEXT    NOT NULL UNIQUE CHECK (length(CAST(name AS BLOB)) BETWEEN 1 AND 128),
    head_revision     TEXT    REFERENCES revisions (id) ON DELETE RESTRICT DEFERRABLE INITIALLY DEFERRED,
    forked_from       TEXT    REFERENCES revisions (id) ON DELETE RESTRICT DEFERRABLE INITIALLY DEFERRED,
    kind              TEXT    NOT NULL CHECK (kind IN ('main', 'draft', 'alternative')),
    archived          INTEGER NOT NULL DEFAULT 0 CHECK (archived IN (0, 1)),
    created_at        TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX branches_head ON branches (head_revision);
CREATE INDEX branches_forked ON branches (forked_from);

CREATE TABLE revisions (
    id                TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'rev_'),
    sequence          INTEGER NOT NULL UNIQUE CHECK (sequence >= 1),
    branch_id         TEXT    NOT NULL REFERENCES branches (id) ON DELETE RESTRICT DEFERRABLE INITIALLY DEFERRED,
    envelope_hash     TEXT    NOT NULL REFERENCES blobs (hash) ON DELETE RESTRICT,
    score_hash        TEXT    NOT NULL REFERENCES blobs (hash) ON DELETE RESTRICT,
    plan_state        TEXT    NOT NULL CHECK (plan_state IN ('none', 'attached', 'detached')),
    plan_hash         TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    constraint_hash   TEXT    NOT NULL REFERENCES blobs (hash) ON DELETE RESTRICT,
    lock_hash         TEXT    NOT NULL REFERENCES blobs (hash) ON DELETE RESTRICT,
    author            TEXT    NOT NULL CHECK (length(author) BETWEEN 1 AND 32),
    reason            TEXT    NOT NULL CHECK (length(CAST(reason AS BLOB)) <= 2000),
    scope             TEXT    NOT NULL CHECK (length(CAST(scope AS BLOB)) <= 2000),
    created_at        TEXT    NOT NULL CHECK (length(created_at) = 24),
    CHECK ((plan_state = 'none') = (plan_hash IS NULL))
) STRICT;
CREATE INDEX revisions_branch ON revisions (branch_id);
CREATE INDEX revisions_envelope ON revisions (envelope_hash);
CREATE INDEX revisions_score ON revisions (score_hash);
CREATE INDEX revisions_plan ON revisions (plan_hash);
CREATE INDEX revisions_constraint ON revisions (constraint_hash);
CREATE INDEX revisions_lock ON revisions (lock_hash);

CREATE TABLE revision_parents (
    revision_id  TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    ordinal      INTEGER NOT NULL CHECK (ordinal BETWEEN 0 AND 7),
    parent_id    TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    PRIMARY KEY (revision_id, ordinal),
    UNIQUE (revision_id, parent_id),
    CHECK (revision_id <> parent_id)
) STRICT;
CREATE INDEX revision_parents_parent ON revision_parents (parent_id);

CREATE TABLE sessions (
    id          TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'ses_'),
    branch_id   TEXT    NOT NULL REFERENCES branches (id) ON DELETE RESTRICT,
    mode        TEXT    NOT NULL CHECK (mode IN ('guided', 'collaborative', 'autonomous')),
    brief_hash  TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    policy      TEXT    NOT NULL CHECK (length(CAST(policy AS BLOB)) <= 16384),
    status      TEXT    NOT NULL CHECK (status IN ('active', 'paused', 'completed', 'cancelled', 'interrupted')),
    created_at  TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at  TEXT    NOT NULL CHECK (length(updated_at) = 24)
) STRICT;
CREATE INDEX sessions_branch ON sessions (branch_id);
CREATE INDEX sessions_brief ON sessions (brief_hash);

CREATE TABLE tasks (
    id                TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'tsk_'),
    session_id        TEXT    NOT NULL REFERENCES sessions (id) ON DELETE RESTRICT,
    role              TEXT    NOT NULL CHECK (length(role) BETWEEN 1 AND 32),
    scope             TEXT    NOT NULL CHECK (length(CAST(scope AS BLOB)) <= 4000),
    base_revision     TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    read_set          TEXT    NOT NULL CHECK (length(CAST(read_set AS BLOB)) <= 16384),
    write_set         TEXT    NOT NULL CHECK (length(CAST(write_set AS BLOB)) <= 16384),
    provider_profile  TEXT    NOT NULL CHECK (length(provider_profile) BETWEEN 1 AND 64),
    seed              INTEGER NOT NULL,
    call_budget       INTEGER NOT NULL CHECK (call_budget >= 0),
    status            TEXT    NOT NULL CHECK (status IN ('queued', 'running', 'waiting_review', 'approved', 'rejected',
                                                         'failed', 'interrupted', 'uncertain', 'cancelled', 'skipped')),
    reason            TEXT    NOT NULL CHECK (length(CAST(reason AS BLOB)) <= 2000),
    created_at        TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at        TEXT    NOT NULL CHECK (length(updated_at) = 24)
) STRICT;
CREATE INDEX tasks_session ON tasks (session_id);
CREATE INDEX tasks_base ON tasks (base_revision);

CREATE TABLE task_dependencies (
    task_id     TEXT NOT NULL REFERENCES tasks (id) ON DELETE RESTRICT,
    depends_on  TEXT NOT NULL REFERENCES tasks (id) ON DELETE RESTRICT,
    PRIMARY KEY (task_id, depends_on),
    CHECK (task_id <> depends_on)
) STRICT;
CREATE INDEX task_dependencies_on ON task_dependencies (depends_on);

CREATE TABLE attempts (
    id                      TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'att_'),
    task_id                 TEXT    NOT NULL REFERENCES tasks (id) ON DELETE RESTRICT,
    dispatch_state          TEXT    NOT NULL CHECK (dispatch_state IN ('intent', 'dispatched', 'completed', 'failed',
                                                                       'uncertain', 'cancelled')),
    reserved_budget_micros  INTEGER NOT NULL CHECK (reserved_budget_micros >= 0),
    usage_known             INTEGER NOT NULL CHECK (usage_known IN (0, 1)),
    input_tokens            INTEGER CHECK (input_tokens >= 0),
    output_tokens           INTEGER CHECK (output_tokens >= 0),
    cost_micros             INTEGER CHECK (cost_micros >= 0),
    response_hash           TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    created_at              TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at              TEXT    NOT NULL CHECK (length(updated_at) = 24),
    CHECK (usage_known = 1 OR (input_tokens IS NULL AND output_tokens IS NULL AND cost_micros IS NULL))
) STRICT;
CREATE INDEX attempts_task ON attempts (task_id);
CREATE INDEX attempts_response ON attempts (response_hash);

CREATE TABLE candidates (
    id             TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'cnd_'),
    task_id        TEXT    NOT NULL REFERENCES tasks (id) ON DELETE RESTRICT,
    attempt_id     TEXT    REFERENCES attempts (id) ON DELETE RESTRICT,
    base_revision  TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    result_hash    TEXT    NOT NULL REFERENCES blobs (hash) ON DELETE RESTRICT,
    patch_hash     TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    validation     TEXT    NOT NULL CHECK (validation IN ('valid', 'invalid')),
    metrics        TEXT    NOT NULL CHECK (length(CAST(metrics AS BLOB)) <= 65536),
    provenance     TEXT    NOT NULL CHECK (length(CAST(provenance AS BLOB)) <= 4000),
    created_at     TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX candidates_task ON candidates (task_id);
CREATE INDEX candidates_attempt ON candidates (attempt_id);
CREATE INDEX candidates_base ON candidates (base_revision);
CREATE INDEX candidates_result ON candidates (result_hash);
CREATE INDEX candidates_patch ON candidates (patch_hash);

CREATE TABLE proposals (
    id            TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'prp_'),
    candidate_id  TEXT    NOT NULL REFERENCES candidates (id) ON DELETE RESTRICT,
    status        TEXT    NOT NULL CHECK (status IN ('pending', 'approved', 'rejected', 'stale', 'superseded')),
    created_at    TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at    TEXT    NOT NULL CHECK (length(updated_at) = 24)
) STRICT;
CREATE INDEX proposals_candidate ON proposals (candidate_id);

CREATE TABLE decisions (
    id               TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'dec_'),
    kind             TEXT    NOT NULL CHECK (kind IN ('approve', 'reject', 'revise', 'promote', 'restore', 'merge',
                                                      'lock', 'detach_plan')),
    proposal_id      TEXT    REFERENCES proposals (id) ON DELETE RESTRICT,
    base_revision    TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    result_revision  TEXT    REFERENCES revisions (id) ON DELETE RESTRICT,
    actor            TEXT    NOT NULL CHECK (length(actor) BETWEEN 1 AND 32),
    rationale        TEXT    NOT NULL CHECK (length(CAST(rationale AS BLOB)) <= 2000),
    created_at       TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX decisions_proposal ON decisions (proposal_id);
CREATE INDEX decisions_base ON decisions (base_revision);
CREATE INDEX decisions_result ON decisions (result_revision);

CREATE TABLE events (
    seq         INTEGER PRIMARY KEY,
    id          TEXT    NOT NULL UNIQUE CHECK (length(id) = 40 AND substr(id, 1, 4) = 'evt_'),
    kind        TEXT    NOT NULL CHECK (length(kind) BETWEEN 1 AND 64),
    subject     TEXT    CHECK (subject IS NULL OR length(subject) = 40),
    payload     TEXT    NOT NULL CHECK (length(CAST(payload AS BLOB)) <= 16384),
    created_at  TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX events_subject ON events (subject);

CREATE TABLE checkpoints (
    id           TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'chk_'),
    branch_id    TEXT    NOT NULL REFERENCES branches (id) ON DELETE RESTRICT,
    revision_id  TEXT    NOT NULL REFERENCES revisions (id) ON DELETE RESTRICT,
    session_id   TEXT    REFERENCES sessions (id) ON DELETE RESTRICT,
    draft_hash   TEXT    REFERENCES blobs (hash) ON DELETE RESTRICT,
    reason       TEXT    NOT NULL CHECK (reason IN ('timer', 'stage', 'close', 'manual')),
    created_at   TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX checkpoints_branch ON checkpoints (branch_id);
CREATE INDEX checkpoints_revision ON checkpoints (revision_id);
CREATE INDEX checkpoints_session ON checkpoints (session_id);
CREATE INDEX checkpoints_draft ON checkpoints (draft_hash);

CREATE TABLE audit (
    seq         INTEGER PRIMARY KEY,
    actor       TEXT    NOT NULL CHECK (length(actor) BETWEEN 1 AND 32),
    action      TEXT    NOT NULL CHECK (length(action) BETWEEN 1 AND 64),
    subject     TEXT    CHECK (subject IS NULL OR length(subject) = 40),
    detail      TEXT    NOT NULL CHECK (length(CAST(detail AS BLOB)) <= 4000),
    created_at  TEXT    NOT NULL CHECK (length(created_at) = 24)
) STRICT;
CREATE INDEX audit_subject ON audit (subject);

CREATE TABLE view_preferences (
    scope       TEXT NOT NULL CHECK (length(scope) BETWEEN 1 AND 64),
    key         TEXT NOT NULL CHECK (length(key) BETWEEN 1 AND 128),
    value       TEXT NOT NULL CHECK (length(CAST(value AS BLOB)) <= 4096),
    updated_at  TEXT NOT NULL CHECK (length(updated_at) = 24),
    PRIMARY KEY (scope, key)
) STRICT;
