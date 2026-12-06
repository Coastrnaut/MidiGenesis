# Tasks: E42 brief-paraphrase robustness of the offline parser (MG-799, R6-144)

**Input**: spec.md, plan.md, data-model.md, contracts/e42-check.md

## Phase 1: Setup

- [X] T001 Freeze check: E42 entry sha256 `0d8db23f…a0933acf883` in scripts/experiments/frozen.json; registry entry (feature MG-799, runner E42) in scripts/experiments/evidence_registry.json; paraphrase set manifest tests/r6/metamorphic/briefs/manifest.json present

## Phase 2: User Story 1 - Explicit-field agreement under paraphrase (P1)

Independent test: `research.r6_e42` (simulated studio CLI whose parser honours the frozen targets, planted defects,
bounded dry run).

- [X] T002 [US1] Write research.r6_e42 test-first in tests/r6/e42/test_e42.py: a simulated `song create` that writes a plan MGL from the paraphrase's frozen targets (genre in result.genre.used); perfect parser -> support, agreement 1.0, lower bound >= 0.90; planted defect (one template id's tempo falls back to the probe tempo on every brief) -> contrary naming tempo; a mild defect giving agreement near 0.90 with every field >= 0.90 -> null; a changed set file -> not_estimable before any call; a parse failure scored as disagreement; a crash of an original excludes its 10 pairs; no process/socket import; bounded dry run of the real entry (BRIEFS bound to two briefs; skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e42/analysis.py: set check, probe, per-text plan via ctx.studio, validity.plan_fields/compare, pair agreement, stats.cluster_bootstrap_ci primary, verdict per FR-006, pairs.json, DEVIATIONS (plan-path flag, manifest pin, class tags)

## Phase 3: User Story 2 - Per-field, per-class, silent defaults and mock check (P2)

- [X] T004 [US2] Extend tests/r6/e42/test_e42.py: per-field (six fields) and per-class rates with intervals; silent default counted for a stated tempo that fell to the probe value; mock rows labelled `mock`, is_model_result false, never in rates; mock setup calls (import setup, consent record, budget set)
- [X] T005 [US2] Implement agreement.json (fields, classes, silent defaults, parse failures) and the mock pipeline check in scripts/experiments/e42/analysis.py

## Phase 4: Polish

- [X] T006 Add the E42 row to scripts/experiments/README.md
- [X] T007 Run `ctest -R "^research\.r6_e42$"` through the build token; fix until green
- [X] T008 Test-count check `ctest -N -R "^(research\.r6_e42)$"` gives 1; full Release ctest after merging main
- [X] T009 Evidence of the dev test run under .autonomy/evidence/MG-799/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E42 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, pairs.json, agreement.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-42/

## Dependencies

T001 first; T002 before T003; T004 before T005; T003 before T005 (same file); T010 waits on MG-769. MVP: Phase 2.
Parallel: T006 beside T004/T005 (different file).
