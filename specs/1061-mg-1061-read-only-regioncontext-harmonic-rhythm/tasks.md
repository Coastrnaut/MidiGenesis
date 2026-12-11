# Tasks: Read-only region context with harmonic and rhythm joins (MG-1061)

**Input**: Design documents from `specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md; MG-1059 implemented
**Tests**: requested (spec Independent Tests); hand values and tick tables written before code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Confirm MG-1059 (and MG-1060) green on the branch; no further merges

## Phase 2: Foundational

- [X] T002 Declare `ContextSide` (available, reason `song_start` | `song_end` | `empty_window`, chord, own last/first note, other-track onsets), `RegionContext`, `JoinDiagnostic`, `buildRegionContext`, `joinDiagnostic`, `joinDiagnosticText`, `applyContext` in include/midigenesis/generators/region_context.h
- [X] T003 Add `RegenSpec.contextAware` (default false) and report counts `delayed`, `dropped`, `targetSkipped`, flag `contextUnavailable` in include/midigenesis/generators/edit.h
- [X] T004 Register `core.region_context_standalone` in tests/regen_scope.cmake; create tests/core_standalone/region_context_check.cpp skeleton printing `region_context_check: OK`; add src/generators/region_context.cpp to the generators sources

## Phase 3: User Story 1 - lead into the following cadence (P1)

**Goal**: the context arm's last note lands on a chord tone of the chord sounding at its onset; both arms keep locks and outside notes exact. **Independent test**: cadence fixture, both arms, hand diagnostic values.

- [X] T005 [US1] Write the US1 cases first in tests/core_standalone/region_context_check.cpp: cadence fixture (G7 locked bar 8, C bar 9), seed 7, both arms; MG-1059 `checkScopedResult` passes for both; context last note pc in {G, B, D, F}; harmonic diagnostic fields (prepared, resolved, interval, markers) equal hand values for both arms; no score or winner field; a range-blocked retarget reports `target_skipped` and keeps the basic note
- [X] T006 [US1] Implement `buildRegionContext` (one-bar windows, chord at a and at b, own notes, other onsets; reads only, never past the song) in src/generators/region_context.cpp
- [X] T007 [US1] Implement the harmonic half of `joinDiagnostic` and `joinDiagnosticText` in src/generators/region_context.cpp
- [X] T008 [US1] Implement the final-beat retarget of `applyContext` (beat = 4*PPQ/denominator at the position; nearest chord tone, tie to lower; range or retained-collision -> `target_skipped`; no retarget on drum tracks) and call it from `regenerateRegion` only when `contextAware` in src/generators/edit.cpp
- [X] T009 [US1] Build and run `core.region_context_standalone` through the tokens; fix until green

## Phase 4: User Story 2 - enter after a pickup, land on the accent (P1)

**Goal**: the context arm enters at or after the pickup end; no note sounds past the accent. **Independent test**: hand tick table.

- [X] T010 [US2] Write the US2 cases in tests/core_standalone/region_context_check.cpp: pickup fixture and accent (kick + bass at bar 9 beat 1) with the hand tick table; context entry >= pickup end; no note past b in either arm; basic arm with an overlapping entry reports `overlaps_pickup = true` without refusal
- [X] T011 [US2] Implement the pickup rule of `applyContext` (delay to pickup end when the next fresh onset leaves >= 30 ticks, else drop; counts) in src/generators/region_context.cpp
- [X] T012 [US2] Implement the rhythm half of `joinDiagnostic` (entry offset, overlaps_pickup, accent within one beat after b, distance) in src/generators/region_context.cpp
- [X] T013 [US2] Run the targeted tests through the test token; fix until green

## Phase 5: User Story 3 - no neighbour, no invented context (P1)

**Goal**: missing sides are reported, nothing invented, context result equals basic. **Independent test**: three negative fixtures.

- [X] T014 [US3] Write the US3 cases: scope at bar 1 (`song_start`), scope ending at the song end (`song_end`), empty window (`empty_window` both sides) -> context result byte-equal to basic, `context_unavailable`, same lock rules; meter change inside the window, a sub-beat scope, and a drums track (no retarget, pickup rule applied) (edge cases)
- [X] T015 [US3] Implement the unavailable reasons and the declared fallback in src/generators/region_context.cpp
- [X] T016 [US3] Run the targeted tests through the test token; fix until green

## Phase 6: Polish

- [X] T017 Parity (SC-004): with `contextAware` off, `canonicalEventHash` equals the MG-1059 result on 3 fixtures; rerun `core.regen_scope_standalone` and `unit.edit`
- [X] T018 Save evidence/region-context-ctest.log in this feature folder
- [X] T019 Run `^(governance|docs)\.`, governance.r8_module_edges and the core touched-area tests through the test token (known integ failures excepted)

## Dependencies

MG-1059 -> T001 -> T002-T004 -> US1 -> US2 -> US3 -> Polish. US2 and US3 build on `buildRegionContext` from US1.

## Parallel examples

- T007 (harmonic diagnostic) beside T008 (retarget) once T006 exists; T012 beside T011.

## Implementation strategy

MVP = US1; then US2 and US3; each ends with a green targeted run and a commit. No studio, CLI or MCP switch.
