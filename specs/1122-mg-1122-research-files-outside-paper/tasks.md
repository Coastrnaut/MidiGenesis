# Tasks: MG-1122 Research files outside the paper (F43-D7)

**Input**: specs/1122-mg-1122-research-files-outside-paper/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: research's second map committed; MG-1099 recorded.

## Phase 1: Setup

- [X] T001 Copy the second map's rows into specs/1122-mg-1122-research-files-outside-paper/map-rows.tsv (`path`, `action` one of move | merge | retire | keep, `target`) by a wording note (`mg_ledger wording`) before the batch gate (FR-006a); refuse protected-set rows and engineering-owned rows (route to MG-1123/MG-1124 or MG-1112/MG-1113) Done 2026-12-22 (slot 1): 557 rows from b1-merge-map-outside-paper.md at d89c66ed8c (section 4; merge 224, move 167, retire 102, keep 64); no searched row names a protected path. The wording note itself is the lead's ledger write (agents do not write the ledger).
- [X] T002 Record sha256 of the protected set (FR-006 list) on the base commit Done: protected.sha256 (16 files, committed blob bytes).

## Phase 2: Foundational

- [X] T003 Tests first: add `governance.r8_research_map_readers` (verify mode: fails on a working-tree read of a moved or retired row path, on a planted reader fixture, and on any protected-set byte change); it fails before T005 Done: governance.r8_research_map_readers and _selftest (tests/repo_check/batches/mg-1122.cmake); 8 planted cases (open read, changed fixture, stale row, row without a reader row, changed protected file, protected row, table draft).

## Phase 3: User Story 1 - Readers move before files move (P1)

- [X] T004 [US1] Implement `mg_repo_check research-map-readers` in tools/repo_check/checks/research_map_readers.cpp: path search over tests/, tools/, scripts/, cmake/, src/, .github/ and CMakeLists files, `out/r6-holdout` pruned, name lists filtered with `grep -iv holdout`; `--table` writes reader-table.tsv (`path`, `reader`, `source`, `test`, `before`, `after`) Done: tools/repo_check/checks/research_map_readers.cpp; `--table` prints draft rows for unlisted open reads.
- [X] T005 [US1] For each reader row: record the reader test result (`before`), repoint to `fixture:<tests path>` (bytes unchanged) or `pin:<commit>:<path>:<sha256>`, rerun (`after`); `before` must equal `after`; `src/` readers are routed to MG-1113 by wording note Done: 1 fixture (governance.r7_residual_python reads tests/fixtures/lab/research-map/round7/residual-python-baseline.md, sha256 guard RS-007; result before and after: pass), 9 planted, 4 cite, 12 route rows (MG-1113 product and evidence-pipeline inputs including src/cli/studio_corpus.cpp, MG-1100 owner guide, MG-1125 Round 6 bootstrap tools); src/ readers only cite the paths.
- [X] T006 [US1] Run `governance.r8_research_map_readers` -> pass Done: pass (0 defects).

## Phase 4: User Story 2 - Rows without readers (P2)

- [X] T007 [US2] Mark every row without a reader `reader: none` in reader-table.tsv and hand that list to research Done: 484 `none` rows; the list goes to research with the hand-back.

## Phase 5: User Story 3 - Protected set untouched (P1)

- [X] T008 [US3] Compare protected-set sha256 with T002; run `mg_ledger registration-unchanged` -> pass Done: check hashes the protected set (0 defects); `mg_ledger registration-unchanged --base origin/main --head HEAD`: OK, 25 files byte-identical.

## Phase 6: Polish

- [X] T009 Targeted tests: feature tests, `^(governance|docs)\.`, tests/repo_check and every suite named in reader-table.tsv; split by rule 7 (wording note) if the table makes the work exceed 3 h Done: governance.r8_research_map_readers(_selftest), governance.r7_residual_python, governance.r8_repo_check_subcommands(_selftest), governance.interface_index, governance.r6_test_honesty, build.tiers: 8/8 pass. No split needed.

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T006) -> US2 (T007) -> US3 (T008) -> T009.

## Implementation strategy

MVP: US1 (reader table and repoint). If the map never lands before X06, nothing beyond T001 starts and the lead records the feature as not started.

## Phase 7: Convergence

- [ ] T010 Name the 12 route rows of reader-table.tsv and their 5 held map paths (docs/lab/p1/RESULTS.md, docs/lab/round6/inventory.md, docs/lab/round6/ledger-proposal.json, docs/lab/round6/round6-plan.md, docs/lab/owner/owner-validation.md) in the lead's wording note (`mg_ledger wording`), so research merges or retires them only after MG-1113, MG-1100 or MG-1125 repoints their tool readers, per FR-003 (partial)
  Note in place of the wording note, which `mg_ledger wording` takes only for a gated revision (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, block 2, read at cd0451833d; reader-table.tsv has 13 route rows, not 12, on the same 5 paths; box left open for a re-read): Held until their readers are moved: docs/lab/p1/RESULTS.md (2 rows) and docs/lab/round6/inventory.md (2) for MG-1113; docs/lab/round6/ledger-proposal.json (3) and docs/lab/round6/round6-plan.md (4) for MG-1125; docs/lab/owner/owner-validation.md (2) for MG-1100. Research merges or retires them only after that.
  The note stands in amendments/001.md (2026-12-31). Box open: a reader compares it with reader-table.tsv.
