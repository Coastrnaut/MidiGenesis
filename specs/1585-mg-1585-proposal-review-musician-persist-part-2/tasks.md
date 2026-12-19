# Tasks: Arrangement templates keep the tempo map of placed sections (MG-1585)

**Input**: spec.md, plan.md, research.md. Tests first (ledger test name).

## Phase 1: Tests

- [ ] T001 Write tests/core_standalone/template_tempo_check.cpp: a 4/4 song at 100 BPM with sections intro, verse, outro (4 bars each, notes on one track) and tempo points 90, 80, 70 in the outro's last bar; apply the built-in template with an outro; check SC-001 (3 carried points at the placed outro's matching ticks, the rest at 100), SC-002 (the original's tempo map equal before and after), a repeated short source (each repeat carries the points, none past the section end) and SC-003 (a single-tempo song gives 1 tempo point); register `backlog.cap_0211.ac02_template_keeps_tempo_ramp` (pass on "template_tempo_check: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 (P1)

- [ ] T002 [US1] In src/arrange/templates.cpp, per placed section set the source-start tempo at the placement start when it differs from the tempo in force, and per repeat copy the source's interior tempo changes at the same offset before the template section's end (FR-001, FR-002, FR-004)
- [ ] T003 [US1] Replace the dropped-tempo notice with "N tempo change(s) carried with their sections" when N > 0 (FR-005) in src/arrange/templates.cpp

## Phase 3: Polish

- [ ] T004 Build `mg_core_tests` through the build token and run `^backlog\.cap_0211\.ac02_`; record the result here

## Dependencies

T001 -> T002 -> T003 -> T004.
