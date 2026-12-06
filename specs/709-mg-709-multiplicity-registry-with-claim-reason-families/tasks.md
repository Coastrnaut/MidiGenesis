# Tasks: Multiplicity registry with claim-reason families (MG-709)

**Input**: specs/709-mg-709-multiplicity-registry-with-claim-reason-families/
**Tests**: requested (governance.r6_multiplicity_registry, _unregistered_refused, _claim_families)

## Phase 1: Setup

- [X] T001 Register the three ctests in tests/governance/CMakeLists.txt (python -I tests/r6/stats/test_multiplicity.py --part <part> --evidence .autonomy/evidence/MG-709/multiplicity-selftest.json, PASS_REGULAR_EXPRESSION "r6_multiplicity_<part>: OK", RUN_SERIAL for the evidence file)
- [X] T002 Add `Claim reasons it may move` lines to the contrast entries of tests/r6/runner/fixtures/entries.md so planted roots keep freezing

## Phase 2: Foundational

- [X] T003 Add `bh(cells, q=0.05)` and `adjust_families(reg, raw)` to scripts/experiments/stats.py (Holm through the existing holm(); not-run members p = 1, listed)

## Phase 3: User Story 1 - registry declared before any run (P1)

- [X] T004 [US1] Add `registry(entries)`, `entry_family_problems(entry)` and the registry write/check with the frozen.json record {path, sha256, deviations} to scripts/experiments/freeze.py (pattern `C\d\d-R\d+`; p tokens `p`, `p_raw`, `*_p`)
- [X] T005 [US1] Generate scripts/experiments/multiplicity_registry.json and record its sha256 in scripts/experiments/frozen.json with `freeze.py --write`
- [X] T006 [US1] Write tests/r6/stats/test_multiplicity.py part `registry`: regeneration byte-identical, sha recorded, every contrast primary in exactly one family = its family in moves, no non-contrast key, planted registry edit refused by check (and accepted with a deviation), 5 planted bad entries refused at freeze

## Phase 4: User Story 2 - unregistered and adjusted p refused (P1)

- [X] T007 [US2] Add `result_p_problems(result, entry, reg)` to scripts/experiments/freeze.py and call it from validate() in scripts/experiments/run_experiment.py (adjusted keys anywhere: holm, adjust, fdr, q_value)
- [X] T008 [US2] Test part `unregistered`: accepted result; refused unregistered p, two primary p, census p, secondary p without id, adjusted key in a secondary; runner end-to-end on a planted root refuses an unregistered p (exit 5)

## Phase 5: User Story 3 - families adjusted once (P1)

- [X] T009 [US3] Test part `claim_families`: two-entry reason family adjusted with m = 2 (0.02, 0.04), not-run member p = 1 listed, exploratory BH, Holm constructed four-test example (0.03, 0.06, 0.06, 0.02), BH 1995 fifteen-p example (4 rejections), brute-force definitions agree, one `def holm` and one `def bh` under scripts/experiments/, and no holm/bh/adjust_families call in freeze.py or run_experiment.py (FR-009)

## Phase 6: Polish

- [X] T010 Update scripts/experiments/README.md (registry, bh, adjust_families) and run the three tests plus governance.r6_runner*, governance.r6_stats_* and research.r6_e1*
