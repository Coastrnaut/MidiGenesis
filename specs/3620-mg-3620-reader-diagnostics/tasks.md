# MG-3620 tasks

- [x] T001 Record the MIDI golden of every repository chart fixture from the unchanged build.
- [x] T002 Implement readerDiagnostics and the merge in chart check (FR-1..FR-9).
- [x] T003 Print the findings in midi-export with the severity line format (FR-8).
- [x] T004 Add fire and no-fire fixtures, the golden test and update the check rules version in tests.
- [x] T005 Build the needed targets, run core.chart_diagnose, cli.chart_diagnostics and core.chart_check (owner speed rule, 2026-12-16: no wider suites); count the 200 funk charts locally.
- [x] T006 Step 2: CHART 3 in the reader and expansion (FR-11..FR-19).
- [x] T007 Step 2: version-3 fixtures with version-1 twins; MIDI golden and the 200-chart local golden unchanged.
- [x] T008 F13: core.chart_lossless (FR-20..FR-23), the edge-note fix, the incompatible-reader refusal; local sweep over the 200 installed charts.
- [x] T009 F13 parked: 001 parent chains and linked returns wait on F12 (divergence note in spec.md). Still parked on cand/f-programme (2026-12-16): F12 (MG-3619) supplies the parent-digest receipts, but the proposal selector is not part of it and the 001 chains are private installed charts, so this is not a small change.

Tick review 2026-12-18: T009 is met through amendments/001.md (proposal selector and the 001-shaped dev chains,
A001-A004 done; MG-3619 has passed). core.chart_proposal passed again on fix/pregate-ticks (run of 2026-12-18,
2081 of 2081 passed, MidiGenesis-tmp/f-programme/pregate-ticks-ctest-20261218.log), with core.chart_identity,
core.chart_protection and core.chart_lossless.
