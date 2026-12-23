# Implementation Plan: Section-anchored velocity arc (MG-2116)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an opt-in "section" velocity arc to song generation. Today `humanize` (src/generators/rhythm_arrangement.cpp:936) puts
every note on a four-bar phrase counted from tick 0 (`x = start % (4 bars) / (4 bars)`, arc
`1 + 0.15a*sin(pi*x) - 0.05a`, a = `phraseArc`). With "section", notes inside a section use that section's start and length
instead, and the falling half of the arc is floored at the arc value at the end of the section's first bar, so no note after
the first bar can be softer (by the arc) than the first bar's softest point. The random draws stay in the same order, so the
default route is byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Qt-free `mg_core` (src/generators, src/export).
**Primary Dependencies**: none new.
**Storage**: the compose request JSON in projects and packages (src/export/package.cpp ~820 write, ~858 read).
**Testing**: one new Qt-free check program in tests/core_standalone, registered in tests/generators/CMakeLists.txt.
**Target Platform**: Windows x64 (record), Linux and macOS (development).
**Project Type**: library plus CLI.
**Performance Goals**: none; one extra section lookup per note.
**Constraints**: default output byte-identical; stored requests without the field replay unchanged; no metric row (decision 325).
**Scale/Scope**: about 1.5 h; no split.

## Constitution Check

- Qt-free core: all changes in mg_core and the CLI; no Qt. PASS.
- Offline and no provider: no network or model calls. PASS.
- Historical fixtures: default route unchanged by construction (same draws, same arithmetic when the option is off); stored
  requests keep the old route (FR-004). PASS.
- No metric change (decision 325): the option changes generated notes only; `expression.velocity_arc` and the registry are
  untouched. Experiment-lane use waits on research (spec Assumptions). PASS.

## Design

1. `HumanizeOptions` (include/midigenesis/generators/generators.h:212) gains
   `struct ArcSpan { Tick start = 0, firstBarEnd = 0, end = 0; };` and `std::vector<ArcSpan> sectionSpans;  // MG-2116:
   empty = four-bar phrase arc (today)`, one span [start, end) per section, sorted, with the tick where its first bar ends.
2. `humanize`: compute `x` as today; when `sectionSpans` is non-empty and the note's original start lies in a span
   [s, e) with first-bar end f, use `x = (start - s) / (e - s)` and `xf = (f - s) / (e - s)`; the arc shape is `sin(pi*x)` for
   `x <= 0.5` and `max(sin(pi*x), sin(pi*min(xf, 0.5)))` above 0.5. Notes outside every span keep the phrase arc. No new random
   draw; the draw order (offset gaussian, velocity gaussian, gate gaussian) is unchanged.
3. `ComposeRequest` (include/midigenesis/generators/song.h:53) gains `std::string velocityArc;  // MG-2116: "" or "phrase" =
   today, "section"`. In src/generators/song.cpp at the humanize call (~1238), when it is "section" fill `ho.sectionSpans` from
   `c.sections` (`barToTick(startBar)`, `barToTick(startBar + bars)`, first bar end `barToTick(startBar + 1)`), and add the report
   note "velocity arc: per section" next to the kick-bass note (~987).
4. src/export/package.cpp: write `j["velocityArc"] = "section"` only when it is "section" (~820); read
   `r.velocityArc = j["velocityArc"].asString()` (absent = "", ~858). Only the exact value "section" turns the route on; any other stored value takes the old route.
5. src/cli/main.cpp: `velocity-arc` joins the generate value options (~145); `phrase` or `section`, anything else
   `cli.bad_velocity_arc` usage error (exit 2) naming the values; help line (~231) gains `[--velocity-arc phrase|section]`;
   tests/cli/help_output.cmake expectation updated if it pins the line.

## Test

`tests/core_standalone/velocity_arc_section_check.cpp` (Qt-free, links mg_core), registered as
`backlog.cap_0500a.ac01_velocity_arc_section_start` in tests/generators/CMakeLists.txt with PASS_REGULAR_EXPRESSION
`velocity_arc_section_check: OK`:

- (a) unit: `humanize` with timing, velocity spread and gate at 0, `phraseArc` 1, notes on every beat over sections starting on
  bars 1, 7 and 15 (lengths 6, 8, 4): in each section the minimum arc velocity is in its first bar and no later note is lower.
- (b) unit, off: the same notes with `sectionSpans` empty give exactly today's velocities (checked against the phrase formula
  computed in the test).
- (c) composeSong with a fixed preset, seed and form `a:6,b:8,c:4`: with `velocityArc` "" and "phrase" the SMF bytes are equal
  to each other and to a sha256 recorded from main before the change (constant in the test); with "section" the bytes differ.
- (d) request JSON round trip: "" writes no `velocityArc` key; "section" round-trips.
- Planted faults (in the test): `mid-section-minimum` (spans shifted by two bars, so the minimum falls mid-section; the verdict
  must fail) and `off-changes-output` (a request with "phrase" compared against a recorded hash altered by one byte; the
  verdict must fail).

## Project Structure

```text
include/midigenesis/generators/generators.h, song.h
src/generators/rhythm_arrangement.cpp, song.cpp
src/export/package.cpp
src/cli/main.cpp
tests/core_standalone/velocity_arc_section_check.cpp (new)
tests/generators/CMakeLists.txt
```

Goldens: none change (the default route is unchanged). GUI: none.
