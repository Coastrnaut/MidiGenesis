# Tasks: A song that was sent with a stored brief can be filed (MG-4228)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/cli.md](contracts/cli.md)

A task is ticked only when a test result shows it.

## Phase 1: Setup

- [X] T001 Bind MG-4228 to specs/4228-mg-4228-from-cell-files-cells-with-stored-briefs (its row is on main since 8cc7df6f5f), started.json

## Phase 2: Foundation

- [ ] T002 Give the reader of the list a name of its own, `readStoredBriefs(file, only)`, in include/midigenesis/orchestration/factory_cells.h and src/orchestration/factory_cells.cpp; with `only` it opens one brief file (FR-007); a changed brief's message names both hashes (FR-005)
- [ ] T003 [P] Test the reader in tests/core_standalone/factory_sent_brief_check.cpp: with `only` another cell's changed brief does not matter, the own changed brief is refused with both hashes; every older case stays

## Phase 3: User Story 1 - A song with a stored brief gets its record (P1)

**Goal**: the record names the brief that was sent. **Independent test**: a made-up run folder with one finished song.

- [ ] T004 [US1] Test first in tests/cli/factory_from_cell.cmake: a planted cell with a stored brief is filed; `brief.txt` has the stored bytes; `brief.sha256`, `from_cell.brief.source` = `plan`, `from_cell.brief.sent_briefs_sha256` and `from_cell.brief.pool_brief_sha256`; the send event lists `brief.txt`; `record check` and `post` work; with the default place and with `--sent-briefs` (AC-1; FR-001 to FR-004); a brief with CRLF line ends and no last line end keeps its bytes; a pool brief outside the ranges for new briefs; a twist other than 0 is named; made-up texts only and no program but midigenesis (FR-011, FR-013)
- [ ] T005 [US1] Build the request from the stored brief and write the new fields in src/orchestration/factory_from_cell.cpp and include/midigenesis/orchestration/factory_from_cell.h
- [ ] T006 [US1] The option `--sent-briefs` and the usage text in src/cli/factory_cli.cpp

## Phase 4: User Story 2 - A brief that is not the plan's is refused (P1)

**Goal**: no wrong record. **Independent test**: change the brief or the list and look for written files.

- [ ] T007 [US2] Tests in tests/cli/factory_from_cell.cmake: a changed brief and a changed list are refused with the cell and both hashes; a missing list, a list without the cell and a request that differs are refused; no song folder exists after each and the run folder's files are the same (AC-2; FR-005, FR-006, FR-008, FR-009)
- [ ] T008 [US2] The refusals with `factory.from_cell_brief` in src/orchestration/factory_from_cell.cpp

## Phase 5: User Story 3 - Songs with pool briefs stay as they are (P1)

**Goal**: 0 changed bytes. **Independent test**: the same planted cell with the program before and after.

- [ ] T009 [US3] Tests in tests/cli/factory_from_cell.cmake: a cell with a pool brief has no `from_cell.brief` and no `brief.txt`; `--sent-briefs` for such a plan is refused (FR-006, FR-010)
- [x] T010 [US3] File the same planted cell with the program of 654f8d38ed and with this one and compare every file of the song folder byte for byte (AC-3, SC-004); write the result into this file

## Phase 6: Polish

- [ ] T011 [P] Describe the option, the new fields and the refusals in docs/cli/README.md (FR-012)
- [ ] T012 Planted fault: `recordFromCell` takes the pool's brief for a plan with stored briefs, in src/orchestration/factory_from_cell.cpp; cli.factory_from_cell must fail; revert after
- [ ] T013 The product guards (`ctest --preset agent-ninja-product`) on the final commit

## Dependencies

T002 before T005 and T008. T004 before T005; T007 before T008. T010 and T012 need a build. T003 and T011 can go beside the others.

## Strategy

User Stories 1 and 2 belong together: a record from a stored brief is only right when a wrong one is refused. User Story 3 guards the rest.

## Where this stands (2026-12-23, 01:40 EST)

- T010: the song folder of a cell without stored briefs, filed by a build from before this feature and by the build of 45f754ec7a, is the
  same byte for byte (`diff -r` empty).
- First test run of the joint tip 45f754ec7a: every refusal case of cli.factory_from_cell passed up to the twist case, which asked for a
  profile that doesn't exist (`industrial`; it is `industrial_metal`). Changed in the test; the run after the change is still open.
- Next: that run, the planted fault, then the ticks and the converge table.
