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

- [ ] T016 Planted faults in src/ai/factory/factory_join.cpp, one build with five switches and one test run for each: `part_length` off, `unplaced_part` off, `drum_rows` off, `empty_bar` off,
  `line_twice` off; core.factory_run must fail with the cases of exactly that check (SC-002)
- [ ] T024 [US2] Planted fault in src/ai/factory/factory_run.cpp: every sign holds although the plan names no check; core.factory_run must fail with the cases "setting none"
  (FR-009, FR-015)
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

## Phase 7: Convergence

- [ ] T020 [US1] Add made-up songs to tests/core_standalone/factory_run_check.cpp: a metre of its own, `once`, `from=` and `skip=`, a repeat in brackets, two findings of one check, three
  answers, the same place twice at the cut, a cut inside a section and a copied part at the cut, per FR-006 and the edge cases (partial)
- [ ] T021 [US2] Find the warning in the output of `factory post` after a person accepted the song, in tests/cli/factory/test_factory_cli_route.cpp, per FR-008 (partial)
- [ ] T022 [US1] Test in tests/core_standalone/factory_run_check.cpp that a song whose last answer stands alone gets no `checks`, per FR-012 (partial)
- [ ] T023 [US1] Test in tests/core_standalone/factory_run_check.cpp a mixed run with a chart that only industrial reads, per FR-017 (partial)

## Where this stands (2026-12-23)

Code, tests and guide are written on feat/mg-4251-lost-lines, on top of round2/factory-2 (2cbaf017ef). Nothing of it is compiled yet, so no task but T001 is ticked.

T020 to T023 are written too. Next, in this order: build this branch; the tests of T017; the five planted faults with one build
(C:/GIT/MidiGenesis-tmp/spec-handover/planted-4251-switches.patch and run-planted-switches.sh, variable `MG_PLANT_4251`); the product guards. T019 stays open for research.

## Which lost lines the checks can see, by kind

By reading the code, not by running real songs. Research counted 11 lost lines of 18 that slip through on newly joined songs; those 18 songs were not looked at one by one here.

| Lost at the cut | Seen? |
|---|---|
| an `M` or `G` line | only when the part then has a length that isn't usual (not 1, 2, 4, 8, 12, 16, 24 or 32 bars) and fits none of its places; 4 bars that become 3 are seen, 5 that become 4 are not; never with `BARS`, a metre or unit of its own, or a copy |
| the last bars of a part without a `BARS` line, with their `BAR` lines | only by `part_length`, as in the row above: 3 bars left of 4 are seen, 2 left of 4 are not |
| all lines under a `BAR` line that still stands | yes, `empty_bar` |
| one of several lines under a `BAR` line | no |
| a `BAR` line with its notes | by the bar rule (MG-4250), as before |
| the line that places a part | only when that part isn't at the cut and is placed nowhere else |
| the end of a drum row | when another row of the same bars is still whole |
| a whole drum row | no |
| a `TEMPO`, `CHORDS`, `mute` or `SWING` line | no |

## Converge

Read against commit dbd20ab317, by reading only: this commit has not been compiled. File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_cells.cpp = src/ai/factory/factory_cells.cpp, factory_spec.cpp = src/ai/factory/factory_spec.cpp, factory_batch_cli.cpp = src/cli/factory_batch_cli.cpp, factory.h = include/midigenesis/ai/factory.h, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory.h:154, factory_run.cpp:1182; test run:1894 | none in the code |
| FR-002 | factory_join.cpp:810; test run:1894; near misses run:1900, run:1901 | none in the code |
| FR-003 | factory_join.cpp:819; test run:1895; near misses run:1910, run:1911 | none in the code |
| FR-004 | factory_join.cpp:728; test run:1896; near misses run:1912, run:1914 | none in the code |
| FR-005 | factory_join.cpp:698; test run:1897; near misses run:1915, run:1916 | none in the code |
| FR-006 | factory_join.cpp:719, factory_join.cpp:722, factory_join.cpp:827; test run:1898, run:1919, run:1923; near misses run:1917, run:1918 | none in the code. Two equal lines of 12 or more characters are taken for a repeat and joined once before the checks, so the last sign is for short lines |
| FR-007 | factory_run.cpp:1190, factory_run.cpp:1187; test run:2082, run:2058 | none in the code |
| FR-008 | factory_cells.cpp:330; test run:2091, route:936 | none in the code; `factory record from-cell` and the studio take the warnings from the same function and have no test of their own for a sign |
| FR-009 | factory.h:68, factory_spec.cpp:89, factory_batch_cli.cpp:98; test run:1277, route:919 | none in the code |
| FR-010 | factory_run.cpp:1214; test run:2085, run:2096, run:2099 | none in the code |
| FR-011 | factory_cells.cpp:137, factory_cells.cpp:267; test run:2105, run:2109, route:937 | none in the code |
| FR-012 | factory_run.cpp:1181; test run:2126, run:2143 | none in the code |
| FR-013 | guide:1012, factory_run.cpp:1189; test run:2058 | the texts of the commands are read, not tested, for the word complete |
| FR-014 | factory_join.cpp:740 takes the join read only; test run:2085 | none in the code; the request text is not touched by any change of this branch |
| FR-015 | factory_spec.cpp:89: without the field nothing holds; test run:2085 | open for research (T019) |
| FR-016 | factory_spec.cpp:92, factory_spec.cpp:97; test run:1282, run:1286 | none in the code |
| FR-017 | factory_join.cpp:746; test run:1936, run:1964, run:1970 | none in the code |
| SC-001 | as FR-002 to FR-006 | no result yet (T017) |
| SC-002 | five switches in one patch, planted-4251-switches.patch | no result yet (T016) |
| SC-003 | test run:2063 | no result yet (T017) |
| SC-004 | all older joins of core.factory_run, core.factory_interleave and core.factory_seam_damage run without the setting | no result yet (T017) |
| SC-005 | as FR-011 | no result yet (T017) |
| SC-006 | none here | research repeats its test (T019) |
| US1 scenarios 1 to 6 | as FR-002 to FR-007 | as there |
| US2 scenarios 1 to 4 | as FR-009 to FR-011 and SC-003 | as there |
| US3 scenarios 1, 2 | as FR-013 | as there |
| Edge: one piece, or the last answer is the whole song | as FR-012 | as FR-012 |
| Edge: which part is at the cut | factory_join.cpp:780; test run:1909 | none in the code |
| Edge: a cut in the header | test run:1920, run:1924, run:1921 | none in the code |
| Edge: BARS, own metre or unit, a copy | factory_join.cpp:758; test run:1902, run:1904, run:1922 | `unit=` has no test of its own; it is read in the same line as `metre=` |
| Edge: other parts copy the part | test run:1908 | none in the code |
| Edge: once, loop, from=, skip= | factory_join.cpp:806; test run:1903, run:1905, run:1906, run:1907 | none in the code |
| Edge: a repeat in brackets | factory_join.cpp:723; test run:1913 | none in the code |
| Edge: a drum row that stops inside a bar | the rule of MG-4253, unchanged: factory_join.cpp:25; test run:1799 | none |
| Edge: the text doesn't read as a chart | factory_run.cpp:1174, before the checks | none in the code |
| Edge: several cuts | factory_join.cpp:783; test run:1958 | none in the code |
| Edge: the same thing several times | factory_join.cpp:679; test run:1947 | none in the code |
