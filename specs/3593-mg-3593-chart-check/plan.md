# Implementation Plan: chart_check (MG-3593, design v2 F1)

**Branch**: `feat/mg-3593-chart-check` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free check in mg_core reads MG Chart text, expands it with the existing timing rules and returns every located
finding with a stable code, severity and phase. MCP `chart.check` and `studio chart check` both return the JSON made by
the same core function, so the two surfaces cannot differ. `studio chart check-corpus` runs it over the MG-3574 manifests.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang) | **Dependencies**: none new | **Storage**: none (reads text; writes only
`--out`) | **Testing**: mg_core_tests programs registered in tests/mgl/CMakeLists.txt | **Target**: Windows x64 primary,
Linux and macOS development | **Constraints**: mg_core stays Qt-free and network-free; builder wording and rebuilt music
unchanged (parity tests of MG-3570..3574 untouched).

## Constitution Check

- Qt-free core: chart_check.cpp and chart_codes.cpp live in src/mgl (mg_core) and use only core Json. PASS.
- Offline, no provider, no mutation: the check reads text only; the MCP tool is ReadOnly with capability `mgl.read`. PASS.
- Holdout: the studio commands pass every path through `analysis::corpus::holdoutGuard`. PASS.
- MCP tool budget: no role list changes (composer swap is a later commit). PASS.

## Design

1. **Diagnostic fields** (include/midigenesis/mgl/chart.h): `code`, `severity` (enum Severity {Error, Warning, Note}),
   `phase` (enum Phase {Read, Expand, Check}). The reader's `say()` and the expansion's `say()`/`remark()` call one
   classifier, `classifyDiagnostic(message, phase)` in src/mgl/chart_codes.cpp: an ordered table of the builder's fixed
   wordings (prefix or substring) to code and severity. Unknown wording falls back to `chart.read.other` (error) or
   `chart.expand.other` (warning) so nothing is silently dropped. Messages are not changed.
2. **Check** (include/midigenesis/mgl/chart_check.h, src/mgl/chart_check.cpp): `checkChart(text, dialect, options)` reads,
   records a fatal reading as `chart.fatal`, expands (an expansion stop becomes its error code, phase expand), copies
   the diagnostics as findings, then runs the lane hook. Rules version `kCheckRules = "mgchart-check/1"`.
3. **Lane hook** (FR-004): `LaneManifest {version, kitRevision, lanes: [LaneCapability {lane, low?, high?,
   articulations?}]}` passed by pointer in `CheckOptions`. With a manifest, built notes outside a known range give
   `chart.lane.out_of_range` (phase check, error, located at the written event's line through the event id); voices not
   in a known articulation list give `chart.lane.articulation`. Missing manifest or unknown capability: `range =
   "unassessed"`. MG-3591 supplies the manifest from the lane wiring; this slice only fixes the contract and tests it
   with a synthetic manifest.
4. **JSON** (`checkJson`): schema `mg.chart.check/1`; rules, timing, dialect, accepted, counts, range, findings (first 500)
   with `findings_total`, summary. Both surfaces return exactly this object.
5. **Corpus** (`checkCorpusRow`, `checkCorpusTableText`): per manifest row, check raw reply and effective source
   separately; totals per dialect, all, `raw_from=source`, industrial 001-014.
6. **MCP**: `chart.check` in src/mcp/tools/mgl_tools.cpp (`registerMglTools`), input `{source, dialect}`, ReadOnly.
   The MCP tools/list golden (tests/fixtures/mcp/interop/tools.catalog.txt) is regenerated through
   `cmake/goldens_update.cmake` class mcp in the same commit, and any census golden the registration changes.
7. **Studio**: `chart check` and `chart check-corpus` rows in src/cli/studio/studio_chart.cpp with catalog entries.

## Tests

- `core.chart_check` (tests/mgl/chart_check_check.cpp): codes on the fixtures; planted pairs: 10 seeds per dialect over
  the two committed fixtures (no new fixture tree), each planting one fault kind (unreadable note, unknown drum, unknown
  lane, hits against notes, unknown pattern, missing END OF SONG) at a known line; located recall 20/20, no new error on
  any other line beyond the fault's own consequences, the three funk variants raise no new error; the lane hook with a
  synthetic manifest; parity unchanged.
- `mcp.chart_check` (same program): the MCP tool's structured output equals `checkJson` for every planted copy and
  both fixtures; bad dialect and empty source are typed errors.
- Optional local mode of the same program: given manifests, it picks 10 songs per dialect by the fixed seed, plants and
  scores on the delivered corpus (run by hand; results go to C:/GIT/MidiGenesis-tmp/f1-corpus/).

## Project Structure

```text
include/midigenesis/mgl/chart.h          Diagnostic gains code, severity, phase
include/midigenesis/mgl/chart_check.h    new
src/mgl/chart_codes.cpp                  new: classifier table
src/mgl/chart_check.cpp                  new: check, lane hook, JSON, corpus rows
src/mgl/chart_reader.cpp, chart_expand.cpp  say()/remark() classify
src/mcp/tools/mgl_tools.cpp              chart.check
src/cli/studio/studio_chart.cpp          chart check, chart check-corpus
tests/mgl/chart_check_check.cpp, tests/mgl/CMakeLists.txt
```
