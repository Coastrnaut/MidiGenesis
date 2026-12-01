-- MidiGenesis workspace schema, migration 0002 (MG-485 provider budget ledger). Contract:
-- specs/485-mg-485-provider-budget-ledger/data-model.md. Applied after 0001 inside the same migration transaction.
-- Session and per-role provider budgets and every provider attempt with its reservation, reported usage and failure
-- state, so concurrent calls cannot overspend a configured reservation and usage survives restart. Labels, opaque
-- profile ids and codes only: never prompts, responses, credentials, account e-mail or personal paths.
-- Edit only by adding a new migration file; this file is pinned by its SHA-256 in src/workspace/schema.cpp.

PRAGMA user_version = 2;

CREATE TABLE provider_budgets (
    id                 TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'bdg_'),
    kind               TEXT    NOT NULL CHECK (kind IN ('session', 'role')),
    parent_id          TEXT    REFERENCES provider_budgets (id) ON DELETE RESTRICT,
    session_label      TEXT    NOT NULL CHECK (length(CAST(session_label AS BLOB)) BETWEEN 1 AND 64),
    role               TEXT    CHECK (role IS NULL OR length(role) BETWEEN 1 AND 32),
    max_requests       INTEGER NOT NULL CHECK (max_requests >= 0),
    max_input_tokens   INTEGER NOT NULL CHECK (max_input_tokens >= 0),
    max_output_tokens  INTEGER NOT NULL CHECK (max_output_tokens >= 0),
    max_cost_micros    INTEGER NOT NULL CHECK (max_cost_micros >= 0),
    currency           TEXT    NOT NULL CHECK (length(currency) BETWEEN 1 AND 8),
    created_at         TEXT    NOT NULL CHECK (length(created_at) = 24),
    CHECK ((kind = 'session') = (parent_id IS NULL)),
    CHECK ((kind = 'role') = (role IS NOT NULL))
) STRICT;
CREATE INDEX provider_budgets_parent ON provider_budgets (parent_id);
CREATE UNIQUE INDEX provider_budgets_session ON provider_budgets (session_label) WHERE kind = 'session';
CREATE UNIQUE INDEX provider_budgets_role ON provider_budgets (parent_id, role) WHERE kind = 'role';

CREATE TABLE provider_attempts (
    id                      TEXT    PRIMARY KEY CHECK (length(id) = 40 AND substr(id, 1, 4) = 'pat_'),
    session_budget_id       TEXT    NOT NULL REFERENCES provider_budgets (id) ON DELETE RESTRICT,
    role_budget_id          TEXT    REFERENCES provider_budgets (id) ON DELETE RESTRICT,
    role                    TEXT    NOT NULL CHECK (length(role) BETWEEN 1 AND 32),
    provider_profile        TEXT    NOT NULL CHECK (length(provider_profile) BETWEEN 1 AND 64),
    model                   TEXT    NOT NULL CHECK (length(CAST(model AS BLOB)) <= 128),
    state                   TEXT    NOT NULL CHECK (state IN ('reserved', 'dispatched', 'completed', 'failed_unsent',
                                                              'failed_sent', 'uncertain', 'cancelled')),
    dispatched              INTEGER NOT NULL CHECK (dispatched IN (0, 1)),
    reserved_input_tokens   INTEGER NOT NULL CHECK (reserved_input_tokens >= 0),
    reserved_output_tokens  INTEGER NOT NULL CHECK (reserved_output_tokens >= 0),
    reserved_cost_micros    INTEGER CHECK (reserved_cost_micros >= 0),
    usage_known             INTEGER NOT NULL CHECK (usage_known IN (0, 1)),
    input_tokens            INTEGER CHECK (input_tokens >= 0),
    output_tokens           INTEGER CHECK (output_tokens >= 0),
    cost_micros             INTEGER CHECK (cost_micros >= 0),
    overrun                 INTEGER NOT NULL CHECK (overrun IN (0, 1)),
    failure_code            TEXT    NOT NULL CHECK (length(failure_code) <= 64),
    created_at              TEXT    NOT NULL CHECK (length(created_at) = 24),
    updated_at              TEXT    NOT NULL CHECK (length(updated_at) = 24),
    CHECK (usage_known = 1 OR (input_tokens IS NULL AND output_tokens IS NULL)),
    CHECK (state <> 'dispatched' OR dispatched = 1)
) STRICT;
CREATE INDEX provider_attempts_session ON provider_attempts (session_budget_id);
CREATE INDEX provider_attempts_role ON provider_attempts (role_budget_id);
CREATE INDEX provider_attempts_state ON provider_attempts (state);
