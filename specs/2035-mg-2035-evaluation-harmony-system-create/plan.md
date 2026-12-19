# Implementation Plan: Local-key cadences, three-voice counterpoint review and distinct voicing modes (MG-2035)

**Branch**: `feat/g018-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Three narrow changes in the Qt-free core, one per acceptance item:
1. `sectionCadencesLocalKey(c)` beside the MG-1985 reading in `src/analysis/section_cadence.cpp`: each section (or
   8-bar window) is read in the notes-only key estimate of its own notes when defined and untied; the cadence rules are
   the existing `readSection`.
2. The counterpoint review (`src/orchestration/specialists/counterpoint_specialist.cpp`) gains a three-voice split
   (`splitThreeVoices`) used for tracks of polyphony 3, reviewed as three pairs with the existing `checkPair`.
3. Drop3 on exactly three voices lowers the second and third voices from the top (drop 2 and 3) in
   `src/mgl/directives.cpp` (`voicingShape`) and `src/mgl/harmony.cpp` (`voiceChord`).

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (analysis, orchestration, mgl, theory)
**Storage**: N/A
**Testing**: one Qt-free program `harmony_create_check` (cases `local_key`, `three_voice`, `voicing`) registered in
`tests/adherence.cmake` as `backlog.cap_0453.ac01_apply_local_key_cadence_check`,
`backlog.cap_0453.ac02_extend_counterpoint_review_three_voi` and `backlog.cap_0453.ac03_realize_chord_voicing_mode_note`;
existing tests whose expectations change on purpose: `test_orch_counterpoint` (twoVoiceSplit: the 3-note chord track CH
is now reviewed; the texture check moves to a 4-note chord) and any voicing golden that uses DROP3 on triads.
**Target Platform**: Windows x64 (primary), Linux, macOS
**Project Type**: library (mg_core)
**Performance Goals**: no measurable change; the local reading estimates one key per section
**Constraints**: Qt-free core; seam-frozen files (key_estimate.*, checkers_harmony.*, metric_*.cpp) untouched; no
metric registry id; MG-1985 output unchanged; deterministic (std::stable_sort only)
**Scale/Scope**: about 250 lines of product code and one test program

## Constitution Check

- Principle I (platforms): no platform code. PASS.
- Qt-free core: all three files are mg_core. PASS.
- Offline and deterministic: no provider, no randomness. PASS.
- Locks and transactions: the counterpoint review is read-only; voicing changes only the compiled notes. PASS.
- Spec Kit and ledger: spec folder present; the lead binds the id. PASS.
- Version changes explicit: drop3 on triads changes compiled notes; recorded in this plan, research.md R3 and the
  voicing reference text. PASS.

## Project Structure

```text
include/midigenesis/analysis/section_cadence.h      + sectionCadencesLocalKey
src/analysis/section_cadence.cpp                    + local key choice, windows
src/orchestration/specialists/counterpoint_specialist.cpp  + splitThreeVoices, three pairs
src/mgl/directives.cpp                              drop3 on three voices
src/mgl/harmony.cpp                                 drop3 on three voices
tests/core_standalone/harmony_create_check.cpp      new
tests/adherence.cmake                               + three tests
tests/unit/test_orch_counterpoint.cpp               twoVoiceSplit expectation
```

**Structure Decision**: extend the existing modules in place; no new module.

## Complexity Tracking

None.
