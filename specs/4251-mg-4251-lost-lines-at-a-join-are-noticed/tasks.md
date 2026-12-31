# Tasks: Lost lines at a join are noticed (MG-4251)

**Input**: Design documents from `specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/join-checks.md

**Tests**: asked for by the ledger (AC-1: a made-up case for each check, and each can be switched off alone [planted]).

A task is ticked only when a test result or a named record shows it.

## Phase 1: Setup

- [x] T001 Bind MG-4251 to this folder with `mg_ledger bind` (specs/4251-mg-4251-lost-lines-at-a-join-are-noticed/started.json)

## Phase 2: Foundational

- [x] T002 Declare the five names in fixed order, the version 1, the sign (check, line, note) and the field `join_checks` of the arm in include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - The record names the signs (P1)

**Goal**: every joined song's record says which signs the text shows. **Independent test**: core.factory_run with one made-up song for each check.

- [x] T003 [US1] Write a made-up joined song for each of the five checks that shows only that sign, and at least one near miss for each that shows
  none, in tests/core_standalone/factory_run_check.cpp (SC-001)
- [x] T004 [US1] Write the edge cases of spec.md as made-up songs in tests/core_standalone/factory_run_check.cpp: a cut in the header, a part with `BARS`, a
  copied part, a part at the cut that is never placed, the same empty `BAR` line twice, two equal `M` lines
- [x] T005 [US1] Write the five checks in src/ai/factory/factory_join.cpp with the program's chart reader, a drum row that stops inside a bar refused as
  today (FR-001 to FR-006, FR-017)
- [x] T006 [US1] Write `joined.checks` with `version`, `checked` and `signs` into the record in src/ai/factory/factory_run.cpp, only for songs that were joined
  from several answers (FR-007, FR-012)
- [x] T007 [US1] Turn each sign into a warning of the song in src/ai/factory/factory_cells.cpp (FR-008)

## Phase 4: User Story 2 - A plan says which checks hold (P1)

**Goal**: the plan names the checks that hold a song. **Independent test**: the songs of T003 with all five names, and with one left out.

- [x] T008 [US2] Read `join_checks` in src/ai/factory/factory_spec.cpp: "a list of 1 to 5 names in the order `part_length`, `unplaced_part`, `drum_rows`, `empty_bar`,
  `line_twice`, each at most once", only with route `cli` and `allow_continuation`; refuse everything else with the reason (FR-009, FR-016)
- [x] T009 [US2] Hold the song in src/ai/factory/factory_run.cpp when a named check gives a sign; keep the joined text as `joined-held.txt` with its hash and
  cuts in the record; send nothing again (FR-010)
- [x] T010 [US2] Offer exactly that text to `factory accept-join` in src/ai/factory/factory_cells.cpp and keep the signs after the acceptance (FR-011)
- [x] T011 [US2] Show the setting in plan, ask and consent in src/cli/factory_batch_cli.cpp (FR-009)
- [x] T012 [US2] Test the refused settings, each check held and left out, the note, the kept files, the acceptance and the unchanged label of an arm without the
  setting in tests/core_standalone/factory_run_check.cpp (SC-003, SC-004, SC-005); the joined text and the choice of the reading are the same with and without the setting (FR-014)
- [x] T013 [US2] Test plan, consent and one held song through the real command with the stand-in in tests/cli/factory/test_factory_cli_route.cpp

## Phase 5: User Story 3 - No sign isn't "complete" (P2)

**Goal**: guide and texts promise nothing. **Independent test**: read the guide; search the texts for "complete".

- [X] T014 [US3] Describe the checks, the setting and what they can't see, with examples, in docs/cli/README.md (FR-013) (reader tick00, 2026-12-24: docs/cli/README.md:1115-1131)
- [x] T015 [US3] Test that a song without signs is described with "no sign of a lost line was found" and that no text about a joined song says "complete", in
  tests/core_standalone/factory_run_check.cpp

## Phase 6: Polish

- [x] T016 Planted faults in src/ai/factory/factory_join.cpp, one build with five switches and one test run for each: `part_length` off, `unplaced_part` off, `drum_rows` off, `empty_bar` off,
  `line_twice` off; core.factory_run must fail with the cases of exactly that check (SC-002)
- [x] T024 [US2] Planted fault in src/ai/factory/factory_run.cpp: every sign holds although the plan names no check; core.factory_run must fail with the cases "setting none"
  (FR-009, FR-015)
- [x] T017 Run core.factory_run, core.factory_seam_damage, core.factory_interleave, cli.factory_from_cell and cli.factory_cli_route on the final commit
- [X] T018 Run the product guards (`ctest --preset agent-ninja-product`), or name the gate run that did (reader tick00, 2026-12-24: gate 2, MG-1807 run 20261224T082002Z, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [x] T019 (moved to MG-5384, ruling 582; not done here. Independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-low-2-fixed-1231.md, section MG-4251, sha256 77b62974d6, and reads-low-3-fixed-1231.md, parts 2 and 4, sha256 70e3f89516) Research repeats its test with the finished build (SC-006, AC-5). Outside the repository; stays open until research has reported. Until then no check
  holds by default (FR-015)
  Carried by **MG-5384** (lead ruling 582, 2026-12-31; pending, predecessor MG-4251): research's repeat, its limits and the decision whether a check
  holds by default. Until then no check holds a song unless the plan names it, which is what AC-5 of the ledger says now.

## Dependencies

T001 and T002 first. User Story 1 before User Story 2 (a song can be held only by a sign that exists). User Story 3 after both. T016 to T018 at the end; T019 needs
the finished build.

## Parallel work

All code tasks touch few and partly the same files, so one person does them in order. T014 can go beside T008 to T013.

## Strategy

User Story 1 alone is already useful: it names signs, holds nothing, and gives research its measurement.

## Phase 7: Convergence

- [x] T020 [US1] Add made-up songs to tests/core_standalone/factory_run_check.cpp: a metre of its own, `once`, `from=` and `skip=`, a repeat in brackets, two findings of one check, three
  answers, the same place twice at the cut, a cut inside a section and a copied part at the cut, per FR-006 and the edge cases (partial)
- [x] T021 [US2] Find the warning in the output of `factory post` after a person accepted the song, in tests/cli/factory/test_factory_cli_route.cpp, per FR-008 (partial)
- [x] T022 [US1] Test in tests/core_standalone/factory_run_check.cpp that a song whose last answer stands alone gets no `checks`, per FR-012 (partial)
- [x] T023 [US1] Test in tests/core_standalone/factory_run_check.cpp a mixed run with a chart that only industrial reads, per FR-017 (partial)

## Where this stands (2026-12-23)

Built and tested on the joined version of gate 2, see the results at the end. Open: T018 (product guards, by the run of gate 2) and T019 (research). Until research has
reported, no check holds a song by default.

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

Read against commit ed18ccece4, built and run (see the results). File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_cells.cpp = src/ai/factory/factory_cells.cpp, factory_spec.cpp = src/ai/factory/factory_spec.cpp, factory_batch_cli.cpp = src/cli/factory_batch_cli.cpp, factory.h = include/midigenesis/ai/factory.h, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory.h:168, factory_run.cpp:1330; test run:2030 | none |
| FR-002 | factory_join.cpp:838; test run:2030; near misses run:2038, run:2039 | none |
| FR-003 | factory_join.cpp:847; test run:2031; near misses run:2048, run:2049 | none |
| FR-004 | factory_join.cpp:756; test run:2032; near misses run:2050, run:2052 | none |
| FR-005 | factory_join.cpp:726; test run:2033; near misses run:2053, run:2054 | none |
| FR-006 | factory_join.cpp:747, factory_join.cpp:750, factory_join.cpp:855; test run:2034, run:2057, run:2061; near misses run:2055, run:2056 | none. Two equal lines of 12 or more characters are taken for a repeat and joined once before the checks, so the last sign is for short lines |
| FR-007 | factory_run.cpp:1338, factory_run.cpp:1335; test run:2224, run:2196 | none |
| FR-008 | factory_cells.cpp:360; test run:2233, route:937 | none; `factory record from-cell` and the studio take the warnings from the same function and have no test of their own for a sign |
| FR-009 | factory.h:75, factory_spec.cpp:89, factory_batch_cli.cpp:109; test run:1313, route:919 | none |
| FR-010 | factory_run.cpp:1362; test run:2227, run:2238, run:2241 | none |
| FR-011 | factory_cells.cpp:137, factory_cells.cpp:297; test run:2247, run:2251, route:938 | none |
| FR-012 | factory_run.cpp:1329; test run:2268, run:2285 | none |
| FR-013 | guide:1130, factory_run.cpp:1337; test run:2196, run:2200, route:940 | none; the texts of the studio are read, not tested, for the word complete |
| FR-014 | factory_join.cpp:768 takes the join read only; test run:2227 | none; the request text is not touched by any change of this branch |
| FR-015 | factory_spec.cpp:89: without the field nothing holds; guide:1124; test run:2227, and the planted fault of T024 | open for research (T019) |
| FR-016 | factory_spec.cpp:92, factory_spec.cpp:97; test run:1318, run:1322 | none |
| FR-017 | factory_join.cpp:774; test run:2074, run:2102, run:2108 | none |
| SC-001 | as FR-002 to FR-006 | none |
| SC-002 | six switches in one patch, planted-4251-switches-2.patch, one run each: the five checks, and "holds by default" | none |
| SC-003 | test run:2205 | none |
| SC-004 | all older joins of core.factory_run, core.factory_interleave and core.factory_seam_damage run without the setting | none |
| SC-005 | as FR-011 | none |
| SC-006 | none here | research repeats its test (T019) |
| AC-1 | the five signs as FR-002 to FR-006; held, and each switched off alone: factory_run.cpp:1362, test run:2205; planted: five checks off, one run each (T016) | held only when the plan names the check; holding by default waits for research (AC-5) |
| AC-2 | as FR-010 and FR-011: factory_run.cpp:1362; test run:2227, run:2238, run:2241; factory_cells.cpp:137, factory_cells.cpp:297; test run:2247, run:2251, route:938 | none |
| AC-3 | as FR-012: factory_run.cpp:1329; test run:2268, run:2285 | none |
| AC-4 | as FR-013: guide:1130, factory_run.cpp:1337; test run:2196, run:2200, route:940 | the guide's meaning is for a reader (T014) |
| AC-5 | until then nothing holds by default: factory_spec.cpp:89: without the field nothing holds; guide:1124; test run:2227, and the planted fault of T024 | open: research repeats its test (T019) |
| US1 scenarios 1 to 6 | as FR-002 to FR-007 | none |
| US2 scenarios 1 to 4 | as FR-009 to FR-011 and SC-003 | none |
| US3 scenarios 1, 2 | as FR-013 | none |
| Edge: one piece, or the last answer is the whole song | as FR-012 | none |
| Edge: which part is at the cut | factory_join.cpp:808; test run:2047 | none |
| Edge: a cut in the header | test run:2058, run:2062, run:2059 | none |
| Edge: BARS, own metre or unit, a copy | factory_join.cpp:786; test run:2040, run:2042, run:2060 | `unit=` has no test of its own; it is read in the same line as `metre=` |
| Edge: the last bars of a part without `BARS` | test run:2036, run:2037 | seen only when the length that is left is unusual; the guide says so |
| Edge: other parts copy the part | test run:2046 | none |
| Edge: once, loop, from=, skip= | factory_join.cpp:834; test run:2041, run:2043, run:2044, run:2045 | none |
| Edge: a repeat in brackets | factory_join.cpp:751; test run:2051 | none |
| Edge: a drum row that stops inside a bar | the rule of MG-4253, unchanged: factory_join.cpp:25; test run:1854 | none |
| Edge: the text doesn't read as a chart | factory_run.cpp:1322, before the checks | none |
| Edge: several cuts | factory_join.cpp:811; test run:2096 | none |
| Edge: the same thing several times | factory_join.cpp:707; test run:2085 | none |

## Results (2026-12-23)

Logs are in C:/GIT/MidiGenesis-tmp/mg4119-logs. Each run's log begins with "ninja: no work to do", so the programs were current.

- T017, on ed18ccece4: core.factory_run, core.factory_seam_damage, core.factory_interleave, cli.factory_from_cell and cli.factory_cli_route pass
  (marks-4188-ed18ccece4.log, 29 of 29 tests).
- T016 and T024, on b9ec343911 (the join code is the same on ed18ccece4): without a planted fault the three core tests pass. With each of the six only core.factory_run fails, for the
  five checks with exactly the cases of that check, and for "every sign holds by default" with only the cases "setting none" of all five signs (planted-MG_PLANT_4251-NAME.log).
- A wider run on f893190988 (green-4251-f893190988.log): 117 of 132 pass. The other 15 fail through other features or through lists that the joined version had not renewed. Three of
  them are repaired on ed18ccece4: cli.factory_marks, cli.factory_marks_planted and test_factory_panel.
- T014 stays open for a reader, because no test reads the guide's meaning. The word check of T015 leaves out the plan's output, because the plan prints the request itself.

## For the reader

To judge by someone who did not write this: all 17 boxes of checklists/join-checks.md (CHK001 to CHK017), all 16 of checklists/requirements.md, and T014 (does the guide say plainly
what the checks can't see?). T018 closes with the run of gate 2 and T019 with research's report.
