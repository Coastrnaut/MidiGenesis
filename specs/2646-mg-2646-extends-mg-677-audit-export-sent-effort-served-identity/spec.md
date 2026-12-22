# Feature Specification: Sent effort and served identity in the audit export (MG-2646)

**Feature Branch**: `feat/r7-g002-privacy`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2646 (R8-373), a rule-8 addition to the passed MG-677 (audit telemetry fields and audit export). Part 1:
AC-1, AC-3 and the per-configuration part of AC-2.

## Clarifications

### Session 2026-12-21

- Q: When the provider named no model (model_reported false), does served match requested? → A: It is counted as matching only in the sense that `model` holds the requested id; `served_matches_requested` is true and the existing `model_reported` false flag (MG-3798) says the served id is unknown.
- Q: Do the new fields join the configuration key, so a mismatch splits the summary? → A: No; the configuration stays as in MG-677 (FR-004) and the mismatch is counted inside it.
- Q: Where is the effort value cut? → A: It is copied through the same redaction as other identities (64-character cut); MG-2620 already bounds it to 16 printable characters.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The exported table says what each call sent and who answered (Priority: P1)

A researcher exports a session audit with `studio audit export` to compare runs. Today each exported call names one
model label. The researcher cannot see which effort setting the call actually carried or whether the provider served the
model that was asked for. Each exported call now also names the effort that was sent (or that none was), the model that
was asked for, and whether the served model matched it.

**Why this priority**: AC-1 and AC-3; without them results from different effort settings or substituted models are
pooled unseen.

**Independent Test**: export a planted audit with one call per case (effort sent, no effort, served equals asked,
served differs) and read the call lines.

**Acceptance Scenarios**:

1. **Given** a call that carried effort "high", **When** exported, **Then** its line has `effort_sent` "high".
2. **Given** a call that carried no effort, **When** exported, **Then** `effort_sent` is null (not missing, not "").
3. **Given** a call asked for model A and served A, **When** exported, **Then** `requested_model` is A and
   `served_matches_requested` is true.
4. **Given** a call asked for model A and served B, **When** exported, **Then** `model` is B, `requested_model` is A and
   `served_matches_requested` is false.

---

### User Story 2 - The summary keeps reported and unknown apart (Priority: P2)

Per configuration the summary counts calls by sent effort with an explicit `none` bucket for calls that sent none, and
counts the calls whose served model differed from the asked one.

**Why this priority**: AC-2 (per configuration); an average over unknown values must not look like a measured one.

**Independent Test**: the same planted audit; read the summary lines.

**Acceptance Scenarios**:

1. **Given** two calls with "high" and one with none in one configuration, **When** exported, **Then** the summary has
   `effort_sent` {"high": 2, "none": 1}.
2. **Given** one served-differs call in a configuration, **When** exported, **Then** `served_mismatch_calls` is 1.

### Edge Cases

- An audit written before the effort field existed exports `effort_sent` null for every call.
- A call whose answer named no model keeps `served_matches_requested` true and the MG-3798 `model_reported` false flag.
- An effort or model id holding a planted secret or a private path is redacted before export, never copied.
- The export never contains request or response hashes, prompts, answers or keys.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each exported call MUST carry `effort_sent`: the effort value sent with it, or null when none was sent.
- **FR-002**: Each exported call MUST carry `requested_model` (the asked-for or pinned id; equal to `model` when the
  provider served what was asked) and `served_matches_requested` (true or false).
- **FR-003**: Each summary MUST carry `effort_sent` counts by value with `none` for calls without effort, and
  `served_mismatch_calls`.
- **FR-004**: The summary grouping (configuration) MUST stay as in MG-677.
- **FR-005**: Every copied value MUST go through the existing secret and path redaction; nothing content-bearing is read.
- **FR-006**: The export MUST stay deterministic (the same audit gives the same bytes).

### Key Entities

- **Exported call**: the MG-677 call line plus `effort_sent`, `requested_model`, `served_matches_requested`.
- **Configuration summary**: the MG-677 summary plus `effort_sent` counts and `served_mismatch_calls`.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 planted calls show the expected effort and served-versus-requested values.
- **SC-002**: 0 planted secrets, private paths, request or response hashes appear in the export.
- **SC-003**: One golden change of `cli.r6_audit_export` (shared with MG-2647 part 1), its old and new sha256 named;
  every other golden byte-identical.
- **SC-004**: A planted export that drops `effort_sent` or reports served-equals-requested for a substituted model fails.

## Assumptions

- Per-task aggregates (AC-2, per task) are a split: the audit record carries no task id.
- The MG-677 exact-key expectations in `core.r6_audit_fields` change with this feature (named in the hand-back).
