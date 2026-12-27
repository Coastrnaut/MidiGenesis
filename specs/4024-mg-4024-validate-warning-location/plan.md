# Implementation Plan: validation warnings say where they are (MG-4024)

**Branch**: `spec/chart-language-n` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

A check that knows its tick hands it over; for all other messages one step after the check works out the place from the JSON pointer, the
laid-out sections and the parts that play. The printed line and the JSON answers show it. Messages, codes and repair texts stay.

## Technical Context

**Language/Version**: C++20 as set by the CMake presets

**Primary Dependencies**: none new; `mg_core` stays free of Qt

**Storage**: none new

**Testing**: CTest: core checks and the suites named in tasks.md

**Target Platform**: Windows x64 for runs of record; Linux and macOS in CI

**Project Type**: core library with command line, MCP server and Qt studio

**Performance Goals**: none; the work grows with the number of notes, as today

**Constraints**: byte-identical songs where the spec asks for it

**Scale/Scope**: MGL validation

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

1. **Known place first.** `Diagnostic` and `LintFinding` get an optional `place` at the end. A site whose text names a bar fills it with the
   tick it already has, among them `lint.theme.strong_beat_chord`. `mgl.compile.harmony_unheard` of MG-4569 counts harmony bars and gets `not_played`. The test finds the sites: a message with "bar N"
   and a place with another bar is red, unless the place names a theme or harmony with bar N. Two such sites are known by reading:
   `lint.theme.barline_crossing` counts the theme's bars, `mgl.harm.cadence_mismatch` the harmony's. They hand over the name, their bar and the place of the
   note that they name inside it, and the place step finds the song bar and tick in which it first sounds. `lint.theme.strong_beat_chord` counts the song's
   bars. It reports a theme note once and drops the later clashes (`Collector::add`, `dedupe`); from now on a dropped one adds to `places` of the first. The check against a brief
   hands over `whole_song` and keeps its line, that of the first section. A tick is that of the named note or bar.
2. **Pointer to place.** For the rest, a helper `placeDiagnostics` in `src/mgl/warning_place.cpp` reads the JSON pointer, which text plans
   have too (`tokenSpan`, `src/mgl/ast_json.cpp`): a section gives its starts, a track the sections in which it plays, a theme, pattern or
   harmony its first use. It uses the timeline and the section order of the preview (`include/midigenesis/mgl/preview.h`). It never
   replaces a place that is there.
3. **Where it runs.** At the end of `checkPlan` (`src/mgl/editor.cpp`), before the list is cut, on `check.diagnostics` and on
   `preview->diagnostics`, because `--lint --json` prints the second list. In `src/cli/mgl_cli.cpp` again after the `--brief` checks
   have added theirs, and on lint findings before `lintReportJson`. `mgl.format` parses only: line, and `plan_has_errors` or, for a
   sound plan, the same step after a layout.
4. **Output.** One function writes the object; `validateDiagnosticsJson` and `diagnosticsJson` in `src/cli/mgl_cli.cpp` (the second one writes the key
   `validation` of `--lint --json`), `lintReportJson` and `src/mcp/tools/mgl_tools.cpp` call it. The
   schemas there are closed (`additionalProperties: false`), so `kDiagnosticsSchema` and the findings schema of `mgl.lint` get the object
   as optional. The printed line keeps its order of today (file and line, code, message, hint if any) and
   adds the place in brackets at the end.
5. **Guard.** Two tables in the test. The first names, for each code that a plan check gives as a warning, a small plan and the awaited place or reason. The
   second names the others with one of these reasons: decompile, full build only, base song only, given as an error (`mgl.arr.too_many_tracks`), only
   with an option (`mgl.compile.development_fold`). Severity comes from the finding of the run, not from `src/mgl/diagnostic_registry.cpp`:
   `mgl.harm.cadence_mismatch` stands there as an error and is given as a warning, so it's in the first table. Red: a warning code of the registry
   or a lint rule in neither or in both tables; a run of any plan of the first table that gives a warning whose code isn't in the first table.
   Not red: a line whose code isn't in the registry; the line is printed as "not in this build".
   Lines that wait: `mgl.compile.harmony_unheard` (first), `mgl.compile.follow_register`, `mgl.compile.variation_chord_tone` (full build only),
   `mgl.compile.anchor_left_out` (base song only).

## Project Structure

```text
include/midigenesis/mgl/diagnostic.h     the optional place
src/mgl/warning_place.cpp                new
src/mgl/editor.cpp                       the call
src/cli/mgl_cli.cpp                      printed line and JSON
src/mcp/tools/mgl_tools.cpp              three tools and their schemas
src/mgl/lint.cpp                         finding with a place; the JSON report
docs/mgl/grammar.md                      how to read a place
tests/core_standalone/mg4024_warning_place_check.cpp
```

**Structure Decision**: one resolver after the check, and a handed-over place only at the few sites that name a bar.

## Risks

- A warning whose pointer names a whole track although it means one bar would give the track's first bar. The table of the test shows
  each such case; those sites get a finer pointer.
- Tests that compare whole printed lines change with the new words. They are counted in T008 and changed in the same commit.
