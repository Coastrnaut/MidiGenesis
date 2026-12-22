# Implementation Plan: Brief re-check on the delivered notes (MG-2641, part 1)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Prove AC-1 with a new Qt-free test that measures the delivered MIDI files read back, and AC-5 by registering the MG-1279
command-line check under a backlog name. No product change unless the test shows a gap.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Dependencies**: mg_core only (midi, analysis, orchestration)
**Storage**: none (work folder for the AC-5 run) | **Testing**: CTest via `mg_core_tests`
**Target Platform**: Windows x64 (Linux/macOS dev) | **Constraints**: Qt-free, offline, mock providers only, goldens unchanged

## Constitution Check

- Qt-free core: the test links mg_core (and mg_studio_cli for AC-5, already Qt-free). PASS
- Offline default / mock only: no provider at all in ac01; ac05 uses the scripted mock plan. PASS
- Goldens byte-identical: no product file changes. PASS

## Project Structure

```text
tests/orchestration/recheck/delivered_notes_recheck_check.cpp   # new, ac01
tests/core/CMakeLists.txt or tests/privacy_provider.cmake        # registration (privacy_provider.cmake, this group's file)
tests/governance/gate_core_step/core-step-dropped-tests.tsv      # two rows
```

## Design

1. Build the song from the MG-674 test's MGL (C major, 96 BPM, 4/4, 8 bars), compile, `compositionToSmf` V3, `writeSmf`,
   `readSmf`, `smfToComposition`: this is "the delivered song".
2. Revisions: moved key (every pitch +5, declared key left at C major, a claim string "kept"), velocity-only.
3. Brief: tempo, metre, key stated (sections and length not stated: a plain file carries no section labels).
4. `recheckBriefConstraints(brief, deliveredBefore, deliveredAfter)`: moved key -> broken [key]; velocity -> none.
5. Planted rule: a function that marks key kept when the declared key equals the brief's; the assertion helper run on it
   must fail.
6. A file that cannot be read back (truncated bytes) is refused by the reader, never replaced by the in-memory song.
7. AC-5: `add_test(backlog.r8_368.ac05 COMMAND mg_core_tests studio_song_accept_plan_value_check <own dir>)`.

## Results

(filled at implement)

Targeted run 2026-12-22: backlog.r8_368.ac01, backlog.r8_368.ac05 (alias of core.studio_song_accept_plan_value), core.r6_recheck_gate passed. Planted trusts-declared-key rule refused. No golden changed. Split: AC-2, AC-3, AC-4.
