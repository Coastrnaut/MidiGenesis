# Tasks: Track C equivalence report and the experiments-path-map rows (MG-962)

**Input**: specs/962-mg-962-track-c-equivalence-report/ (spec, plan, research, data-model, contracts/report.md, quickstart)
**Prerequisites**: implement starts only after MG-930..MG-949 (all eight waves) and MG-960 are reported done and merged.
Doc-only slot: no native build; the check runs through the build token.

## Phase 1: Setup

- [ ] T001 Merge main; list every docs/lab/engineering/rounds/round7/equivalence/eNN.md with its last commit and the scripts/experiments/eNN folders (folder names only) in the open items of docs/lab/engineering/rounds/round7/equivalence-report.md
- [ ] T002 Create docs/lab/engineering/rounds/round7/equivalence-report.md in the contracts/report.md layout with `Report status: in-progress` and empty sections

## Phase 2: Foundational (check first)

- [ ] T003 [P] Write planted copies tests/governance/r7/equivalence_report/planted/report-missing-row.md (E44 row removed), report-pass-different.md (a `pass` row with Different 1), report-complete-no-pathmap.md (`complete` without a `Path-map commit:` line)
- [ ] T004 Extend tests/governance/r7/equivalence_report_test.cmake with the per-entry rules of contracts/report.md (every eNN folder has a row; log file exists; row cells non-empty; classes D, S, P, I-intermediate; verdict pass or deviation with reference; pass needs Different 0, technical_failure and not_run, pinned tests, path-map row, silent-defaults list and raise map; complete needs the hex path-map commit and no pending orchestration row; holdout-text rule on the report); OK line `r7_equivalence_report: OK (9 rows, 42 entries, 8 planted)` only when all pass and all eight planted copies fail

## Phase 3: User Story 1 - 42 entry rows (P1)

**Goal**: one row per entry with copied facts and a verdict.
**Independent test**: the check passes; 42 rows.

- [ ] T005 [US1] Write rows and detail blocks for wave M1 (E02, E06, E17, E29, E59; MG-930..934) and M2 (E43, E63, E57, E52, E31; MG-935..937) in docs/lab/engineering/rounds/round7/equivalence-report.md from their logs (counts, inputs and classes, failure paths, pinned tests, realise identity, silent defaults with emitter file:line, raise map, verdict)
- [ ] T006 [US1] Write rows for M3 (E03, E64, E01, E07, E44; MG-938..939) and M4 (E51, E48, E49, E42, E47; MG-940..941) in the same file
- [ ] T007 [US1] Write rows for M5 (E39, E32, E50, E04, E56, E58; MG-942..944) and M6 (E05, E08, E09, E11, E10; MG-945..946) in the same file
- [ ] T008 [US1] Write rows for M7 (E13, E60, E14, E15, E26; MG-947..948) and M8 (E34, E35, E36, E41, E46, E65; MG-949) in the same file
- [ ] T009 [US1] Write `Shared proofs` (stats parity and draw order MG-898..905, generator independence I1/I3, pinned paths MG-930 segment_notes and MG-947 loader, condition (a) E17/E39/E43/E44/E59) and the `Orchestration` summary O1-O10 linking equivalence/orchestration.md, in the same file
- [ ] T010 [US1] For every `deviation` row, write the proposed deviation-log row text in `Open items` (research writes the row) in the same file

## Phase 4: User Story 2 - path-map gate (P1)

**Goal**: research commits the rows; the report names the commit.
**Independent test**: `Path-map commit:` names a main commit touching docs/lab/round6/experiments-path-map.md.

- [ ] T011 [US2] Consolidate every log's path-map proposals (and MG-960's) into `Proposed path-map rows` (old path, new command, commit, test names, source log); list conflicts in `Open items`, in the same file
- [ ] T012 [US2] Hand the table to research through the lead; when research's commit lands, write `Path-map commit: <hex>` and set `Report status: complete` in the same file

## Phase 5: User Story 3 - the check (P2)

- [ ] T013 [US3] Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` through the build token at below-normal priority; `governance.r7_equivalence_report` prints its OK line; keep the log path for the commit message

## Phase 6: Polish

- [ ] T014 Write `Inputs and registration` and `Research checks at merge` (path-map rows, report with classes and per-field verdicts, pinned tests, failure paths, `freeze --check` OK) in the same file; confirm `git diff main -- scripts/experiments docs/lab/paper/v2/deviation-log.md docs/lab/engineering/rounds/round6/claim-table-rules.md` is empty

## Dependencies

- Phase 2 before 3-5. T005..T010 in sequence (one file). T012 after research's commit; MG-963 starts only after T012.

## Parallel examples

- T003 with T002 (different files).

## Implementation strategy

- MVP: Phase 2 and US1 with status `in-progress`; US2 completes the gate.
