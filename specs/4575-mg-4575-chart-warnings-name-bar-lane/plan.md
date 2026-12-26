# Implementation Plan: chart warnings name bar and lane (MG-4575)

**Branch**: `spec/chart-language-n` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The check of a built chart finds three more things and gives each finding a place. One function makes the list; both commands print it. The rule for silence moves to a function that the judge also calls.

## Technical Context

**Language/Version**: C++20 as set by the CMake presets

**Primary Dependencies**: none new; `mg_core` stays free of Qt

**Storage**: none new

**Testing**: CTest: core checks and the suites named in tasks.md

**Target Platform**: Windows x64 for runs of record; Linux and macOS in CI

**Project Type**: core library with command line, MCP server and Qt studio

**Performance Goals**: none; the work grows with the number of notes, as today

**Constraints**: byte-identical songs where the spec asks for it

**Scale/Scope**: MGChart checks

## Constitution Check

| Principle | Result |
|---|---|
| II Qt-free, deterministic core | Met: the change is in the core and has no random part |
| III modules, offline | Met: no provider, no network |
| IV verified MIDI, locks | Met: locked notes and tracks are never changed |
| V proportionate verification | Met: focused tests with planted faults, one batch gate for the part |
| VI honest claims | Met: no claim that the result sounds better; listening is separate |
| VII provenance, licence | Met: examples are synthetic |

Checked again after the design: no violation to justify.

## Design

1. **Finding.** `src/mgl/chart_places.cpp` (new, or from MG-4576) with `chartWarnings(built)`: a list of findings with code, chart place, line and text. Input is
   the built chart: document, sections with their bars, placed notes with pattern, lane and line, controls, tempo map.
2. **Unplayed controls.** The finding of `src/mgl/chart_diagnose.cpp` stays. The new function looks up where its pattern is used and gives the
   place beside it. `unplayedControls`, which other callers count, isn't touched.
3. **Bend.** After `writeBends` in `src/mgl/chart_expand.cpp` the values and the notes of each lane are known. The writer's return to 0 stands 30 ticks after
   a ramp's end. If a note of the same placement rings 60 ticks (half a step) or more past the *return*, it gives `chart.bend.falls_back`.
   `BEND 13 -2 > -2 3.5` under a note to step 17 returns 30 ticks before the end, so it's silent. Suggested length = end − 36 ticks (0.3 of a sixteenth) − start, then given in the
   pattern's steps (`unit=`, `BEND` lines count in them, src/mgl/chart_reader.cpp), rounded down to two decimals; end = the earlier of the note's end after swing and
   `late=`, before the random shift, and the lane's next note start. The start is written with its bar when that isn't the bend's own. It never runs past
   the pattern's end, where the reader cuts a bend; if the note rings 60 ticks or more past the return even then, no suggestion. MG-4501 adds "not for version 4".
4. **Mute.** The mute loop in `src/mgl/chart_expand.cpp` counts the notes (each of a chord) that it drops for each lane. Left out: lanes that the line names, and notes whose
   pattern was written for the muted group. That is the test that `over` uses (MG-4187, same file); it becomes one shared helper. What is left
   gives `chart.mute.more_lanes`.
5. **Silence.** The loop of `factory.judge.silence` and `plannedHole` in `src/analysis/factory_judge.cpp` move unchanged into
   `src/analysis/song_silence.cpp`: input is notes, a tick-to-seconds function and comment lines, output the held silences (from tick 0, so also one before the first note) and
   the rule for their bars: every bar of which the silence covers more than 12 ticks. The judge
   and the check call it. Code: `chart.song.silence`. `src/mgl` doesn't call `src/analysis` today, so the two commands call this one.
6. **Output.** `src/cli/chart_identity_cli.cpp` prints them before the summary line, whose count stays; exit code from unplayed controls only.
   JSON: the list `warnings` beside `findings` (MG-4576 makes it), and `place` in both, with the fields of ruling 301. `src/cli/main.cpp` (`midi-export`) prints them on stderr with the other
   warnings, outside the list that `--strict-warnings` reads.
7. **Kept apart.** The finds go into fields of `BuiltSong` in `include/midigenesis/mgl/chart.h`, as `takeWins` did for MG-4221, never into the chart's list
   of problems and not into `src/mgl/chart_codes.cpp`, whose list belongs to the check rules. So `chart check`, the record in
   `src/orchestration/factory_post.cpp`, `factory.judge.warnings` and `--strict-warnings` don't see them.
8. **Lines.** A mute in the built section has no chart line, and a bend neither line nor use. `chart.h` gets both fields and `src/mgl/chart_reader.cpp`
   fills them.
9. **Order.** `midi-export` prints the new lines after its last `fail`. `warnings=N` in its summary keeps today's count: every warning line printed before (unplayed controls,
   filled drum rows, shared channels, tolerated errors), and none of the new ones.

## Project Structure

```text
src/mgl/chart_places.cpp              new: places and three findings
src/mgl/chart_expand.cpp              counts of the mutes, ends of bends
include/midigenesis/mgl/chart.h       lines of mutes and bends, the found warnings
src/mgl/chart_reader.cpp              fills the lines
src/analysis/song_silence.cpp         new: the judge's rule, moved
src/analysis/factory_judge.cpp        calls it
src/cli/chart_identity_cli.cpp        chart lint
src/cli/main.cpp                      midi-export
docs/mgl/chart.md                     the four warnings
tests/core_standalone/mg4575_chart_places_check.cpp
```

**Structure Decision**: findings in the chart library, silence in the analysis library, printing in the commands.

## Risks

- The factory reads the output of `midi-export`. T001 lists all readers of its warnings before a line is added.
- Moving the silence rule must not change a verdict: `constants_sha256` of the judge and its tests stay.
