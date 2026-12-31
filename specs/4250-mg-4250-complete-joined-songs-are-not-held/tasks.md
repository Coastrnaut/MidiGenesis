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

- [x] T016 [US2] Tests first: a song cut right after its `PAT` line, followed by `BAR 2` (held) and by `BAR 1` (joined), and one cut right before a `PAT` line with `BAR 2` (joined), in
  tests/core_standalone/factory_run_check.cpp, and the row "line end, BAR 1 lost, PAT line" in tests/core_standalone/factory_seam_damage_check.cpp; both
  fail with the code of before (FR-015, SC-007)
- [x] T017 [US2] A `PAT` line at the cut counts as the cut in src/ai/factory/factory_join.cpp; the other counts of core.factory_seam_damage are read
  from a run and changed only with a reason (FR-015, FR-004, FR-006)
- [x] T018 [US2] Planted fault: the `PAT` line at the cut is forgotten, in src/ai/factory/factory_join.cpp; the tests of T016 fail; put back

- [x] T026 [US2] Tests first: the next piece writes the `PAT` line again (whole, without its line break, cut inside, with `BARS`, with a drum line above
  it, in three pieces), with bar 1 and without it; two names that differ only in case; the whole song again; in
  tests/core_standalone/factory_run_check.cpp, and two rows in tests/core_standalone/factory_seam_damage_check.cpp (FR-015, SC-007)
- [x] T027 [US2] Every line that is written again counts as a line at the cut in src/ai/factory/factory_join.cpp (FR-015)
- [x] T028 [US2] Planted faults, each alone: the lines written again don't count (the code before T027); lines are compared without regard to case; the
  tests of T026 fail; put back
- [x] T029 [US1] A `BARS` line between two equal `BAR` lines at the cut is not "nothing": test in tests/core_standalone/factory_run_check.cpp, red without the repair, then the
  repair in src/ai/factory/factory_join.cpp (FR-013). Red on 7e579c279d with this case alone (red-4250-bars-between-7e579c279d.log); core.factory_run
  passed in gate 1 (MG-1807/20261223T204027Z, test-release.log)

## Phase 5: User Story 3 - The record says which rule decided (P2)

**Goal**: the version (2; since T024: 3) in every new record of a judged song. **Independent test**: core.factory_run and cli.factory_cli_route.

- [X] T008 [US3] Tests: a taken and a held record name `bar_rule_version` 2 and the held note begins with "bar rule 2: " in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp; a record without the field gives today's words (FR-008, FR-009)
- [X] T009 [US3] The version in include/midigenesis/ai/factory.h, src/ai/factory/factory_join.cpp, src/ai/factory/factory_run.cpp and src/ai/factory/factory_cells.cpp

- [x] T023 [US3] Tests first: a new record names 3; a record with 2 is read, shown with 2 and not rewritten; a record without a number gets none, in
  tests/core_standalone/factory_run_check.cpp, tests/core_standalone/factory_reprove_check.cpp and tests/cli/factory/test_factory_cli_route.cpp (FR-008, FR-016, SC-004)
- [x] T024 [US3] Version 3 in include/midigenesis/ai/factory.h; the recorded number in src/ai/factory/factory_run.cpp, src/cli/factory_batch_cli.cpp and
  src/orchestration/factory_reprove.cpp (FR-016)
- [x] T025 [US3] Planted fault: the status shows the program's own number, in src/ai/factory/factory_run.cpp; the test of T023 fails; put back

## Phase 6: User Story 4 - The finished songs that nobody has accepted are counted (P2)

**Goal**: the line with the finished songs names the joined ones. **Independent test**: core.factory_run and core.factory_watch.

- [x] T019 [US4] Tests first: one joined song before and after a person accepts it in tests/core_standalone/factory_run_check.cpp; three such songs, and a
  run without any, in tests/core_standalone/factory_watch_check.cpp (FR-014, SC-008)
- [x] T020 [US4] Count and print them in include/midigenesis/ai/factory.h, src/ai/factory/factory_run.cpp and src/ai/factory/factory_watch.cpp (FR-014)
- [x] T021 [US4] Planted fault: the joined songs are not counted, in src/ai/factory/factory_run.cpp; the tests of T019 fail; put back

## Phase 7: Polish

- [X] T010 How bars are counted, the version, and what the rule doesn't show, in docs/cli/README.md (FR-011)
- [X] T011 core.factory_run, core.factory_interleave, core.factory_seam_damage, core.factory_songs, cli.factory_from_cell and cli.factory_cli_route pass (tests/core_standalone, tests/cli)
- [x] T022 What the rule doesn't see when the `BAR` line stands, version 3 and its readers, and the line with the finished songs, in docs/cli/README.md (FR-011, FR-014, FR-016); docs.jargon passes
- [X] T012 The product guards pass on the branch or on the batch that takes it (tests/gate_scope.cmake) **Result**: product guards: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: 4,764 tests, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [ ] T013 Research repeats its test on the 3 real songs with the shared build; the result is named here, no text of a song (SC-005), specs/4250-mg-4250-complete-joined-songs-are-not-held/tasks.md

## Dependencies

T002 → T003 → T005 → T009. T004 and T006 are written first and fail before T005. T007 after T005. T008 before T009. T010 any time. T011 → T012; T013
needs a shared build with this change. T016 → T017 → T018 and T019 → T020 → T021 and T023 → T024 → T025; all before T012 and T013.

All code tasks but T009, T020 and T021 change one file, so they run in order. T010 can run beside them.

## Implementation strategy

User Stories 1 and 2 go together: the new count without the tests of the damaged songs is never delivered. User Story 3 follows in the same branch.

## Converge

Read against commit ca46a299a6, built and run (see the results). File names: run = tests/core_standalone/factory_run_check.cpp, route = tests/cli/factory/test_factory_cli_route.cpp, factory_run.cpp = src/ai/factory/factory_run.cpp, factory_join.cpp = src/ai/factory/factory_join.cpp, factory_cells.cpp = src/ai/factory/factory_cells.cpp, factory.h = include/midigenesis/ai/factory.h, guide = docs/cli/README.md, watch = tests/core_standalone/factory_watch_check.cpp, damage = tests/core_standalone/factory_seam_damage_check.cpp, reprove = tests/core_standalone/factory_reprove_check.cpp, factory_watch.cpp = src/ai/factory/factory_watch.cpp, factory_batch_cli.cpp = src/cli/factory_batch_cli.cpp, factory_reprove.cpp = src/orchestration/factory_reprove.cpp.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_join.cpp:440; test run:1701 | none |
| FR-002 | factory_join.cpp:338; test run:1745 (`M` lines), run:1768 (`N` lines, repeats), run:1796 (drum rows) | none |
| FR-002, `G`, `S` and `A` lines | test run:1763, run:1764, run:1775 | none |
| FR-003 | factory_join.cpp:350: the chart reader's own count; test run:1768 (own metre, sum of metres, unit, repeat), run:1740 | none |
| FR-004 | factory_join.cpp:449; test run:1807, run:1809, run:1810; at a `PAT` line factory_join.cpp:430; test run:1811, damage:256 | a cut right after a `PAT` line was forgotten until commit d253f753f0 and a lost bar 1 was taken |
| FR-005 | factory_join.cpp:442; test run:1813, run:1912 | none |
| FR-006 | factory_join.cpp:405; test run:1814 | none for the older cuts; at a `PAT` line as FR-015 |
| FR-007 | test run:1745: the joined text equals the song | none |
| FR-008 | factory.h:135, factory_run.cpp:1241; test run:1960, run:1996, route:404 | none; the number is 3 since commit af2d608c8d |
| FR-009 | factory_cells.cpp:285; test run:779 and the lines after it | none |
| FR-010 | the rule runs on stored replies only; no request text changed | read; no test of its own |
| FR-011 | guide:953, guide:1007 | none |
| FR-012 | test run:1723 | none |
| FR-013 | factory_join.cpp:406, factory_join.cpp:442; test run:1908, run:1923, run:1926 | none |
| FR-014 | factory_run.cpp:604, factory_run.cpp:695, factory_watch.cpp:267; test run:2007, run:2010, watch:182 | none |
| FR-015 | as FR-004, at a `PAT` line; test run:1824, run:1900; lines written again: factory_join.cpp:378, test run:1855, run:1872, run:1884, run:1893, damage:261 | A part that left bars out on purpose right after the cut is held needlessly; none of the 204 real joined songs that were read has this shape |
| FR-016 | factory_run.cpp:602, factory_run.cpp:670, factory_batch_cli.cpp:421, factory_cells.cpp:285, factory_reprove.cpp:437; test run:1974, run:1980, route:409, reprove:182 | The re-proof reads the number from the song's warnings, so it names none for a song that a person accepted |
| SC-001 | as FR-002: `fourBars`, `sevenEight` and `twice` in run:1730 | none |
| SC-002 | test run:1819 and the unchanged older cases of core.factory_run and core.factory_seam_damage | none; FR-015 changed no older count of core.factory_seam_damage |
| SC-003 | the planted faults under T007 and T015 | none |
| SC-004 | as FR-008 and FR-009 and FR-016 | none |
| SC-005 | - | open: research repeats its test (T013) |
| SC-006 | as FR-013 | none |
| SC-007 | as FR-015 | none |
| SC-008 | as FR-014 | none |
| US1 scenarios 1 to 3 | as FR-002 and FR-013 | none |
| US2 scenarios 1 to 5 | as FR-004, FR-005, FR-013 and SC-002 | none |
| US2 scenario 6 | as FR-015 | none |
| US2 scenario 7 | as FR-015, lines written again | none |
| Edge: the last bars of a pattern without `BARS` | named in the spec, the contract and guide:1008 | not noticed; belongs to MG-4251 |
| US3 scenarios 1, 2 | as FR-008 and FR-009 | none |
| US3 scenario 3 | as FR-016 | none |
| US4 scenarios 1, 2 | as FR-014 | none |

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
- 2026-12-23, an independent reader of 796d2b4f32 found that a bar lost right after a `PAT` line was taken. The tests above pass for the code of
  before that point; FR-014 and FR-015 have their results below. Of the 204 real joined songs that were read, 17 have a first reply that
  ends in a `PAT` line; none of them lost a bar there.
- 2026-12-23, commit 2cbaf017ef: 60 of 62 factory and docs.jargon tests pass (tip-2cbaf017ef-ctest.log). The lines of test_factory_ask and test_factory_panel in this log don't count: their program was older than the code. core.factory_run found that the first form of
  FR-015 also judged a `PAT` line that begins the text after the cut (corrected, with a test of its own); docs.jargon_check found an abbreviation in
  the text of MG-4200.
- 2026-12-23, commit 699e55b8f9: all 62 pass (tip-699e55b8f9-ctest.log). The lines of test_factory_ask and test_factory_panel in this log don't count: their program was older than the code. No older count of core.factory_seam_damage changed; the new row "line end, BAR 1 lost, PAT
  line" has 3 cuts, all held.
- Planted faults on 699e55b8f9, one build, each switched on alone (6 of 6 tests pass with none, planted-MG_PLANT_FACTORY2-none.log): T018, the `PAT` line forgotten, which is
  the code of before: core.factory_run and core.factory_seam_damage fail, the 3 cuts give 3 wrong songs (planted-MG_PLANT_FACTORY2-pat_line.log, lines 36, 142 and 170); T021, the
  joined songs not counted: core.factory_run fails (planted-MG_PLANT_FACTORY2-not_counted.log, line 17), while core.factory_watch tests only the words of the line and passes;
  T025, today's number shown: core.factory_run fails (planted-MG_PLANT_FACTORY2-todays_number.log, line 17).
- 2026-12-23, a third reader of 699e55b8f9 found that a lost bar was still taken when the next piece writes the `PAT` line again. Shown by tests on 3f19a7fc5c
  (red-4250-pat-again-3f19a7fc5c.log): seven cases of core.factory_run are taken, and in core.factory_seam_damage 6 of 9 such cuts give a wrong song. Repaired in 4df226ef4a
  (green-4250-pat-again-4df226ef4a.log): all 9 are held, "PAT line again, no damage" has 69 right, 21 held and 0 wrong, and no older count changed.
- A check of all 923 replies made so far (by the songs' lane): of 267 cuts 19 end in a `PAT` line, none goes on with `BAR 2` or later. So no song is known to have lost a bar this way.
- Planted faults of T028 on ca46a299a6, one build, each switched on alone (3 of 3 tests pass with none, planted-MG_PLANT_FACTORY3-none.log): lines written again don't count:
  core.factory_run and core.factory_seam_damage fail (planted-MG_PLANT_FACTORY3-pat_again.log, lines 13-19 and 134); case not regarded: core.factory_run fails
  (planted-MG_PLANT_FACTORY3-name_case.log, line 13).

## Phase 8: Convergence

- [x] T030 (gate 38, run 20261231T112840Z at 61ca852466: core.factory_reprove and cli.factory_from_cell Passed; independent reader: yes, factory_reprove_check.cpp:175-188, factory_from_cell.cmake:349, :369-370, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Make `factory reprove` name the BAR rule version that the record holds also for a song a person accepted (read `joined.bar_rule_version`, not only the warning words) in src/orchestration/factory_reprove.cpp, with a case in tests/core_standalone/factory_reprove_check.cpp per FR-016 (partial) (built 2026-12-31: the acceptance keeps the number, `factory record from-cell` writes it to the song's record, and reprove reads it; songs filed before are named by their warning only)
- [x] T031 (docs.factory_bar_rule_text runs in CI, not in the gate (tests/gate_scope.cmake, MG_GATE_FULL_DOCS), so gate 38, run 20261231T112840Z at 61ca852466, doesn't show it; it Passed in the selected run at 9660e1c935, C:/GIT/MidiGenesis-tmp/closeout/g38/selected-tests.log, sha256 104d30d648, line 1813, and neither the page nor the check changed up to 61ca852466; independent reader: yes, promise_texts.cmake:12-15, :76-79, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add a registered docs place check that docs/cli/README.md says how bars are counted and that the rule does not show that nothing is missing per FR-011 (partial)
- [x] T032 (gate 38, run 20261231T112840Z at 61ca852466: core.factory_run Passed; independent reader: yes, factory_run_check.cpp:3683-3694, the two patches named here were not run; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add a test that a continued song judged by the bar rule leaves the request text and its sha256 unchanged and causes no new send per FR-010 (partial) (as built 2026-12-31: the request is compared with that of an arm without `allow_continuation`, so a program that tells the model of the rule is red, planted-4250-request-names-rule.patch; the file's time shows a second write also of the same bytes, planted-4250-request-written-again.patch)
