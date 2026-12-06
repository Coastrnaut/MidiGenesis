# Tasks: E58 recorded-plan re-analysis (MG-813, R6-222)

**Input**: spec.md, plan.md, data-model.md, contracts/e58-reanalysis.md

## Phase 1: Setup

- [X] T001 Freeze check: E58 entry sha256 `7e8132c4…8682aa5259` in scripts/experiments/frozen.json; registry entry (feature MG-813, runner E58) in scripts/experiments/evidence_registry.json

## Phase 2: User Story 1 - Recompile drift by cause (P1)

Independent test: `research.r6_e58` (simulated studio CLI, synthetic recorded corpus, bounded dry run).

- [X] T002 [US1] Write research.r6_e58 test-first in tests/r6/e58/test_e58.py: synthetic corpus written as LF bytes (prompts A, B, C under a Claude-like and a local-like arm; one failed cell; one plan whose sha256 differs from its cell) with a corpus_sources.json override; every plan realises to its hash -> support, 0 mismatches; a drifting plan with CADENCE -> cause a, support; a drifting plan with no listed construct -> contrary naming it; a realisation crash -> excluded, not_estimable; absent sources -> not_estimable listing them, nothing synthesised; no process/socket import; bounded dry run of the real entry (N_SEEDS 5 -> 1; skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e58/analysis.py part 1 (loader, exclusions of sha256-mismatched plans, `studio snapshot --input --seed --out --overwrite`, hash comparison, causes a/b by the word rule outside string literals, c/d not_testable, unexplained, outcome, drift-causes.json, DEVIATIONS for c/d, the first differing event and the loader path)

## Phase 3: User Story 2 - Constructs, funnel and seed variance (P2)

- [X] T004 [US2] Extend tests/r6/e58/test_e58.py: keyword table per arm from the grammar export with never_used; funnel counts every cell including the failed one; variance split per provider (prompt, residual, seed shares sum to 1; llm_sample not_estimable); a metric null for a seed leaves that plan out of that metric's split; Claude and local never pooled
- [X] T005 [US2] Implement parts 2-4 in scripts/experiments/e58/analysis.py (constructs.json, funnel.json, five seeds from ctx.seeds with `studio metrics --mgl --seeds` and `studio adherence --plan --score`, variance.json)

## Phase 4: Polish

- [X] T006 Add the E58 row to scripts/experiments/README.md
- [X] T007 Run `ctest -R "^research\.r6_e58$"` through the build token; fix until green
- [ ] T008 Test-count check `ctest -N -R "^(research\.r6_e58)$"` gives 1; full Release ctest after merging main (count check done: 1 test; full Release ctest pending the final merge of main)
- [X] T009 Evidence of the dev test run under .autonomy/evidence/MG-813/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E58 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree with the recorded sources present; result.md, drift-causes.json, constructs.json, funnel.json, variance.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-58/

## Dependencies

T001 first; T002 before T003; T004 before T005; T003 before T005 (same file); T010 waits on MG-769. MVP: Phase 2.
Parallel: T006 [P-able] beside T004/T005 (different file).
