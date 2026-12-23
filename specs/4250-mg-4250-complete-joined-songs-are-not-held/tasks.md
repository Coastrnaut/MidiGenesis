# Tasks: Complete joined songs are no longer held by the bar-number rule (MG-4250)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/bar-rule.md](contracts/bar-rule.md)

A task is ticked only when a test result shows it.

## Phase 1: Setup

- [X] T001 Bind MG-4250 to specs/4250-mg-4250-complete-joined-songs-are-not-held

## Phase 2: Foundational

- [X] T002 Move the search for the first line of the chart (`CHART` or `SONG`) out of `chartMidi` into its own function in src/ai/factory/factory_join.cpp, with the same result for every existing test
- [X] T003 Count the bars written in the last pattern up to a line with the chart reader in src/ai/factory/factory_join.cpp: `BARS` lines of the pattern left out; both dialects for `mixed` or none; at most one bar when the reader's last pattern is another one (FR-002, FR-003)

## Phase 3: User Story 1 - A complete song is delivered (P1)

**Goal**: the three shapes join. **Independent test**: core.factory_run.

- [X] T004 [US1] Tests with made-up songs in tests/core_standalone/factory_run_check.cpp: four `M` lines and `BAR 4`; 7/8 with one `M` line of 28 steps and `BAR 3`; the empty line `BAR 3` twice; each cut inside a line and at a line end; the text is kept as it came
- [X] T005 [US1] Use the count for the gap and the missing end, and let the same empty `BAR` line stand twice, in src/ai/factory/factory_join.cpp (FR-004 to FR-007)

## Phase 4: User Story 2 - A lost bar is still noticed (P1)

**Goal**: damaged songs stay held. **Independent test**: core.factory_run.

- [X] T006 [US2] Tests in tests/core_standalone/factory_run_check.cpp: `BAR 6` after four bars; one bar in 7/8 and then `BAR 3`; `BAR 3`, notes, `BAR 3`; `BARS 8` with four `M` lines at the cut; a pattern's own `metre=`; every older damaged case unchanged (FR-004 to FR-006, SC-002)
- [X] T007 [US2] Planted fault: the rule switched off in src/ai/factory/factory_join.cpp; the tests of T006 and the older damaged cases fail; put it back (SC-003)
- [X] T014 [US2] The same `BAR` line twice at the cut: only when it's empty and the part has all its bars, in src/ai/factory/factory_join.cpp, with made-up
  complete and damaged songs in tests/core_standalone/factory_run_check.cpp (FR-013, SC-006)
- [X] T015 [US2] Two planted faults in src/ai/factory/factory_join.cpp, each alone: notes between the two lines allowed; the bar count not asked. The tests
  of T014 fail each time; put back (SC-003)

## Phase 5: User Story 3 - The record says which rule decided (P2)

**Goal**: version 2 in every new record of a judged song. **Independent test**: core.factory_run and cli.factory_cli_route.

- [X] T008 [US3] Tests: a taken and a held record name `bar_rule_version` 2 and the held note begins with "bar rule 2: " in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp; a record without the field gives today's words (FR-008, FR-009)
- [X] T009 [US3] The version in include/midigenesis/ai/factory.h, src/ai/factory/factory_join.cpp, src/ai/factory/factory_run.cpp and src/ai/factory/factory_cells.cpp

## Phase 6: Polish

- [X] T010 How bars are counted, the version, and what the rule doesn't show, in docs/cli/README.md (FR-011)
- [X] T011 core.factory_run, core.factory_interleave, core.factory_seam_damage, core.factory_songs, cli.factory_from_cell and cli.factory_cli_route pass (tests/core_standalone, tests/cli)
- [ ] T012 The product guards pass on the branch or on the batch that takes it (tests/gate_scope.cmake)
- [ ] T013 Research repeats its test on the 3 real songs with the shared build; the result is named here, no text of a song (SC-005), specs/4250-mg-4250-complete-joined-songs-are-not-held/tasks.md

## Dependencies

T002 → T003 → T005 → T009. T004 and T006 are written first and fail before T005. T007 after T005. T008 before T009. T010 any time. T011 → T012; T013
needs a shared build with this change.

All code tasks but T009 change one file, so they run in order. T010 can run beside them.

## Implementation strategy

User Stories 1 and 2 go together: the new count without the tests of the damaged songs is never delivered. User Story 3 follows in the same branch.

## Converge

Read against commit 2686d67ed9. File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_cells.cpp = src/ai/factory/factory_cells.cpp, factory.h = include/midigenesis/ai/factory.h, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_join.cpp:428; test run:1701 | none |
| FR-002 | factory_join.cpp:338; test run:1745 (`M` lines), run:1768 (`N` lines, repeats), run:1796 (drum rows) | none |
| FR-002, `G`, `S` and `A` lines | test run:1763, run:1764, run:1775 | none |
| FR-003 | factory_join.cpp:350: the chart reader's own count; test run:1768 (own metre, sum of metres, unit, repeat), run:1740 | none |
| FR-004 | factory_join.cpp:437; test run:1807, run:1809, run:1810 | none |
| FR-005 | factory_join.cpp:430; test run:1811, run:1829 | none |
| FR-006 | factory_join.cpp:394; test run:1812 | none |
| FR-007 | test run:1745: the joined text equals the song | none |
| FR-008 | factory.h:134, factory_run.cpp:1199; test run:1877, run:1896, route:404 | none |
| FR-009 | factory_cells.cpp:285; test run:779 and the lines after it | none |
| FR-010 | the rule runs on stored replies only; no request text changed | read; no test of its own |
| FR-011 | guide:953 | none |
| FR-012 | test run:1723 | none |
| FR-013 | factory_join.cpp:395, factory_join.cpp:430; test run:1825, run:1840, run:1843 | none |
| SC-001 | as FR-002: `fourBars`, `sevenEight` and `twice` in run:1730 | none |
| SC-002 | test run:1817 and the unchanged older cases of core.factory_run and core.factory_seam_damage | none |
| SC-003 | the planted faults under T007 and T015 | none |
| SC-004 | as FR-008 and FR-009 | none |
| SC-005 | - | open: research repeats its test (T013) |
| SC-006 | as FR-013 | none |
| US1 scenarios 1 to 3 | as FR-002 and FR-013 | none |
| US2 scenarios 1 to 5 | as FR-004, FR-005, FR-013 and SC-002 | none |
| US3 scenarios 1, 2 | as FR-008 and FR-009 | none |

Results (logs and patches are kept outside the repository, in MidiGenesis-tmp/mg4119-logs and MidiGenesis-tmp/spec-handover):

- 2026-12-23, commit 751711186f: 160 of 163 tests passed in the first run, among them all that this feature names
  (joint-tip-751711186f-ctest.log). The three others were not about this feature: two needed a helper program that was not built and passed
  after it was (joint-tip-751711186f-ledger-rerun.log); docs.jargon_check was corrected in e8b0e48820.
- 2026-12-23, commit cb73a28c24 (adds two test cases of MG-4210 and MG-4250): all 49 factory and docs.jargon tests pass (try-cb73a28c24-ctest.log).
- Planted fault of T007, the rule switched off: core.factory_run fails, in the older damaged cases and in those of T006
  (planted-five-together.log, lines 62-65 and 93-107); core.factory_seam_damage fails too (line 115).
- Planted faults of T015, each alone: notes between the two lines allowed, core.factory_run (planted-4250-notes.log, lines 39-40) and
  core.factory_seam_damage (line 146) fail; the bar count not asked, core.factory_run fails (planted-4250-count.log, lines 36-42).
- core.factory_seam_damage passed when the bar count was not asked, until MG-4208 added a case for it in commit 2686d67ed9: with the same planted
  fault that case fails too (planted-4250-count-seam.log, line 137), and without the fault the test passes (seam-damage-2686d67ed9.log).
- Open: the product guards, and research's own test on the three real songs (T013).
