# Converge record: MG-2416 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report. Outcome: built (reports and the test tool route);
the studio display surfaces of FR-008 are the GUI split the spec names. Bars are 0-based, as MG-272 slices number them.
Placement: the opt-in limits block is a new `motifSearchReportJson(song, report, includeLimits)` in change_localization.h,
so motif_search.h/.cpp stay unchanged and the MG-687 report is byte-identical by construction (FR-007).

Entry point chain: `mg_core_tests metric_tool localize-change BEFORE AFTER ID` (tests/tools/metric_tool.cpp:452) ->
`localizeChange` src/analysis/change_localization.cpp:49 (two `localizeMetric` runs) -> `changeLocalizationJson` :174.
Limits: `motifSearchLimits` :225 and `motifSearchReportJson(song, report, true)` :242.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 changed bars and notes (added, removed, modified) | change_localization.cpp:62-124 | backlog.r8_143.ac01 (tier_gate), cli.localize_change_mg2416 | met |
| FR-002 per-bar before/after/change, ranked | :98-132 | backlog.r8_143.ac04 | met |
| FR-003 regions at the threshold, merged | :134-142 | backlog.r8_143.ac05 | met |
| FR-004 finding status stable/changed/new/gone | :144-171 | backlog.r8_143.ac06 | met |
| FR-005 opt-in limits; hit bar and tick ranges | :225-262 | backlog.r8_143.ac02, ac03 | met |
| FR-006 inputs and song-level values unchanged | read-only; ac04 compares the input JSON | backlog.r8_143.ac04 | met |
| FR-007 stored motif reports replay unchanged | default route is the MG-687 function | backlog.r8_143.ac02 | met |
| FR-008 studio surfaces | GUI split (spec Notes) | none | split |
| FR-009 errors | :52-56 (errors of localizeMetric pass through) | backlog.r8_143.ac04, cli.localize_change_mg2416 | met |
| SC-008 200 bars under 1 s | timed in ac01 | backlog.r8_143.ac01 | met |

```
PATH   command: midigenesis mgl compile (two plans), then mg_core_tests metric_tool localize-change before.mgproj after.mgproj harmony.dissonance_rate
INPUT  the second plan adds a C# D F# G# cluster in bar 6 (index 5) on the BELL part
SEES   exit 0; changedBars [5]; ranked[0] 5; one region [5,6); bar 5 added 4
STORED nothing (both projects keep their SHA-256)
KILL   not applicable
NOT    an unknown metric id exits non-zero with localization.unknown_metric
TEST   cli.localize_change_mg2416 (gate tier), runs the binaries
```
Planted faults: planted-mg2416-changed-bars-empty, -limit-block-dropped, -hit-bar-shifted-by-one, -ranking-in-bar-order,
-regions-not-merged, -findings-all-changed (patches in MidiGenesis-tmp/spec-handover).

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, SC-001, SC-008 | change_localization.cpp | backlog.r8_143.ac01 (t1.log:44) |
| FR-002, SC-003 | change_localization.cpp: ranking, unknown bars | backlog.r8_143.ac04 (t1.log:57) |
| FR-003, SC-004 | regions | backlog.r8_143.ac05 (t1.log:60) |
| FR-004, SC-005 | stable, changed, new, gone | backlog.r8_143.ac06 (t1.log:62) |
| FR-005, SC-002 | opt-in limits; caller metric_tool motif-search --limits | backlog.r8_143.ac02 (t1.log:37), backlog.r8_143.ac03 (t1.log:41), cli.localize_change_mg2416 (t1.log:153) |
| FR-006 | registry and metric values | cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211), test_localization (t3.log:11) |
| FR-007, SC-007 | stored MG-687 report re-read; localize: compare-localize.log:3, 126 outputs, 0 differences | backlog.r8_143.ac02 (t1.log:37), cli.localize_change_mg2416 (t1.log:153) |
| FR-008 | split to MG-4728; the test tool prints the reports | cli.localize_change_mg2416 (t1.log:153) |
| FR-009 | unknown metric, audio family, bad threshold | backlog.r8_143.ac04 (t1.log:57), cli.localize_change_mg2416 (t1.log:153) |

The reports reach a person only through the studio display split MG-4728; here the test tool prints them.
