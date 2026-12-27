# Converge record: MG-3043 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; all FR/SC
reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> src/cli/main.cpp:3861 (`cmdAnalyze`) -> main.cpp:1078 (`coverage`, only
without --all, only when the song has a part) -> src/analysis/coverage_report.cpp:14 (`coverageReport`) and its JSON writer.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 report in normal output, none without parts, not with --all, metrics unchanged | main.cpp:1078; coverage_report.cpp `coverageReportToJson` about text | cli.analyze_coverage (tier_gate); analysis.coverage_report_states (tier_gate); cli.analyze_all_metrics, core.metrics_identity_w1 green | met |
| FR-002 bars sounded per part, song bars, playing/stray/silent | coverage_report.cpp:14-35 | analysis.coverage_report_states (tier_gate) | met |
| FR-003 playing count, total, full; role line by best part | coverage_report.cpp:36-48 | analysis.coverage_report_states (tier_gate) | met |
| FR-004 planted wrong report rejected | tests/analysis/coverage_report_check.cpp `planted` | analysis.coverage_report_planted (tier_gate) | met |
| SC-001 four planted cases | `states` | analysis.coverage_report_states | met |
| SC-002 planted report rejected | `planted` | analysis.coverage_report_planted | met |
| SC-003 full listing and metric values byte-identical | main.cpp guard `!all` | cli.analyze_all_metrics, core.metrics_identity_w1, cli.r6_studio_analyze_seeds (green, log group-logs/g15/test-a5.log) | met |

User-path acceptance (template a-r07):
```
PATH   command: midigenesis analyze song.mgproj (song compiled from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  a plan whose pad BELL has one note in bar 3 of 8 bars
SEES   exit 0; coverage.parts[2] {part BELL, bars_sounded 1, state stray}; playing_parts 2; full false
STORED nothing (the project's SHA-256 is the same after the run)
KILL   not applicable: nothing is stored or paid
NOT    analyze --all shows no coverage key
TEST   cli.analyze_coverage (gate tier), runs the binary
```
Planted faults (patches in MidiGenesis-tmp/spec-handover): planted-mg3043-stray-counted-as-playing.patch (states, planted
and cli.analyze_coverage go red), planted-mg3043-report-shown-with-all.patch (the cli.analyze_* tests go red).

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, SC-003 | src/cli/main.cpp; coverage_report.cpp | cli.analyze_coverage (t1.log:93), cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211) |
| FR-002, FR-003, SC-001 | coverage_report.cpp | analysis.coverage_report_states (t1.log:120) |
| FR-004, SC-002 | coverage_report_check.cpp planted | analysis.coverage_report_planted (t1.log:119) |
