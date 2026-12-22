# Feature Specification: MG-2940 plain explanations, versions, seed, not-run reason and per-leg tolerance in reproduction leg records

**Feature Branch**: `feat/r7-g056-evaluation`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Additions to passed MG-1162 (`mg_evidence reproduce label`, CTest `evidence.reproduce_labels`). Ledger AC-1:
plain explanations of missing renders or scores, and the exact engine/model version and regeneration seed, so a
musician can tell a reproducible render from a fresh take. AC-3: a not_run leg record carries no reason field and no
per-leg tolerance is defined in the protocol file or the record. AC-2 (running and recording the three-track audit
itself) is out of scope here.

## Clarifications

### Session 2026-12-21

- Q: Does the `none` tolerance rule also apply to version-1 legs? → A: Yes; it depends only on the protocol file, and
  version-1 records keep their fields (only a three-column protocol can trigger it, so every existing case is unchanged).
- Q: What form may the regeneration seed take? → A: A JSON string or integer in the input; it is written as text.
- Q: Must a leg that did not run still give the engine version, model version and seed? → A: Yes; they name the build
  the leg was meant to reproduce, so a musician knows what a later fresh take would be compared with.
- Q: Is the explanation also printed? → A: Yes; a version-2 record adds a second stdout line `reproduce label:
  explanation: <sentence>`; the first line is unchanged.
- Q: Which explanation wins when several causes apply (for example patched with a failed entry)? → A: The first in the
  order of FR-003.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plain explanation, versions and seed on every new leg record (Priority: P1)

A musician reads a reproduction leg record and learns, in one plain sentence, whether the render is a reproducible
render of the commit, a fresh take, or missing and why, together with the engine version, the model version and the
regeneration seed it was made from.

**Why this priority**: AC-1; without it a fresh take can be mistaken for a reproduction.

**Independent Test**: planted version-2 legs labelled with `mg_evidence reproduce label`, records byte-compared with
expected files.

**Acceptance Scenarios**:

1. **Given** a version-2 leg that ran on the record host with every entry reproduced, **When** it is labelled, **Then**
   the record is version 2 with outcome `exact`, render kind `reproducible render`, the engine version, model version
   and regeneration seed copied from the input, and an explanation naming the commit, engine, model and seed.
2. **Given** a version-2 leg with one failed entry, **When** it is labelled, **Then** outcome is `failed`, render kind
   `fresh take`, and the explanation says how many entries differ and that the render is not a reproduction.
3. **Given** a version-2 leg that is patched, whose inputs are missing, or with no compared entry, **When** it is
   labelled, **Then** render kind is `missing` and the explanation names that cause in plain words.
4. **Given** a version-2 leg without an engine version, a model version or a regeneration seed, **When** it is
   labelled, **Then** it is refused (exit 7) and no record is written.

---

### User Story 2 - A not-run leg says why (Priority: P1)

**Why this priority**: AC-3 first half.

**Independent Test**: planted version-2 not-run legs with and without a reason.

**Acceptance Scenarios**:

1. **Given** a version-2 leg that did not run with a stated reason, **When** it is labelled, **Then** the record carries
   that reason as `not_run_reason`, origin `not_run`, outcome `unavailable`, render kind `missing`, and the explanation
   repeats the reason and says anything made now is a fresh take.
2. **Given** a version-2 leg that did not run without a reason, **When** it is labelled, **Then** it is refused (exit 7).

---

### User Story 3 - A per-leg tolerance in the protocol file and the record (Priority: P1)

**Why this priority**: AC-3 second half.

**Independent Test**: planted protocol file with a third `tolerance` column; version-2 and version-1 legs labelled
against it; a version-2 leg against a two-column protocol file.

**Acceptance Scenarios**:

1. **Given** a protocol file whose header is `leg_id`, `allowed_origins`, `tolerance` and a leg whose tolerance is a
   description, **When** a version-2 leg with an entry reproduced within tolerance is labelled, **Then** outcome is
   `tolerance` and the record's `tolerance` is that description.
2. **Given** a leg whose tolerance is `none`, **When** any entry of it is reproduced only within tolerance, **Then**
   outcome is `failed` (never `tolerance` or `exact`), for version-1 and version-2 legs alike, and the version-2
   explanation says the leg allows no tolerance.
3. **Given** a two-column protocol file, **When** a version-2 leg is labelled, **Then** it is refused (exit 7).

### Edge Cases

- Version-1 legs keep writing version-1 records byte for byte; every existing expected file stays unchanged.
- A protocol file with any other header is refused, as before.
- A leg id missing from a three-column protocol file gets tolerance `not stated` and `label_conflict` `yes`.
- `model_version` is `none` when no model was used (offline engines).
- `regeneration_seed` may be a string or an integer in the input and is written as text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A leg input with schema `mg.reproduce_leg_input/2` MUST produce a record `mg.reproduce_leg/2` holding
  every version-1 field plus `engine_version`, `model_version`, `regeneration_seed`, `tolerance`, `render_kind` and
  `explanation`, and `not_run_reason` when the leg did not run.
- **FR-002**: `render_kind` MUST be `reproducible render` for outcomes `exact` and `tolerance`, `fresh take` for
  `failed`, and `missing` for `unavailable`.
- **FR-003**: `explanation` MUST be one plain sentence chosen by the first matching cause: not run, patched, inputs
  missing, no compared entry, entries differ (failed or not reproduced), tolerance not allowed, within tolerance,
  exact (the same order as the outcome rule, so the sentence always matches the outcome).
- **FR-004**: A version-2 input missing `engine_version`, `model_version` or `regeneration_seed`, or (when not run)
  `not_run_reason`, MUST be refused with exit 7 and no record; the three are required whether or not the leg ran.
- **FR-010**: A version-2 record MUST add a second stdout line `reproduce label: explanation: <sentence>`.
- **FR-005**: The protocol file MUST accept the header `leg_id<TAB>allowed_origins<TAB>tolerance` as well as the
  two-column header; a version-2 leg read with the two-column header MUST be refused with exit 7.
- **FR-006**: A leg whose protocol tolerance is `none` MUST get outcome `failed` when any entry is reproduced within
  tolerance and no entry failed or was not reproduced.
- **FR-007**: Version-1 inputs MUST write version-1 records unchanged; every existing expected file stays byte-identical.
- **FR-008**: The version-2 record schema MUST be registered as `evidence-reproduce-leg-v2.schema.json` beside the
  version-1 schema, with every new field.
- **FR-009**: Offline only; no CHART input, metric, song, golden or seeded output changes.

### Key Entities

- **Leg input v2**: version-1 fields plus engine version, model version, regeneration seed and, for a leg that did not
  run, the reason.
- **Leg record v2**: version-1 fields plus the fields of FR-001.
- **Protocol row**: leg id, allowed origins and (new) tolerance.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `evidence.reproduce_labels` passes with every existing case unchanged and the new cases added, each run
  twice with byte-equal records.
- **SC-002**: Each new refusal (missing version, missing seed, missing not-run reason, two-column protocol) exits 7
  and writes no record.
- **SC-003**: A planted tolerance entry on a `none` leg is labelled `failed`, never `exact` or `tolerance`.
- **SC-004**: Planted faults (explanation dropped, not-run reason not required, tolerance rule removed) each fail the
  test.

## Assumptions

- AC-2 (running the three-track reproduction audit on real WSL and macOS legs and recording it) needs those legs on
  the candidate; it is proposed as a split and reported as an open point.
- The regeneration seed is recorded as given (text), so engine-specific seed formats stay intact.
- New planted legs use short non-hash placeholders for the hash fields, so no new pinned 64-digit value appears.
