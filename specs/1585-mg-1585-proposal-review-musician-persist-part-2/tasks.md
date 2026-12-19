# Tasks: Arrangement templates keep the tempo map of placed sections (MG-1585)

**Input**: spec.md, plan.md, research.md. Tests first (ledger test name).

## Phase 1: Tests

- [x] T001 Write tests/core_standalone/template_tempo_check.cpp: a 4/4 song at 100 BPM with sections intro, verse, outro (4 bars each, notes on one track) and tempo points 90, 80, 70 in the outro's last bar; apply the built-in template with an outro; check SC-001 (3 carried points at the placed outro's matching ticks, the rest at 100), SC-002 (the original's tempo map equal before and after), a repeated short source (each repeat carries the points, none past the section end) and SC-003 (a single-tempo song gives 1 tempo point); register `backlog.cap_0211.ac02_template_keeps_tempo_ramp` (pass on "template_tempo_check: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - a copied outro keeps its ritardando (P1)

**Goal**: every placed section starts at its source tempo and carries its interior tempo changes.
**Independent test**: `backlog.cap_0211.ac02_template_keeps_tempo_ramp`.


- [x] T002 [US1] In src/arrange/templates.cpp, per placed section set the source-start tempo at the placement start when it differs from the tempo in force, and per repeat copy the source's interior tempo changes (strictly after the source start and before its end; a change at the end belongs to the next section) at the same offset before the template section's end, writing only into the alternative so the original song stays unchanged; update the minutes comment in include/midigenesis/arrange/templates.h (FR-001..FR-004)
- [x] T003 [US1] Replace the dropped-tempo notice with "N tempo change(s) carried with their sections" when N > 0 (FR-005) in src/arrange/templates.cpp

## Phase 3: Polish

- [x] T004 Build `mg_core_tests` through the build token and run `^backlog\.cap_0211\.ac02_`; record the result here

## Dependencies

T001 -> T002 -> T003 -> T004. No [P] tasks: T002 and T003 edit the same function.

## Implementation strategy

One story (the MVP): test first, then the placement change and the notice, then the build and the own test.

## Results (2026-12-19)

Built targets `mg_core_tests` and `mg_gui` (agent-ninja-release, build token). Ran `ctest -R "^backlog\.cap_0[25][0-9][0-9]b?\."` through the test pool: 32 of 32 passed, including this feature's own tests. Under the coordinator's minimal-build rule (owner, 2026-12-18: own tests only) the wider suites named above are left to the batch gate.
