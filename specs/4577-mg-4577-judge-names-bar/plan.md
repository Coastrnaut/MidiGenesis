# Implementation Plan: the judge names bars (MG-4577)

**Branch**: `spec/chart-language-n` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Each finding of the judge gets a list of places beside its sentence. The judge already has the bars, so the loops keep where they find something. The stored result and the reasons of holds carry the places as extra fields.

## Technical Context

**Language/Version**: C++20 as set by the CMake presets

**Primary Dependencies**: none new; `mg_core` stays free of Qt

**Storage**: none new

**Testing**: CTest: core checks and the suites named in tasks.md

**Target Platform**: Windows x64 for runs of record; Linux and macOS in CI

**Project Type**: core library with command line, MCP server and Qt studio

**Performance Goals**: none; the work grows with the number of notes, as today

**Constraints**: byte-identical songs where the spec asks for it

**Scale/Scope**: the factory judge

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

1. **Struct.** Guard and read-back entries in `include/midigenesis/analysis/factory_judge.h` get the kind, a list `at` (at most 6 of: `lane`, `lanes`,
   `section`, `section_bar`, `song_bar`, `last_song_bar`, `equals_song_bar`, `line`; an entry of `chart_lines` has only `line`) and the number `places`. Empty for a pass.
2. **Bar of a tick.** `Look` in `src/analysis/factory_judge.cpp` gets `barOf(tick)`: 1 + the index in `grid`, with the same 12-tick tolerance that it uses to
   sort notes into bars.
3. **Loops.** Silence, range, stuck note, machine parts, three hands and the read-back collect their ticks where they count today. The bars
   of a silence come from `src/analysis/song_silence.cpp` (MG-4575). `copies` also looks for the longest run: for each distance d from 1 up, the longest
   stretch of bars that equal the bar d earlier, at most d long. The first of equal length wins. The key of a bar is the one that `copies` builds; an empty key equals nothing, so it ends a run.
   Kick with bass collects the bars of the pairs above 15 ms. The count of copied bars isn't touched. `run` keeps where its best run ends. The numbers
   that decide aren't touched.
4. **Chart lines.** `ChartFindings` in `include/midigenesis/analysis/factory_judge.h` holds texts of the form "CODE: line N: ...". It gets the line as a number
   beside each text, filled in `src/orchestration/factory_post.cpp` from the finding itself. No text is searched. No line: "whole song".
5. **Output.** `judgementJson` writes `kind`, `at`, `places` and `where` (the ready text) after today's fields. In
   `src/orchestration/factory_post.cpp` the reason of a hold gets the same `where`. `kJudgeRules` and `constants_sha256` stay.
6. **Mark.** The judge's part of the record gets `"places_rules": "mg.factory.places/1"`. `src/orchestration/factory_reprove.cpp` reads it as it reads the rules of
   the check (MG-4187, MG-4221): no mark, then `computeAttempt` gets the option "no places" and the new record has none of the new fields. A mark
   that this build doesn't know is refused by name.
7. **AI.** T001 lists every reader of the result and the reasons. Research found no way to an AI in what it could read; not proven for the whole program. A
   test keeps the list of the source files that read the result or a song's record; a new reader turns it red until somebody has looked whether it writes a
   text for an AI. Such a text gets a copy without the new fields.
8. **Guard.** The test lists all codes that `judgeSong` returns for both profiles and asks for a case each.

## Project Structure

```text
include/midigenesis/analysis/factory_judge.h   places
src/analysis/factory_judge.cpp                 bars, loops, JSON
src/orchestration/factory_post.cpp             where beside a reason, line numbers, the mark
src/orchestration/factory_reprove.cpp          reads the mark
tests/analysis/mg4577_judge_places_check.cpp
tests/analysis/factory_judge_check.cpp         unchanged expectations
docs/mgl/chart.md                              how to read a place
```

**Structure Decision**: an extra field, so that the sentence, which older tools compare, stays.

## Risks

- The record's hash changes for songs judged after the feature, because it has more fields. Old records are proved by their own form (design 6).
- A route to an AI that nobody has seen (design 7).
