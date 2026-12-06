# Contract: TOST and wording guard

stats.py (alpha 0.05; intervals 90% for equivalence, 95% for difference):
- `hl_exact_interval(diffs, level=0.90) -> (low, high)` (infinite limits when n is too small)
- `tost_paired(diffs, margin)`; `tost_proportions(k1, n1, k2, n2, margin)`; `tost_paired_proportions(a, b, c, d,
  margin)`; `tost_correlation(r, n, margin, kind="pearson"|"spearman")` -> TOST result
- `equivalence_outcome(different, equivalent, margin) -> label`

freeze.py: `Entry.margin`; `write()` refuses (exit 7) a new contrast entry whose null branch is not `n/a`/`not
applicable` and has no margin.

run_experiment.py: `wording_problems(text) -> [(line, rule, text)]`; result.md names `Equivalence margin: +/-m` (or
`margin: not declared`) and the MDE for a null outcome and renders `Equivalence: <label> (...)` from
`result["equivalence"]`; a guard failure of its own output is recorded in deviations.md.

evidence.py: `wording [PATH ...] [--root DIR]` scans PATHs or every result.md under the results folder; prints each
violation `file:line: rule: text`; exit 0 clean, 5 violations, 3 unreadable path.
