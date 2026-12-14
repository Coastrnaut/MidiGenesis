# Implementation Plan: MG Chart format preview (diff only)

**Branch**: `feat/mg-3594-chart-format-spec` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3594-mg-3594-chart-format-preview/spec.md` (MG-3594, reserved, not yet in
the ledger).

## Summary

A Qt-free core function `previewFormat(text, dialect)` reads the chart with the MG-3570 reader, asks F1 chart_check
(MG-3593) whether it has a blocking problem, finds the five version-1 rules (three funk variants, two whitespace
normalisations) per statement span, builds the candidate text by replacing only those byte spans, and proves each
applied change by expanding both texts (MG-3571) and comparing them under design v2 equality. Changes that fail the
proof, or whose canonical form would change a bend or a length, become proposals. The result is one
`mg.chart.format/1` object, given unchanged by `studio chart format` and the MCP read tool `chart.format_preview`.
Nothing is written anywhere.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang as in the presets)

**Primary Dependencies**: mg_core only (MG-3570 reader, MG-3571 expansion and `toComposition`, MG-3572 canonical
SMF listing, F1 chart_check diagnostics); the CLI and MCP layers that already host `studio chart ...` and the MGL tools.

**Storage**: none (no file, no workspace version is written; MCP project-id input reads the head version's kept chart
source through `chartSourceOf`, MG-3573).

**Testing**: CTest, one core check program `core.chart_format` beside `core.chart_reader` (tests/mgl), plus a CLI case
and an MCP case in their existing suites; fixtures are small inline texts in the test plus the two existing
`tests/fixtures/chart` charts.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: library function plus CLI and MCP surfaces.

**Performance Goals**: SC-006, one preview of a corpus chart in under 1 s on the record machine (two expansions plus one
per demoted change at worst; measured in the corpus test, not assumed).

**Constraints**: offline, deterministic, Qt-free core; no write effect on any surface.

**Scale/Scope**: five rules; corpus of 400 charts (MG-3574) for SC-001/002.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only, no new tool or language. |
| II Offline deterministic core | Pass: Qt-free, no network or provider; the same input gives the same JSON byte for byte. |
| III Modular, safe integrations | Pass: core function in mg_core; CLI and MCP only call it; MCP tool is read-only, no path input. |
| IV Verified MIDI correctness | Pass: equality uses the independent canonical SMF listing of MG-3572 plus event IDs; source bytes never overwritten. |
| V Test-first, evidence | Pass: tests per FR/SC listed in tasks; written before the code. |
| VI Honest claims | Pass: the preview claims only identical expansion, never musical quality. |
| VII Provenance | Pass: fixtures are our own pipeline outputs already in the repo. |

Post-design re-check: no change.

## Design decisions

1. **Equality (FR-005)**: two expansions are equal when the MG-3572 canonical listing of `writeSmf` is equal (lanes in
   order including empty ones, note ticks, pitch, velocity, controller and bend order, tempo in microseconds, metre,
   section markers) and the `toComposition` notes carry the same event IDs in the same order. Seeds and timing rules
   are the source's.
2. **Proof per change**: apply all candidate changes, expand once; if not equal, try each change alone, demote every
   failing one to `proposal` (`expansion_changed`), and re-prove the rest. Worst case is linear in the number of
   changes.
3. **Spans**: only bytes inside a statement span (`statementSpan`) change; comment lines, fences, blank lines and line
   endings are copied unchanged. Header title text is excluded from `text.inner_space`.
4. **Proposals by rule**: `funk.m_mark_after_length/1` on a bracketed chord token (the builder drops the mark) is a
   proposal `mark_ignored_by_builder`: attaching it would add a bend or fall.
5. **F1 seam**: the preview calls F1's check and uses only its diagnostic type and its blocking flag. Until MG-3593
   merges, implementation waits; this plan does not define codes beyond `chart.format.nothing` and
   `chart.format.encoding`.
6. **MCP**: tool `chart.format_preview` (read, no write class), inputs `{text, dialect}` or `{project_id}`. Role table:
   added to the composer chart binding only within the 16-tool cap after F1's binding lands; otherwise left to the
   role-swap change (spec Assumptions). The MCP tools/list golden is regenerated in the registering commit.

## Project Structure

### Documentation (this feature)

```text
specs/3594-mg-3594-chart-format-preview/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/format-preview.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart_format.h    # previewFormat, FormatChange, FormatPreview, toJson
src/mgl/chart_format.cpp                  # rules, span edits, proof, JSON
src/cli/studio/studio_chart.cpp           # `studio chart format <file> <industrial|funk>`
src/mcp/tools/mgl_tools.cpp               # chart.format_preview (or the chart tool file F1 creates)
tests/mgl/chart_format_check.cpp          # core.chart_format
tests/mgl/CMakeLists.txt                  # registration (serialised with other tests/ CMake edits)
```

**Structure Decision**: one header and one source in mg_core beside the other chart files; the CLI and MCP changes
are a few lines each. If F1 puts its MCP chart tools in a new file, F5's tool goes there too.

## Complexity Tracking

None.
