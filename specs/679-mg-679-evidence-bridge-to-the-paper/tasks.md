# Tasks: Evidence bridge to the paper (MG-679)

**Input**: spec.md, plan.md, data-model.md, contracts/evidence-cli.md
**Tests**: required (test-first). Named test: `governance.r6_results_registry`.

## Phase 1: Setup

- [X] T001 Register `governance.r6_results_registry` in tests/governance/CMakeLists.txt (`${Python3_EXECUTABLE} -I scripts/experiments/evidence.py results test`, PASS_REGULAR_EXPRESSION `r6_results_registry: OK`, LABELS governance); configure and run it red (evidence.py missing)

## Phase 2: User Story 1 - One registry of every result (P1)

**Independent test**: self-test lists every synthetic entry with the values of its files.

- [X] T002 [US1] Write the self-test in scripts/experiments/evidence.py first: synthetic root (experiments file with 6 entries; results support, null, contrary, not_estimable, not_run; one entry without a folder), expected rows in entry order with status, outcome, estimate, interval, p_raw, mde, reason and file hashes (US1 AS1-AS2), tables contain every entry (US1 AS3)
- [X] T003 [US1] Implement build(), render_md() and write() in scripts/experiments/evidence.py (rows per FR-002 from freeze.load and E-NN result/manifest files; status mapping; registry.json LF, sorted keys, no timestamps)

## Phase 3: User Story 2 - Missing or changed results detected (P1)

- [X] T004 [US2] Add the planted failures to the self-test (removed row, changed outcome -> check fails naming the entry; wrong entry hash, wrong weight, unknown entry folder, missing manifest, manifest outcome differing -> problems) (US2 AS1-AS3)
- [X] T005 [US2] Implement check() (file equality plus row diff messages; the row count equals the frozen entry count, SC-001) and the `test` command (self-test then check of the repository) (US2 AS4)

## Phase 4: Polish

- [X] T006 Write docs/lab/engineering/rounds/round6/results/README.md; add the evidence.py row to scripts/experiments/README.md; run `evidence.py results write` and commit registry.json and registry.md
- [X] T007 Count check `ctest -N -R "^(governance\.r6_results_registry)"` = 1; run it and `ctest -R "^(governance|docs)\."`; write the evidence under .autonomy/evidence/MG-679/ (command, exit code, log sha256, revision); checklists 0 unchecked

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 (one file, sequential).
