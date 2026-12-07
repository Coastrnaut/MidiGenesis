# Tasks: mg_evidence preflight and result check (MG-915)

**Input**: Design documents from `specs/915-mg-915-mg-evidence-preflight-and-result-check/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/runner-cli.md, quickstart.md
**Tests**: requested (SC-001..005 name evidence.r7_preflight, evidence.r7_result_check, evidence.r7_endpoint_poller).
**Precondition**: implementation starts only after G7b (MG-903..905) and MG-914 are on the branch (`git merge main`, reconfigure).

## Phase 1: Setup

- [X] T001 Merge main once G7b is on main, reconfigure `windows-msvc-ninja`, and confirm tools/evidence/freeze.h (MG-914) exports entry parsing, registry_problems, rules_sha256 and result_p_problems for reuse
- [X] T002 [P] Plant the test inputs under tests/evidence/runner/plant/: a dev repository (experiments file with dev entries, frozen.json, multiplicity_registry.json, claim-table rules, validated_methods.json, evidence-build.json, fixture manifest), results/*.json, md/*.md (clean, overclaim, CRLF) and runs/* (six finding classes); synthetic records only

## Phase 2: Foundational

- [X] T003 Add the source lines and the `mg_evidence_poll` target skeleton to tools/evidence/CMakeLists.txt and one registration line per command in tools/evidence/commands.h and tools/evidence/commands.cpp
- [X] T004 [P] Add the schemas docs/cli/schema/evidence-preflight.schema.json, evidence-result-check.schema.json, evidence-deviations.schema.json and evidence-poll.schema.json (fields as data-model.md; outcome enums `pass|refused`, `valid|invalid`, `observed|not_supported|poller_unavailable`)
- [X] T005 Pin the oracle outputs once from run_experiment.py and evidence.py on the planted inputs into tests/evidence/runner/plant/expected/ (scratch oracle commands recorded in equivalence.md)

## Phase 3: User Story 1 - Preflight (P1) MVP

**Goal**: `mg_evidence preflight` equals run_experiment.py's step list and refusal.
**Independent test**: evidence.r7_preflight on the planted cases (>=10: each refusal code, dry pass, fallback pass).

- [X] T006 [US1] Write the preflight cases in tests/evidence/runner/runner.cmake (MODE preflight) comparing the JSON result with expected/, exit 7 on refusal and 0 on pass; register evidence.r7_preflight in tests/evidence/CMakeLists.txt
- [X] T007 [US1] Implement the steps entry_hash, multiplicity_registry, analysis_module, claim_table_rules, fixture_manifest and clean_tree (runGit rev-parse/status) in tools/evidence/runner_checks.cpp with run_experiment.py's detail texts
- [X] T008 [US1] Implement the evidence_build step (each CLI's `--version --json`, VERSION_FIELDS sourceCommit, buildType, fpMode, qt, compiler; never the sha256) and the dry-run provenance in tools/evidence/runner_checks.cpp
- [X] T009 [US1] Implement the method gate with `--use-fallback` (validated or `descriptive` fallback, deviation text) and the mode rule in tools/evidence/runner_checks.cpp; the `preflight` command in tools/evidence/runner_commands.cpp

## Phase 4: User Story 2 - Result check and wording (P1)

**Goal**: validate() problems, the cluster-count gate and the wording guard/lint equal the oracle.
**Independent test**: evidence.r7_result_check (>=12 planted result and result.md cases).

- [X] T010 [US2] Write the result and wording cases in tests/evidence/runner/runner.cmake (MODE result); register evidence.r7_result_check
- [X] T011 [US2] Implement validate() (outcomes, raw-p-only and registry keys via freeze.h, not_estimable/not_run, primary block, estimate, mde, interval, p_raw) and the `--clusters` gate in tools/evidence/result_check.cpp
- [X] T012 [US2] Implement wording_problems (CRLF to LF, rows sorted by line) and the lint exits 0/5/3 in tools/evidence/result_check.cpp; `result check` and `result wording` in tools/evidence/runner_commands.cpp

## Phase 5: User Story 3 - Deviations (P2)

**Goal**: deviation report (midigenesis.r6.deviations.v1) and summary equal run_experiment.py.
**Independent test**: deviation cases inside evidence.r7_result_check (six finding classes, summary byte for byte).

- [X] T013 [US3] Implement the findings, report, `--write` section merge and summary in tools/evidence/deviations.cpp; `deviations` and `deviation-summary` in tools/evidence/runner_commands.cpp; add the deviation cases to tests/evidence/runner/runner.cmake

## Phase 6: User Story 4 - E15 poller (P2)

**Goal**: out-of-process endpoint observation that never reports an unobserved zero.
**Independent test**: evidence.r7_endpoint_poller (`mg_evidence_poll self-test`).

- [X] T014 [US4] Implement tools/evidence/poll/poll_main.cpp (`run [--timeout S] -- <command...>`, `self-test`, exits 0/2/3) and tools/evidence/poll/poll_posix.cpp (outcome not_supported)
- [X] T015 [US4] Implement tools/evidence/poll/poll_windows.cpp (TCP/UDP tables, IPv4 and IPv6, by owner pid every 100 ms, bound sweep every 1000 ms, poller_unavailable on a read failure) and the self-test children (loopback listener, bound-only socket); register evidence.r7_endpoint_poller

## Phase 7: Polish

- [X] T016 Write specs/915-mg-915-mg-evidence-preflight-and-result-check/equivalence.md (oracle commands, inputs by class D/S/P, verdicts, known differences such as the Bound sweep without PowerShell, path-map rows O3 and O5 as proposals)
- [ ] T017 Regenerate catalogs/goldens if the evidence catalog changed (`cmake -DCLASS=catalogs -P cmake/goldens_update.cmake`) and run the three named ctests plus `^(governance|docs)\.` through the build token

## Dependencies

- T001 blocks everything; T002-T005 block the story phases. US1 and US2 share runner_commands.cpp (sequential edits); US3 after US2 (same test script); US4 is independent of US1-US3 (own target).

## Parallel opportunities

- T002 and T004; US4 (T014-T015) beside US1-US3.

## Implementation strategy

- MVP: US1 (preflight) after the merge; then US2, US3, US4; equivalence log last.

## Phase 8: Convergence

- [X] T018 Add docs/cli/schema/evidence-deviation-summary.schema.json for the `deviation-summary` result (schema mg.evidence.deviation_summary/1, field text) per FR-009 (partial)
