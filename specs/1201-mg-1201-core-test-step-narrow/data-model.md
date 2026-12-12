# Data model: MG-1201

## Dropped list (docs/lab/engineering/gates/core-step-dropped-tests.tsv)
- Line 1 header: `test<TAB>reason<TAB>in_release_suite`.
- One row per dropped test: `test` (plain test name, `[A-Za-z0-9_.]+`), `reason` = `same test, same sources, runs in
  test-release`, `in_release_suite` = `yes`.
- Rows sorted by name (byte order), names unique, LF line ends, file ends with a newline.
- Invariants: no name matches the core filter; each name is in the Release suite (FR-006); the set equals the Qt-free
  build's core inventory less the filter (FR-007).

## Gate run files (in `.autonomy/evidence/<feature>/<run>/`)
- `core-test-release-inventory.txt`: sorted names that the step runs.
- `core-test-release-dropped.txt`: sorted names the step does not run.

## Core filter
- `^(core|unit|regression|policy|perf)\.`, one definition: `_GATE_CORE_TEST_FILTER` in cmake/gate.cmake; the check
  reads it from there.
