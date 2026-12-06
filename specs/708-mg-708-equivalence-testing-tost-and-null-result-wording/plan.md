# Implementation Plan: Equivalence testing (TOST) and null-result wording guard

**Branch**: `feat/mg-708-722-stats-validity` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/708-mg-708-equivalence-testing-tost-and-null-result-wording/spec.md (MG-708, R6-122)

## Summary

`scripts/experiments/stats.py` gains an "Equivalence (TOST)" section: `hl_exact_interval(diffs, level)` (Walsh-average
order statistics with the exact signed-rank critical value), `tost_paired(diffs, margin)` (Wilcoxon one-sided tests on
d + m and d - m via the existing `wilcoxon_signed_rank`), `tost_proportions(k1, n1, k2, n2, margin)` and
`tost_paired_proportions(a, b, c, d, margin)` (MG-710 Newcombe intervals at 90% and 95%), `tost_correlation(r, n,
margin, kind)` (Fisher z) and `equivalence_outcome(different, equivalent, margin)`. `freeze.py` parses the margin of
an entry (`Entry.margin`) and refuses a new contrast entry whose null branch names none. `run_experiment.py` gains the
pure-text guard `wording_problems(text)` and renders the margin (or `margin: not declared`) and an equivalence block;
the runner records a guard failure of its own result.md as a deviation (never silently). `evidence.py wording [PATH
...]` scans result.md files (exit 5 on a violation). Planted runner fixtures gain margins. Tests
`tests/r6/stats/test_tost.py` (governance.r6_stats_tost) and `tests/r6/stats/test_null_wording.py`
(governance.r6_null_wording).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake for ctest registration
**Primary Dependencies**: stats.py (wilcoxon_signed_rank, wilson, MG-710 Newcombe functions), freeze.py (Entry),
run_experiment.py (render_md), evidence.py (CLI)
**Storage**: none new (evidence files of the two tests)
**Testing**: governance.r6_stats_tost, governance.r6_null_wording; runner and multiplicity tests stay green
**Target Platform**: Windows x64, Python 3.10+
**Project Type**: experiment statistics and pipeline scripts
**Performance Goals**: each test under 120 s
**Constraints**: offline; runner still imports no statistics; freeze.py uses stats only for the power gate
**Depends on**: MG-710 (`risk_difference`, `paired_risk_difference` at level 0.90/0.95) and MG-709 (claim-reason
family ids `Cxx-Rn` named next to an adjusted p), both in this group branch
**Scale/Scope**: about 8 functions, 2 test files, fixture margins

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments Python exception; ctest registration |
| II Offline deterministic | PASS | exact enumeration and closed forms; no randomness in TOST |
| III Modular | PASS | TOST in the one statistics package; guard is pure text in the runner |
| V Test-first | PASS | brute-force and planted result files |
| VI Honest quality | PASS | four labels; nulls name margin and MDE; overclaiming phrases refused |
| VII Provenance | PASS | margin frozen in the entry before the run |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/stats.py           (+ hl_exact_interval, tost_paired, tost_proportions, tost_paired_proportions,
                                          tost_correlation, equivalence_outcome)
scripts/experiments/freeze.py          (+ Entry.margin, margin refusal for new contrast entries)
scripts/experiments/run_experiment.py  (+ wording_problems, margin and equivalence rendering)
scripts/experiments/evidence.py        (+ `wording` command)
scripts/experiments/README.md
tests/r6/runner/fixtures/entries.md    (null branches name margins)
tests/r6/stats/test_tost.py, tests/r6/stats/test_null_wording.py (new)
tests/governance/CMakeLists.txt        (2 tests)
```

## Complexity Tracking

None.
