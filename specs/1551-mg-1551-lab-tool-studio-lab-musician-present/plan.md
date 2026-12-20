# Implementation Plan: Studio lab presents rankings and refines honestly (MG-1551)

**Branch**: `feat/g-audit-lab` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`labcmd::rank` (src/evolution/lab_commands.cpp, Qt-free) gains an optional weight-profile source, a disclosure object,
summary lines and, with a previous setting, a second ranking of the same metrics and the strict pairwise reversals
(a core helper `rankReversals(previousOrder, currentOrder)` in src/analysis/ranking.cpp). `labcmd::critiqueLoop` in a1
mode diffs the start song against `SearchRun::best` with `orch::diffNotes` and adds `changed_notes` and, at zero, a
`regenerate_offer`. `studio lab rank` and `studio lab critique-loop` (src/cli/studio/studio_lab.cpp) pass the new options
and declare them in their command schema.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: none new · **Storage**: none (reads .mgl files)
**Testing**: cmake -P script driving `midigenesis_ws studio lab ...` (tests/cli/studio/lab/), backlog test names
**Target Platform**: Windows x64 of record; Linux, macOS dev · **Project Type**: CLI (studio family)
**Performance Goals**: the previous-setting ranking reuses the computed metrics (one metric pass)
**Constraints**: mg_core Qt-free; existing fields unchanged; deterministic
**Scale/Scope**: pools up to 200 candidates (existing limit); reversal pairs at most n(n-1)/2

## Constitution Check

I native C++/CMake PASS · II deterministic offline core PASS · III no provider PASS · IV MIDI unchanged PASS ·
V tests with planted negatives PASS · VI honest claims: the label says the profile is a developer preference PASS ·
VII no copied music PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/analysis/ranking.h, src/analysis/ranking.cpp   # RankReversal + rankReversals()
include/midigenesis/evolution/lab_commands.h, src/evolution/lab_commands.cpp  # rank options, disclosure, refine count
src/cli/studio/studio_lab.cpp                                       # options + schema rows
tests/cli/studio/lab/mg1551_lab_present.cmake                       # three acceptance modes
tests/cli/CMakeLists.txt                                            # registers backlog.cap_0187.ac01/ac04/ac05
```

**Structure Decision**: existing files. Slots: experiment runner (slot 3) and brief/critique (slot 6) are not touched:
lab_commands.cpp is the lab tool, not the experiment runner or the critique engine; only its rank and a1 report change.

## Complexity Tracking

None.
