# Converge record: MG-3042 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> main.cpp:3861 -> main.cpp:1082 (`dynamics`, only without --all, only with a
part with notes) -> src/analysis/dynamics_report.cpp:29 (`dynamicsReport`) and `dynamicsReportToJson`.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 report shown, not with --all, metrics unchanged | main.cpp:1082 | cli.analyze_dynamics (tier_gate) | met |
| FR-002 swell carrier velocity/controller/both/none | dynamics_report.cpp `hasSwell`, swell line | analysis.dynamics_report_swell (tier_gate) | met |
| FR-003 run rule: 3 readings, 16 steps, bars without notes break velocity runs; CC7/CC11 at bar ends | dynamics_report.cpp:43-80 | analysis.dynamics_report_swell | met |
| FR-004 accent steps within the part's own onsets | dynamics_report.cpp onsets loop | analysis.dynamics_report_accents (tier_gate) | met |
| FR-005 within-role and cross-role levels apart | dynamics_report.cpp role loops, `levels` JSON | analysis.dynamics_report_levels (tier_gate) | met |
| FR-006 three planted wrong reports rejected | dynamics_report_check.cpp `planted` | analysis.dynamics_report_planted (tier_gate) | met |
| SC-001..SC-005 | as above; SC-005 by cli.analyze_all_metrics, core.metrics_identity_w1 | | met |

```
PATH   command: midigenesis analyze song.mgproj (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  three parts at one velocity, no controllers
SEES   exit 0; dynamics.parts[0].swell none, accent_steps 0; levels.cross_role has 3 roles, within_role is empty
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze --all shows no dynamics key
TEST   cli.analyze_dynamics (gate tier), runs the binary
```
Planted fault: planted-mg3042-controller-swell-ignored.patch.

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, SC-005 | src/cli/main.cpp | cli.analyze_dynamics (t1.log:89), cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211) |
| FR-002, FR-003, SC-001 | dynamics_report.cpp: hasSwell, controller readings by time | analysis.dynamics_report_swell (t1.log:123) |
| FR-004, SC-002 | dynamics_report.cpp: onsets | analysis.dynamics_report_accents (t1.log:126) |
| FR-005, SC-003 | dynamics_report.cpp: role loops | analysis.dynamics_report_levels (t1.log:125) |
| FR-006, SC-004 | dynamics_report_check.cpp planted | analysis.dynamics_report_planted (t1.log:129) |
