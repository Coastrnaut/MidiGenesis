# Quickstart: MG-3620

Build Release (agent preset), then run the feature's tests:

```text
ctest --preset agent-ninja-release -R "^(core\.chart_diagnose|cli\.chart_diagnostics|core\.chart_check|core\.chart_lossless|core\.chart_proposal)$"
```

- `core.chart_diagnose`: each fire fixture in tests/fixtures/chart_diag/ gives exactly its code at its line, each clean
  fixture none (expected.tsv, SC-1); the CHART 3 fixtures under v3/ against their version-1 twins (SC-5).
- `cli.chart_diagnostics`: midi-export writes the bytes of chart_diag/midi-golden.tsv for every repository chart fixture
  and prints the expected `<severity> <code>: line N:` lines (SC-2, FR-8).
- `core.chart_lossless`: the F13 sweep (SC-6); `core.chart_proposal`: the selector and the dev chains (amendment 001).

By hand, on a fire fixture:

```text
midigenesis_ws studio chart check tests/fixtures/chart_diag/funk.control_outside.fire.mgchart --dialect funk --json
midigenesis midi-export tests/fixtures/chart_diag/funk.control_outside.fire.mgchart --dialect funk --out out.mid
```

The first prints a `chart.control.outside` finding at line 8; the second prints the same as a `warning` line on
standard error and still writes the MIDI (exit 0).
