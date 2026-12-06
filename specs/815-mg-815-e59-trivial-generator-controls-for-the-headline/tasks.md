# Tasks: E59 trivial-generator controls for the headline metrics (MG-815, R6-223)

**Input**: spec.md, plan.md, data-model.md, contracts/e59-result.md

## Phase 1: Setup

- [X] T001 Freeze check: E59 entry sha256 `f6f839ce…de40` in scripts/experiments/frozen.json and the registry entry (runner E59) in scripts/experiments/evidence_registry.json; no edit
- [X] T002 Allow tests/r6/e59/ in tools/repo_check/checks/no_python_tooling.cpp (permanent entry beside tests/r6/e65/, "tests of the E59 analysis in scripts/experiments/") and list test_e59.py in the python-checks programs of tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: User Story 1 - composite separation (P1)

- [X] T003 [US1] Write research.r6_e59 test-first in tests/r6/e59/test_e59.py and register it in tests/r6/experiments.cmake (LABELS research, PASS_REGULAR_EXPRESSION "r6_e59: OK", TIMEOUT 300): simulated studio CLI (snapshot, analyze --all with planted composite and metric values, metrics card --all) on two songs and one seed with reduced resamples: support (every song above every control), null (one generator like the songs), contrary (a generator above the songs), not_estimable when no composite is reported (per-metric secondaries still present), crash excluded and listed; exactly one primary p; no adjusted key; controls.json written before the first analyze call; generator SMF files parse with smf.py at the reference's tempo, metre and length; rank AUC equals stats.auc_mann_whitney; no process/socket import
- [X] T004 [US1] Implement the SMF writer and the three generators (chord, arpeggio, random; data-model "Control") in scripts/experiments/e59/analysis.py
- [X] T005 [US1] Implement references, scoring through `studio analyze --all --input`, directions from `metrics card --all`, the within-set bootstrap AUC test and the outcome rules of contracts/e59-result.md in scripts/experiments/e59/analysis.py
- [X] T006 [US1] Bounded dry run of the real E59 entry on a planted root with the slot binaries in tests/r6/e59/test_e59.py (two songs, one seed, 200 resamples by editing the planted copy): `not_estimable` while the build reports no composite, every analyze call through `--input X.mid`

## Phase 3: User Story 2 - per-metric separation per reference set (P2)

- [X] T007 [US2] Per-metric table (per-metric.json): AUC, interval, p_raw for headline directed metrics with ids, above-median names, registry-wide share; recorded plans per provider through corpus.py with prompt-cluster intervals; absent sources -> recorded sets not_estimable (scripts/experiments/e59/analysis.py; planted cases in tests/r6/e59/test_e59.py)

## Phase 4: Polish

- [X] T008 Add the E59 row to scripts/experiments/README.md
- [X] T009 Build through the build token and run `ctest -R "^research\.r6_e59$"`, governance.r6_no_python_tooling, governance.r6_test_honesty, governance.r6_repo_check_helpers; fix until green
- [ ] T010 run of record: waits on MG-769 (evidence build freeze); pass needs the frozen-build run: result.md, per-metric.json, controls.json, manifest and attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-59/ (also needs the composite exposed by the studio CLI, spec Notes 2)

## Dependencies

T002 before T009; T003 before T004-T007; T006 needs a Release build; T010 waits on MG-769 and the composite follow-up.

## Parallel

T002 and T008 touch disjoint files and can run beside T004-T007.

## Phase 5: Research ruling follow-up (2026-12-06, research/paper d6bacd469, docs/lab/paper/v2/deviation-log.md E59)

Appended under the lead's instruction; the ruling is binding over the earlier spec text on the headline list
(Clarifications "optional headline.py"), which it supersedes.

- [X] T011 Fix the headline list in scripts/experiments/e59/analysis.py (`HEADLINE`, the closest existing file; no headline.py): the composite plus harmony.chord_tone_ratio, melody.stepwise_ratio, melody.leap_recovery, melody.motif_recurrence, melody.interval_entropy, melody.phrase_development, rhythm.accent_alignment, interval.gap_fill, longform.energy_arc_fit, tension.curve_correlation; a headline metric unknown after import stays in the list as `not_estimable` with its count (`headline_not_estimable`)
- [X] T012 Composite never computed by the analysis (primary `not_estimable` without a studio composite, secondaries still reported); the two-sample AUC = 0.5 permutation reported as not computed (deviations D4, D7)
- [X] T013 Prompt-cluster counts are the prompts present per provider; each provider whose count differs from 30 is named (`prompt_cluster_notes`, deviation D8)
- [X] T014 tests/r6/e59/test_e59.py on dev fixtures only (simulated studio, bounded dry run on main-01/02; never out/r6-holdout): fixed list, not_estimable counts, permutation not computed, cluster notes; `research.r6_e59` 33/33
