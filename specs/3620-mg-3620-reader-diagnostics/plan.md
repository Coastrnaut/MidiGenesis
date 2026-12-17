# MG-3620 implementation plan

One Qt-free pass, `readerDiagnostics`, in a new src/mgl/chart_diagnose.cpp reads the finished ChartDocument (patterns,
events, controls and the decoded lines) and returns the MG-3620 findings. It never changes the document, so reading,
expansion and SMF bytes stay as they are. `mergeReaderDiagnostics` adds the warnings after the expansion remarks and
replaces, on a line it names, the generic reader errors of FR-6 and FR-7 by one error with the new code.
`checkChart` calls the merge, so `studio chart check` and MCP `chart.check` share it. `midi-export` prints each MG-3620
finding with `diagnosticLine` (`<severity> <code>: <message>`) on standard error, and uses the MG-3620 text for its
refusal when the first error's line has one; exit codes stay as they are. The check rules constants move to
`mgchart-check/3` and `/4`.

Tests: tests/mgl/chart_diagnose_check.cpp with fire and no-fire fixtures under tests/fixtures/chart_diag/, a golden of
the exported MIDI SHA-256 of every repository `.mgchart` fixture (recorded from the build before the change), and the
existing chart, CLI and MCP suites plus the product preset.

## Step 2

The reader keeps one flag per rule, all on only when `CHART 3` was read (`ChartDocument::version >= 3`): control
places with `bar:step` (patternLine), a per-pattern carried `@` (melody), the `'` length on G and S (grid, stream),
the union grid letters and loudness tables, the funk N-bracket and mark-after-length rewrites, and `+` in number().
Expansion cuts ramps at the pattern end only for version 3. Every `version == 2` test becomes `version >= 2`.
readerDiagnostics skips the rules version 3 removes and adds chart.clear.open_end. Tests: version-3 fixtures with their
version-1 twins under tests/fixtures/chart_diag/v3/ and the unchanged MIDI golden.
