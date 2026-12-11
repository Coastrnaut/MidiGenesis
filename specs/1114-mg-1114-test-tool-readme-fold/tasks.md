# Tasks: MG-1114 Test and tool README fold (F43-C)

**Input**: specs/1114-mg-1114-test-tool-readme-fold/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end and the Wave 0 documentation environment (FR-009); removal after X06.

## Phase 1: Setup

- [ ] T001 Confirm the start conditions (experiments ended, Wave 0 documentation environment active, MG-1099 and MG-1100 or the Wave 0 testing page present); record the base SHA and the volume path in the header of specs/1114-mg-1114-test-tool-readme-fold/fold-table.tsv (`# base <sha>`, `# volume <path>`, `# removed no`)
- [ ] T002 List every `README*`/`SOURCE*`/`NOTES*` under tests/, scripts/, examples/ on the base and classify each by the rule (folder words `fixtures`, `planted`, `expected`, `golden`, `recorded`, `data`, or passed to a checker -> `test-input`; licence notice that must stay -> `notice-kept`; else `prose`); one row each in fold-table.tsv ("`kind` (`prose` | `test-input` | `notice-kept`)")

## Phase 2: Foundational

- [ ] T003 Tests first: add `readme-fold` in tools/repo_check/checks/readme_fold.cpp (fails on a prose source with no row, on a row without a 40-hex commit, on any reader of a prose source in tests, tools, cmake, scripts, .github, and, when the header says `# removed yes`, on any prose source still present; never opens `manual/`), registered as CTest `governance.r8_readme_fold` in tests/governance/CMakeLists.txt, with planted fixtures under tests/repo_check/readme_fold/

## Phase 3: User Story 1 - One testing volume (P1)

- [ ] T004 [US1] For each prose row, write one section into the testing volume: heading `<source_path> @ <commit>`, body copied from `git show <commit>:<source_path>`, heading levels shifted, relative links rewritten to repository-root paths; record each rewrite in the row's `rewrites` column
- [ ] T005 [US1] For each SOURCE row, confirm every provenance fact (origin, licence, hash, date) appears verbatim in its section; check licence notices against THIRD_PARTY_NOTICES and mark rows that must stay `notice-kept`
- [ ] T006 [US1] Add the read-only fold-provenance adapter to the docs CI job (docs environment only): for each prose row, the section exists with path and commit and its body equals the source after the listed rewrites

## Phase 4: User Story 2 - No test depends on a README (P1)

- [ ] T007 [US2] Switch any reader found by `governance.r8_readme_fold` to a resource file under its suite (none expected at the design base, research R2); run the touched suites -> unchanged results
- [ ] T008 [US2] Run `governance.r8_readme_fold` -> pass with `# removed no`

## Phase 5: User Story 3 - Removal after X06 (P2)

- [ ] T009 [US3] After X06 and the owner's wave approval (words, session, EST time in `# approval`), set `# removed yes` and `git rm` every `prose` row's source in one commit
- [ ] T010 [US3] Run `governance.r8_readme_fold` and `governance.r8_docs_count_selftest` -> pass; record the recount with `mg_repo_check docs-count` (drop equals the number of prose rows) in the fold-table footer

## Phase 6: Polish

- [ ] T011 Targeted tests (cycle-time rule 2): `^(governance|docs)\.` and the touched suites; confirm no `out/` or holdout path and no product file in the diff

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T006) and US2 (T007-T008) -> US3 (T009-T010, after X06) -> T011.
Parallel: T004/T005 and T007 touch different files after T003.

## Implementation strategy

MVP: fold stage (US1 + US2) after the experiments end; removal (US3) as a separate small commit after X06.
