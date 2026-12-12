# Tasks: CI signal, concurrency and cancel policy (MG-1011)

**Input**: Design documents from `specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ci-policy-check.md, quickstart.md

**Tests**: requested (FR-009, constitution V test-first): the check and its planted cases come first and must fail on
the current workflow files.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create TEMP folder C:\GIT\MidiGenesis-tmp\mg-1011-1014-buildci and confirm the slot tree build/windows-msvc-ninja is configured (configure through the build token only if missing)

## Phase 2: Foundational (blocking)

- [X] T002 Write the workflow reader (top-level keys, `on:` triggers, `concurrency:` block, jobs at indent 2, job keys at indent 4, steps at `      - `, comments stripped) and rule R0 ("each of windows-ci.yml, linux-ci.yml, macos-ci.yml exists and has at least one job") in tests/cmake/ci_signal_policy_test.cmake
- [X] T003 Add rules R1..R8 exactly as contracts/ci-policy-check.md states them, with recorded test job timeouts {windows-ci.test: 60, linux-ci.test: 60, macos-ci.core: 28, macos-ci.qt: 120}, failure lines `ci_signal_policy: FAIL <rule> <workflow>[:<job>[:<step>]] <message>` in tests/cmake/ci_signal_policy_test.cmake
- [X] T004 Add the SELFTEST mode: copy the workflows to WORK, apply planted cases P1..P5 (contracts) one at a time, run the rules on each copy in a child `cmake -P` with SELFTEST=OFF and require a FAIL line with the expected rule, in tests/cmake/ci_signal_policy_test.cmake
- [X] T005 Register `build.ci_signal_policy` (WORK under the binary dir, PASS_REGULAR_EXPRESSION "ci_signal_policy: OK", TIMEOUT 120) in tests/build.cmake
- [X] T006 Run the check on the unchanged workflows with SELFTEST=OFF and record that it fails (R1, R3, R6, R7, R8 expected) before any YAML edit (test-first evidence in the feature report)

**Checkpoint**: check exists and fails on the old policy.

## Phase 3: User Story 1 - A record commit gets a finished CI run (P1)

**Goal**: manual runs are never cancelled; push runs still supersede. **Independent test**: rule R1 passes; P2 refused.

- [X] T007 [P] [US1] Set concurrency group `windows-ci-${{ github.event_name == 'workflow_dispatch' && github.run_id || github.ref }}` and `cancel-in-progress: ${{ github.event_name != 'workflow_dispatch' }}` with a comment naming MG-1011 in .github/workflows/windows-ci.yml
- [X] T008 [P] [US1] Same concurrency rule (group prefix linux-ci) in .github/workflows/linux-ci.yml
- [X] T009 [P] [US1] Same concurrency rule (group prefix macos-ci) in .github/workflows/macos-ci.yml

## Phase 4: User Story 2 - A cache-warming shard can never turn a run red (P1)

**Goal**: only the macOS compile shard is non-blocking. **Independent test**: rules R2, R3, R4 pass; P1, P3 refused.

- [X] T010 [US2] In .github/workflows/macos-ci.yml job `compile`: add job-level `continue-on-error: true`, give step "Compile this shard's object files" `timeout-minutes: 20` and `continue-on-error: true`, keep "Save this shard's cache" at `if: always()`, and update the header comment

## Phase 5: User Story 3 - Slow tests and queue delays are visible (P2)

**Goal**: slowest tests and queue facts in every run summary. **Independent test**: rules R6, R7 pass.

- [X] T011 [P] [US3] .github/workflows/linux-ci.yml test-summary (its "Merge the shard results" step already writes the 15 slowest tests; keep it): add job-level `permissions: {contents: read, actions: read}` and an information-only queue-facts step (`gh api repos/${{ github.repository }}/actions/runs/${{ github.run_id }}/jobs`, per job queue wait = started_at - created_at and run time = completed_at - started_at, continue-on-error, GH_TOKEN from github.token)
- [X] T012 [P] [US3] .github/workflows/windows-ci.yml test-summary: job-level `permissions: {contents: read, actions: read}` and the same information-only queue-facts step (pwsh)
- [X] T013 [P] [US3] .github/workflows/macos-ci.yml core and qt jobs: information-only step "Slowest tests (information only)" reading build/ci/Testing/Temporary/CTestCostData.txt into $GITHUB_STEP_SUMMARY (top 15, `if: ${{ !cancelled() }}`, continue-on-error); qt job: information-only queue-facts step (qt already has actions: write at workflow level)

## Phase 6: User Story 4 - Linux runtime and pin information is information only (P2)

**Goal**: R8F27-AC05. **Independent test**: rule R8 passes; P4 refused.

- [X] T014 [US4] .github/workflows/linux-ci.yml build-release, after the identity step: step "Runner C runtime (glibc) vs the Linux pin sets (information only)" with `if: ${{ !cancelled() && steps.build.outcome != 'skipped' }}`, continue-on-error, printing `ldd --version | head -1`, `mg_core_tests r7_stats_check math_runtime`, and "pin set present: glibc-X.Y" or "no pin set for this runtime (information only)" from tests/fixtures/runtime-pins/

## Phase 7: Polish & verification

- [X] T015 Run `build.ci_signal_policy` through the test-token wrapper (`ctest --preset agent-ninja-release -R "^build\.ci_signal_policy$"`) and require `ci_signal_policy: OK` with 5 planted refusals; reconfigure first through the build token because tests/build.cmake changed
- [X] T016 Run targeted tests through the test token: `^(governance|docs)\.` and `^build\.` (-j 4 --timeout 900); only the 4 known round8/integ failures may fail
- [X] T017 Note for the lead in the feature report: SC-004 and quickstart step 4 (manual run survives a push; summaries show slowest tests and queue facts) are confirmed only after the paid window on the first real runs
- [X] T018 Confirm no file outside the plan's list changed (`git diff --stat <base>..HEAD`): no CMake product file, preset or source; record the evidence (FR-012) in the feature report

## Dependencies & Execution Order

- T001 -> T002 -> T003 -> T004 -> T005 -> T006 (foundational, sequential: one file).
- US1 (T007-T009) and US2 (T010) and US3 (T011-T013) and US4 (T014) after T006; T007/T008/T009 parallel (different
  files); T010, T013 share macos-ci.yml (sequential); T011, T014 share linux-ci.yml (sequential).
- T015-T017 after all stories.

## Parallel Example

```text
T007 windows-ci.yml | T008 linux-ci.yml | T009 macos-ci.yml
```

## Implementation Strategy

MVP = Phase 2 + US1 + US2 (the two P1 stories: finished record runs and no red-by-cache runs). US3 and US4 add the
visibility and the AC05 report. Nothing is pushed; the first real CI run is the lead's after the paid window.

## Targeted test run (2026-12-09 ~21:18 EST, test token 2/3, log C:/GIT/MidiGenesis-tmp/mg-1011-1014-buildci/ctest-t2.log)

`ctest --preset agent-ninja-release -R "^(build|governance|docs)\." -j 4 --timeout 900`: 371/378 passed. build.ci_signal_policy,
build.repro_manifest, build.core_only, build.oracle_warnings, build.incremental_graph, build.option_split_fp,
governance.r7_fp_flags, governance.oracle_independence and governance.r8_dep_graph_* passed. Failures: the 4 known
round8/integ ones (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak); governance.r6_test_honesty and
governance.r6_tooling_portable (fixed in 91e809f31 and c32c68502, both re-run and passing); governance.r6_evidence_build_record
(EBR-007 "build input after freeze": every Round 8 branch that changes a build input fails it, including MG-1005/1008
commits from the census group; not fixable on a round8 branch without changing the freeze rule, reported to the lead).
