# Converge record: MG-3041 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE --by-role` -> main.cpp:3861 -> main.cpp:1087 (`byRole`, only with the flag) ->
src/analysis/role_metrics.cpp:45 (`roleMetricsJson`) -> :27 (`roleOnlySongs`) and :9 (`listedMetricValues`, also used by
`--all` at main.cpp:1031 so the two cannot disagree).

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 opt-in --by-role; without it no byte changes | main.cpp option table, :1087 | cli.analyze_by_role (tier_gate); cli.analyze_all_metrics, cli.r6_studio_analyze_seeds (green) | met |
| FR-002 each role once in TrackRole order with part names | role_metrics.cpp:27 | analysis.role_metrics_split (tier_gate) | met |
| FR-003 every registered metric per role, default rules | role_metrics.cpp:45 | analysis.role_metrics_split/equal | met |
| FR-004 entry equals --all on a role-only file | `listedMetricValues` shared with --all | analysis.role_metrics_equal (tier_gate) | met |
| FR-005 not fed to CHART, ranges, scores, gates | output key only | (by reading) | met |
| FR-006 three planted wrong reports rejected | role_metrics_check.cpp `planted` | analysis.role_metrics_planted (tier_gate) | met |
| SC-001..SC-004 | as above | | met |

```
PATH   command: midigenesis analyze song.mgproj --by-role (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  a plan with lead, bass and pad parts
SEES   exit 0; byRole has 3 entries (bass, lead, pad; pad parts [BELL]); each lists metricCount metrics, equal to analyze --all's metricCount
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze without --by-role and analyze --all show no byRole
TEST   cli.analyze_by_role (gate tier), runs the binary
```
Planted fault: planted-mg3041-role-song-keeps-every-part.patch. Note: the docs paragraph of T010 is in docs/cli/README.md.

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, SC-004 | src/cli/main.cpp option | cli.analyze_by_role (t1.log:111), cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211) |
| FR-002, FR-003, SC-001 | role_metrics.cpp | analysis.role_metrics_split (t1.log:147) |
| FR-004, SC-002 | role_metrics.cpp: listedMetricValues; every entry of lead, drums and bass | analysis.role_metrics_equal (t1.log:161) |
| FR-006, SC-003 | role_metrics_check.cpp planted | analysis.role_metrics_planted (t1.log:173) |
| FR-005 | output key only | (by reading) |
