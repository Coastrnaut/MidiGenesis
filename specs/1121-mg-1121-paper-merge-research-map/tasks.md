# Tasks: MG-1121 Paper merge by research's map (F43-D0)

**Input**: specs/1121-mg-1121-paper-merge-research-map/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: X06 and research's closing verdict; D1-D6 per blocked file.

## Phase 1: Setup

- [ ] T001 From the merge's base commit write tests/fixtures/r8_paper_merge/outline-census.tsv (`# base <40 hex>`, sorted rows `claim\treason\tE\tcitekey\tlocator`, unique key (claim, reason, E)) and tests/fixtures/r8_paper_merge/final-set.txt (`# base <40 hex> map e34ec8af3`; 19 paths; 8 records with sha256; `docs/lab/paper/deviations.md` with sha256 and byte length); add `tests/fixtures/r8_paper_merge/** -text` to .gitattributes

## Phase 2: Foundational

- [ ] T002 Tests first: tests/repo_check/batches/mg-1121-paper.cmake registers `governance.r8_outline_census` (runs `--self-test` then the check) and `governance.r8_paper_final_set` (DISABLED until research's last wave, FR-010); the CTest driver passes the tracked file list with every path containing `holdout` (case-insensitive) removed

## Phase 3: User Story 1 - Outline kept whole (P1)

- [ ] T003 [US1] Implement `mg_repo_check outline-census` in tools/repo_check/checks/outline_census.cpp: parse `## C<nn>`, `### C<nn>-R<n>`, `- E<n>: [<citekey>] <locator>: <finding>`; compare keys with the fixture; print missing, extra and changed keys; `--self-test` plants a dropped E-line, a renamed reason id and a changed locator
- [ ] T004 [US1] Run `governance.r8_outline_census` on the base commit -> pass (all base E-lines parse; 20 claims, 80 reasons)

## Phase 4: User Story 2 - Final set and records (P1)

- [ ] T005 [US2] Implement `mg_repo_check paper-final-set` in tools/repo_check/checks/paper_final_set.cpp: the 17 paper paths are the only tracked files under docs/lab/paper; the 2 outside paths exist; 8 records hash to the fixture; deviations.md starts with the base bytes (a record-hash-only mode runs on every wave)
- [ ] T006 [US2] Wire the record-hash and prefix mode into `governance.r8_outline_census`'s batch so it runs on every wave; run it on the base commit -> pass

## Phase 5: User Story 3 - Locator rows for pinned deletions (P1)

- [ ] T007 [US3] For each research wave that deletes a hash-pinned working file: confirm X06 and amendment 11 a are recorded, add the locator rows (path, last commit, blob id, sha256, new home) in the paper README's RC1 closeout section (research writes the text) and run MG-1123's `governance.r8_locator_rows` -> pass; otherwise hold the deletion

## Phase 6: User Story 4 - Landing order (P2)

- [ ] T008 [US4] Per research wave: list the paths it removes (name list filtered with `grep -iv holdout`), compare with the reader lists of MG-1115..MG-1120; hold the wave if any still-open feature reads a removed path; run the six reader tests on the wave commit
- [ ] T009 [US4] Route `v2/equivalence-checklist.md` content to the MG-1114 testing volume (engineering section), not topic 5
- [ ] T010 [US4] Land each wave through a batch gate; after research's last wave enable `governance.r8_paper_final_set` and run it -> pass

## Phase 7: Polish

- [ ] T011 Record in the implement notes the dates of X06, research's closing verdict and amendment 11 a, the base commit, and each wave's commit; run targeted tests: the two new tests, `^(governance|docs)\.`, tests/repo_check suite

## Dependencies

T001 -> T002 -> US1 (T003-T004) and US2 (T005-T006) in parallel [different files] -> per wave: US4 (T008, T009) -> US3 (T007, waves with pinned deletions) -> T010 -> T011.

## Parallel example

T003 [US1] and T005 [US2] touch different files and can be written at the same time.

## Implementation strategy

MVP: US1 (the outline census guards the owner's condition from the first wave); then US2 checks; then wave landing (US4, US3).
