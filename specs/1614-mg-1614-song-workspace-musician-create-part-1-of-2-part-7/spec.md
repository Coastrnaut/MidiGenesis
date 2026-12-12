# Feature Specification: Try another seed for a duplicate variant

**Feature Branch**: `feat/b1000-workspace-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1614 (ledger AC-7): "When two takes are identical, the studio marks them as duplicates and shows a
try-another-seed action that produces a different take." A "take" here is a generated variant, not a recorded MIDI take.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Compare with the duplicate only or with every variant of the task? â†’ A: Every stored variant of the task.
- Q: Does the studio repeat by itself? â†’ A: Only with the offline engine, at most 3 seeds; never with a provider engine.
- Q: Is the new variant added to the old job? â†’ A: No, it is a job of its own; stored jobs do not change.
- Q: Which limits apply? â†’ A: Those shown in the window at that moment, as for Generate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Replace a wasted variant (Priority: P1)

A musician asks for three bass variants. The list says that variant 3 is a duplicate of variant 1. They select that row and
choose "Try another seed". The studio generates one new variant and says in words that it is different.

**Why this priority**: the mark exists already, but the person has to find an unused seed and build a new job by hand.

**Independent Test**: generate a job with a planted duplicate, select the row, use the action, compare the notes.

**Acceptance Scenarios**:

1. **Given** a job with a row marked as a duplicate, **When** the person selects that row, **Then** "Try another seed" can be
   used; on any other row it cannot.
2. **Given** the selected duplicate, **When** the person uses the action, **Then** one new variant is generated with a seed
   that no variant of this task has used, for the same tracks, and stored like any other.
3. **Given** the new variant has other notes than every stored variant of the task, **When** it is done, **Then** it is shown and
   the status gives its seed and says that it is different.
4. **Given** the earlier job, **When** the action is done, **Then** that job, its variants, seeds and marks are unchanged.

### User Story 2 - No endless or surprising retries (Priority: P1)

**Why this priority**: some engines give the same notes for every seed, and an online engine costs money per try.

**Independent Test**: use a generator that ignores the seed, and a provider-like generator that counts its calls.

**Acceptance Scenarios**:

1. **Given** the offline engine and a new variant with the same notes again, **When** it is done, **Then** the studio tries the
   next unused seed, at most 3 seeds in all, then stops and says that other seeds gave the same notes.
2. **Given** 3 seeds gave the same notes, **When** the person looks at that row again, **Then** the action is not available and
   the reason has been given.
3. **Given** an online engine, **When** the person uses the action, **Then** at most one variant is requested per use, under the
   limits shown in the window and the same consent and provider state as Generate.

### Edge Cases

- The project is read-only, the task takes no new variants, the provider is unavailable or consent is denied: not available,
  with the same reasons as Generate.
- A job is running: not available. Cancelling stops further tries after the running one.
- The job was made with another engine than the chosen one: not available, because the comparison would be with other music.
- The new variant is refused or fails: the status gives its state; no further try.
- The notes cannot be compared (unknown mark): the status says so; no further try.
- The largest seed is used: the search goes on from 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST offer "Try another seed" for a selected row marked as a duplicate, and only then.
- **FR-002**: The action MUST use a seed that no variant of the task has, the tracks of the job of that row, and the engine and
  limits shown in the window.
- **FR-003**: The new variant MUST be requested, stored, checked and counted in the same way as one made with Generate.
- **FR-004**: The result MUST be compared with every stored variant of the task by the existing comparison of notes, and the
  status MUST say in words whether it is different, the same (and as which variant of which job) or not comparable.
- **FR-005**: With the offline engine the studio MUST go on to the next unused seed after a same result, at most 3 seeds per
  duplicate; after that it MUST say so and not offer the action for that duplicate again while the window is open.
- **FR-006**: With a provider engine one use of the action MUST request at most one variant.
- **FR-007**: The action MUST NOT be available when Generate is not, or while a job runs.
- **FR-008**: Existing jobs, variants, seeds, the duplicate rule and the stored formats MUST NOT change.
- **FR-009**: The action MUST be reachable by keyboard and have an accessible name and description.

### Key Entities

- **Duplicate**: a stored variant with the same notes as an earlier one of its job (existing rule).
- **Try**: a job with one variant and an unused seed, made by the action.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a generator that depends on the seed, 1 use gives 1 stored variant with other notes.
- **SC-002**: With a generator that ignores the seed, 1 use stops after exactly 3 variants.
- **SC-003**: With a provider-like generator, 1 use makes exactly 1 request.
- **SC-004**: Seeds used twice for one task by the action: 0. Changed records of the earlier job: 0.

## Assumptions

- The limit of 3 is a fixed, reversible default: it covers an unlucky repeat and keeps the list short.
- The count of tries is kept while the window is open and is not stored; a reopened window may try again.
- A new variant is a job of its own, because the number of variants of a job is fixed when it is requested.
- A job's own "distinct" mark still compares only within that job, so a same result is told in the status.

## Dependencies

MG-457 (variant jobs), MG-1072 (comparison of notes), MG-1073 (duplicate mark).
