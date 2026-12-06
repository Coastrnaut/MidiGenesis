# Tasks: Frozen critique statement generator for checker validation (MG-701, R6-211)

**Input**: spec.md, plan.md, data-model.md, contracts/validation-set.md, research.md, quickstart.md
**Tests**: required (test-first); the one named test is `governance.r6_critique_validation_set`.

## Phase 1: Setup

- [X] T001 Register CTest `governance.r6_critique_validation_set` (`python -I scripts/experiments/validity.py critique test`, PASS_REGULAR_EXPRESSION `r6_critique_validation_set: OK`, LABELS governance) in tests/governance/CMakeLists.txt and re-run `cmake --preset windows-msvc-ninja`
- [X] T002 Write the frozen template list scripts/experiments/critique_templates.json (`midigenesis.r6.critique_templates.v1`: checker_paths, aliases, invented_metrics, templates with class, forms, pattern, number format)

## Phase 2: Foundational (facts)

- [X] T003 Add `critique capture --bin DIR` to scripts/experiments/validity.py: run `studio analyze --all --mgl <song> --json` for main-01..24, write tests/r6/critique/validation_set/facts.json (metric, located, section and direction facts; capture provenance from `--version --json`); null values never become facts
- [X] T004 Run the capture once on the slot Release build and commit tests/r6/critique/validation_set/facts.json

## Phase 3: User Story 1 - labelled statement set (P1)

**Independent test**: `critique check` passes on the committed set; planted label, text and removal defects fail naming the statement.

- [X] T005 [US1] Write the failing self-test first in scripts/experiments/validity.py (`critique test`): planted changed label, edited text, removed statement, altered number inside precision, wrong_bar at the true section, wrong_direction equal to the fact, invented name equal to an id; each must be reported
- [X] T006 [US1] Implement `critique write` in scripts/experiments/validity.py: seeded draw (RandomStream 20261203), 200 true_precision (150 metric + 50 located), 50 each altered_number, wrong_bar, wrong_direction, invented_metric, 200 taste_advice; precision rule from plan; unique texts; fails loudly on too few facts
- [X] T007 [US1] Implement statement checks in scripts/experiments/validity.py (`critique check`): 600 records, counts per class and label, label = LABEL[class], source fact exists, precision agreement/disagreement, section and direction differ for contradicted classes, invented names not ids or aliases, texts unique
- [X] T008 [US1] Generate tests/r6/critique/validation_set/statements.jsonl and README.md (classes, counts, loading rule, limits) and confirm two runs are byte-identical

## Phase 4: User Story 2 - frozen, manifest-only, no checker imports (P1)

**Independent test**: manifest hash mismatch, a planted checker import and a planted checker path literal all fail.

- [X] T009 [US2] Add planted self-tests for a changed listed file, a planted `import critique_check` and a checker path literal in scripts/experiments/validity.py
- [X] T010 [US2] Implement manifest write and check (sha256 and size of facts.json, critique_templates.json, statements.jsonl, README.md; set hash; counts) writing tests/r6/critique/validation_set/manifest.json
- [X] T011 [US2] Implement the import rule (ast scan of validity.py imports and string literals against checker_paths) and the frozen-before-checker rule (git ancestry when checker paths exist; stated note when history is unavailable) in scripts/experiments/validity.py

## Phase 5: User Story 3 - surface forms (P2)

- [X] T012 [US3] Add the form-coverage check (each class uses >= 3 of the 5 families; no template > 25% of its class) and its planted self-test in scripts/experiments/validity.py

## Phase 6: Polish

- [X] T013 Document the critique area in scripts/experiments/README.md and the validity.py docstring
- [X] T014 Test-count check: `ctest --preset agent-ninja-release -N -R "^(governance\.r6_critique_validation_set)"` lists 1 test; run it and `-R "^(governance|docs)\."`
- [X] T015 Write evidence under .autonomy/evidence/MG-701/ (command, exit code, log sha256, revision, manifest set hash)
- [X] T016 Checklist count 0 (`grep -c "\- \[ \]" specs/701-mg-701-frozen-critique-statement-generator-for-checker/checklists/*.md`) and final report

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2 (T009-T011) -> US3 (T012) -> Polish. All tasks touch validity.py, so no [P].

## Implementation strategy

MVP = US1 with the manifest of US2 (the set must be frozen to be usable); US3 adds the coverage guard.

## Phase 7: Convergence

- [X] T017 Cross-check the "N bars measured" of song.section_contrast against the plan length of each song in crit_capture (scripts/experiments/validity.py) and refuse the capture on a mismatch per plan: Assumptions (partial)
