# Tasks: Equivalence testing (TOST) and null-result wording guard (MG-708)

**Input**: specs/708-mg-708-equivalence-testing-tost-and-null-result-wording/
**Tests**: requested (governance.r6_stats_tost, governance.r6_null_wording)

## Phase 1: Setup

- [X] T001 Register governance.r6_stats_tost and governance.r6_null_wording in tests/governance/CMakeLists.txt (python -I, --evidence .autonomy/evidence/MG-708/tost-selftest.json and wording-selftest.json, PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 600)
- [X] T002 Add `margin <number>` to the null branch of every contrast entry in tests/r6/runner/fixtures/entries.md so planted roots keep freezing

## Phase 2: Foundational

- [X] T003 Add `Entry.margin` (first positive number within 12 characters after `margin` in `Back to the paper if null`) and the freeze refusal for a new contrast entry whose null branch is not `n/a`/`not applicable` and has no margin to scripts/experiments/freeze.py

## Phase 3: User Story 1 - equivalence against the margin (P1)

- [X] T004 [US1] Add `hl_exact_interval`, `tost_paired`, `tost_proportions`, `tost_paired_proportions`, `tost_correlation` and `equivalence_outcome` (labels `difference`, `equivalent within +/-m`, `difference but within margin`, `inconclusive`; margin must be > 0) to scripts/experiments/stats.py
- [X] T005 [US1] Write tests/r6/stats/test_tost.py: Wilcoxon TOST p and HL limits against brute-force enumeration, Fisher z against statistics.NormalDist, Newcombe 90%/95% limits against hand formulas, the four labels from planted inputs, edge cases

## Phase 4: User Story 2 - wording guard (P1)

- [X] T006 [US2] Add `wording_problems(text)` to scripts/experiments/run_experiment.py (paragraph scope; quoted `Back to the paper: "` lines exempt; case-insensitive word-boundary phrases; `significant` needs `adjusted p` and a `Cxx-Rn` id; null needs a numeric margin or `margin: not declared` and `MDE`); render `Equivalence margin` and `Equivalence` lines in render_md; record a guard failure of its own output in deviations
- [X] T007 [US2] Add the `wording [PATH ...]` command to scripts/experiments/evidence.py (exit 0 clean, 5 violations, 3 unreadable)
- [X] T008 [US2] Write tests/r6/stats/test_null_wording.py: planted "no effect" + inconclusive fails and corrected passes; unadjusted significant, null without margin, null without MDE fail; runner dry run of a planted null entry passes and names margin and MDE; evidence.py wording exit codes

## Phase 5: User Story 3 - margins before the run (P2)

- [X] T009 [US3] In tests/r6/stats/test_null_wording.py: a planted new contrast entry without a margin is refused at freeze (exit 7); with `margin 0.2` it is accepted

## Phase 6: Polish

- [X] T010 Document TOST and the guard in scripts/experiments/README.md; run governance.r6_stats_tost, governance.r6_null_wording, governance.r6_runner*, governance.r6_multiplicity_*, governance.r6_stats_*

## Dependencies

T002, T003 before T008/T009; T004 before T005; T006 before T007/T008. MVP: Phases 1-4.

## Constraints (from analyze)

- run_experiment.py and evidence.py stay free of statistics imports (governance.r6_runner_raw_p_only); the guard in T006
  is pure text. freeze.py (T003) parses the margin with a regex and calls no new statistics function.
- Analyze 2026-12-06: 8/8 FR and 5/5 SC covered; 0 critical, 0 high; 1 low (this constraint note).

## Phase 7: Convergence

- [X] T011 Exercise render_md with an `equivalence` block (from stats.tost_paired) in tests/r6/stats/test_null_wording.py: the `- Equivalence:` line carries the outcome, the 90% interval and the TOST p, and the text passes the guard per FR-006 (partial)
