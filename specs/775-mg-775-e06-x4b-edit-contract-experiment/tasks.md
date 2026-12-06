# Tasks: E06 X4b edit-contract experiment (MG-775)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e06-experiment.md
**Tests**: test-first; the named test is `research.r6_e06`.

## Phase 1: Setup

- [X] T001 Confirm the frozen entry hash of E06 (`9b8c123b…6eee6dd`) in docs/lab/round6/experiments-r6.md and scripts/experiments/evidence_registry.json, and the E06 keys in scripts/experiments/multiplicity_registry.json (read only)

## Phase 2: Foundational

- [X] T002 Add `Context.mcp(config, workspace, calls, grants, timeout)` to scripts/experiments/run_experiment.py: one `midigenesis_ws_mcp --workspace W <grants> --quiet` process per batch (initialize, notifications/initialized, one tools/call per call), returns (exit or None, [{ok, data, error_code, text}]), one attempt line `kind: mcp` per call with tool, exit, ok, error_code, result_sha256 (contract §Context.mcp)
- [X] T003 Write the failing test tests/r6/e06/test_e06.py (Sim studio CLI + Sim MCP host over a toy score; planted cases: all commit, a fifth of adjacent refused, lost concurrent change, disjoint refusal, missing command, crash, tampered cases) and register `research.r6_e06` in tests/r6/experiments.cmake; add test_e06.py to tests/r6/end_user_paths/honesty-reasons.json and tests/r6/e06 to tools/repo_check/checks/no_python_tooling.cpp

## Phase 3: User Story 1 - Adjacent false-refusal rate (P1)

**Independent test**: research.r6_e06 planted all-commit -> support; fifth refused -> contrary; missing command -> not_estimable.

- [X] T004 [US1] `make_cases()` and the frozen scripts/experiments/e06/cases.json (schema midigenesis.r6.e06_cases.v1, seed 20261203; sizes adjacent on 300, adjacent off 300, disjoint 300, overlapping 60, rt_c07_2 30, half per principal; expected decision per case)
- [X] T005 [US1] Pair procedure in scripts/experiments/e06/analysis.py: import, head and snapshot, lock window by the documented region rule with the frozen fallback, `studio lock add` (locks on), concurrent change by the other principal, case proposal by CLI (`studio edit apply`) or MCP (`song.read`, `song.propose`, `song.read`, `song.promote` apply), read back
- [X] T006 [US1] Refusal classes (lock_scope, stale, other; frozen code sets) and the primary: exact binomial p_less against 0.10, Wilson interval, binomial_mde, outcome per FR-009, coverage table

## Phase 4: User Story 2 - Disjoint check and lost-change census (P1)

- [X] T007 [US2] Read-back checks in scripts/experiments/e06/analysis.py: concurrent change present, own change present when committed, locked notes intact; disjoint false refusals and lost changes make the outcome contrary

## Phase 5: User Story 3 - Secondaries and RT-C07-2 (P2)

- [X] T008 [US3] Secondaries in scripts/experiments/e06/analysis.py: locks off, per principal (raw p, ids E06.secondary.*), overlapping refusal rate and lock leaks, stale refusals, other refusal codes, semantic flags per promote, RT-C07-2 commit share; cases.json and cases-result.json written beside the result

## Phase 6: Polish

- [X] T009 Bounded dry run of the real entry in tests/r6/e06/test_e06.py (planted root, 4 pairs: one per principal x adjacent/disjoint, slot binaries; never of record) and an E06 row in scripts/experiments/README.md
- [ ] T010 Build and run `research.r6_e06` through the build token; full Release ctest after the final merge of main
- [ ] T011 Run of record (open until MG-769): `python -I scripts/experiments/run_experiment.py E06 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree after merging main; result.md with outcome, estimate, Wilson interval, raw p and MDE under docs/lab/engineering/rounds/round6/results/E-06/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 (one analysis file; no parallel tasks). MVP: through T006.

## Phase 7: Convergence

- [X] T012 Align plan.md (Summary and Design 4) with the implemented MCP sequence `song.read` -> `song.propose` -> one batch [`song.promote` apply false (preview, conflict reasons), `song.promote` apply true] per plan: MCP principal (partial)
- [X] T013 Align plan.md Design 2 with the locks-off procedure (the person adds the lock, then removes it with `studio lock remove --allow-lock-override`) per spec Clarifications (partial)
- [X] T014 Align contracts/e06-experiment.md attempt field `answer_sha256` (was `result_sha256`) per plan: Context.mcp (partial)
