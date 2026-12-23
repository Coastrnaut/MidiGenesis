# Tasks: Lost lines at a join are noticed (MG-4251)

**Input**: Design documents from `specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/join-checks.md

**Tests**: asked for by the ledger (AC-1: a made-up case for each check, and each can be switched off alone [planted]).

A task is ticked only when a test result or a named record shows it.

## Phase 1: Setup

- [x] T001 Bind MG-4251 to this folder with `mg_ledger bind` (specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/started.json)

## Phase 2: Foundational

- [ ] T002 Declare the five names in fixed order, the version 1, the sign (check, line, note) and the field `join_checks` of the arm in include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - The record names the signs (P1)

**Goal**: every joined song's record says which signs the text shows. **Independent test**: core.factory_run with one made-up song for each check.

- [ ] T003 [US1] Write a made-up joined song for each of the five checks that shows only that sign, and at least one near miss for each that shows
  none, in tests/core_standalone/factory_run_check.cpp (SC-001)
- [ ] T004 [US1] Write the edge cases of spec.md as made-up songs in tests/core_standalone/factory_run_check.cpp: a cut in the header, a part with `BARS`, a
  copied part, a part at the cut that is never placed, the same empty `BAR` line twice, two equal `M` lines
- [ ] T005 [US1] Write the five checks in src/ai/factory/factory_join.cpp with the program's chart reader, a drum row that stops inside a bar refused as
  today (FR-001 to FR-006, FR-017)
- [ ] T006 [US1] Write `joined.checks` with `version`, `checked` and `signs` into the record in src/ai/factory/factory_run.cpp, only for songs that were joined
  from several answers (FR-007, FR-012)
- [ ] T007 [US1] Turn each sign into a warning of the song in src/ai/factory/factory_cells.cpp (FR-008)

## Phase 4: User Story 2 - A plan says which checks hold (P1)

**Goal**: the plan names the checks that hold a song. **Independent test**: the songs of T003 with all five names, and with one left out.

- [ ] T008 [US2] Read `join_checks` in src/ai/factory/factory_spec.cpp: "a list of 1 to 5 names in the order `part_length`, `unplaced_part`, `drum_rows`, `empty_bar`,
  `line_twice`, each at most once", only with route `cli` and `allow_continuation`; refuse everything else with the reason (FR-009, FR-016)
- [ ] T009 [US2] Hold the song in src/ai/factory/factory_run.cpp when a named check gives a sign; keep the joined text as `joined-held.txt` with its hash and
  cuts in the record; send nothing again (FR-010)
- [ ] T010 [US2] Offer exactly that text to `factory accept-join` in src/ai/factory/factory_cells.cpp and keep the signs after the acceptance (FR-011)
- [ ] T011 [US2] Show the setting in plan, ask and consent in src/cli/factory_batch_cli.cpp (FR-009)
- [ ] T012 [US2] Test the refused settings, each check held and left out, the note, the kept files, the acceptance and the unchanged label of an arm without the
  setting in tests/core_standalone/factory_run_check.cpp (SC-003, SC-004, SC-005); the joined text and the choice of the reading are the same with and without the setting (FR-014)
- [ ] T013 [US2] Test plan, consent and one held song through the real command with the stand-in in tests/cli/factory/test_factory_cli_route.cpp

## Phase 5: User Story 3 - No sign isn't "complete" (P2)

**Goal**: guide and texts promise nothing. **Independent test**: read the guide; search the texts for "complete".

- [ ] T014 [US3] Describe the checks, the setting and what they can't see, with examples, in docs/cli/README.md (FR-013)
- [ ] T015 [US3] Test that a song without signs is described with "no sign of a lost line was found" and that no text about a joined song says "complete", in
  tests/core_standalone/factory_run_check.cpp

## Phase 6: Polish

- [ ] T016 Planted faults in src/ai/factory/factory_join.cpp, one build for each: `part_length` off, `unplaced_part` off, `drum_rows` off, `empty_bar` off,
  `line_twice` off; core.factory_run must fail with the cases of exactly that check (SC-002)
- [ ] T017 Run core.factory_run, core.factory_seam_damage, core.factory_interleave, cli.factory_from_cell and cli.factory_cli_route on the final commit
- [ ] T018 Run the product guards (`ctest --preset agent-ninja-product`), or name the gate run that did
- [ ] T019 Research repeats its test with the finished build (SC-006, AC-5). Outside the repository; stays open until research has reported. Until then no check
  holds by default (FR-015)

## Dependencies

T001 and T002 first. User Story 1 before User Story 2 (a song can be held only by a sign that exists). User Story 3 after both. T016 to T018 at the end; T019 needs
the finished build.

## Parallel work

All code tasks touch few and partly the same files, so one person does them in order. T014 can go beside T008 to T013.

## Strategy

User Story 1 alone is already useful: it names signs, holds nothing, and gives research its measurement.

## Where this stands (2026-12-23, 01:40 EST)

Code, tests and guide are written on feat/mg-4251-lost-lines, on top of the joint tip 45f754ec7a, the fix for empty keys in records (0386191dc2)
and the test fixes of the joint tip (fix/joint-tip-tests). Nothing of it is compiled yet, so no task but T001 is ticked.

Next, in this order: build this branch; core.factory_run, core.factory_seam_damage, core.factory_interleave, cli.factory_from_cell and
cli.factory_cli_route; the five planted faults, one build each (T016); the converge table; the product guards. T019 stays open for research.
