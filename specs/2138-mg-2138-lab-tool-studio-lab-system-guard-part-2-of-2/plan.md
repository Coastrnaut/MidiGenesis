# Implementation Plan: Four guards on lab candidates

**Branch**: `feat/g-lab-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The lab cycle skips seed duplicates before it measures them and gives two warnings. `studio lab rank` gets one option that
checks a saved result against the pool as it is now.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: discovery lab (MG-255, MG-2132), `labcmd` rank report (MG-1551)
**Storage**: recorded lab reports tests/fixtures/lab/cycles (written again by `lab_tool run`)
**Testing**: the four `backlog.cap_0512.*` tests; `catalog.discovery_lab*`, `catalog.lab_*`, `backlog.cap_0510b.*`
**Target Platform**: all three; Qt-free
**Project Type**: library, command and check program
**Performance Goals**: fewer measurements; one more pass over at most 256 candidates
**Constraints**: no strategy or engine code, no change of generated notes, `lab rank` output unchanged without the option
**Scale/Scope**: 4 source files, 1 check program mode per criterion

## Constitution Check

*GATE: passed before research and again after design.*

- Evidence: a warning says what the measured values can show; it makes no quality claim.
- Offline, Qt-free, deterministic. No new language or dependency.
- Fixture changes are explicit: only reports with skipped duplicates or a warning, listed in quickstart.md.

## Project Structure

```text
include/midigenesis/generators/discovery_lab.h   factor, skipped seeds, warnings
src/generators/discovery_lab.cpp                 cycle, reports, brief field
include/midigenesis/evolution/lab_commands.h     resolveRanks
src/evolution/lab_commands.cpp                   resolveRanks
src/cli/studio/studio_lab.cpp                    lab rank --resolve
tests/tools/lab_tool.cpp                         modes seed-duplicates, band-warning, factor-warning
tests/cli/studio/lab/check/lab_rank_resolve_check.cpp   the resolve test
tests/catalog/CMakeLists.txt, tests/core/CMakeLists.txt   CTest entries
```

**Structure Decision**: `discovery_lab.cpp` is the research tool of the generators folder, not a generation engine; no strategy
file is touched. The rank check is a pure function over two JSON values, so that the test can plant every case.

## Complexity Tracking

None.
