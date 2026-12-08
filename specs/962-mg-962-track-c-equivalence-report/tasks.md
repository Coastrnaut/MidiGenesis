# Tasks: Track C equivalence report and the experiments-path-map rows (MG-962)

**Input**: specs/962-mg-962-track-c-equivalence-report/ (spec, plan, research, data-model, contracts/report.md, quickstart)
**Prerequisites**: MG-960 merged; 41 of 42 logs on main (E06 of MG-931 in flight: `pending` row, divergence note,
filled at the final merge of main if it has landed). The check runs through the test token.

## Phase 1: Setup

- [X] T001 Merge main; list every docs/lab/engineering/rounds/round7/equivalence/eNN.md with its last commit and the scripts/experiments/eNN folders (folder names only) in the open items of docs/lab/engineering/rounds/round7/equivalence-report.md
- [X] T002 Create docs/lab/engineering/rounds/round7/equivalence-report.md in the contracts/report.md layout with `Report status: in-progress`, `Path-map commit: none`, the `Removal gate:` line and empty sections

## Phase 2: Foundational (check first)

- [X] T003 [P] Write planted copies tests/governance/r7/equivalence_report/planted/report-missing-row.md (E44 row removed), report-pass-different.md (a `pass` row with Different 1), report-complete-no-pathmap.md (`complete` without a `Path-map commit:` line)
- [X] T004 Extend tests/governance/r7/equivalence_report_test.cmake with the per-entry rules of contracts/report.md (every eNN folder has a row; log file exists; row cells non-empty; classes D, S, P, I-intermediate; verdict pass, deviation or pending; deviation names `deviation-log`; pending refused when complete and only with Features and Notes; every non-pending row has a details block with the six field lines; pass needs Different 0, technical_failure and not_run, pinned tests, path-map row, silent-defaults list and raise map; complete needs the hex path-map commit, no pending entry or orchestration row and no `proposed` deviation reference; holdout-text rule on the report); OK line `r7_equivalence_report: OK (9 rows, 42 entries, 8 planted)` only when all pass and all eight planted copies fail

## Phase 3: User Story 1 - 42 entry rows (P1)

**Goal**: one row per entry with copied facts and a verdict.
**Independent test**: the check passes; 42 rows.

- [X] T005 [US1] Write rows and detail blocks for wave M1 (E02, E06, E17, E29, E59; MG-930..934) and M2 (E43, E63, E57, E52, E31; MG-935..937) in docs/lab/engineering/rounds/round7/equivalence-report.md from their logs (counts, inputs and classes, failure paths, pinned tests, realise identity, silent defaults with emitter file:line, raise map, verdict)
- [X] T006 [US1] Write rows for M3 (E03, E64, E01, E07, E44; MG-938..939) and M4 (E51, E48, E49, E42, E47; MG-940..941) in the same file
- [X] T007 [US1] Write rows for M5 (E39, E32, E50, E04, E56, E58; MG-942..944) and M6 (E05, E08, E09, E11, E10; MG-945..946) in the same file
- [X] T008 [US1] Write rows for M7 (E13, E60, E14, E15, E26; MG-947..948) and M8 (E34, E35, E36, E41, E46, E65; MG-949) in the same file
- [X] T009 [US1] Write `Shared proofs` (stats parity and draw order MG-898..905, generator independence I1/I3, pinned paths MG-930 segment_notes and MG-947 loader, condition (a) E17/E39/E43/E44/E59) and the `Orchestration` summary O1-O10 linking equivalence/orchestration.md, in the same file
- [X] T010 [US1] Mark `deviation` every row whose log has a "Not yet proven" or "Open" section (E04, E13, E17, E32, E50, E56, E58) and copy no S value (E50); for every `deviation` row, write the proposed deviation-log row text in `Open items` (research writes the row) in the same file

## Phase 4: User Story 2 - path-map gate (P1)

**Goal**: research commits the rows; the report names the commit.
**Independent test**: `Path-map commit:` names a main commit touching docs/lab/round6/experiments-path-map.md.

- [X] T011 [US2] Consolidate every log's path-map proposals (and MG-960's) into `Proposed path-map rows` (old path, new command, commit, test names, source log); list conflicts in `Open items`, in the same file
- [X] T012 [US2] Append the consolidated table as a `## Round 7 consolidated rows (MG-962)` section to docs/lab/round6/experiments-path-map.md (rows already in the file from MG-950..955 are referenced, not repeated), commit it, and write that commit on the `Path-map commit:` line of the report; the status stays `in-progress` until research confirms and commits the deviation-log rows (report the hand-off in the slot report)

## Phase 5: User Story 3 - the check (P2)

- [X] T013 [US3] Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` through the build token at below-normal priority; `governance.r7_equivalence_report` prints its OK line; keep the log path for the commit message

## Phase 6: Polish

- [X] T014 Write `Inputs and registration` and `Research checks at merge` (path-map rows, report with classes and per-field verdicts, pinned tests, failure paths, `freeze --check` OK) in the same file; confirm `git diff main -- scripts/experiments docs/lab/paper/v2/deviation-log.md docs/lab/engineering/rounds/round6/claim-table-rules.md` is empty

## Dependencies

- Phase 2 before 3-5. T005..T010 in sequence (one file). T012 after research's commit; MG-963 starts only after T012.

## Parallel examples

- T003 with T002 (different files).

## Implementation strategy

- MVP: Phase 2 and US1 with status `in-progress`; US2 completes the gate.

## Evidence (2026-12-08, slot-1)

- T013: `ctest --preset agent-ninja-release -R ^governance\.` 296/296 passed (2 skipped by their own conditions) on
  59f5be372; `-R ^docs\.` 48/48 passed; `governance.r7_equivalence_report` prints
  `r7_equivalence_report: OK (9 rows, 42 entries, 8 planted)`.
- Converge (2026-12-08): converged against spec, plan and tasks; nothing appended. Open outside the codebase: research
  confirms the MG-962 path-map section (ed4c34198845) and commits deviation-log rows D1-D26; then the report turns
  `complete`. E06 row fills in when MG-931's log reaches main.
