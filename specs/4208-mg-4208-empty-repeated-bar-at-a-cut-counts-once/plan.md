# Implementation Plan: an empty BAR line written twice at a cut counts once (MG-4208)

**Branch**: `feat/mg-4208-4209-bar-rule` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4208-mg-4208-empty-repeated-bar-at-a-cut-counts-once/spec.md`

## Summary

The bar rule of MG-4182 (`barProblem` in src/ai/factory/factory_join.cpp) remembers whether the last `BAR` line of the
pattern was empty (only blank and `#` lines after it so far). A judged `BAR` line with the same number directly after an
empty one is not a problem when the part has all its bars (spec.md FR-001): it is checked against the bar before the empty line, and the empty line's number is reported
back as a note. joinContinued adds the note to the reason of the seam it belongs to. The text is not edited.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets windows-msvc-ninja)
**Primary Dependencies**: mg_core only (factory join); no Qt, no network
**Storage**: run folders unchanged; the seam's `note` (and `reason` for a seam inside a line) gains one sentence
**Testing**: core.factory_run (tests/core_standalone/factory_run_check.cpp), core.factory_seam_damage
(tests/core_standalone/factory_seam_damage_check.cpp); replay outside the repository (scratchpad r4182 tool)
**Target Platform**: Windows x64 (runs of record); Linux and macOS build the same core
**Project Type**: core library and CLI
**Performance Goals**: none; one more flag per `BAR` line
**Constraints**: Qt-free core; nothing is sent again; raw replies stay; old records unchanged
**Scale/Scope**: one function and its two callers, two test files, one docs sentence

## Constitution Check

- I. Native toolchains, Qt-free core: the change is in mg_core and links no Qt. PASS
- II. Offline, deterministic core: the join is offline and deterministic. PASS
- IV. Verified MIDI correctness: a song is taken only when it still exports and the damage test does not get worse. PASS
- V. Proportionate verification: feature tests, a planted fault and the damage table; no gate of its own. PASS
- VI. No unsupported claims: the rule chooses whether a repeat is harmless; it does not show that nothing is missing. PASS
- VII. Provenance: fixtures are made up; real streams are read only in the replay outside the repository. PASS

## Design

**Amended 2026-12-22 night (one rule with MG-4250)**: the branch is now feat/mg-4208-on-4250 on top of 8e8624e272. Items
1 and 4 below are MG-4250's code and tests and are not written again; there is one `barProblem`. MG-4208 writes only the
out-list for the mark (at MG-4250's `twice = bar;`, where `lastLine` is the empty line), item 2, item 3, the damage table
and the replay.

1. `barProblem(text, seamLines, notes)`: a new optional out-list `std::vector<int>* countedOnce` (the line numbers of
   empty `BAR` lines that were counted once). State per pattern: `emptyBar` (line number of the last `BAR` line while
   nothing but blank or `#` lines follows it, else 0) and `before` (the bar number before that line).
   - Any other non-blank line inside the pattern clears `emptyBar`.
   - `PAT`, `SECTION` and `END` clear it (FR-001: same pattern only).
   - On a judged `BAR n`: when `emptyBar` is set and `n == last`, set `last = before`, record `emptyBar`, then run the
     existing checks (so `BAR 1`, empty `BAR 3`, `BAR 3` is still "a bar may be missing").
   - When the counted-once line is itself empty, it becomes the new `emptyBar` and keeps the same `before`, so three
     `BAR 3` lines with the first two empty count as one bar (spec Edge Cases).
2. joinContinued, final bar check: for each counted line, the seam with the largest `line` not above it gets
   "; an empty BAR line (line N) was written twice at the cut and counted once" added to `note`, and to `reason` when the
   seam is `inside_line`. The reading decision's own call of barProblem passes no list (only the final call marks).
3. docs/cli/README.md: one sentence in the bar-rule paragraph.
4. Planted fault for SC-004: take every repeated `BAR` (drop the `emptyBar` condition); the tests of AC-2 must fail.

## Project Structure

```text
specs/4208-mg-4208-empty-repeated-bar-at-a-cut-counts-once/
├── plan.md  research.md  data-model.md  quickstart.md
├── checklists/
└── tasks.md
src/ai/factory/factory_join.cpp            barProblem, joinContinued
tests/core_standalone/factory_run_check.cpp     made-up charts (AC-1, AC-2, edge cases)
tests/core_standalone/factory_seam_damage_check.cpp   damage table (AC-3)
docs/cli/README.md                          bar-rule sentence
```

## Complexity Tracking

None.
