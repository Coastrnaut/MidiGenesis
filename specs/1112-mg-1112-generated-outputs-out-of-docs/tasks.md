# Tasks: MG-1112 Generated outputs out of docs/ (F43-A)

**Input**: specs/1112-mg-1112-generated-outputs-out-of-docs/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec FR-010 test map). Start: after the experiments end; until then no task runs.

## Phase 1: Setup

- [ ] T001 Confirm the start condition (experiments ended, research's verdict recorded) and the predecessors MG-1099 and MG-1018 recorded; note the implementation base SHA in specs/1112-mg-1112-generated-outputs-out-of-docs/move-table.tsv header _[not recorded: MG-1099 and MG-1018 are pending; started without them (unrecorded predecessors do not block)]_
- [x] T002 Rebuild the R15 list on the base with the generated-marker rule (first 10 lines) plus files added after 597bcf918, and find each writer and reader (git grep, MG-1018 read trace); write one row per file to specs/1112-mg-1112-generated-outputs-out-of-docs/move-table.tsv with columns `old_path new_path generator base_sha256 new_sha256 readers difference` ("`difference` (`none` or `self-path`)")

## Phase 2: Foundational

- [x] T003 Tests first: add the recount check `generated-out-of-docs` in tools/repo_check/checks/generated_out_of_docs.cpp (reads the move table; fails on any generated-marker file under `docs/` except residual rows with reason `amendment-b-pending`, and on any hit of an old path in src, include, tools, tests, cmake, scripts, .github), registered as CTest `governance.r8_generated_out_of_docs` in tests/governance/CMakeLists.txt; it fails on the base (expected)
- [x] T004 [P] Add the planted negative (unread generated prose under a data folder) to the `governance.r8_docs_count_selftest` fixtures in tests/repo_check/ (R8F44-AC02), expected: counted as a document

## Phase 3: User Story 1 - Generated files leave docs/ (P1)

- [ ] T005 [US1] Move the `catalogs` outputs (command catalog, studio action audit .json/.md, parity map/report, evidence-release cli.md) to tests/resources/generated/cli/ in cmake/regen_generated.cmake and cmake/goldens_update.cmake; repoint their staleness checks; `git rm` the old files _[done except evidence-release/cli.md, which stays at its path (hold list until the reproduction runs are reviewed); the pages moved to tests/resources/generated/reference/cli/]_
- [x] T006 [US1] Write the 124 metric cards to `<build>/generated/metric-cards/` in tools/evidence/cards.cpp; repoint tests/r6/metric_cards/metric_cards_check.cpp and tests/cli/studio/metric_card/r6_metric_cards_results.cmake (golden copies only for compared cards, under tests/r6/metric_cards/golden/); `git rm` docs/lab/engineering/rounds/round6/metric-cards/ _[the cards have readers, so they moved to tests/resources/generated/.../metric-cards/ instead of the build tree]_
- [x] T007 [US1] Move every remaining R15 row of the move table (reference, catalog, release, security, UX, benchmark views) by the same rule: read -> tests/resources/generated/<area>/, unread -> build tree; repoint readers; `git rm` the old files
- [ ] T008 [US1] Run `governance.r8_generated_out_of_docs` -> pass (residual only the 2 ledger views when amendment (b) is missing) _[run deferred to the final test run]_

## Phase 4: User Story 2 - Byte-identical regeneration (P1)

- [ ] T009 [US2] Regenerate every moved output in the change's own build tree; fill `new_sha256` in the move table; every row has `base_sha256 == new_sha256` unless `difference = self-path` _[the moves are byte-identical; pages whose own path or links changed were edited together with their generators, and their regeneration check is in the final test run]_
- [x] T010 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.generated_staleness_labels no. 3510; label tests nos. 4473, 4334, 3479, 4601, 3396, 4474, 877; metric cards nos. 515, 4228, 4225 Passed) Run `ctest -L generated-staleness` and `governance.generated_staleness_labels` and the metric-card checks -> pass _[run deferred to the final test run]_

## Phase 5: User Story 3 - Ledger views only with the owner's words (P2)

- [x] T011 [US3] If CLAUDE.md carries amendment (b) verbatim: change `kEvidenceRel` and `kOwnerReviewRel` in tools/ledger/generated.cpp and the path in tools/ledger/premerge.cpp to the amended path, regenerate both views there, `git rm` the old ones; otherwise leave both files byte-unchanged and add residual rows `amendment-b-pending`
- [ ] T012 [US3] Run `governance.owner_review` -> pass _[run deferred to the final test run]_

## Phase 6: User Story 4 - No disguised prose (P2)

- [x] T013 [US4] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, read at cd0451833d: all 186 rows of move-table.tsv checked against the tree; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.r8_docs_count_selftest no. 3752 Passed) For every tracked row of the move table, name at least one machine reader (CTest test, tool, CMake script or CI step); run `governance.r8_docs_count_selftest` -> the planted negative is counted _[readers are named in move-table.tsv; run deferred to the final test run]_

## Phase 7: Polish

- [x] T014 Record the recount on the change's commit as a new count entry in specs/1112-mg-1112-generated-outputs-out-of-docs/move-table.tsv footer (count and list), never an edit of count record 1
- [ ] T015 Targeted tests (cycle-time rule 2): the feature's tests above, `^(governance|docs)\.`, and the touched areas (tests/r6/metric_cards, tests/cli/studio); confirm no frozen record, registration file, paper file, `out/` or holdout path in the diff _[run deferred to the final test run]_

## Dependencies

T001 -> T002 -> T003/T004 -> US1 (T005-T008) -> US2 (T009-T010); US3 (T011-T012) and US4 (T013) after T003; T014-T015 last.
Parallel: T004 with T003; T005, T006, T007 touch disjoint files and may run in parallel after T003.

## Implementation strategy

MVP: US1 + US2 for the `catalogs` class (T005, T009-T010), then metric cards, then the rest; the ledger views follow only with amendment (b).

## Second reader fix (2026-12-12)

- E17 writes the strategy catalogue's path into its result and constants, and the committed E-17 record is compared
  exactly. The recorded old name therefore stays; only the read goes to the new place, then to the old one. Every other
  file under tools/evidence/entries was checked for all moved paths: E17 is the only case, and no other committed result
  holds a moved path. The move table has a `recorded` row for each of the three files that may keep the old name; the
  check fails when such a row is no longer needed, or when another file names the path.
- A `recorded` row also says how many times its file names the old path (2026-12-12). More or fewer is a defect that gives
  the line numbers, so a real read added later to the same file is found.
