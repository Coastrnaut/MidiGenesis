# Feature Specification: Local model call record with context length (MG-1693)

**Feature Branch**: `feat/g-studio-window-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1693 AC-7 (CAP-0244 part 6): the local model call record holds the sampler values actually sent (temperature,
top_p, top_k, max tokens, seed, or not sent), the weights SHA-256 or server-reported hash, the runtime name and version, and
the context length; a field the runtime does not expose is stored as "unavailable", never omitted or guessed. The AC is
merged into MG-1228's call identity record.

## Already met by MG-1228 (evidence)

MG-1228's call identity record (contract specs/1228-mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro/
contracts/call-identity.md, test `ai.call_identity`) already stores, per provider call and before it is sent: temperature,
top_p, top_k, seed and max tokens as `requested` with the value sent or `provider_default` (this feature's "not sent");
the weights SHA-256 from a file or a server-reported hash; the runtime name and version; each runtime field `known` or
`unavailable` with a reason, never left out. Only the context length is missing.

## Clarifications

### Session 2026-12-20

- Q: Should the context length be an optional extra field in schema 1, or a required field under a new schema version? → A: Required field, schema 2; schema 1 records still read with the field unavailable ("not recorded by schema 1"). An optional field would let a record leave it out, which AC-7 forbids.
- Q: Which routes count as cloud for the context length? → A: Every route that is not the local compatible route (the Claude API and the Claude Code CLI routes); they record the cloud reason, as for the weights and runtime fields.
- Q: Which context length does the local route record when its settings hold one? → A: The value in its connection settings at send time (source `settings`), the one the route uses for its own size checks; 0 or less means unknown and gives unavailable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The record names the context length the local call ran with (Priority: P1)

A musician works with a local model. Later they want to know what each call ran with, including how much context the
model had, so that a weak answer can be traced to a short context rather than guessed at.

**Why this priority**: it is the only part of AC-7 not yet met.

**Independent Test**: record calls through a mock local route with and without a known context length and through a mock
cloud route; read the records back.

**Acceptance Scenarios**:

1. **Given** a local route whose context length is known (detected from the loaded model or set in the connection
   settings), **When** a call is recorded, **Then** the record holds that context length as known, with where it came
   from (the route's settings).
2. **Given** a local route whose context length is unknown, **When** a call is recorded, **Then** the record holds the
   context length as unavailable with a reason, and no number.
3. **Given** a cloud route, **When** a call is recorded, **Then** the context length is unavailable with the cloud reason.
4. **Given** a log written before this feature (schema 1), **When** it is read, **Then** every record still reads, with
   the context length unavailable and the reason "not recorded by schema 1".

### Edge Cases

- A record of the new schema without the context length field is refused as damaged, like any other missing field.
- A known context length that is not a positive whole number is refused as damaged.
- Two records that differ only in context length are reported as differing in `runtime.context_length`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each call record MUST hold a context length field: known with a positive whole number and its source, or
  unavailable with a non-empty reason. It is never left out.
- **FR-002**: The local route MUST record the context length its settings hold when it is known (source `settings`), and
  unavailable ("the runtime did not report a context length") when it is not.
- **FR-003**: The cloud routes MUST record the context length as unavailable with the cloud reason.
- **FR-004**: The record's schema version MUST move to 2; records of schema 1 MUST still read, with the context length
  unavailable ("not recorded by schema 1"). New records are always written as schema 2.
- **FR-005**: The field comparison MUST name `runtime.context_length` when the context lengths differ.
- **FR-006**: Tests MUST use mock providers only; no call reaches a real model.

### Key Entities

- **Call identity record**: MG-1228's per-call record, extended with the context length runtime field.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 route cases (local known, local unknown, cloud) record the context length as the rule says.
- **SC-002**: 100% of schema 1 records in a planted old log still read.
- **SC-003**: `ai.call_identity` (MG-1228) and the new test `ai.call_identity_context_length` pass with 0 real sends; the new test prints its route cases and the schema 1 read.

## Assumptions

- "not_sent" in the AC is MG-1228's `provider_default` state; no rename.
- The context length known to the local route is the one in its connection settings (filled from the loaded model's
  report by detection, or typed by the person); its source is recorded as `settings` so it is never presented as a value
  the server reported on this call.
- The studio shows nothing new; the record is the artifact.
