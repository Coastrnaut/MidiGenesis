# Implementation Plan: Song length and metre on the command line (MG-1395)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The song engine already takes any metre; only the command line had no option for it. The compose request gets one optional
field, the total length in bars. The engine fits the sections of the form to it right after it has read the form, so
preset forms, inline forms, arrangement templates and sections from a prompt all work the same way.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new.

**Constraints**: the field is optional; without it no code path changes and the saved settings have no new key.

**Testing**: command-line test `cli.generate.length_and_metre` (written, run deferred).

**Files**: include/midigenesis/generators/song.h, src/generators/song.cpp, src/export/package.cpp (settings),
src/cli/main.cpp, tests/cli/generate_length_metre.cmake.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access | Pass |
| Deterministic output for the same settings | Pass: the fit uses whole numbers and a fixed order |
| Recorded outputs change only with a stated version | Pass: nothing changes without the option |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| Fit inside the engine | arrangement templates keep their parts per section | explicit sections from the command line, which switch the template off |
| Groups of 4, 2, 1 bars | presets change chords every 1, 2 or 4 bars | plain rounding, which breaks chord groups |
| Range check in the engine | one place; the command prints its named error | a second check on the command line |

## Phases

1. Request field and fit. 2. Options and errors. 3. Test and guide.
