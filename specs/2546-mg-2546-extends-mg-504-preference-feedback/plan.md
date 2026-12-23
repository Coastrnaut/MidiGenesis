# Implementation Plan: Section-level preference between takes (MG-2546)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional section label to the MG-504 pairwise choice. A labelled choice is validated against the sections of both
takes and stored with a `section` field; an unlabelled choice keeps the MG-504 payload byte for byte. The scan keeps every
active choice for reset; `activePreferences` and `preferenceSummary` (default) keep returning whole-take choices only, so
every existing reader is unchanged; new `activeSectionPreferences` and the summary's section parameter read one section.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (preference feedback, candidate store, Bradley-Terry `pref::fitBradleyTerry`)
**Storage**: the song workspace event log (`candidate.preference` events); no schema version change (optional field)
**Testing**: `mg_core_tests` program `section_preference_check` (`backlog.r8_273.ac01`); unchanged `core.preference_feedback`,
`core.variant_ranking`, `core.revision_request`, `core.comparison_journey_standalone`, `core.preference_loop` (listening
import)
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library change in mg_core
**Constraints**: local only; person only; old payload bytes unchanged; no Qt, network or provider
**Scale/Scope**: two edited files, one new check program

## Constitution Check

- Qt-free, offline core: PASS. Privacy (local only, never in a provider payload): PASS. Preserve stored records: PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/preference_feedback.h   (section fields, activeSectionPreferences, summary section parameter)
src/orchestration/preference_feedback.cpp                 (validation, payload, scan, filters)
tests/core_standalone/section_preference_check.cpp        (new)
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
