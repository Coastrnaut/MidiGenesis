# Tasks: E63 parser-only route on held-out phrasings

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e63-result.md, quickstart.md
**Tests**: requested (`research.r6_e63` is the feature's acceptance test).

## Phase 1: Setup

- [X] T001 Register `research.r6_e63` (TIMEOUT 900, PASS_REGULAR_EXPRESSION "r6_e63: OK") in tests/r6/experiments.cmake, add test_e63.py to tests/r6/end_user_paths/honesty-reasons.json, the tests/r6/e63/ row to tools/repo_check/checks/no_python_tooling.cpp and the E63 row to scripts/experiments/README.md

## Phase 2: Foundational

- [X] T002 Sources and scoring in scripts/experiments/e63/analysis.py: load the E57 helpers by file path; `prompt_sets(ctx, holdout)` (committed held-out with `holdout_hash_ok`, sealed briefs only from a given folder or a `verified` holdout minus the unseal record's excluded files, tuning); `brief_attrs` (brief_targets.v1 -> attribute shape, `stated_in_text: true` -> source `text`); `text_attrs`; `verdicts` (key tonic, mode, tempo within 0.5 BPM, metre); value = met / stated in [0, 1]

## Phase 3: User Story 1 - Held-out non-inferiority (P1)

**Independent test**: `research.r6_e63` support, null, contrary, sealed and Round 1 cases.

- [X] T003 [US1] Realisation loop in scripts/experiments/e63/analysis.py: `lab arm --arm P-text` without hints per (unit, seed 20261203..20261205), E57 `realised`; crash or timeout -> ctx.exclude; refusal -> 0 on every stated attribute, listed with its exit code; grammar and defaulted recorded; any `round1` -> not_estimable
- [X] T004 [US1] Primary in scripts/experiments/e63/analysis.py: within-set percentile bootstrap (10,000, seed 20261203) of held-out minus tuning means, two-sided 95% interval, one-sided lower bound, p = (count <= -0.15 + 1)/(B + 1), normal-theory MDE; outcome rules of FR-005 (n < 2 in a set or a not-estimable source -> not_estimable)
- [X] T005 [P] [US1] Simulated-CLI tests in tests/r6/e63/test_e63.py: support, null, contrary with hand-computed rates; sealed holdout gives a not_estimable sealed source and zero calls on briefs; Round 1 grammar; hint-only attribute never scored; crash excluded and listed; no network or process import in the analysis

## Phase 4: User Story 2 - Secondaries (P2)

**Independent test**: `research.r6_e63` secondary assertions.

- [X] T006 [US2] Secondaries in scripts/experiments/e63/analysis.py: derangement over the ordered held-out ids (E57 Sattolo, seed 20261203, no fixed point) written to derangement.json; matched minus deranged Wilcoxon p_greater and HL interval; per-source rates and two-sided bootstrap p; Holm over the three members (uncomputable -> p = 1); Wilson per attribute (prompt met at >= 2 of 3 seeds); key misses (E57 `key_miss`) and tempo misses (`announced_default` when defaulted); E57 seed-2026 check against results/E-57/result.json or not_estimable
- [X] T007 [US2] Evidence writing in scripts/experiments/e63/analysis.py: prompts.json (sealed units by id only, no text) and derangement.json; result dict per contracts/e63-result.md
- [X] T008 [P] [US2] Secondary tests and a bounded dry run in tests/r6/e63/test_e63.py: derangement has no fixed point; Holm members; miss classes; E57 check not_estimable without a recorded E57 result; dry run of the real entry on a planted root with a synthetic stand-in holdout (MG-776 layout via tests/r6/holdout/standin.py), bounded prompts and one seed, checking no sealed brief text and no temporary path in the evidence

## Phase 5: Polish

- [X] T009 Build the slot and run `ctest -R "^research\.r6_e63$"` through the build token; fix failures (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)
- [ ] T010 Run of record (after MG-769 evidence build and MG-776 unseal only): `python -I scripts/experiments/run_experiment.py E63 --bin-root <main>/out/r6-evidence/<commit>`; commit docs/lab/engineering/rounds/round6/results/E-63/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T007; T005 after T004; T008 after T007; T009 after T008; T010 after MG-769,
MG-776 and MG-812's run of record.

## Parallel example

T005 (test file) can be written alongside T006 (analysis file).

## Strategy

MVP = US1 (primary); US2 adds the secondaries; T010 stays open in this pre-build.
