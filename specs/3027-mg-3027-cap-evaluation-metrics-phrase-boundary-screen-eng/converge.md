# Converge record: MG-3027 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built; every FR
and SC is reached from `midigenesis analyze` and covered by gate-tier tests; checklist boxes left for an independent reader.

Entry point chain: `midigenesis analyze FILE` -> main.cpp:3861 -> main.cpp:1085 (`phrases`, only without --all) ->
src/analysis/phrase_boundaries.cpp:30 (`phraseBoundaryReport`: `detail::melodyPhrases`, `boundaryCadenceLabels`).

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 phrases of the metric's melody line by its rest rule | phrase_boundaries.cpp:30-50 (`detail::melodyPhrases`) | analysis.phrase_boundaries_rests (tier_gate) | met |
| FR-002 start/end bar:beat, quarters, rest before | phrase_boundaries.cpp phrase rows, `barBeat` | analysis.phrase_boundaries_rests | met |
| FR-003 durations equal phraseLengths | same rule | analysis.phrase_boundaries_rests (compares with `phraseLengths`) | met |
| FR-004 every section end with kind, label, join rest/no_rest/song_end/none | phrase_boundaries.cpp boundary loop | analysis.phrase_boundaries_cadence (tier_gate) | met |
| FR-005 none/unknown no cadence boundary | `closesOrOpens` | analysis.phrase_boundaries_cadence | met |
| FR-006 read-only; --all unchanged | main.cpp:1085 | cli.analyze_phrases, cli.analyze_all_metrics | met |
| FR-007 three planted wrong reports rejected | phrase_boundaries_check.cpp `planted` | analysis.phrase_boundaries_planted (tier_gate) | met |
| SC-001..SC-004 | as above | | met |

```
PATH   command: midigenesis analyze song.mgproj (from tests/cli/fixtures/g15-analysis-reports.mgl)
INPUT  a lead playing its hook without rests through intro and verse
SEES   exit 0; phrases.source lead; phrases[0] {start 1:1, quarters 32.0}; boundaries[0].bar 5; boundaries[1].join song_end
STORED nothing (project SHA-256 unchanged)
KILL   not applicable
NOT    analyze --all shows no phrases key
TEST   cli.analyze_phrases (gate tier), runs the binary
```
Planted fault: planted-mg3027-duration-to-last-onset.patch.
