# Tasks: Repeatable baseline, timing hygiene and coverage denominator (MG-1009)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/baseline-cli.md, quickstart.md
**Tests**: requested by the spec (FR-015-style planted cases): self-tests in each command, planted fixtures, CLI driver.

## Phase 1: Setup

- [X] T001 Create tools/repo_check/checks/timing_summary.cpp with two MG_REPO_CHECK registrations (`timing-summary`, `coverage-denominator`), option parsing per contracts/baseline-cli.md, shared TSV writer (schema line first, cells escaped, deterministic order) and a three-decimal number formatter

## Phase 2: Foundational

- [X] T002 Manifest reader in tools/repo_check/checks/timing_summary.cpp: `mg.timing_sample/1` only; required `schema`, `label`, `preset`, `configuration`, `jobs`, `host_id`, `comparable`, `not_comparable_reasons`, `test_set` (null or {count, sha256}), `samples[]` with `step`, `kind`, `seconds` (number or null), `exit_code` (number or null), `stale` (bool or null); any violation, invalid JSON or a repeated file is exit 2 naming the file

## Phase 3: User Story 2 - Timing summary (P1)

**Goal**: groups, medians, ranges, raw values, exclusions and refused comparisons (FR-006..FR-010, FR-017).
**Independent test**: planted manifests give the expected `summary.tsv`, `excluded.tsv`, `compare.tsv`.

- [X] T003 [US2] Self-test cases in tools/repo_check/checks/timing_summary.cpp: odd/even median, empty group, not-comparable manifest exclusion with reasons, stale and failed (exit N, exit null) exclusions, clean and warm never grouped together, refusal per field (host_id, preset, configuration, jobs, test_set for list/test), one-sided groups, insufficient samples (clean <3, warm <5, other <3), zero baseline median `n/a`, invalid inputs exit 2, determinism
- [X] T004 [US2] Summary: group key (host_id, preset, configuration, jobs, kind, step), count, median (mean of two middle values for even counts), min, max, raw `;`-joined in input order; `summary.tsv` (`# schema mg.timing_summary/1`, columns `side host_id preset configuration jobs kind step count median min max raw`) and `excluded.tsv` (`# schema mg.timing_excluded/1`, `side label step reason`) in tools/repo_check/checks/timing_summary.cpp
- [X] T005 [US2] Comparison (`--baseline`/`--candidate`): refusal on the first differing field in order host_id, preset, configuration, jobs, then test_set for list/test kinds; exit 1 on any refusal; `only in baseline`/`only in candidate`; ratio with three decimals and `insufficient samples`; `compare.tsv` (`# schema mg.timing_compare/1`) in tools/repo_check/checks/timing_summary.cpp

## Phase 4: User Story 1 - Repeatable baseline (P1)

**Goal**: five cases generated twice offline, file and event hashes, build identity, compare mode (FR-001..FR-005).
**Independent test**: `governance.r8_baseline_repeatable` passes: five `match`, different build refused, planted mismatch found.

- [X] T006 [US1] tests/governance/r8/baseline_repeatable.cmake MODE=record: build identity from `CLI --version --json` (refuse exit 2 when empty) and file(SHA256) of the CLI; cases `lofi_hiphop`, `pop`, `rnb`, `rock`, `trap` with `generate --preset P --seed 2026 --out F` twice; file SHA-256 and SHA-256 of `ORACLE --dump F`; status `match`/`mismatch`/`failed (<why>)`; record `# schema mg.repeatable_baseline/1` sorted by case
- [X] T007 [US1] MODE=compare in tests/governance/r8/baseline_repeatable.cmake: `different build: not compared` (exit 1) when `# build` or `# binary_sha256` differ; per-case `mismatch` lines with both values (exit 1); `compare.tsv` (`# schema mg.repeatable_compare/1`)
- [X] T008 [US1] MODE=test in tests/governance/r8/baseline_repeatable.cmake: record, compare with itself (exit 0), with a planted different-build copy (refused), with a copy whose `pop` event hash is changed (mismatch on `pop` only); no absolute checkout path in outputs

## Phase 5: User Story 3 - Coverage denominator (P2)

**Goal**: per-capability and critical counts, defects, mutation groups, F24 deferral (FR-011..FR-015).
**Independent test**: the planted catalog, JUnit and mutation map give the expected `denominator.tsv`.

- [X] T009 [US3] Self-test cases in tools/repo_check/checks/timing_summary.cpp: each JUnit state mapping, not run, invariant per scope, critical listing, uncatalogued test defect, duplicate result keeps the worst outcome, empty result file, mutation covered/not covered/unknown killer, no rows for config/platform exit 2, determinism
- [X] T010 [US3] Catalog reader (`mg.capability_catalog/1` by header name; `name`, `config`, `platform`, `capability`, `critical`) and JUnit reader via helpers/xml_lite.h (`testcase` `name`, `status`, `failure`/`error`/`skipped` children) in tools/repo_check/checks/timing_summary.cpp
- [X] T011 [US3] `denominator.tsv` (`# schema mg.coverage_denominator/1`, `scope registered executed passed failed skipped not_run`, capabilities sorted then `CRITICAL`, `TOTAL`), `tests.tsv`, `mutation.tsv`, `summary.txt` with the line `deferred: branch coverage and planted-fault runs (F24)` in tools/repo_check/checks/timing_summary.cpp

## Phase 6: Fixtures, registration, verification

- [X] T012 [P] Planted files in tests/governance/r8/baseline_fixture/: manifests (host A: 3 clean + 5 warm comparable; host A: one not-comparable manifest; one stale edit and one failed sample; host B baseline for the refusal; a list sample with another test set), catalog.tsv, junit.xml, mutations.tsv, and expected files
- [X] T013 Driver tests/governance/r8/baseline_fixture.cmake: runs both commands on the planted files, compares outputs with the expected files, checks the refusal exit 1 and the uncatalogued defect exit 1, runs each twice for byte identity
- [X] T014 Append registrations to tests/repo_check/batches/r8-g2.cmake (`governance.r8_timing_summary_selftest`, `governance.r8_coverage_denominator_selftest`, `governance.r8_baseline_fixture`, `governance.r8_baseline_repeatable` with `$<TARGET_FILE:midigenesis>` and `$<TARGET_FILE:mg_oracle_smf>`) and parity entries to tests/repo_check/parity/r8-g2.json
- [X] T015 Build through the build token; run `^governance\.r8_(timing_summary|coverage_denominator|baseline)` and `^(governance|docs)\.` through the test token; record results in this file

## Dependencies

T001 → T002 → US2 (T003-T005); US1 (T006-T008) independent of the C++ work; US3 (T009-T011) after T001; T012-T013 after US2 and US3; T014 after all; T015 last.

## Parallel examples

- T006-T008 (CMake driver) can run beside T003-T005 (C++).
- T012 (planted files) beside T009-T011.

## Implementation strategy

MVP: US2 timing summary plus US1 baseline (both P1); then US3; one build and one targeted test run at the end.

## Phase 7: Convergence

- [X] T016 Plant a comparison whose sides differ only in `preset` and one whose sides differ only in `configuration` in the timing-summary self-test (tools/repo_check/checks/timing_summary.cpp) and expect exit 1, the field named and no ratio; today only host_id, jobs, a mixed side and test_set are planted per T003, FR-009, SC-003 (partial)
