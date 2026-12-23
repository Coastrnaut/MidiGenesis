# Tasks: Hashed evidence bundle (MG-791)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bundle.md, quickstart.md
**Tests**: requested (the three named CTest tests are the acceptance).

## Phase 1: Setup

- [x] T001 Allow tests/r6/pipeline/ as a whole in tools/repo_check/checks/no_python_tooling.cpp (permanent entry replacing tests/r6/pipeline/orchestrator/) and keep its self-test counts consistent
- [x] T002 Create tests/r6/pipeline/bundle/ with a committed synthetic run folder tests/r6/pipeline/bundle/fixture-run/ (plan.json, summary.json, run.log, E-81/{manifest.json,result.json,attempts.jsonl,result.md,deviations.md,song.mid}) holding planted timestamps, a planted absolute path (no home path) and a nested volatile key inside a list

## Phase 2: Foundational

- [x] T003 Add the atomic write helper (temporary file, flush, fsync, rename) to scripts/experiments/evidence.py

## Phase 3: User Story 1 - The same run gives the same bundle (P1)

- [x] T004 [US1] Write tests/r6/pipeline/bundle/test_bundle_canonical.py: fixture-run bundled twice byte-identical and equal to golden-manifest.json; two planted pipeline runs (same folder name, different parents) give equal content roots; zip entries sorted, dated 1980-01-01, stored, 0644; JSON content sorted keys and LF
- [x] T005 [US1] Implement canonical form and the deterministic zip in scripts/experiments/evidence.py (command `bundle <run-dir> [--out FILE]`, contracts/bundle.md layout, bundle-manifest.json "schema midigenesis.r6.bundle_manifest.v1" with files, content_root, environment_root)
- [x] T006 [US1] Make `run-all` bundle the run folder as its last step in scripts/experiments/evidence.py
- [x] T007 [US1] Record tests/r6/pipeline/bundle/golden-manifest.json from fixture-run and classify its literals in tests/fixtures/pins-manifest.json

## Phase 4: User Story 2 - A changed byte is found and named (P1)

- [x] T008 [US2] Write tests/r6/pipeline/bundle/test_bundle_verify.py: untouched verified; changed run-folder byte changes the content root; changed entry byte, removed entry, added entry, edited content_root each named with outcome bundle_mismatch; exit 3 for missing path and non-zip, 5 for a zip without manifest
- [x] T009 [US2] Implement `verify <bundle>` in scripts/experiments/evidence.py (data-model "Verify result")

## Phase 5: User Story 3 - Volatile values stay out of the content part (P1)

- [x] T010 [US3] Write tests/r6/pipeline/bundle/test_bundle_volatile_split.py: scan every content entry of a planted run's bundle and of fixture-run for the volatile key names, ISO timestamps and absolute paths (none); environment part holds run.log, raw manifests with start/end UTC and environment.json with host; nested list key removed from content and kept raw
- [x] T011 [US3] Implement the volatile rules (key list, ISO and absolute-path strings, text replacement) in scripts/experiments/evidence.py

## Phase 6: Polish

- [x] T012 Register governance.r6_bundle_{canonical,verify,volatile_split} in tests/r6/experiments.cmake (LABELS governance, PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 900)
- [x] T013 [P] Document the commands in scripts/experiments/README.md and the evidence.py docstring
- [X] T014 Run the three tests and the MG-786 pipeline tests; record the run of record as the only open item (divergence note). 2026-12-22 slot 1: governance.r6_bundle_canonical, _verify, _volatile_split pass (agent-ninja-release, with the evidence.run_preflight_selftest fixture). Divergence: MG-786 is parked (owner decision 298), so no run of record exists; the bundle of a registered run is built when MG-786 runs, with no change to this feature

## Dependencies

T001-T003 → US1 (T004-T007) → US2 (T008-T009) → US3 (T010-T011) → T012-T014. Tests are written before their
implementation task and seen failing.

## Parallel

T013 beside T012; the three test files are independent.

## MVP

User Story 1 (deterministic bundle); verify and the volatile scan follow.

## Phase 7: Convergence

- [x] T015 Cover the spec edge cases in tests/r6/pipeline/bundle/test_bundle_verify.py: empty run folder and a file path exit 3; a non-UTF-8 file is stored byte-for-byte; an unparsable .json file is kept as canonical text; a non-ASCII file name is stored with the UTF-8 flag 0x800, per spec Edge Cases (missing)
