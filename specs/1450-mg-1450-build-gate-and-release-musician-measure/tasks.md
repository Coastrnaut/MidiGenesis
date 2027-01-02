# Tasks: A brief selects the preset of its own genre, offline

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-634. The boxes stay open until an
independent reader confirms them in a written report.

## Phase 1: User Story 1 - Name a genre and get its preset (P1)

**Goal**: a brief selects the preset of the genre it names.

**Independent test**: the test of [quickstart.md](quickstart.md).

- [x] T001 [US1] Code: genre words select a preset without a network, and a brief without one gets the announced default (FR-001, FR-004), `resolvePromptPreset()` in `src/generators/preset_alias.cpp`
- [x] T002 [US1] Code: the offline planner uses the preset and reports it (FR-003), `compilePrompt()` and `planWithFallback()` in `src/ai/ai.cpp`
- [x] T003 [US1] Test: `core.preset_aliases` checks three briefs with three presets, every preset by its name, the planner with "boom bap beat" and the announced default (FR-001 to FR-004, SC-001, SC-002), in `tests/core_standalone/preset_aliases_check.cpp`; Passed in gate 42
- [x] T004 [US1] Reading: a reader that always answers "pop" would fail the check at "lofi" (SC-003; decision 494, no planted fault), in `tests/core_standalone/preset_aliases_check.cpp`

## Dependencies

None; the four can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
