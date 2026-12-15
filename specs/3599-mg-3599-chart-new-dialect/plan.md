# Implementation Plan: declared chords in a new MG Chart dialect version (MG-3599, design v2 F4)

**Branch**: `feat/mg-3599-f4-spec` | **Date**: 2026-12-15 | **Spec**: [spec.md](spec.md)
**Status**: plan only. Nothing is built until the lead schedules MG-3599; the build starts from a main that contains F2
and F3 (MG-3596, MG-3597), which changed the reader's neighbours last.

## Summary

Version 2 of both MG Chart dialects adds a song-header line `CHART 2` and section lines `CHORDS <bars> <chord>`. The
reader records the version and the declared chords; expansion ignores them (no notes, no timing change); the score gets
the declared chord list; the F1 check adds located errors for bad chord lines and one chord-fit note per section and
bass lane. Version 1 is untouched: every version-1 path keeps its bytes, and the version-2 code runs only when the
reader has seen `CHART 2`.

## Technical Context

C++20, mg_core only (Qt-free, offline), no new library, studio command or MCP tool. Chord names are read by the existing
`theory::parseChordSymbol`; the strong-beat rule is the one in `src/analysis/metric_song.cpp` (`strongBeat`), applied to
the written bar and step. Tests run through `mg_core_tests` like the other chart tests (tests/mgl).

## Seams (where version 2 touches existing code)

| Seam | File and place | Change for version 2 | Version-1 guard |
|---|---|---|---|
| Reader document | include/midigenesis/mgl/chart.h `ChartDocument`, `Section` | add `version` (1 or 2) and per-section declared chords (bars, step, symbol, pitch classes, bass, line) | defaults 1 and empty; no other field changes |
| Reader head words | src/mgl/chart_reader.cpp `Reader::line` (head lists at about 518-519) | `CHART` is a head word only before the first PAT/SECTION; it sets the version | for version 1 the head lists are not changed; a `CHART` line keeps today's "line outside a PAT or SECTION" problem |
| Reader section lines | src/mgl/chart_reader.cpp `Reader::sectionLine` (about 1045) | `CHORDS` read before the place branch, only when version is 2 | version 1 still sends `CHORDS` to the place branch, same wording |
| Codes | src/mgl/chart_codes.cpp `classifyDiagnostic` | new codes `chart.version.unknown`, `chart.version.position`, `chart.chords.symbol`, `chart.chords.bars`, `chart.chords.overlap` (error, phase read) | existing wordings map exactly as before |
| Expansion | src/mgl/chart_expand.cpp `expandChart` | none: chords make no notes; `kTimingRules` stays `mgchart-timing/1` | proven by SC-002 |
| Score conversion | src/mgl/chart_smf.cpp `toComposition` | version 2 fills `Composition::chords` from the declared chords (estimated false) | version 1 leaves `chords` empty, as now |
| MIDI writer | src/mgl/chart_smf.cpp `writeSmf` | none (no chord data in the file) | unchanged |
| Chart project | src/workspace/chart_project.cpp `chartEnvelope`, keys in include/midigenesis/workspace/chart_project.h | new metadata key `mgchart.version` written only when 2 | version-1 metadata and content hashes unchanged |
| F1 check | src/mgl/chart_check.cpp `checkChart`, `checkJson` | chord-fit note `chart.check.chord_fit` (severity note, phase check) per section and bass lane; summary fields for version 2 only | version-1 JSON gets no new field |
| F1 corpus | src/mgl/chart_check.cpp `runCheckCorpus`, src/mgl/chart_corpus.cpp | none: the corpus is version 1 | SC-005 rerun |
| F5 format preview | src/mgl/chart_format.cpp line walk (about 150-165) and the expansion-equality proof | version and `CHORDS` lines are skipped by every rule; the proof also compares chord lists | no rule changes for version 1 |
| F8 refresh and export | src/workspace/chart_refresh.cpp `refreshImpl` (reads `kDialectKey`, `kTimingKey` at about 203-205) | read `mgchart.version`; compare the score's chord list with the declared one; refuse with `chart.refresh.chords` naming the first difference; canonical export writes `CHART 2` and the `CHORDS` lines | absent key means version 1, the current path |
| F3 patch | src/orchestration/chart_patch.cpp `blocksOf` head lists (about 59-60), whole-score diff at Apply | `CHART` counts as a song-header line (outside every block); chord changes inside a SECTION block are listed as effects and scoped by the time range | version-1 block spans unchanged |
| F2 repair | src/orchestration/chart_repair.cpp | nothing new: it sends errors only, so chord-fit notes are never sent; FR-006 errors are | unchanged |
| F6 analysis | src/analysis/chart_analysis.cpp `analyzeChart` | with declared chords the chord metrics are measured from `Composition::chords`; output adds `chord_source: declared` for version 2 | version-1 output keeps its bytes (no new field) |
| Studio and MCP | src/cli/studio/studio_chart.cpp, src/mcp/tools/mgl_tools.cpp | no new command or tool; output schemas gain optional version-2 fields | generated catalogs regenerate only if a schema text changes |

## Regression set (must stay byte-identical, no expected file edited)

- Fixtures: tests/fixtures/chart/industrial-035.mgchart, funk-002.mgchart, expected.tsv (delivered MIDI SHA-256);
  tests/fixtures/ai_verbs/industrial-small.mgchart, funk-small.mgchart; the chart texts in
  tests/fixtures/proof_d/cases/*/case.json.
- Tests (tests/mgl/CMakeLists.txt): core.chart_reader, core.chart_expand, core.chart_parity, core.chart_project,
  core.chart_corpus, core.chart_check, mcp.chart_check, core.chart_format, mcp.chart_format_preview,
  cli.studio.chart_format, core.chart_patch, core.chart_repair, core.chart_repair_loop, mcp.chart_patch,
  cli.studio.chart_patch, core.chart_trace, core.chart_refresh, mcp.chart_from_score, cli.studio.chart_from_score,
  mgl.chart_analysis, cli.studio.chart_analyze, mgl.chart_analysis_planted_corpus.
- Development reruns (not registered): the 400-song corpus tables in C:/GIT/MidiGenesis-tmp/f1-corpus, f5-corpus,
  f6-corpus and f8-corpus, compared apart from their timing columns.

## Constitution Check

- Qt-free core and offline: pass (mg_core only, no provider).
- Historical records: pass (version 1 frozen; no fixture hash or golden changes; new behaviour has a new version).
- Proportionate verification: pass (targeted tests per FR/SC plus the corpus reruns as development runs).
- No harmony gate, no quality claim: pass (chord fit is a note).

## Project Structure

```text
specs/3599-mg-3599-chart-new-dialect/
├── spec.md
├── plan.md
├── tasks.md
└── checklists/requirements.md
```

Source and tests: the files in the seam table; new tests go in tests/mgl (one new test program `chart_chords_check`,
fixtures built in test code from the two committed fixtures, no new fixture tree).

## Complexity Tracking

None. Effort estimate from the design: 8-12 agent-hours; split by cycle-time rule 7 if over 3 h per task group.
