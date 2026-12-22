# Implementation Plan: MG-2310 genre profile mismatch warning in lab rank

**Branch**: `feat/r7-g057-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio lab rank --weight-profile <p>` gains warning lines in its existing `summary` array for each candidate whose song
records a GENRE other than the profile's genre, plus one count line. The change sits in `mg::lab::rank()`
(src/evolution/lab_commands.cpp, Qt-free); no field is added, so the command's output schema, the generated CLI
reference and the interface index do not change. Reports without `--weight-profile` keep their bytes (the early return
before the summary is untouched).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX) · **Primary Dependencies**: mg_core (evolution, analysis) · **Storage**: none
**Testing**: Qt-free program `mg2310_rank_genre_check` in the `mg_core_tests` runner, test backlog.r8_037.ac01; existing
backlog.cap_0187.* and cli.r6_studio_lab_rank_pools as regressions · **Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library + CLI · **Performance Goals**: one string compare per candidate · **Constraints**: no metric,
ranking, objective or schema change; no Qt in mg_core · **Scale/Scope**: one function, one test program.

## Constitution Check

- Qt-free core: the change is in mg_core's evolution module; the test links mg_core only. PASS
- Determinism and byte identity: without `--weight-profile` the report returns before the summary as today. PASS
- No new metric or CHART input (decision 325): the warning reads only `mgl.genre` metadata. PASS
- Honest wording: the warning says the weights "may not fit", no quality claim. PASS

## Project Structure

```text
src/evolution/lab_commands.cpp                      # rank(): warnings appended to the summary
tests/core_standalone/mg2310_rank_genre_check.cpp   # new test program
tests/core/CMakeLists.txt                           # backlog.r8_037.ac01
```

**Structure Decision**: extend the existing rank function; a separate helper `genreOfProfile` stays file-local.

## Complexity Tracking

None.
