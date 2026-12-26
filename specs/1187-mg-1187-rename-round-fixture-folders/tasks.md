# Tasks: Rename round fixture folders (MG-1187)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/fixture-moves.md](contracts/fixture-moves.md), [quickstart.md](quickstart.md)

**Prerequisites**: MG-1184 and MG-1185 merged (inventory, word lists, shared allow-list, ratchet); MG-1035's fixture names checked. Holdout paths are pruned from every walk; files are listed with `git ls-files`, never with a name filter that drops "holdout" lines.

## Phase 1: Setup

- [ ] T001 Re-run the pin classification of research.md R1 on the implementation base (registration paths from `mg_ledger registration-paths`, tracked `*frozen.json`, `*.sha256` lists, the paper deviation logs) and record any change and any MG-1035 name difference in specs/1187-mg-1187-rename-round-fixture-folders/evidence/classification.md
- [ ] T002 Capture the before evidence: `evidence/ctest-before.txt` (Release preset, test-name lines sorted), `evidence/hashes-before.tsv` (path and blob hash of every file under tests/fixtures), `evidence/summary-before.txt` (inventory `--summary`) in specs/1187-mg-1187-rename-round-fixture-folders/evidence/

## Phase 2: Foundational

- [ ] T003 List every live reader of each old `move` path, including readers that join a folder variable with a bare sub-folder name (research R2), in specs/1187-mg-1187-rename-round-fixture-folders/evidence/readers.md, each marked `live` or `recorded` by the FR-003 definition

## Phase 3: User Story 1 - Purpose names for unpinned fixture folders (P1)

**Goal**: the 19 `move` entries carry purpose names; every live reader points at them.
**Independent test**: inventory path rows under tests/fixtures outside r6 = 0; test list and blob hashes identical.

- [ ] T004 [US1] Move-only commit: `git mv` the eight r7 sub-folders to tests/fixtures/{auto_trace,corpus,form_score,lab,lab_attributes,song_plan,seam_table,smf} (no content edits)
- [ ] T005 [US1] Move-only commit: `git mv` tests/fixtures/r8/mg1074 to tests/fixtures/professional_surface
- [ ] T006 [US1] Move-only commit: `git mv` tests/fixtures/round5/mg620 to tests/fixtures/repair_variants and tests/fixtures/round5/pre-repair to tests/fixtures/pre_repair
- [ ] T007 [US1] Move-only commit: `git mv` the eight sibling entries to tests/fixtures/{adherence,campaign_guard.json,decompile_overlap,export_bundle,registry_report,screen,style_bands,journeys}
- [ ] T008 [US1] Reader commit: repoint every `live` reader from evidence/readers.md (test CMake and C++ under tests/, tools/evidence, tools/repo_check, live engineering docs) and the path rules of tests/fixtures/pins-manifest.json (hash values untouched)
- [ ] T009 [US1] Capture `evidence/ctest-after.txt` and `evidence/hashes-after.tsv`; compare with the before files through the map (FR-005, FR-006); confirm no old `move` path and no empty or redirect entry remains (FR-011) and run the targeted tests of every area with a changed reader plus `^(governance|docs)\.`

## Phase 4: User Story 2 - Pinned fixtures stay with a pointer (P1)

**Goal**: tests/fixtures/r6 unchanged and explained.
**Independent test**: r6 file list and hashes identical; `mg_ledger registration-unchanged` passes.

- [ ] T010 [P] [US2] Create tests/fixtures/README.md (fixture index) with one line for tests/fixtures/r6: why it keeps its name (registration path, its own hash manifest) and where the plain-named fixtures are
- [ ] T011 [P] [US2] Add the row `folder tests/fixtures/r6 registration` to docs/lab/history-words/engineering-allow-list.tsv
- [ ] T012 [US2] Run `mg_ledger registration-unchanged --base <before>` and `mg_ledger validate`; record both results in evidence/records.md

## Phase 5: User Story 3 - Old paths still resolve (P2)

**Goal**: every moved path resolves through the map.
**Independent test**: each old path once in the map, each new path tracked and used once.

- [ ] T013 [US3] Append one row per moved entry and per moved file (`old_path new_path MG-1187`) to docs/lab/history-words/engineering-path-map.tsv; rows are append-only

## Phase 6: Polish

- [ ] T014 Write evidence/summary-after.txt and evidence/content-matches.txt (round words left inside moved fixture content, FR-009); lower the touched ratchet rows with `--lower-ratchet` in docs/lab/history-words/engineering-ratchet.tsv; `governance.no_round_wording` passes
- [ ] T015 Run quickstart.md steps 1-5 and record the results in evidence/records.md

## Dependencies

T001-T003 before T004. T004-T007 in any order, each its own commit; T008 after all four. T009 after T008. US2 (T010-T012) and US3 (T013) can run beside T008. T014-T015 last.

## Parallel examples

T010 and T011 touch different files and can run together; T013 can be written while T009 runs.

## Implementation strategy

MVP is US1 plus US2 (one gate covers both): the moves without the r6 pointer would leave the area's allow-list incomplete.

## Phase 7: Convergence

- [ ] T016 Move the r7, r8/mg1074, round5 and round-named sibling fixtures to their purpose names with git mv and repoint every live reader (tests/fixtures/r7 and the rest are still in place), per FR-002, FR-003, FR-011, SC-001 (missing)
- [ ] T017 Capture evidence/ctest-before/after and hashes-before/after in the spec folder and show 0 changed names and 0 changed blob hashes, per FR-005, FR-006, FR-012, SC-002, SC-003 (missing)
- [ ] T018 Append one MG-1187 row per moved folder and file to docs/lab/history-words/engineering-path-map.tsv, per FR-007, SC-004 (missing)
- [ ] T019 Write tests/fixtures/README.md and the r6 allow-list row, and record mg_ledger registration-unchanged and the 0-row inventory, per FR-008, FR-009, SC-005 (missing)

## Gate 4c review (2026-12-25)

- T001-T015 stay open: not implemented (tests/fixtures/r7 etc. still in place); converge (2026-12-25) appended T016-T019.
