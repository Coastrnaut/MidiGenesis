# Implementation Plan: Exit 2 for an unknown name, 4 for a file that cannot be parsed (MG-4143)

**Branch**: `fix/cli-chart-faults` (from fb5dd0b012, main merged at ef8d378849) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Give every refusal of the listed commands its documented exit code. The writer gets distinct codes where one code
covered an unknown name and a rule refusal (`chart.morph.strategy_name` beside `chart.morph.strategy`,
`chart.replace.dialect` beside `chart.replace.request`), names the value in the unknown-dialect and unknown-lane
messages, and refuses a file that is no chart with `chart.extract.unreadable`. The command line sends chart-write and
chart-morph refusals through the one code table (which learns exit 4), gives the two track-name options exit 2 for a
name that matches nothing, and splits "missing" (3) from "not JSON" (4) for the occurrences JSON inputs.

## Technical Context

**Language/Version**: C++20 (MSVC primary)
**Primary Dependencies**: mg_core `src/mgl/chart_writer.cpp` (Qt-free; extractChart, writeChartImpl, morphChartImpl,
replaceChart); CLI `src/cli/main.cpp` (chartRefusalCode, chartRefusal, cmdAnalyze, cmdChartWrite, readJsonFile and the
occurrences commands). The MCP tools reach the new codes through the shared writer; no MCP source changes.
**Storage**: none
**Testing**: CMake script tests on the user's way: new `cli.exit_names_files` (the midigenesis program: every route of
US1-US3), new `mcp.chart_refusal_codes` (midigenesis_mcp over stdio: chart.extract, chart.write, chart.morph give the
command line's codes), `cli.chart_midi_analysis` updated (AC-4), `cli.cli_faults_bytes` for the byte rule (FR-007)
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Project Type**: CLI and MCP over a Qt-free core
**Performance Goals**: no added work on a successful call; the unreadable check reads the chart a second time only
on the path where compiling already failed
**Constraints**: success output byte-identical; MGL schema and grammar, MCP schemas, `theory::instrumentForTrack`,
frozen hashes and deviations.md unchanged; no file owned by another slot (chart_writer.cpp and main.cpp are not on the
brief's list)
**Scale/Scope**: about 30 lines in chart_writer.cpp, 40 in main.cpp, 250 test lines

## Constitution Check

- I Native C++/CMake: PASS (no Python added; scripts only read). II Qt-free core: the writer changes use the chart
  reader and the generator registry already linked: PASS.
- V Honest verification: every scenario has a planted fault (today's code, or a code table that maps all to 2) that
  the assertions catch: PASS.
- Offline default, providers, holdout, frozen hashes: untouched: PASS. Post-design re-check: PASS.

## Project Structure

```text
specs/4143-mg-4143-exit-codes-name-and-file/  spec, plan, research, data-model, contracts/exit-codes.md, quickstart
src/mgl/chart_writer.cpp      extractChart (unreadable), writeChartImpl (dialect, lane messages),
                              morphChartImpl (strategy_name), replaceChart (chart.replace.dialect)
src/cli/main.cpp              code table with 4; chartRefusal lane codes for chart.write.lane; cmdAnalyze --melody-track;
                              cmdChartWrite (--track; writer refusals through the table); readJsonFile + occurrences
tests/cli/exit_names_files.cmake        new, cli.exit_names_files
tests/mcp/chart_refusal_codes.cmake     new, mcp.chart_refusal_codes
tests/cli/chart_midi_analysis.cmake     melody names that match nothing expect 2
tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt   registration
```

**Structure Decision**: fix at the two places that decide the code: the writer for the refusal code and message
(shared by CLI and MCP), the command line for the exit number.

## Complexity Tracking

None.
