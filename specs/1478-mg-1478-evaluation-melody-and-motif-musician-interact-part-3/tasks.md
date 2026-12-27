# Tasks: a theme starts with its upbeat

**Input**: design documents in `specs/1478-mg-1478-evaluation-melody-and-motif-musician-interact-part-3/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: Foundation (blocks both stories)

- [X] T001 Add the theme's pickup ("a duration; unset = no upbeat") to include/midigenesis/mgl/ast.h and read, write and check it in src/mgl/parser.cpp,
  src/mgl/ast_json.cpp, src/mgl/schema.cpp and src/mgl/format.cpp (FR-001, FR-007)
- [X] T002 Refuse in src/mgl/motif.cpp an upbeat that breaks "It ends where a note or rest ends and is shorter than the whole theme; not together with
  themes[].meter", code `mgl.motif.upbeat` in src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp (FR-001)

## Phase 2: User Story 1 (P1): the melody starts with its upbeat

**Independent test**: PICKUP 1/4 and the theme G4 | C5 E5 G5: G4 on beat 4 of bar 0, C5 on beat 1 of bar 1, no warning.

- [X] T003 [US1] Write the cases upbeat and upbeat_sections in tests/core_standalone/mgl_heard_words_check.cpp: both notes to the tick, repeats, a later
  section, the end of a section, a longer pickup, a developed theme, the refusals, both written forms; register mgl.theme.anacrusis_without_patch in
  tests/mgl/CMakeLists.txt (FR-001 to FR-004, FR-007, SC-001)
- [X] T004 [US1] Place the first statement in the loop that repeats a theme in src/mgl/compiler.cpp (FR-002 to FR-004, FR-006)
- [X] T005 [US1] Keep `mgl.compile.pickup_empty` away when an upbeat sounds in bar 0, and name the new item in its hint, in src/mgl/pickup.cpp (FR-005)

## Phase 3: User Story 2 (P2): the plan check says when the upbeat cannot sound

**Independent test**: the same theme in a plan without a pickup: C5 on beat 1 of bar 1 and one warning.

- [X] T006 [US2] Write the case upbeat_without_room in the same test: no pickup, a short one, two tracks with one theme, a muted track, a theme that enters
  later (FR-005)
- [X] T007 [US2] Give the warning `mgl.compile.upbeat_silent` in src/mgl/pickup.cpp and register it (FR-005)

## Phase 4: Language record, shared with MG-1409, MG-1519, MG-1465 and MG-1404

- [X] T008 Add the item to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md; the new
  files of grammar revision 4 are made by MG-1409 T007 (FR-006, FR-007, SC-002)

## Phase 5: Checks

- [X] T009 Compile the touched libraries, programs and tests, warnings as errors
- [X] T010 Run the tests (run deferred to the one full test run) (met: mgl.theme.anacrusis_without_patch, mgl.theme.upbeat_sections and mgl.theme.upbeat_without_room passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 and T002 before all others; T003 before T004 and T005; T006 before T007; T008 last. Story 1 alone is already useful.

Ticked 2026-12-14: T001, T002, T003, T004, T005, T006, T007, T008, T009 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
