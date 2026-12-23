# Implementation Plan: a chart edit that changes no note is a no-op in the writer (MG-4141)

**Branch**: `fix/cli-chart-faults` (from fb5dd0b012) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Move the MG-3752 no-op rule from the command line into the writer, behind two new edit entry points that the command
line and the MCP tools call; `writeChart` and `morphChart` (used by `chart-replace` and the no-LLM generator) keep
today's path. In the edit path, once the request and parent checks have passed and the final section notes equal the
parent's, the candidate text is the parent's text, so the size, identity, overlap, readback, checker, receipt and
trace all see the bytes that are written. The register-overlap list moves from the command line to the writer, so MCP
returns it too.

## Technical Context

**Language/Version**: C++20 (MSVC primary)
**Primary Dependencies**: mg_core `src/mgl/chart_writer.cpp` and `include/midigenesis/mgl/chart_writer.h` (Qt-free);
CLI `src/cli/main.cpp` (`cmdChartWrite`; the `registerOverlaps` helper moves out); MCP `src/mcp/tools/mgl_tools.cpp`
(two handler lines)
**Storage**: none
**Testing**: CMake script tests on the user's way: `cli.write_noop_overlap` (extended), new `cli.chart_noop_receipt`
(protection record, near-limit chart, parent overlaps, morph, drum lane), new `mcp.chart_noop` (midigenesis_mcp over
stdio); `cli.cli_faults_bytes` for the byte rule
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Project Type**: CLI and MCP over a Qt-free core
**Performance Goals**: a no-op adds no work; an edit computes the overlap list once (two compiles, as today in the CLI)
**Constraints**: chart-replace and nollm output byte-identical; MGL grammar and MCP schemas unchanged; no file owned by
another slot (mgl_tools.cpp, chart_writer.cpp and main.cpp are not on the brief's list)
**Scale/Scope**: about 60 lines in chart_writer.cpp (most of it the moved helper), -60/+10 in main.cpp, 2 in
mgl_tools.cpp, about 200 test lines

## Constitution Check

- I Native C++/CMake: PASS. II Qt-free core: the helper that moves uses only the chart compiler: PASS.
- V Honest verification: every case has a planted fault (today's code) that the assertions catch: PASS.
- Offline default, providers, holdout, frozen hashes: untouched: PASS. Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mgl/chart_writer.h   writeChartEdit, morphChartEdit, registerOverlaps (declarations)
src/mgl/chart_writer.cpp                 OrderRetry.keepParent; the no-op branch in writeChartImpl; morphChartImpl;
                                         registerOverlaps moved from main.cpp; the two edit entry points
src/cli/main.cpp                         cmdChartWrite calls the edit entry points and prints the note from the result
src/mcp/tools/mgl_tools.cpp              chart.write and chart.morph handlers call the edit entry points
tests/cli/write_noop_overlap.cmake       + morph no-op and morph overlap note
tests/cli/chart_noop_receipt.cmake       new: AC-1, AC-2, parent overlaps, drum lane
tests/mcp/chart_noop.cmake               new: AC-3 over stdio
tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt   registrations
```

**Shared with**: MG-4143 and MG-4144 (same branch) also edit main.cpp; they are done after this id.

## Design

1. `struct OrderRetry` gains `bool keepParent = false`. The order retries copy it.
2. In `writeChartImpl`, after the locked-notes check: `unchanged = retry.keepParent && revision && sorted(priorRows) ==
   wanted`. When unchanged, the TAKE line is not built (no overlap refusal on its rows) and `text = base`; the code from
   the size check on runs as today on `text`. `out["unchanged"] = true` is added.
3. `morphChart` becomes `morphChartImpl(request, keepParent)`; its inner write passes the flag.
4. `writeChartEdit` / `morphChartEdit`: call the impl with `keepParent = true`, then, when the result is not unchanged
   and has a parent, add `register_overlaps` if `registerOverlaps(parent, result.source, dialect, lane)` is non-empty.
5. `cmdChartWrite`: the MG-3752 block becomes: print one note per `register_overlaps` entry (same wording). The
   parent-copy code is removed.
6. MCP: `chart::writeChart(args)` → `chart::writeChartEdit(args)`, same for morph. Schemas untouched.

## Byte rule (FR-005)

`writeChart`/`morphChart` callers (replaceChart, nollm) run the unchanged code path (flag off). Command line results: a
no-op wrote the parent's bytes before and after; an edit wrote the candidate before and after. `cli.cli_faults_bytes`
(recorded on fb5dd0b012; includes write and morph no-ops and edits, replace and exports) shows it.

## Complexity Tracking

None.
