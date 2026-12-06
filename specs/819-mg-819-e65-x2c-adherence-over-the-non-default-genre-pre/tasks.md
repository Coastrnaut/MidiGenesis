# Tasks: E65 X2c adherence over the non-default genre presets (MG-819, R6-229)

**Input**: spec.md, plan.md, data-model.md, contracts/e65-check.md

## Phase 1: Setup

- [ ] T001 Freeze check: E65 entry sha256 `8ff4caa5…6351` in scripts/experiments/frozen.json; registry entry (feature MG-819, runner E65) already in scripts/experiments/evidence_registry.json

## Phase 2: User Story 1 - preset census (P1)

- [ ] T002 [US1] Write research.r6_e65 test-first in tests/r6/e65/test_e65.py: simulated studio CLI over two presets and two briefs (support with 0 silent fallbacks; a planted silent fallback named -> contrary; an announced fallback counted, not silent; no genre block -> not_estimable; crash excluded and listed; below-default preset named; no p or interval; no process/socket import) and a dry run of the real E65 entry on a planted root; register in tests/r6/experiments.cmake
- [ ] T003 [US1] Implement scripts/experiments/e65/analysis.py (discover, probe default and available presets, re-targeted briefs, realisation with --out/--plan-out, adherence, silent/announced counts, per-preset.json, outcome and coverage)
- [ ] T004 [US1] Run `ctest -R "^research\.r6_e65$"` through the build token; fix until green

## Phase 3: Polish

- [ ] T005 Add the E65 row to scripts/experiments/README.md
- [ ] T006 Run of record on the R6-230 evidence build after MG-769 (through MG-786): result.md, per-preset.json, manifest, attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-65/ (open until the frozen build exists)

## Dependencies

T002 before T003; T006 waits on MG-769 and MG-696.
