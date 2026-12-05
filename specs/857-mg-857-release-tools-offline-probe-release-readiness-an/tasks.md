# Tasks: Release tools: offline probe, release readiness and the release regression runner

**Input**: Design documents from `specs/857-mg-857-release-tools-offline-probe-release-readiness-an/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (test-first). Named tests: governance.offline_probe_selftest, release.offline_pre_acceptance,
governance.release_readiness, governance.r6_repo_check_batch_parity. Existing names kept: governance.offline_probe_negative,
release.offline_smoke, governance.release_readiness_negative.

## Phase 1: Setup

- [x] T001 Record the CTest name list before the change (`ctest --preset windows-msvc-release -N`) into .autonomy/evidence/MG-857/ctest-names-before.txt
- [x] T002 Record the old tools' outputs on the current tree (readiness verify/write/check, probe selftest, old harnesses) as the parity baseline in the session scratch folder (outside the repository)

## Phase 2: Foundational

- [x] T003 Create the batch file tests/repo_check/batches/r6-282.cmake (header comment, no registrations yet) and the folder tests/repo_check/r6-282/

## Phase 3: User Story 2 - release readiness keeps verdicts and report (P1)

**Goal**: `mg_repo_check release-readiness` with byte-identical report. **Independent test**: governance.release_readiness, governance.release_readiness_negative.

- [x] T004 [US2] Write the planted cases first (every case of tests/scripts/test_release_readiness.py: all-pass go, nine areas, pending/failed/blocked members, performance blocker, CI refused/older/missing/Qt context, RR1, RR2 x6, input errors x3, owner-pending, RR3 x5 incl. real accepted, RR4 tag and MG-135, owner decisions and wrapped bullet, write/check/stale, check without report, Round 4 x4, quality claim, offline source scan) as the `--self-test` of tools/repo_check/checks/release_readiness.cpp, with `--keep DIR`; run them red (subcommand body returns an error)
- [x] T005 [US2] Implement the gate in tools/repo_check/checks/release_readiness.cpp: modes verify|write|check|summary, `--ledger`, RR1..RR4, areas incl. Round 4/5, CI verdict, workflow Qt versions, owner decisions, tags from repository files, report JSON (`py::dumps` indent 2, ensure_ascii false) and Markdown, messages and exit codes of contracts/cli.md
- [x] T006 [US2] Register governance.release_readiness (verify, same pass expression) and governance.release_readiness_negative (`--self-test`) in tests/repo_check/batches/r6-282.cmake; remove the old registrations from tests/governance/CMakeLists.txt and the PROCESSORS entry from tests/CMakeLists.txt
- [x] T007 [US2] Repoint consumers: scripts/final_reconcile.py (summary via MG_REPO_CHECK_EXE), tests/scripts/test_ledger_extend.py and tests/scripts/test_ledger_extend_round5.py (`--ledger`), tests/scripts/test_reconcile_no_side_effects.py (native tool runs, guard admits the summary call); add MG_REPO_CHECK_EXE to the final_reconcile and ledger_extend registrations that lack it (one APPEND block in tests/CMakeLists.txt after every include)

## Phase 4: User Story 1 - offline proof keeps verdicts (P1)

**Goal**: `mg_repo_check offline-probe`. **Independent test**: governance.offline_probe_selftest, governance.offline_probe_negative, release.offline_pre_acceptance, release.offline_smoke.

- [x] T008 [US1] Write the pure planted cases first (12 classification rows, 5 scrub checks, 10 pre-acceptance verdict checks) as the `--self-test` of tools/repo_check/checks/offline_probe.cpp, and the driver tests/repo_check/r6-282/offline_probe_driver.cmake (self-test, seeded deny/allow, quiet, exit mismatch pair, sink-check 2, selftest; prints `test_offline_probe: OK (<n> checks)`); run red
- [x] T009 [US1] Implement the platform layer tools/repo_check/checks/offline_probe_os.h and offline_probe_os.cpp (connection rows, descendants with creation-time rule, process start with output capture and timeout kill, proxy sink, environment, own path; unavailable stub off Windows) and link the system libraries in tools/repo_check/CMakeLists.txt when WIN32
- [x] T010 [US1] Implement tools/repo_check/checks/offline_probe.cpp: modes selftest|watch|smoke|pre-acceptance|child|sink-check, watch loop (5 ms, refresh every 10 samples), reports `midigenesis.offline-smoke` / `midigenesis.offline-pre-acceptance`, messages and exit codes
- [x] T011 [US1] Register governance.offline_probe_selftest, governance.offline_probe_negative (driver), release.offline_smoke and release.offline_pre_acceptance in tests/repo_check/batches/r6-282.cmake under the old conditions and pass expressions; remove the old registrations from tests/regression/CMakeLists.txt and tests/round4_online.cmake
- [x] T012 [US1] Update scripts/online_offer_docs_check.py, docs/guides/privacy-security.md, docs/guides/provider-operations.md and the engineering docs under docs/lab/engineering naming the old probe/readiness commands

## Phase 5: User Story 3 - release regression through CMake (P2)

**Goal**: cmake/release_regression.cmake. **Independent test**: early-failure run (JOBS=-1) gives a manifest with the same keys and statuses as the PowerShell runner.

- [x] T013 [US3] Write cmake/release_regression.cmake (eleven steps, logs, sha256, TEMP/TMP via execute_process ENVIRONMENT, manifest assembled as text in the former key order (string(JSON SET) sorts keys and rewrites decimals), skip after failure, offline-smoke sub-mode with package extraction and checks, exit codes) and update the comment in tests/regression/CMakeLists.txt

## Phase 6: Parity, switch and deletion

- [x] T014 Run the parity runner (.autonomy/evidence/MG-857/parity_run.py, evidence only): readiness current tree + kept planted trees, write byte compare, check; probe selftest, harness vs driver, watch cases, verdict records, pre-acceptance, smoke; regression early-failure manifests; write .autonomy/evidence/MG-857/parity.md and tests/repo_check/parity/r6-282.json
- [x] T015 In one commit delete scripts/offline_probe.py, scripts/release_readiness.py, scripts/release_regression.ps1, tests/scripts/test_offline_probe.py, tests/scripts/test_release_readiness.py together with the registration switch; record the ctest -N list after and its diff in .autonomy/evidence/MG-857/ctest-names-after.txt and ctest-names.diff (empty)

## Phase 7: Polish

- [x] T016 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.offline_probe_selftest|release\.offline_pre_acceptance|governance\.release_readiness|governance\.r6_repo_check_batch_parity)"` gives Total Tests: 5 (the four named tests plus governance.release_readiness_negative, which the unanchored `governance\.release_readiness` prefix also matches; 5 before the change as well)
- [x] T017 Run the named tests plus governance.offline_probe_negative, release.offline_smoke, governance.release_readiness_negative, the final_reconcile/ledger_extend/reconcile_no_side_effects suites, docs.online_offer_policy, governance.r6_repo_check_helpers
- [x] T018 Core-release build and tests: skipped in the slot (B6, gate covers)
- [x] T019 Merge main, Release build, full Release ctest (-j 8, below normal); write evidence under .autonomy/evidence/MG-857/ (command, exit code, log sha256, revision; no user paths)
- [x] T020 Checklist count 0 for every file in checklists/; final report (P9)

## Dependencies

- T001-T003 first. US2 (T004-T007) and US1 (T008-T012) are independent (disjoint files); US3 (T013) uses the probe's smoke mode (after T010). T014 needs T005, T010, T013; T015 after T014; T016-T020 last.

## Parallel examples

- T004/T005 (readiness) and T008-T010 (probe) touch disjoint files and can proceed in parallel.

## Implementation strategy

- MVP: US2 (readiness, the report the helper regenerates) and US1 (offline proof); then US3; then parity, switch, deletion.
