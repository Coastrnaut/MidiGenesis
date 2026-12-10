# Tasks: MG-1122 Research files outside the paper (F43-D7)

**Input**: specs/1122-mg-1122-research-files-outside-paper/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: research's second map committed; MG-1099 recorded.

## Phase 1: Setup

- [ ] T001 Copy the second map's rows into specs/1122-mg-1122-research-files-outside-paper/map-rows.tsv (`path`, `action` one of move | merge | retire | keep, `target`) by a wording note (`mg_ledger wording`) before the batch gate (FR-006a); refuse protected-set rows and engineering-owned rows (route to MG-1123/MG-1124 or MG-1112/MG-1113)
- [ ] T002 Record sha256 of the protected set (FR-006 list) on the base commit

## Phase 2: Foundational

- [ ] T003 Tests first: add `governance.r8_research_map_readers` (verify mode: fails on a working-tree read of a moved or retired row path, on a planted reader fixture, and on any protected-set byte change); it fails before T005

## Phase 3: User Story 1 - Readers move before files move (P1)

- [ ] T004 [US1] Implement `mg_repo_check research-map-readers` in tools/repo_check/checks/research_map_readers.cpp: path search over tests/, tools/, scripts/, cmake/, src/, .github/ and CMakeLists files, `out/r6-holdout` pruned, name lists filtered with `grep -iv holdout`; `--table` writes reader-table.tsv (`path`, `reader`, `source`, `test`, `before`, `after`)
- [ ] T005 [US1] For each reader row: record the reader test result (`before`), repoint to `fixture:<tests path>` (bytes unchanged) or `pin:<commit>:<path>:<sha256>`, rerun (`after`); `before` must equal `after`; `src/` readers are routed to MG-1113 by wording note
- [ ] T006 [US1] Run `governance.r8_research_map_readers` -> pass

## Phase 4: User Story 2 - Rows without readers (P2)

- [ ] T007 [US2] Mark every row without a reader `reader: none` in reader-table.tsv and hand that list to research

## Phase 5: User Story 3 - Protected set untouched (P1)

- [ ] T008 [US3] Compare protected-set sha256 with T002; run `mg_ledger registration-unchanged` -> pass

## Phase 6: Polish

- [ ] T009 Targeted tests: feature tests, `^(governance|docs)\.`, tests/repo_check and every suite named in reader-table.tsv; split by rule 7 (wording note) if the table makes the work exceed 3 h

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T006) -> US2 (T007) -> US3 (T008) -> T009.

## Implementation strategy

MVP: US1 (reader table and repoint). If the map never lands before X06, nothing beyond T001 starts and the lead records the feature as not started.
