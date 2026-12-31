# Tasks: MG-3459 Fewer engineering pages

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md)

Tests are written and compiled; they run at the one full test run.

## Phase 1: Setup

- [X] T001 Write the page table `specs/3459-mg-3459-docs-wave-2-pages/pages.tsv` (306 rows) from the reader search and the comparison (FR-001, FR-002)

## Phase 2: Foundational

- [X] T002 Read every weakly covered sentence of the notes to be retired and note the passages that must move, in `specs/3459-mg-3459-docs-wave-2-pages/pages.tsv` (FR-003)

## Phase 3: User Story 2 - one page of recorded measurements (comes first, so nothing is missing in between)

- [X] T003 [US2] Write `docs/lab/engineering/rounds/round3/performance/measured-results.md` from the eight measurement pages and the observed results of the retiring notes; remove the eight pages; change their links (FR-003, FR-004)
- [X] T004 [US2] Compare: every line of the eight pages and every moved passage is in the results page; every link of it leads to a file (SC-004)

## Phase 4: User Story 1 - repeated source notes

- [X] T005 [US1] Remove the 239 notes under `docs/lab/engineering/rounds/round3/research/` and `docs/lab/engineering/rounds/round4/research/`; change the links of the pages that stay to the features' research pages (FR-002, FR-009)
- [X] T006 [US1] Search for readers of every removed path, by path, path tail and relative link, sealed names left out up front (SC-003)

## Phase 5: User Story 4 - a retired page cannot come back unnoticed

- [X] T007 [US4] Write the planted cases for the row kind `retired` in the self-test of `tools/repo_check/checks/moved_paths_unread.cpp`: clean tree, page back, program names it, row without hash (FR-008)
- [X] T008 [US4] Teach `tools/repo_check/checks/moved_paths_unread.cpp` the row kind and add `specs/1113-mg-1113-reader-migration-resource-moves/waves/W2.tsv` (FR-008)

## Phase 6: User Story 3 - record schemas in one file

- [X] T009 [US3] Write `tools/evidence/record-schemas.json` from the 31 files and remove them; compare data and field order (FR-005, SC-005)
- [X] T010 [US3] Make `tests/ai/boundary/untrusted_text_boundary_check.cpp` and `tests/ai/boundary/boundary.cmake` read it, refuse a missing, empty or unsorted file and a record schema in the old folder; correct the comment in `tools/evidence/reproduce_label.h` (FR-006, FR-007)

## Phase 7: Polish

- [X] T011 Compare the changed paths with the hold list, the registration list and the pin list; count `docs/`; confirm that nothing under `src/` or `include/` changed (FR-010, FR-011, SC-001, SC-006)
- [X] T012 Compile `mg_repo_check` and `untrusted_text_boundary_check`
- [x] T013 (2026-12-30: closed by amendment 012, ruling 553: the check of moved paths is retired, the other tests Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 0d1c7622e0; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Run `governance.r8_moved_paths_unread`, its self-test, `ai.untrusted_text_boundary` and the docs checks - written, not run: run deferred to the final test run

## Dependencies

T001, T002, then T003. T007 and the rule of T008 come before T005, because the retired list (T008) lands in the commit of T005 and the
older check would refuse it. T005 needs T003. T009 and T010 stand alone [P] and are one commit.

The smallest useful part is T001 to T006.

## Phase 8: Convergence

- [X] T014 The eight measurement pages that became one page get rows in the list of retired pages, so that one that comes back is noticed, specs/1113-mg-1113-reader-migration-resource-moves/waves/W2.tsv per FR-008, US4/AC1 (partial)
- [X] T015 Planted faults for each half of FR-007: an unlisted schema, a stale list row, no file, an empty file, a wrong order and a record schema back in the old folder, tests/ai/boundary/untrusted_text_boundary_check.cpp (partial; written, not run)
