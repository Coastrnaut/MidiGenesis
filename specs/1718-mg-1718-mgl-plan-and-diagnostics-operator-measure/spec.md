# Feature Specification: Workspace provider-audit hash chain checked by validate (MG-1718)

**Feature Branch**: `feat/g-audit-lab`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1718: workspace provider-audit hash chain. Every provider_audit row written to a
workspace carries a SHA-256 chain hash over its append-time fields and the previous row's chain hash, and the one-time
result link carries a link hash; `midigenesis_ws validate DIR` (and --json) checks the chain and reports an edited,
deleted or reordered row as audit_chain_broken (with the first broken seq), an untouched chain as intact, rows written
before the chain existed as unchained (not a problem). Ledger acceptance AC-1: Validating the audit log reports an edited
row as audit_chain_broken and reports an untouched chain as intact. Test backlog.cap_0262.ac01_audit_chain_detects_edit."

**Source**: CAP-0262 row 1 (P-E-0204, docs/guides/privacy-security.md: the provider audit should be tamper-evident like
the MG-762 decision log). Nearest: MG-490 (audit persistence, passed), MG-762 (hash-chained decision log, passed).

**Out of scope**: CAP-0262 row 2 (the `mgl` usage text equals the README block) is not part of the ledger acceptance of
MG-1718 and is not built here.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md (resolve clarify questions with documented
defaults), reported in the agent's summary.

- Q: When an older, unchained row is linked to its result after the upgrade, does it get a link value? → A: No. A row
  with no chain value stays unchained as a whole (no link value); validate counts it as unchained and never as broken.
- Q: Do backups, portable archives and restore keep the chain? → A: Yes, unchanged: they copy the database rows as they
  are, so a restored workspace validates the same; no export or import step recomputes or strips chain values.
- Q: Can two appends race and fork the chain? → A: No. The previous chain value is read and the new row written inside the
  store's single write transaction, the same serialisation every audit append already uses; validate reports any fork
  (two rows naming the same previous value) as broken at the later row.
- Q: Is the chain shown anywhere besides validate (studio, MCP, audit listing)? → A: No. Only `midigenesis_ws validate`
  reports it in this feature; the audit listing commands are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An operator finds an edited audit row (Priority: P1)

An operator keeps a workspace whose provider audit records every exchange with Claude or a local model. Someone (or a
tool) edits one stored audit row directly in the database file, for example changing the recorded token count or model.
The operator runs `midigenesis_ws validate DIR`. The check names the audit chain as broken, names the first row whose
stored chain value no longer matches its content, and exits with the validation failure code; nothing in the workspace
is changed.

**Why this priority**: this is the whole acceptance: an edited row must not pass validation.

**Independent Test**: create a workspace, append three audit rows through the normal path, edit the middle row's token
count directly in the database, run validate: the result reports `audit_chain_broken` at the edited row's seq and exits
with the validation code.

**Acceptance Scenarios**:

1. **Given** a workspace with three audit rows written through the normal path and no other change, **When** the operator
   runs `midigenesis_ws validate DIR --json`, **Then** the report's audit chain status is `intact` with 3 chained rows,
   no problem is listed, and the exit code is success (AC-1, intact half).
2. **Given** the same workspace after row 2's recorded output token count is changed directly in the database, **When**
   the operator runs validate, **Then** the audit chain status is `broken`, the first broken seq is 2, a problem starting
   `audit_chain_broken` is listed, and the exit code is the validation failure code (AC-1, edited half).
3. **Given** a workspace whose audit row 2 was deleted directly in the database, **When** the operator runs validate,
   **Then** the chain is reported broken at the row after the gap (seq 3).

---

### User Story 2 - A result link cannot be changed silently (Priority: P2)

An audit row is linked once to the musical result it produced. If the link (result fingerprint, candidate or revision)
is later edited in the database, validate reports the chain broken at that row.

**Why this priority**: the link is the audit's proof of which music came from which exchange; editing it must be as
visible as editing the row.

**Independent Test**: link row 1 to a stored result, then change the row's linked time directly; validate reports
`audit_chain_broken` at seq 1.

**Acceptance Scenarios**:

1. **Given** a linked audit row, **When** its linked result fields are edited directly, **Then** validate reports the
   chain broken at that row.
2. **Given** a linked audit row left untouched, **When** validate runs, **Then** the chain is intact.

---

### User Story 3 - Older workspaces stay valid (Priority: P2)

A workspace created before this feature holds audit rows with no chain value. After it is opened by this version (which
upgrades it), those older rows are reported as unchained, not as a problem; rows written afterwards are chained.

**Why this priority**: an upgrade must never turn a healthy older workspace into a failing one.

**Independent Test**: open a workspace upgraded from the previous schema with two old audit rows, append one row, run
validate: status intact, 2 unchained rows, 1 chained row, exit success.

**Acceptance Scenarios**:

1. **Given** an upgraded workspace with older unchained rows and newer chained rows, **When** validate runs, **Then** the
   chain is intact and the unchained count equals the number of older rows.
2. **Given** an upgraded workspace in which a row written after the upgrade has its chain value removed, **When**
   validate runs, **Then** the chain is reported broken at that row (an unchained row after a chained one is never
   accepted).

### Edge Cases

- A workspace with no audit rows: status `empty`, no problem.
- A row whose stored chain value is not 64 lowercase hex characters: broken at that row.
- Two rows swapped (content of seq 2 and 3 exchanged): broken at seq 2.
- A failed upgrade to the new schema: the migration runs in the existing single migration transaction, so a failure
  leaves the workspace at its previous version with every row unchanged (the existing migration rule).
- An older unchained row linked after the upgrade: still unchained, no link value, not a problem.
- Only the last row edited: broken at the last row (each row's own value covers its content, not only the next row).
- The text output (without --json) names the status in one line ("audit chain: intact, 3 chained rows" or "audit chain:
  broken at row 2") so a person can read it without JSON tools.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every provider audit row appended to a workspace MUST store a chain value: the SHA-256 (lowercase hex) of a
  fixed, documented text form of the row's append-time fields together with the chain value of the previous chained row
  (64 zeros for the first chained row).
- **FR-002**: When an audit row is linked to its result, the store MUST also store a link value: the SHA-256 of the row's
  chain value together with the link fields (result fingerprint, candidate, revision, linked time).
- **FR-003**: Appending and linking MUST keep every existing rule of the audit (MG-490): append-only, one-time link, no
  transcript, no credentials, the same validation errors.
- **FR-004**: The workspace schema MUST gain the two values through a new additive migration; rows written before it keep
  their content and have no chain value.
- **FR-005**: `midigenesis_ws validate DIR` MUST check the audit chain in seq order and report one status: `empty` (no
  rows), `intact`, or `broken` with the first broken seq.
- **FR-006**: A row is broken when its recomputed chain value differs from the stored one, its stored value is missing
  after a chained row, its link value does not match its link fields (or is missing or present without a link), or its
  stored value is not 64 lowercase hex characters.
- **FR-007**: A broken chain MUST add one problem starting `audit_chain_broken:` that names the seq, so validate exits with
  the existing validation failure code (exit code 5); an intact or empty chain adds no problem.
- **FR-008**: `validate --json` MUST add an `auditChain` object with `status`, `chained`, `unchained` and, when broken,
  `brokenAt` (seq) and `reason`; the text output MUST add one plain line with the same status.
- **FR-009**: Validation MUST remain read-only: it never repairs, rewrites or re-chains rows.
- **FR-010**: The chain computation and its verification MUST live in the Qt-free core, so the in-memory store and the
  database store produce the same values for the same rows.

### Key Entities

- **Audit chain value**: per audit row, the hash linking its append-time content to the previous chained row.
- **Audit link value**: per linked row, the hash covering the one-time result link.
- **Audit chain report**: status (empty, intact, broken), counts of chained and unchained rows, first broken seq and reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An edit to any one stored field of any one audit row is reported as `audit_chain_broken` at that row in 100%
  of the planted cases of the test (each append-time field of a middle row, and the last row).
- **SC-002**: An untouched workspace with audit rows is reported `intact` with zero problems.
- **SC-003**: An upgraded older workspace with only unchained rows validates with zero new problems.
- **SC-004**: The test `backlog.cap_0262.ac01_audit_chain_detects_edit` passes and fails on the planted negative (a check
  that ignores the chain lets the edited row pass).

## Assumptions

- The text form hashed for a row is the row's append-time fields in a fixed order, each written as its value with an
  explicit null marker, separated so no two different rows produce the same text; seq is not hashed (the previous chain
  value already fixes order).
- An operator with write access can rewrite the whole chain consistently; the chain makes edits evident to validate, it is
  not a signature (the same limit as MG-762's decision log).
- Prompts, responses and credentials are still never stored; the chain hashes only fields the audit already stores.
