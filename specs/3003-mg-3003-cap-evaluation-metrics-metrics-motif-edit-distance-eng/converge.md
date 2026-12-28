# Converge record: MG-3003 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> main.cpp:3861 -> main.cpp:1086 (`motifReference`, only without --all) ->
src/analysis/motif_reference.cpp:38 (`motifReference`) and `motifReferenceToJson`.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 reference cell bar and intro flag | motif_reference.cpp reference lines | analysis.motif_reference_reference (tier_gate) | met |
| FR-002 intro = type intro or label starting intro, before the first non-intro | `isIntro`, leading loop | analysis.motif_reference_theme (late intro not skipped) | met |
| FR-003 recut after the intro; theme = first cell after it | motif_reference.cpp `from` | analysis.motif_reference_theme | met |
| FR-004 theme bar, later cells, mean distance, exact repeats | motif_reference.cpp cell loop | analysis.motif_reference_theme | met |
| FR-005 unknown with reason, never 0 | reasons, null meanDistance | analysis.motif_reference_reference/theme | met |
| FR-006 note that the metrics still measure the opening cell | JSON `note` | analysis.motif_reference_theme | met |
| FR-007 metrics, registry, stored scores unchanged | metric_development.cpp untouched | core.metrics_identity_w1, cli.analyze_all_metrics (green) | met |
| FR-008 own part in analyze, not in --all | main.cpp:1086 | cli.analyze_motif_reference (tier_gate) | met |
| FR-009 two planted wrong reports rejected | motif_reference_check.cpp `planted` | analysis.motif_reference_planted (tier_gate) | met |
| FR-010 offline | no provider code | (by reading) | met |
| FR-011 the metric's melody line (melodyNotes, melodySource tracks), bars from 1, full cells, 4 decimals | motif_reference.cpp | analysis.motif_reference_reference | met |

```
PATH   command: midigenesis analyze song.mgproj (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  a 4-bar intro section, then a verse stating the hook
SEES   exit 0; motifReference.reference {bar 1, inIntro true}; introEndBar 5; theme {bar 5, meanDistance 0.0}; tracks [MEL]
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze --all shows no motifReference key
TEST   cli.analyze_motif_reference (gate tier), runs the binary
```
Planted fault: planted-mg3003-intro-figure-as-theme.patch.

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, FR-005 | motif_reference.cpp | analysis.motif_reference_reference (t1.log:139), analysis.motif_reference_theme (t1.log:143) |
| FR-002, FR-003, FR-004, FR-006, SC-001 | motif_reference.cpp: isIntro, recut, cell loop, note | analysis.motif_reference_theme (t1.log:143) |
| FR-007, SC-003 | metric code untouched | cli.analyze_all_metrics (t1.log:148), core.metrics_identity_w1 (t1.log:210), cli.r6_studio_analyze_seeds (t1.log:211) |
| FR-008, FR-011 | src/cli/main.cpp; --melody-track leaves the report alone | cli.analyze_motif_reference (t1.log:107), analysis.motif_reference_theme (t1.log:143) |
| FR-009, SC-002 | motif_reference_check.cpp planted | analysis.motif_reference_planted (t1.log:141) |
| FR-010 | no provider code | (by reading) |
