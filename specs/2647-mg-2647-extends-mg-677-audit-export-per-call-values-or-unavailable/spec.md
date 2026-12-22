# Feature Specification: Per-call values or explicit unavailability in the audit export (MG-2647 part 1)

**Feature Branch**: `feat/r7-g002-privacy`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2647 (R8-374), a rule-8 addition to the passed MG-677 audit export. Part 1: AC-7 and the per-call part of
AC-1.

## Clarifications

### Session 2026-12-21

- Q: Is a null `effort_sent` an unknown value? → A: Yes, it is listed in `unavailable`: the record cannot tell "no effort sent" from "recorded before effort was kept" (MG-2620), so it is never shown as measured.
- Q: Is the mock price 0 a known value? → A: Yes; `usd` is unavailable only when it exports as null.
- Q: Does `unavailable` repeat in the summary? → A: No; it is per call only. Summaries already count unknown usage, price and latency (MG-677).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every exported call says its value or that it is unknown (Priority: P1)

A researcher compares two runs from their exported tables. Today some per-call facts the audit holds are dropped on export
(the capability fingerprint, the build that recorded the call, the model selection and whether the pin held), and an
unknown value is only visible as a null here or an "unknown" there. Each exported call now carries those values and a
list naming every exported field whose value is unknown for that call, so nothing unknown can pass for measured.

**Why this priority**: AC-7; values must survive export or be marked unavailable.

**Independent Test**: export a planted audit holding a fully known call, a call with every field unknown, and an older
(format 1) record; read the call lines.

**Acceptance Scenarios**:

1. **Given** a call with a known fingerprint and build, **When** exported, **Then** `capability_fingerprint` is the
   `mg.capfp/1:` value and `app_version` is the build, and `unavailable` is empty.
2. **Given** a call recorded before fingerprints and without a build, **When** exported, **Then**
   `capability_fingerprint` is "unknown", `app_version` is "unknown" and both names are in `unavailable`.
3. **Given** a call without latency, price, usage, raw stop reason or effort, **When** exported, **Then** `unavailable`
   names `millis`, `usd`, `tokens`, `stop_reason_raw` and `effort_sent`, in a fixed order.
4. **Given** a pinned run whose call was served another model, **When** exported, **Then** `selection` is "pinned" and
   `pin_held` is false.

### Edge Cases

- A local call without a declared runtime lists `runtime`, `weight_format` and `quantisation` as unavailable;
  `not_applicable` (non-local classes) is a value, not an unknown.
- A fingerprint that is not of the `mg.capfp/1:` form (planted) exports as "unknown", never copied.
- A build string holding a planted secret or private path is redacted.
- An answer that named no model lists `model` as unavailable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each exported call MUST carry `capability_fingerprint`: the recorded `mg.capfp/1:<hex>`, "none" or
  "unknown"; any other recorded text exports as "unknown".
- **FR-002**: Each exported call MUST carry `app_version`: the redacted build of the audit, "unknown" when empty.
- **FR-003**: Each exported call MUST carry `selection` and `pin_held` as recorded.
- **FR-004**: Each exported call MUST carry `unavailable`: the names of its exported fields whose value is unknown, in the
  fixed order model, millis, usd, tokens, stop_reason_raw, effort_sent, runtime, weight_format, quantisation,
  capability_fingerprint, app_version.
- **FR-005**: The export MUST stay content-free and deterministic; every copied string redacted.

### Key Entities

- **Exported call**: the MG-677 call line plus (with MG-2646) `capability_fingerprint`, `app_version`, `selection`,
  `pin_held`, `unavailable`.

## Success Criteria *(mandatory)*

- **SC-001**: For 3 planted calls, every exported field is either a value or named in `unavailable` (0 silent unknowns).
- **SC-002**: 0 planted secrets or private paths in the export.
- **SC-003**: The single `cli.r6_audit_export` golden change is shared with MG-2646; old and new sha256 named.
- **SC-004**: A planted export that leaves an unknown field out of `unavailable` fails.

## Assumptions

- Split (not delivered here): comparing arms at equal measured budgets (rest of AC-1); file checksum and runtime version
  per call (AC-2); serving layers, weights digest and sampling (AC-3); hardware and measured capabilities (AC-4); the
  join with pin status, requested-form verdict and cap hits by call class (AC-5); pending reservation and retry evidence
  (AC-6).
