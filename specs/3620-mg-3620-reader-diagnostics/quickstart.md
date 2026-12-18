# Quickstart: MG-3620

Build Release (agent preset), then run the feature's tests:

```text
ctest --preset agent-ninja-release -R "^(core\.chart_diagnose|cli\.chart_diagnostics|core\.chart_check|core\.chart_lossless|core\.chart_proposal)$"
```

- `core.chart_diagnose`: each fire fixture in tests/fixtures/chart_diag/ gives exactly its code at its line, each clean
  fixture none (expected.tsv, SC-1); the CHART 3 fixtures under v3/ against their version-1 twins (SC-5).
- `cli.chart_diagnostics`: midi-export writes the bytes of chart_diag/midi-golden.tsv for every repository chart fixture
  and prints the expected `<severity> <code>: line N:` lines (SC-2, FR-8).
- `core.chart_lossless`: the F13 sweep over every repository chart fixture (SC-6); with `cli.chart_diagnostics` it keeps
  the repository MIDI golden (SC-7).
- `core.chart_proposal`: the selector's four reasons and the linked-returns case (SC-8), the two dev chains and the
  cross-chain refusal (SC-9), and identical selection bytes on a second run (SC-10) (amendment 001).

Local only, never committed: the counts over the 200 installed funk charts (SC-3) and their byte-identical export before
and after step 2 and in the F13 sweep (SC-4, SC-6, SC-7) are run by hand; only counts and the aggregate hash are recorded.

By hand, on a fire fixture:

```text
midigenesis_ws studio chart check tests/fixtures/chart_diag/funk.control_outside.fire.mgchart --dialect funk --json
midigenesis midi-export tests/fixtures/chart_diag/funk.control_outside.fire.mgchart --dialect funk --out out.mid
```

The first prints a `chart.control.outside` finding at line 8; the second prints the same as a `warning` line on
standard error and still writes the MIDI (exit 0).
