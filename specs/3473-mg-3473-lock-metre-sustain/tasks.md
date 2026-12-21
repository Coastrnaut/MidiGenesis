# Tasks: Locked notes stay unchanged across a metre change with held notes

**Input**: Design documents from `specs/3473-mg-3473-lock-metre-sustain/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register program `lock_metre_core_check` and test `core.lock_metre_sustain` in tests/regen_scope.cmake

## Phase 2: Foundational

- [ ] T002 Write the table of protected notes by hand in tests/core_standalone/lock_metre/protected.txt (FR-001, FR-003; SC-003)

## Phase 3: User Story 1 - Rework the bars around a metre change without losing locked notes (P1)

**Goal**: both edits keep every protected note.
**Independent Test**: base file and edited files against the table.

- [ ] T003 [US1] Build the fixture, commit the regeneration (new notes on both sides of the change) and the hand move, and write base.mid, regenerated.mid and moved.mid in tests/core_standalone/lock_metre_check.cpp (FR-001, FR-002, FR-007)
- [ ] T004 [US1] Try to shorten, move and delete a held note under each lock kind; each is refused and the song is unchanged, in tests/core_standalone/lock_metre_check.cpp (FR-006)
- [ ] T005 [US1] Read the files with the independent reader and compare them with the table in tests/core_standalone/lock_metre/LockMetreOracle.cmake (FR-003; SC-001)

## Phase 4: User Story 2 - A shortened held note is caught and named (P1)

**Goal**: the comparison is proven.
**Independent Test**: planted.mid is rejected with the name of the note.

- [ ] T006 [US2] Write planted.mid with one protected note cut at the metre change; the driver requires a failure that names exactly this note, in tests/core_standalone/lock_metre_check.cpp and tests/core_standalone/lock_metre/LockMetreOracle.cmake (FR-004, FR-005; SC-002)

## Phase 5: Polish and proof

- [ ] T007 Build and run `^core\.(lock_metre_sustain|regen_scope)`; if a lock is broken, fix it in src/generators/edit.cpp or src/core/region_locks.cpp
- [ ] T008 Planted product fault: the regeneration cuts notes at the metre change; record the failing lines in specs/3473-mg-3473-lock-metre-sustain/evidence/results.md, then remove the plant and rerun

## Dependencies

T002 before T005; T003 before T004 to T006; T007 needs all code; T008 needs T007. No task is marked [P]: they share two files.

## Implementation Strategy

Both stories together; the comparison counts only with its planted fault.
