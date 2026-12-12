# Feature Specification: Compiled revision stores the plan model label and audit id

**Feature Branch**: `feat/mg-1226-1239-workspace`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1236. A revision compiled from an MGL plan whose provider audit row names a model
stores that model label and the plan's audit id. AC-1: a mock-Claude-written plan compiles to a revision whose
history JSON shows the model label and audit id. AC-2: a plan typed by the person compiles to a revision with no
model label."

## Clarifications

### Session 2026-12-12

Resolved by the agent with reversible defaults (no owner question, per the standing autonomy rule):

- Q: Does a refused or failed audit row (outcome refused or failed) count as the plan's origin? → A: No; only a completed row with a model label (`ws.plan.audit` otherwise).
- Q: Is a mock provider's row accepted? → A: Yes; the label is stored exactly as the row names it (for example `mock-claude`), so a mock is never presented as a real model.
- Q: Who is the author of the compiled version? → A: Unchanged (the person who compiled); the plan origin is separate attribution, not the author.
- Q: Should a later compile inherit the plan origin of the version it is based on? → A: No; each compile records only the origin it names (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A compiled version names the model that wrote its plan (Priority: P1)

A person asks a model (Claude, or a local model) to write an MGL plan, then compiles it into the song. Today the
new version records only "user" and "mgl_compile"; nothing tells the person which model wrote the plan or which
audit row holds the exchange. The person wants the version history to show the model label and the audit id.

**Why this priority**: provenance of AI-written music is a core promise (history must not hide which model wrote the
plan behind a compile).

**Independent Test**: record a provider audit row from a mock Claude exchange that returned a plan, compile that plan
naming the audit row, and read the version in the history JSON.

**Acceptance Scenarios**:

1. **Given** an audit row (completed, model `mock-claude`) for the exchange that produced a plan, **When** the person
   compiles the plan naming that audit id, **Then** the new version's history entry and revision details show
   `plan_model` = `mock-claude` and `plan_audit_id` = the row's id.
2. **Given** an audit id that does not exist, is not completed, or names no model, **When** the person compiles naming
   it, **Then** the compile is refused with `ws.plan.audit` and nothing is stored.

---

### User Story 2 - A plan the person typed carries no model label (Priority: P1)

**Why this priority**: the planted failure copies the last provider's label onto every compile.

**Independent Test**: after a provider-written compile, compile a plan typed by the person (no audit id) and read
its history entry.

**Acceptance Scenarios**:

1. **Given** a workspace where an earlier compile carried a model label, **When** the person compiles a plan with no
   audit id, **Then** the new version has no `plan_model` and no `plan_audit_id`.

### Edge Cases

- A plan origin on a change that is not an MGL compile is refused (`ws.service.plan_origin`).
- Versions written before this feature read with no plan origin.
- The model label never contains a key-like value (starts with `sk-`) or spaces; such a label is refused.
- A tampered stored plan origin (bad label or non-positive id) is reported as damaged metadata, not read past.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An MGL compile MAY name the audit id of the provider exchange that wrote its plan; the compile then
  stores, with the new version in the same transaction, the plan origin: the model label of that audit row and the
  audit id. When the plan declares locks and the compile writes two versions (the compiled music, then the plan's
  locks as a `lock_change`), the origin goes on the `mgl_compile` version only.
- **FR-002**: The named audit row MUST exist, have outcome completed and name a model; otherwise the compile is
  refused with `ws.plan.audit` and nothing is stored.
- **FR-003**: A compile that names no audit id MUST store no plan origin, whatever earlier versions recorded.
- **FR-004**: A plan origin MUST be accepted only on changes of kind `mgl_compile`; any other kind is refused with
  `ws.service.plan_origin`.
- **FR-005**: The model label follows the existing provider label rules (1..128 printable characters, no spaces,
  never starting with `sk-`); the audit id is a positive whole number.
- **FR-006**: The version metadata, the studio revision details and the studio history list MUST show
  `plan_model` and `plan_audit_id` when present and omit them otherwise.
- **FR-007**: `studio plan apply` MUST accept `--plan-audit-id N` to name the audit row.
- **FR-008**: Only the label and the id are stored: no prompt, answer, request id or credential.

### Key Entities

- **Plan origin**: the model label and the audit id of the exchange that wrote a compiled plan.
- **Provider audit row**: the existing transcript-free record of one provider exchange (MG-490).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The mock-provider compile shows both fields in the history JSON; a recorder that stores only actor and
  change kind fails.
- **SC-002**: The person-typed compile after it shows neither field; copying the last label fails.
- **SC-003**: 100% of invalid audit references are refused with the version count unchanged.

## Assumptions

- The person (or the studio on the person's behalf) names the audit id; the compile never guesses it from the most
  recent exchange.
- No schema migration: the plan origin lives in the version's commit record, like the MG-378 provider label.
- Linking the audit row to the revision (the one-time MG-490 link) stays a separate step.
