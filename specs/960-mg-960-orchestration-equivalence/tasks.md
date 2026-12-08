# Tasks: Orchestration equivalence section and path-map rows (MG-960)

**Input**: specs/960-mg-960-orchestration-equivalence/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Prerequisites**: implement starts only after MG-950..MG-959 (OA, OB, OC) and the evidence-core features MG-908,
MG-910, MG-911, MG-914, MG-915 are reported done with their equivalence logs; read their specs from their branches
until merged. Doc-only slot: no native build; the check runs through the build token with the governance/docs ctest.

## Phase 1: Setup

- [x] T001 Restructure the existing docs/lab/engineering/rounds/round7/equivalence/orchestration.md (OA/OB per-group summary kept as notes; drift 2026-12-08) into the status line `Section status: in-progress`, the seven required `## ` sections and empty `### O1`..`### O9` blocks in the contract layout (contracts/orchestration-section.md)
- [x] T002 Merge main and list the delivering features' equivalence logs and spec "Record identity" sections (MG-907, MG-908, MG-910, MG-911, MG-914, MG-915, MG-950..MG-959) in a working note at the top of the open-items list in docs/lab/engineering/rounds/round7/equivalence/orchestration.md

## Phase 2: Foundational (the check, test first)

- [x] T003 Write the five planted copies in tests/governance/r7/equivalence_report/planted/ (missing-row.md without O4, pass-missing-case.md, no-inputs.md, bad-class.md with an input class outside D, S, P, I-intermediate, holdout.md carrying the token `@HOLDOUT@`), each otherwise a valid section
- [x] T004 Write tests/governance/r7/equivalence_report_test.cmake: rules of contracts/orchestration-section.md (rows O1..O9 once in order; field lines; verdict in pass, pending, different, deviation; allowed classes; `pass` needs planted rows >= minimum O1 4, O2 3, O3 10, O4 5, O5 per listed rule and banned wording, O6 2, O7 4, O8 4, O9 per listed exit code, all `yes`; `deviation` names a row; `complete` with `pending` refused; required sections; identity rows with two different hex commits; holdout strings built from parts); print `FAIL <file>: <where>: <reason>` lines and `r7_equivalence_report: OK (9 rows, 5 planted)` only when the repository section is clean and every planted copy failed
- [x] T005 Register `governance.r7_equivalence_report` in tests/governance/CMakeLists.txt by adding `equivalence_report` to the r7 foreach (TIMEOUT 300, LABELS governance, PASS_REGULAR_EXPRESSION `r7_equivalence_report: OK`, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `)

## Phase 3: User Story 1 - rows O1-O9 (P1)

**Goal**: one block per row with features, inputs and classes, compared files, revisions, field counts, planted cases and verdict.
**Independent test**: the check passes on the section; each row's planted list matches section 5.2.

- [x] T006 [US1] Fill O1 (MG-914, MG-908, MG-959) and O2 (MG-950, MG-952) in docs/lab/engineering/rounds/round7/equivalence/orchestration.md from their logs, copying every per-field verdict and planted case (O1: changed byte, underpowered, bad claim family, add-only new entry; O2: kill after each journal stage then resume, planted technical failure, missing predecessor)
- [x] T007 [US1] Fill O3 (MG-915, MG-951: seven preflight faults plus adjusted-p, unknown registry key, cluster count below minimum) and O4 (MG-908, MG-956..MG-958: flipped byte, reordered, dropped, appended line, secret-like argument) in the same file
- [x] T008 [US1] Fill O5 (MG-952, MG-959: rule list with one planted case per rule, one null-result sentence per banned wording) and O6 (MG-908, MG-910: changed file in a bundle, planted outbound connection) in the same file
- [x] T009 [US1] Fill O7 (MG-953, MG-954) and O8 (MG-910, MG-911, MG-955) in the same file, or mark them `pending` with the open predecessor named
- [x] T009a [US1] O7 `reproduce --track` cases and verdict from MG-954b's log — done: lead reported MG-954 Part 2 on main (c0eb92a38); O7 pass from amendment 954/001 and evidence.r7_reproduce_tracks, five track rows, 5.3 row 334f5692d -> c0eb92a38
- [x] T009b [US1] O5 lint rule list with one planted case per rule and O1's MG-959 freeze part from the merged op_check.py lint cases — done: MG-959b on main (c0eb92a38); O5 has 12 rows (5 lint rules from op_check.py lintdemo, 7 wordings), O1 and O5 pass; declared unparseable-draft difference (amendment 959/001)
- [x] T010 [US1] Write O9 as the argument and exit-code contract table (every path the runbooks and the r6-* skills call, exit codes 0, 1, 2, 3, 5, 7 per command) marked `pending` for MG-961, MG-963 and MG-964 in the same file

## Phase 4: User Story 2 - record identity 5.3 (P1)

**Goal**: every declared code-identity field once, with its declaring and merge commits; volatile fields apart.
**Independent test**: each declaration in the delivering specs appears once; no undeclared field.

- [x] T011 [US2] Write the `Record identity (rule 5.3)` table (file, field path, declaring feature, declaring commit, group merge commit, hash effect; "none" rows for features that declared none; MG-907's `scripts_r6_sha256` and `driving_clean`, MG-952's runner-run.json `command`) in docs/lab/engineering/rounds/round7/equivalence/orchestration.md
- [x] T012 [US2] Write the `Volatile fields` list (clock time, duration, process id, host) and mark any row whose comparison differs in an undeclared field `different` with its group listed as returned, in the same file

## Phase 5: User Story 3 - path-map proposals, conditions 10 and 5 (P2)

**Goal**: research can commit the path-map rows; every key and raise is classed.
**Independent test**: every moved function of MG-950..MG-959 has one proposed row; every old silent default is classed.

- [x] T013 [US3] Write `Proposed path-map rows` (old path, new command, commit, CTest names) copied from each delivering log; list conflicts as open items, in the same file
- [x] T014 [US3] Write `Required and optional keys (condition 10)`: per command, key, source file, class, emitter file:line, old default for optional keys; every old silent default of evidence.py, run_experiment.py and studio.py the orchestration replaced, classed; state exit 5 naming key and file and fix-and-rerun (never exclusion) in a run of record, in the same file
- [x] T015 [US3] Write `Old raises (condition 5)`: per command, old raise site file:line, new record kind, exit code and error code; an unmapped raise makes its row `different`, in the same file

## Phase 6: User Story 4 - the check stays honest (P2)

**Goal**: the check passes on the section and fails on every planted copy.
**Independent test**: the CTest output.

- [x] T016 [US4] Write `Inputs and registration` (5.1 inputs only; never registered mode, the holdout, its backup or the sealed briefs; no estimate on S inputs; frozen.json, its pinned files and the deviation-log registration rows byte-unchanged) and `Research checks at merge`, in the same file
- [x] T017 [US4] Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` through the build token at below-normal priority after configuring; `governance.r7_equivalence_report` prints its OK line; record the log path in the commit — done: governance 296 run on the merged head, r7_equivalence_report passed; only failure r6_test_honesty fixed by 349fe2a32 and rerun 1/1; docs 48/48; logs in the slot report

## Phase 7: Polish

- [x] T018 Confirm `git diff main -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json docs/lab/engineering/rounds/round6/claim-table-rules.md docs/lab/paper/v2/deviation-log.md` is empty and that no file in the change contains the joined holdout path text
- [x] T019 Hand the proposed path-map rows to research (in the slot report to the lead) and name the request in the section's open items — done: path-map rows handed to the lead in the slot report for research; named in the section's open items

## Dependencies

- Phase 2 before Phases 3-6 (the check guards every write). US1 and US2 are independent of each other; US3 needs the
  delivering logs that US1 reads; US4 last. T009 and T010 may stay `pending` until OB and MG-961/963/964 finish.

## Parallel examples

- T003 and T005 touch different files and can run together; T006..T010 edit one file and run in sequence.

## Implementation strategy

- MVP: Phase 2 plus US1 with O7, O8 and O9 `pending`, status `in-progress`. MG-962 completes the section when every
  row has evidence.
