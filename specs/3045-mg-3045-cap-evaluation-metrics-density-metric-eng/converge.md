# Converge record: MG-3045 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> src/cli/main.cpp:3861 (`cmdAnalyze`) -> main.cpp:1080 (`density`, only
without --all, only with a part) -> src/analysis/density_report.cpp:44 (`densityReport`) and `densityReportToJson`.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 report named density, not with --all, metrics unchanged | main.cpp:1080 | cli.analyze_density, analysis.density_report_parts (tier_gate) | met |
| FR-002 per part: notes, per bar, sounding beats (union), share | density_report.cpp:51-62 | analysis.density_report_parts (tier_gate) | met |
| FR-003 per section in stored order, the same four values over all parts | density_report.cpp:63-79 | analysis.density_report_sections (tier_gate) | met |
| FR-004 one rule for bar count and end (Clarifications 2026-12-24), beats, 4 decimals | density_report.cpp:46-49, `num4` | analysis.density_report_parts/sections | met |
| FR-005 two planted wrong reports rejected | density_report_check.cpp `planted` | analysis.density_report_planted (tier_gate) | met |
| SC-001 / SC-002 / SC-003 | as above; SC-003 by cli.analyze_all_metrics, cli.r6_studio_analyze_seeds, core.metrics_identity_w1 (green, test-a5.log) | | met |

```
PATH   command: midigenesis analyze song.mgproj (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  a plan with a lead in quarters, a bass and a pad with one quarter note
SEES   exit 0; density.parts[2] {notes 1, sounding_beats 1.0}; parts[0] {notes_per_bar 4.0, sounding_share 1.0}; sections[0].section Intro
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze --all shows no density key
TEST   cli.analyze_density (gate tier), runs the binary
```
Planted fault: planted-mg3045-time-as-sum-of-lengths.patch (overlapping notes counted twice).
