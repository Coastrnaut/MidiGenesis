# Converge record: MG-3000 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> main.cpp:3861 -> main.cpp:1084 (`context`, only without --all) ->
src/analysis/song_context.cpp:41 (`songContext`) and `songContextToJson`.

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 role accents and coverage by bars where the role starts a note | song_context.cpp role loop | analysis.song_context_accents (tier_gate) | met |
| FR-002 accent = velocity >= track median + 10, stated as a convention | song_context.cpp median, `convention` text | analysis.song_context_accents | met |
| FR-003 local key per section / 8-bar stretch, unknown with reason, gaps "no section" | song_context.cpp `readKey`, stretches | analysis.song_context_keys (tier_gate) | met |
| FR-004 key coverage | song_context.cpp `known` | analysis.song_context_keys | met |
| FR-005 metre runs and coverage | song_context.cpp metre loop | analysis.song_context_metres (tier_gate) | met |
| FR-006 in analyze, not in --all | main.cpp:1084 | cli.analyze_context (tier_gate) | met |
| FR-007 metrics and existing output unchanged | additive key only | cli.analyze_all_metrics, core.metrics_identity_w1, cli.r6_studio_analyze_seeds (green) | met |
| FR-008 four planted wrong reports rejected | song_context_check.cpp `planted` | analysis.song_context_planted (tier_gate) | met |
| FR-009 offline | no provider or network code in song_context.cpp | (by reading) | met |
| FR-010 song length rule | song_context.cpp first lines | analysis.song_context_accents (held note, no notes) | met |

```
PATH   command: midigenesis analyze song.mgproj (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  an 8-bar plan in C major, intro and verse, a pad with one note in bar 3
SEES   exit 0; context.bars 8; keys[0].key "C major", keys[1].firstBar 5, keyCoverage 1.0; roles[2] {pad, barsCovered 1, coverage 0.125}; metres[0].bars 8
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze --all shows no context key
TEST   cli.analyze_context (gate tier), runs the binary
```
Planted fault: planted-mg3000-held-or-absent-bars-covered.patch.
