# Feature Specification: Pinned model id in audit and run records

**Feature Branch**: `feat/mg-657-pinned-model-id`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-657 (R6-044) Pinned model id in audit and run records. Why: theme T9 (Telemetry and budget); informs paper reasons C11-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: runs are tied to a model version (C11-R2). Acceptance scenarios: Pinned id used for every call; no silent change when a newer model appears; an unpinned run prints the announcement and records `selection: newest`. Failure that must be detectable: A pinned run uses another model."

## Clarifications

### Session 2026-12-04

- Q: Which model is the default when nothing is pinned? → A: Newest Opus stays the default for normal use (owner MG-587).
- Q: Is pinning itself built by this feature? → A: Already merged on main; not rebuilt here.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A pinned run uses exactly the pinned model for every call (Priority: P1)

An experiment runner (a person or an agent driving the MidiGenesis CLI and MCP tools) pins an exact Claude model id so that every result of a run can be tied to one model version. Every provider call of that run uses the pinned id, and every audit record of the run states the pinned id, the selection reason `pinned` and the capability-probe result. When the provider's model list gains a newer model, nothing changes silently: the pinned id stays in use.

**Why this priority**: Tying runs to a model version is the whole value of the feature (C11-R2); a pinned run that uses another model is the failure this feature must make detectable.

**Independent Test**: The named test `core.r6_pin_model` connects with a pinned id against a mock model list that also lists a newer Opus, sends several calls through the audited mock provider and checks the model of every call and every audit record.

**Acceptance Scenarios**:

1. **Given** a pinned model id that the (mock) model list offers together with a newer Opus, **When** the person connects and the run sends three calls, **Then** the connection selects the pinned id (not the newer Opus), every call is sent with the pinned id, and every audit record carries `selection: pinned`, `pinned_model: <id>`, `model: <id>`, `pin_held: true` and `capability_probe: not_probed`.
2. **Given** a connected pinned run, **When** a newer model appears in a later model list (a second connect against the extended list), **Then** the selection is still the pinned id and no announcement or record names the newer model as the selected one.
3. **Given** a pinned run, **When** a call is about to be sent with any other model id (planted negative case), **Then** the call is refused before it reaches the provider with the existing code `connect.pinned_unavailable`, the provider receives nothing, and the audit record states `pin_held: false`.
4. **Given** a pinned run, **When** the provider answers a call with a different served model id (planted negative case), **Then** the audit record keeps the served id in `model`, the pinned id in `requested_model`, and states `pin_held: false`, so the deviation is detectable from the record alone.
5. **Given** a pinned id that the model list does not offer (or offers only as retired), **When** the person connects, **Then** the connection fails with `connect.pinned_unavailable` and no other model is chosen (existing behaviour, kept).

---

### User Story 2 - An unpinned run announces its model and records `selection: newest` (Priority: P1)

A person who does not pin a model keeps the default (the newest Opus offered to the key). Before the first call, MidiGenesis announces `model not pinned; using <id>` so that the person knows which model version the run uses, and every audit record and run record states `selection: newest`.

**Why this priority**: The default must stay usable for normal work (owner MG-587) while every run is still tied to a model version.

**Independent Test**: `core.r6_pin_model` connects without a pin against the mock list and checks the announcement text, its place before the first call, and `selection: newest` in the run record and in every audit record.

**Acceptance Scenarios**:

1. **Given** no pinned id and a mock model list with two Opus models, **When** the person connects, **Then** the newest Opus is selected and the connect result carries the announcement `model not pinned; using <newest id>` before any call is sent.
2. **Given** that connected unpinned run, **When** calls are sent, **Then** every audit record carries `selection: newest`, an empty `pinned_model`, `model: <newest id>` and `capability_probe: not_probed`.
3. **Given** no pin and no Opus in the list, **When** the person accepts the offered best available model, **Then** the selection is recorded as `best_available` and the announcement names that model (`model not pinned; using <id>`).

---

### User Story 3 - Run records carry the model selection (Priority: P2)

A run record (the JSON a studio CLI command or an experiment runner writes per run) carries one model-selection object with the selected model id, the selection reason, the pinned id, the announcement and the capability-probe result, so a run can be tied to its model version without opening the audit.

**Why this priority**: Experiment manifests and CLI output need the same tie as the audit; the audit already gives it per call.

**Independent Test**: `core.r6_pin_model` writes the model-selection object for a pinned, an unpinned and a non-Claude run, reads it back and compares field by field; it also reads an older audit that lacks the new fields.

**Acceptance Scenarios**:

1. **Given** a pinned and an unpinned connect, **When** the run's model-selection object is written, **Then** it has exactly the fields `selection`, `model`, `pinned_model`, `reason`, `announcement` and `capability_probe`, and reading it back gives the same values.
2. **Given** an audit without any model selection (a local, offline or plain mock run), **When** it is recorded, **Then** every record carries `selection: none`, an empty `pinned_model` and `capability_probe: not_probed`.
3. **Given** an audit file written before this feature (no selection fields), **When** it is read, **Then** it is accepted and its records read as `selection: none`.

### Edge Cases

- A pin with surrounding whitespace is trimmed before comparison (existing behaviour).
- The pinned id never appears with an API key: records and announcements are redacted like every other connect message.
- A retired pinned model is not used (existing `connect.pinned_unavailable`).
- More than the audit's record limit: overflow counting is unchanged; the refused-call record counts like any record.
- A mock or replay provider stays labelled mock; the selection fields never turn a mock record into a model result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The connect flow MUST produce a model-selection description with: selection reason (`pinned`, `newest`, `best_available` or `none`), selected model id, pinned id (empty when not pinned), a human reason, the announcement text and the capability-probe result.
- **FR-002**: When no pin is set and a model is selected, the connect result MUST carry the announcement `model not pinned; using <id>` before any call is sent; a pinned connect MUST NOT carry that announcement.
- **FR-003**: Every audit record MUST carry the fields `selection`, `pinned_model`, `pin_held` and `capability_probe`; records of a run without a Claude model selection carry `selection: none`, `pinned_model: ""`, `pin_held: true` and `capability_probe: not_probed`; records of an unpinned run (`newest` or `best_available`) carry `pin_held: true` (there is no pin to hold).
- **FR-004**: In a pinned run every call MUST be sent with the pinned id; a call with another model id MUST be refused before reaching the provider with the existing code `connect.pinned_unavailable` (not retryable, never resent automatically) and recorded with `pin_held: false`, the sent id in `model` and the pinned id in `requested_model`.
- **FR-005**: When the provider serves a different model id than the pinned one, the record MUST keep the served id in `model`, the pinned id in `requested_model` and state `pin_held: false`.
- **FR-006**: A newer model in the list MUST NOT change a pinned selection (existing selection behaviour kept and tested).
- **FR-007**: The capability-probe result MUST be `not_probed`: MidiGenesis sends no probe request; capabilities stay declared (existing contract).
- **FR-008**: The session audit MUST carry the run's model-selection object, and the same object MUST be available as a run-record fragment (exactly the fields of US3 scenario 1) for the studio CLI and experiment runners to embed.
- **FR-009**: Older audit files without the new fields MUST still be read; their records read as `selection: none`, `pin_held: true`.
- **FR-010**: The documented list of recorded audit fields MUST name the new fields (the audit-fields documentation check stays green).
- **FR-011**: Everything runs offline: no outbound connection, 0 USD; tests use the mock provider and mock model lists only. The core stays Qt-free.

### Key Entities

- **Model selection record**: selection reason, selected model id, pinned id, human reason, announcement, capability-probe result. One per run.
- **Audit record (extended)**: the existing per-call record plus `selection`, `pinned_model`, `pin_held`, `capability_probe`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the pinned test run, 100% of calls (3 of 3) and 100% of audit records use the pinned id while a newer Opus is listed.
- **SC-002**: The planted wrong-model call is refused in 1 of 1 cases with `connect.pinned_unavailable`, the provider receives 0 requests for it, and the record states `pin_held: false`.
- **SC-003**: The unpinned connect carries the announcement `model not pinned; using <id>` in 1 of 1 cases, and 100% of its audit records state `selection: newest`.
- **SC-004**: The model-selection object round-trips (write, read) with 0 field differences for pinned, unpinned and `none` runs; an older audit file is read without error.
- **SC-005**: `core.r6_pin_model` passes and its log is kept as evidence under `.autonomy/evidence/MG-657/` (command, exit code, log sha256, revision); the existing suites `core.provider_ops` and `docs.audit_fields` stay green; 0 outbound connections and 0 USD.

## Assumptions

- Pinning itself (selecting the exact listed id, refusing an unavailable pin) is already on main and is not rebuilt here.
- The studio CLI (R6-061) that writes run records is not yet on main; this feature provides the run-record fragment and the session-audit field, and the CLI embeds the fragment when it lands.
- The workspace's persisted per-exchange audit rows are out of scope; they keep their current schema.
- Copying the saved selection into the desktop app's provider chain (the Qt layer) is out of scope for this Qt-free feature; until a follow-up wires it, records written by the desktop chain read `selection: none` (plan Known issue K1).
- The announcement is part of the connect result (shown by the connect surface before any message call); the Qt connect surface shows connect notices already.
