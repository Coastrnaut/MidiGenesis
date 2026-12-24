# Tasks: A song that was sent with a stored brief can be filed (MG-4228)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/cli.md](contracts/cli.md)

A task is ticked only when a test result shows it.

## Phase 1: Setup

- [X] T001 Bind MG-4228 to specs/4228-mg-4228-from-cell-files-cells-with-stored-briefs (its row is on main since 8cc7df6f5f), started.json

## Phase 2: Foundation

- [X] T002 Give the reader of the list a name of its own, `readStoredBriefs(file, only)`, in include/midigenesis/orchestration/factory_cells.h and src/orchestration/factory_cells.cpp; with `only` it opens one brief file (FR-007); a changed brief's message names both hashes (FR-005)
- [X] T003 [P] Test the reader in tests/core_standalone/factory_sent_brief_check.cpp: with `only` another cell's changed brief does not matter, the own changed brief is refused with both hashes; every older case stays

## Phase 3: User Story 1 - A song with a stored brief gets its record (P1)

**Goal**: the record names the brief that was sent. **Independent test**: a made-up run folder with one finished song.

- [X] T004 [US1] Test first in tests/cli/factory_from_cell.cmake: a planted cell with a stored brief is filed; `brief.txt` has the stored bytes; `brief.sha256`, `from_cell.brief.source` = `plan`, `from_cell.brief.sent_briefs_sha256` and `from_cell.brief.pool_brief_sha256`; the send event lists `brief.txt`; `record check` and `post` work; with the default place and with `--sent-briefs` (AC-1; FR-001 to FR-004); a brief with CRLF line ends and no last line end keeps its bytes; a pool brief outside the ranges for new briefs (that one in tests/core_standalone/factory_sent_brief_check.cpp); a twist other than 0 is named; made-up texts only and no program but midigenesis (FR-011, FR-013)
- [X] T005 [US1] Build the request from the stored brief and write the new fields in src/orchestration/factory_from_cell.cpp and include/midigenesis/orchestration/factory_from_cell.h
- [X] T006 [US1] The option `--sent-briefs` and the usage text in src/cli/factory_cli.cpp

## Phase 4: User Story 2 - A brief that is not the plan's is refused (P1)

**Goal**: no wrong record. **Independent test**: change the brief or the list and look for written files.

- [X] T007 [US2] Tests in tests/cli/factory_from_cell.cmake: a changed brief and a changed list are refused with the cell and both hashes; a missing list, a list without the cell and a request that differs are refused; no song folder exists after each and the run folder's files are the same (AC-2; FR-005, FR-006, FR-008, FR-009)
- [X] T008 [US2] The refusals with `factory.from_cell_brief` in src/orchestration/factory_from_cell.cpp

- [x] T014 [US2] Tests first in tests/cli/factory_from_cell.cmake: a pool with another seed is refused with the cell, both hashes and `--pool FILE`, beside
  the run folder and named with `--pool`; the plan's own pool named with `--pool` gives the same header; a list without the cell says what to do;
  they fail with the code of before (FR-006, FR-014)
- [x] T015 [US2] The comparison and the longer message in src/orchestration/factory_from_cell.cpp (FR-006, FR-014)
- [x] T016 [US2] Planted fault: the pool file is not compared, in src/orchestration/factory_from_cell.cpp; cli.factory_from_cell fails; put back

## Phase 5: User Story 3 - Songs with pool briefs stay as they are (P1)

**Goal**: 0 changed bytes. **Independent test**: the same planted cell with the program before and after.

- [X] T009 [US3] Tests in tests/cli/factory_from_cell.cmake: a cell with a pool brief has no `from_cell.brief` and no `brief.txt`; `--sent-briefs` for such a plan is refused (FR-006, FR-010)
- [x] T010 [US3] File the same planted cell with the program of 654f8d38ed and with this one and compare every file of the song folder byte for byte (AC-3, SC-004); write the result into this file and name the saved log. Open again on
  2026-12-23: the first comparison left no log, and src/orchestration/factory_from_cell.cpp has changed since

## Phase 6: Polish

- [X] T011 [P] Describe the option, the new fields and the refusals in docs/cli/README.md (FR-012)
- [X] T012 Planted fault: `recordFromCell` takes the pool's brief for a plan with stored briefs, in src/orchestration/factory_from_cell.cpp; cli.factory_from_cell must fail; revert after
- [x] T017 The refusal of another pool in docs/cli/README.md (FR-012); docs.jargon passes
- [X] T013 The product guards (`ctest --preset agent-ninja-product`) on the final commit **Result**: product guards: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: 4,764 tests, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies

T002 before T005 and T008. T004 before T005; T007 before T008. T010 and T012 need a build. T014 before T015 before T016; T010 after T015. T003 and T011 can go beside the others.

## Strategy

User Stories 1 and 2 belong together: a record from a stored brief is only right when a wrong one is refused. User Story 3 guards the rest.

## Where this stands (2026-12-23, 01:40 EST)

- T010, first comparison, without a saved log (made again after T015, see the results at the end): the song folder of a cell without stored briefs, filed by a build from before this feature and by the build of 45f754ec7a, is the
  same byte for byte (`diff -r` empty).
- First test run of the joint tip 45f754ec7a: every refusal case of cli.factory_from_cell passed up to the twist case, which asked for a
  profile that doesn't exist (`industrial`; it is `industrial_metal`). Changed in the test; the run after the change is still open.
- Next: that run, the planted fault, then the ticks and the converge table.

## Converge

Read against commit ca46a299a6, built and run (see the results). File names: cell = tests/cli/factory_from_cell.cmake, brief = tests/core_standalone/factory_sent_brief_check.cpp, factory_from_cell.cpp = src/orchestration/factory_from_cell.cpp, plan_cells.cpp = src/orchestration/factory_cells.cpp, guide = docs/cli/README.md.

| Item | Met by | Gap |
|---|---|---|
| FR-001 | factory_from_cell.cpp:203, factory_from_cell.cpp:209; test cell:443 to cell:452 | none |
| FR-002 | factory_from_cell.cpp:388; test cell:465 | none |
| FR-003 | factory_from_cell.cpp:290, factory_from_cell.cpp:328; test cell:452; with a twist cell:521 | the hash of the pool's brief and the seed could come from another pool until commit f2daacf635; now see FR-014 |
| FR-004 | factory_from_cell.cpp:186; test: named cell:444, beside the run folder cell:472, not found cell:443 | none |
| FR-005 | factory_from_cell.cpp:195, factory_from_cell.cpp:197; test cell:496 and cell:500 | none |
| FR-006 | factory_from_cell.cpp:187, factory_from_cell.cpp:193, factory_from_cell.cpp:199; test cell:526, cell:443, cell:502 | the message for a list without the cell didn't say what to do until commit f2daacf635; none now |
| FR-007 | plan_cells.cpp:68; test brief:240 | none |
| FR-008 | factory_from_cell.cpp:217; test cell:502 | none |
| FR-009 | test cell:432: the hash of every file before and after, and no song folder | none |
| FR-010 | test cell:530; the comparison under T010 | none |
| FR-011 | factory_from_cell.cpp:182: the file has no sender and starts no process | read; no test of its own |
| FR-012 | guide:2811, guide:2838 | none |
| FR-013 | test cell:385; brief:240 (made-up briefs) | none |
| FR-014 | factory_from_cell.cpp:158; test cell:486, cell:488, cell:492; the run's own plan in brief:231 | none |
| SC-001 | as FR-001 (a plain list) and FR-003 (a list with a twist) | none |
| SC-002 | as FR-002 and FR-003: the hash in the header is the hash of the sent bytes | none |
| SC-003 | as FR-009, for every refusal | none |
| SC-004 | the comparison under T010 | none |
| US1 scenarios 1 to 3 | as FR-001 to FR-003; check and post in cell:444 and the lines after it | none |
| US2 scenarios 1 to 3 | as FR-005 and FR-006 | none |
| US2 scenario 4 | as FR-014 | none |
| US3 scenarios 1, 2 | as FR-010 and FR-006 | none |
| Edge: a pool brief outside the ranges | test brief:231 (its tempo is 999) | none |

Results (logs and patches are kept outside the repository, in MidiGenesis-tmp/mg4119-logs and MidiGenesis-tmp/spec-handover):

- 2026-12-23, commit 751711186f: 160 of 163 tests passed in the first run, among them all that this feature names
  (joint-tip-751711186f-ctest.log). The three others were not about this feature: two needed a helper program that was not built and passed
  after it was (joint-tip-751711186f-ledger-rerun.log); docs.jargon_check was corrected in e8b0e48820.
- 2026-12-23, commit cb73a28c24 (adds two test cases of MG-4210 and MG-4250): all 49 factory and docs.jargon tests pass (try-cb73a28c24-ctest.log).
- Planted fault of T012, the pool's brief taken for a plan with stored briefs: cli.factory_from_cell fails, the request differs from the plan and
  nothing is written (planted-five-together.log, lines 41-57).
- Open: the product guards.
- 2026-12-23, an independent reader of 796d2b4f32 found that another pool than the plan's was taken for a cell with a stored brief. The results above
  are for the code of before that point; FR-014, the longer message of FR-006 and the comparison of T010 have their results below.
- 2026-12-23, commit 699e55b8f9: all 62 factory and docs.jargon tests pass (tip-699e55b8f9-ctest.log). The lines of test_factory_ask and test_factory_panel in this log don't count: their program was older than the code.
- T010: the same planted cell without stored briefs, filed by the shared build of 1996e5c352 (older than 654f8d38ed and than this feature) and by the build of 699e55b8f9: the
  same 5 files, byte for byte, `diff -r` empty (mg4228-t010-699e55b8f9.log).
- Planted fault of T016 on 699e55b8f9, the pool file not compared, which is the code of before: cli.factory_from_cell fails, the song with another pool is filed
  (planted-MG_PLANT_FACTORY2-pool.log, lines 14-22). The longer message of FR-006 (T014) was run only with the new code.

