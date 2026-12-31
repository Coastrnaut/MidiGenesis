# Converge MG-4576

Date: 2026-12-31 · Code read: main 8bac560fe5 · By reading, by the author of the notes in research.md R6, not by an independent reader. Nothing was run.
Test numbers: gate 37, run 20261231T091106Z on 68740bde79 (closeout copy evidence-backup-g37/test-product.log).
Outcome: no gap found. Read independently on 2026-12-31, row by row, no gap: C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, part 4, sha256 70e3f89516.

Ways in: `midigenesis chart lint FILE --dialect ... [--keymap MAP [--kit KIT]] [--json]` (src/cli/chart_identity_cli.cpp:42) and `midigenesis midi-export`
for a chart (src/cli/main.cpp:3324 `cmdChartMidiExport`, options checked at :2915-2921, lines printed from :3043). Both call `checkRanges` and
`rangeLines` in src/analysis/lane_ranges.cpp. The judge reads the same list (src/analysis/factory_judge.cpp:6).

| Requirement | Test, all Passed in gate 37 | Gap |
|---|---|---|
| FR-001, SC-001, SC-002: note, lane, side, bar | analysis.mg4576.instrument_range (5484), cli.mg4576.range_before_render (3968) | none |
| FR-002, SC-003: one list with the judge | analysis.mg4576.instrument_range (5484) | none |
| FR-003, FR-008, SC-005: silent and untested keys | analysis.mg4576.kit_keys (5486) | none |
| FR-004, FR-011, FR-014: what wasn't checked, order of the lines, silent export | cli.mg4576.range_before_render (3968); help at src/cli/main.cpp:325; docs/mgl/chart.md:375 | none |
| FR-005: only sounding notes, bar of the written step | analysis.mg4576.sounding_only (5485) | none |
| FR-006, SC-004: verdicts, records and songs as before | cli.mg4576.range_before_render (3968) | none |
| FR-007: JSON | cli.mg4576.range_before_render (3968) | none |
| FR-009, SC-006: lane by code, name or number | analysis.mg4576.keymap_lanes (5487) | none |
| FR-010: the kit and the dialect of the map | analysis.mg4576.keymap_kit (5488) | none |
| FR-012: without CHART 4 and MG-4575 | by reading: the check takes the built song only | none |
| FR-013: severity, not the prefix, says what is an error | docs/mgl/chart.md:357; research.md R6 | none |

Not covered, by the spec's own scope: the MCP tools `chart.check` and `chart.export_midi` give no such warning. A person who works through MCP
isn't told of a note out of range before the render.
