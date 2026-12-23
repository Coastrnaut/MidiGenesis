# Implementation Plan: A drum row that stops in the middle of a bar is filled with rests and named (MG-4253)

**Branch**: `feat/mg-4253-drum-row-fill` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4253-mg-4253-drum-row-that-stops-mid-bar-is-filled/spec.md`

## Summary

The chart reader already keeps the hits of an uneven drum row and gives the pattern enough bars; only the finding is an error. The reader
now gives a warning with a new wording, and counts the bars of the filled row also for fine step sizes. An option keeps the old reading:
the join rules use it, and so does the re-proof of records made before this feature. The song factory carries the warning to the record,
the event log, the index note and the studio.

## Technical Context

**Language/Version**: C++20, CMake; Qt 6 Widgets for the studio page only

**Primary Dependencies**: none new

**Storage**: song record folder (`post.json`, `events.jsonl`), delivery index (`index.csv`)

**Testing**: CTest: core programs (`tests/mgl`, `tests/core_standalone`, `tests/core`), CLI scripts (`tests/cli`), one studio test (offscreen)

**Target Platform**: Windows x64 (runs of record), Linux x64, macOS arm64

**Project Type**: desktop app with command line and MCP server over one core library

**Performance Goals**: no measurable change; one comparison for each drum row

**Constraints**: `mg_core` stays free of Qt; MIDI bytes of charts without such a row stay the same; no MGL grammar change

**Scale/Scope**: up to 64 bars for each row; every row of a song may be uneven

## Constitution Check

*GATE: passed before Phase 0 and again after Phase 1.*

- Native C++ core without Qt: the reader, checker and factory changes are in `mg_core`; only the song page is in the studio. Pass.
- Offline by default: nothing here contacts a provider; the tests use made-up songs and no real model. Pass.
- One durable song record: the warning is written with the attempt, before it is shown. Existing records are never rewritten. Pass.
- Versioned changes: the check's rules get new version names, used only for charts that the new rule reads differently. Pass.
- No copied music: research's cases are read only and are not in the repository. Pass.

## Design

1. **Reader** (`chart_reader.cpp`): `ReadOptions{ wholeDrumRows }`, default false. For a row longer than a bar, take the bars it reaches:
   the steps in sixteenths divided by the bar, rounded up, where less than 0.01 sixteenth over or under a whole bar is no difference. If it
   isn't whole: with the option, today's finding and today's bar count; without it, the new wording and the pattern length of the filled row.
2. **Codes** (`chart_codes.cpp`): the new wording gives `chart.count.bar_steps` as a warning; the old wording stays an error.
3. **Options passed on**: `ExpandOptions::wholeDrumRows` (compile) and `CheckOptions::wholeDrumRows` (check).
4. **Rules version**: `ChartCheck::rules()` gives `mgchart-check/7`, `/8` or `/9` (chart version 1, 2 or 3) when the chart has a filled row,
   else today's `/3`, `/4` or `/6`. The check's JSON, the corpus table and the factory record use it.
5. **`midi-export`**: the warning is printed with severity and code. Exit codes and `--strict-warnings` need no change.
6. **Factory post**: `record["remarks"]` gets one entry for each filled row, appended to remarks that are already there. The `scores` event
   carries the same texts, which the notes already print as "Check remarks". `factory post` prints them as `remark CODE: TEXT`.
7. **Index**: the note gets "; N drum rows filled with rests (first: line L, S steps, bar of B)".
8. **Studio**: `listSongs` reads the remarks of the newest `scores` event. The song's row gets the count, and the notes field lists the
   remarks also when the song's state has no notes yet.
9. **Joins** (`factory_join.cpp`, a commit of its own): both places read with `wholeDrumRows`, through one named constant.
10. **Re-proof** (`factory_reprove.cpp`): the archived record's rules version decides the option. A harness song was judged before this
    feature: its archived judgement uses the old reading, the judgement of today uses the new one.

## Project Structure

### Documentation (this feature)

```text
specs/4253-mg-4253-drum-row-that-stops-mid-bar-is-filled/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/filled-row.md
└── checklists/requirements.md, filled-row.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart.h, chart_check.h
src/mgl/chart_reader.cpp, chart_codes.cpp, chart_smf.cpp, chart_check.cpp
src/cli/main.cpp, factory_post_cli.cpp
src/ai/factory/factory_join.cpp
include/midigenesis/orchestration/factory_post.h, factory_songs.h
src/orchestration/factory_post.cpp, factory_songs.cpp, factory_reprove.cpp
src/gui/factory_panel.cpp
docs/mgl/chart.md, docs/cli/README.md
tests/mgl/chart_filled_row_check.cpp, tests/cli/chart_filled_row.cmake
tests/core_standalone/factory_filled_row_check.cpp, tests/gui/test_factory_panel.cpp, tests/mcp/chart_cli_parity_check.cpp
```

**Structure Decision**: existing layers; no new module.

## Complexity Tracking

No violation to justify.
