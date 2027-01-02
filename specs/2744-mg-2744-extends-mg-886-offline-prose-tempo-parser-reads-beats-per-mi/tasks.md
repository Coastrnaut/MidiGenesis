# Tasks: A stated tempo is read, and a default tempo is announced

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with the fix to MG-064 and with MG-886. The boxes
stay open until an independent reader confirms them in a written report.

## Phase 1: User Story 1 - Say the tempo in everyday words (P1)

**Goal**: the song gets the stated tempo, or the person is told which one was taken.

**Independent test**: the two tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: numbers, units and ranges are read, other numbers aren't (FR-001, FR-002), `tempoValueAt()`, `tempoUnitAt()` and `compilePrompt()` in `src/ai/ai.cpp`
- [ ] T002 [US1] Code: the notice names the default or the changed tempo (FR-003), `tempoAnnouncement()` and `planWithFallback()` in `src/ai/ai.cpp`
- [ ] T003 [US1] Test: `core.prompt_tempo` checks 30 prompts, 22 further phrasings, 17 prompts without a tempo and the notices (FR-001 to FR-003, SC-001 to SC-003), in `tests/core_standalone/prompt_tempo_check.cpp`; Passed in gate 42
- [ ] T004 [US1] Test of the predecessor: `core.r6_prose_tempo_units` checks the brief reader of MG-886 (FR-001, FR-002), in `tests/core_standalone/r6_prose_tempo_units_check.cpp`; Passed in gate 42

## Dependencies

None; the four can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
