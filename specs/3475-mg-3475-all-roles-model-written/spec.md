# Feature Specification: A song counts as model-written when every role that asks the model was answered

**Feature Branch**: `feat/mg-3453-3487-small`

**Created**: 2026-12-18

**Status**: Planned

**Input**: User description: "MG-3475: `generation.all_roles_model_written` is never true in a normal run: the revision
specialist always runs offline with 0 calls, and the real-validation harness sets the flag false for any role outcome
whose source is not `model`; the Q11 reader has the same rule. AC-1: roles that never ask the model by design are listed
by name and left out of the flag; the list is in the result file. AC-2: a run in which every asked role was answered by
the model gives true. AC-3: one truncated, refused or empty answer gives false and names the role and reason. AC-4: Q11
gives the same verdict from the result file with its own code. AC-5: stored results of frozen runs are not changed; the
new rule has its own version field." Predecessor: MG-1141.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (agent; no questions asked).

- Q: Which roles never ask the model by design? → A: A fixed, named list kept in the harness. Today it holds one role,
  the revision specialist, which regenerates parts with the planned engine and has no provider call path.
- Q: When is a listed role left out? → A: Only when its outcome is offline, made 0 calls and has no fallback. A listed
  role that did call a provider, or fell back, is judged like any other role, so the list can never hide a failure.
- Q: Where does the version of the rule live? → A: A new field `generation.model_written_rule` = 2 in each new result
  file (rule 1 is MG-1141's rule; a result without the field is read with rule 1).
- Q: How does Q11 keep "its own code"? → A: Q11 recomputes the verdict from the role outcomes and the listed roles in
  the result file, and checks the recorded flag agrees; it does not trust the flag alone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A clean model run is recorded as model-written (Priority: P1)

A researcher runs a full song on a real model. Every role that asks the model is answered; the revision specialist
runs offline as designed. The result file says the song is model-written and lists the revision specialist as a role
that never asks the model.

**Why this priority**: today no run can qualify, so the study qualification that needs the flag refuses every song.

**Independent Test**: build a result from planted role outcomes (model roles answered, revision specialist offline with
0 calls) and read the flag and the listed roles.

**Acceptance Scenarios**:

1. **Given** every asked role answered by the model and the revision specialist offline with 0 calls, **When** the
   result is written, **Then** `all_roles_model_written` is true, `model_written_rule` is 2 and the listed roles are
   `["revision_specialist"]`.
2. **Given** one asked role whose answer was truncated, refused or empty and fell back offline, **When** the result is
   written, **Then** the flag is false and the warnings name the role and its reason.
3. **Given** a mock provider, **When** the result is written, **Then** the flag is false (mocks never count).

### User Story 2 - Q11 reaches the same verdict on its own (Priority: P1)

The Q11 oracle reads a result file and passes it only when its own count of the outcomes says every asked role was
model-written.

**Independent Test**: Q11 cases with rule 2 records: clean with an offline revision specialist passes; a listed role
with calls or a fallback fails; a flag that disagrees with the outcomes fails.

**Acceptance Scenarios**:

1. **Given** a rule-2 record whose only non-model outcome is a listed role with 0 calls and no fallback, **When** Q11
   runs, **Then** it passes.
2. **Given** a rule-2 record whose flag is true but whose outcomes contain an unlisted offline role, **When** Q11 runs,
   **Then** it fails and names the role.
3. **Given** a stored record without `model_written_rule`, **When** Q11 runs, **Then** the MG-1141 rule applies
   unchanged (every existing Q11 case keeps its expected line).

### Edge Cases

- A run with no role outcomes at all: false (unchanged).
- A listed role that appears with source `model`: counted like any role.
- The listed-role array is always present in rule-2 results, even when empty of matches.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The result file lists, by name, the roles that never ask the model by design (`roles_offline_by_design`).
- **FR-002**: `all_roles_model_written` is true when the run has at least one role outcome, no role fell back, and
  every outcome is from a real model, except outcomes of listed roles that are offline with 0 calls and no fallback.
- **FR-003**: A truncated, refused or empty answer that falls back makes the flag false and is announced with the role
  and reason (MG-1141 behaviour, unchanged).
- **FR-004**: Each new result file carries `model_written_rule` = 2.
- **FR-005**: Q11 recomputes the verdict from the outcomes and the listed roles, fails when the recorded flag disagrees,
  and reads a record without the rule field with the MG-1141 rule.
- **FR-006**: No stored result file is rewritten.

### Key Entities

- **Role outcome**: role, stage, source (model, mock, offline), calls, fallback and reason (from MG-1141).
- **Offline-by-design role list**: names of roles with no provider call path.

## Success Criteria *(mandatory)*

- **SC-001**: A planted clean run with an offline revision specialist is recorded model-written (1 of 1).
- **SC-002**: Planted truncated, refused and empty answers each give false with the role and reason (3 of 3).
- **SC-003**: All 12 existing Q11 cases keep their expected verdicts, and the new rule-2 cases give the expected ones.
- **SC-004**: 0 stored result files change.

## Assumptions

- The revision specialist has no provider call path (src/orchestration/specialists/revision_specialist.cpp).
- Music's lane does not read this flag; it changes no catalogue, chart or score number.
