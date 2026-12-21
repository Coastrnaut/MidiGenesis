# Feature Specification: Sent effort and served model joined per call

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2620, a rule-8 addition to the passed MG-657 (pinned model id in audit and run records); source R8-347
(R-IDEA-7768, "record the provider-native effort parameter and served model per call"). Ledger AC-1: join the actually
sent effort and the returned model per call; the pin audit alone is insufficient (residual after MG-657). AC-2 (studio
text naming served and pinned model), AC-3 (projection to every run and audit output) and AC-4 (per-draft provenance
with two distinct configured ids) are proposed as a split under cycle-time rule 7; they are not delivered by this id.

## Clarifications

### Session 2026-12-20

- Q: Should `effort_sent` be part of the request hash, so two calls differing only in effort hash differently? → A: No; the request hash (MG-171/MG-657) stays byte-identical for old audits; `effort_sent` is a separate field read beside it (FR-004).
- Q: Should the per-call calls table (the audit calls report) also show the effort? → A: Not in this id; that is projection work of the split AC-3. This id writes and reads it in the audit record (FR-004, FR-005).
- Q: Is a value outside the known set (for example a future effort level) refused? → A: No; it is recorded as given, bounded to 16 printable characters, because the adapters already validate what they send (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One call record says what was sent and what answered (Priority: P1)

A researcher reads the audit of a run. For every provider call there is one record that names, together: the model the
provider actually answered with (served), the model that was asked for when it differs (requested or pinned), and the
effort setting that was actually put on the request (for Claude the reasoning effort; for a local model the reasoning
effort or "off" when thinking was switched off), or that no effort was sent. Two calls of one run that used different
effort settings can be told apart from their records alone.

**Why this priority**: MG-657 proves the pin is held but not which effort each call carried; results from different
effort levels could be pooled without anyone noticing.

**Independent Test**: send planted calls through the audit layer with scripted providers that report a served model
and the effort they put on the request; read the records and the reloaded audit file.

**Acceptance Scenarios**:

1. **Given** a Claude-kind call that carried effort "high" and was answered by the requested model, **When** it is
   audited, **Then** its record has `effort_sent` = "high", `model` = the served id and no `requested_model`.
2. **Given** a call whose provider answered with another model than requested, **When** audited, **Then** the record
   has the served `model`, the `requested_model`, and the `effort_sent` the call carried.
3. **Given** a call that carried no effort setting, **When** audited, **Then** `effort_sent` is null (not an empty or
   guessed value).
4. **Given** a local-model call with thinking switched off, **When** audited, **Then** `effort_sent` = "off".
5. **Given** an audit file written by this version, **When** it is read back, **Then** every record's `effort_sent`
   round-trips; an older audit without the field reads as null.

---

### User Story 2 - The adapters report the effort they put on the wire (Priority: P1)

The Claude adapter and the local-model adapter report, with each answer, the effort value the request they handed to
the network carried. A request refused before it was handed over (invalid settings, no consent, no key, the payload
check) reports none.

**Independent Test**: the adapters' existing loopback mock-server tests: a request with effort configured reports it;
a refused request reports none.

**Acceptance Scenarios**:

1. **Given** the Claude adapter configured with effort "medium" and a loopback mock server, **When** a request is sent,
   **Then** the answer reports sent effort "medium".
2. **Given** the local adapter with request reasoning "low", **When** sent to a loopback mock server, **Then** the answer
   reports sent effort "low".
3. **Given** a request refused before transmission, **When** the answer returns, **Then** it reports no sent effort.

### Edge Cases

- Mock, replay and offline providers send nothing: `effort_sent` is null for them.
- A transport failure after the request was handed over (connection refused, timeout): the effort is reported, since
  the body carrying it was handed to the transport.
- The Claude Code program route records its effort flag in its own per-call record (owner amendment 2026-12-13:
  "Each call records the CLI version and flags"); this id does not change it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every provider answer MUST carry the effort value its request carried when handed to the network
  (empty when none was sent or nothing was handed over).
- **FR-002**: The Claude adapter MUST report its configured effort for every request handed to the transport.
- **FR-003**: The local-model adapter MUST report the request's reasoning value ("off", "low", "medium", "high") for
  every request handed to the transport.
- **FR-004**: Every audit record MUST carry `effort_sent` (string, or null when none) next to `model` (served),
  `requested_model` (when different), `selection`, `pinned_model` and `pin_held`.
- **FR-005**: The audit reader MUST round-trip `effort_sent` and read an absent field as null.
- **FR-006**: The documented list of audit record fields MUST include `effort_sent`.
- **FR-007**: No prompt, key or other request text is added to the record; `effort_sent` is a short setting value,
  bounded to 16 printable characters.

### Key Entities

- **Audit record**: gains `effort_sent`.
- **Provider answer**: gains the sent effort (never serialised to a provider, never shown as model text).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted run, 100% of records carry `effort_sent`, with the exact value each call carried (4 cases:
  high, none, off, mismatch with medium); checked by `backlog.r8_347.ac01`.
- **SC-002**: With the MG-657 behaviour restored (no per-call effort), `backlog.r8_347.ac01` fails.
- **SC-003**: The audit field list check and the existing audit, pin and adapter tests pass.

## Assumptions

- Proposed split (cycle-time rule 7): AC-2 (studio text naming served and pinned model), AC-3 (projection of the full
  selection and effort to every run and audit output, including studio run records) and AC-4 (per-draft provenance
  with two distinct configured model ids) each need separate surfaces (studio status, run-record writers, draft
  provenance); together with AC-1 they exceed 3 hours. Proposed as new ids extending MG-657 (lead to allocate).
- Tests use scripted providers and loopback mock servers only; no provider is contacted.
