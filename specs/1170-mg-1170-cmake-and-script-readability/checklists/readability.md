# Readability Requirements Checklist: CMake and script readability

**Purpose**: Unit tests for the requirements of MG-1170 (header rule, step-script limit, gate function list, exempt list, work packets, equivalence)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [ ] CHK001 - Is "purpose comment" defined in a requirement (form and minimum content), not only in Clarifications? [Clarity, Spec §FR-001]
- [ ] CHK002 - Does FR-003 say whether CMake `macro(...)` definitions in gate.cmake count as functions to list? [Gap, Spec §FR-003]
- [ ] CHK003 - Is the file scope of FR-001 exact (top-level `cmake/*.cmake` only or `cmake/**`; tracked files only)? [Clarity, Spec §FR-001]
- [ ] CHK004 - Is "step script" defined as `scripts/experiments/eNN/analysis.py` consistently in FR-002 and US2? [Consistency, Spec §FR-002]

## Requirement Completeness

- [ ] CHK005 - Are exit codes and the unreadable-exempt-list case of the check specified? [Gap, Exception Flow]
- [ ] CHK006 - Is the deferred list for WP5-WP10 given a location (which file, which fields)? [Completeness, Spec §FR-007]
- [ ] CHK007 - Is the evidence log for byte-identical results named? [Gap, Spec §SC-004]
- [ ] CHK008 - Is the planted-file set for the negative test listed with its three cases? [Completeness, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 - Does US4's "gate dry run on a planted feature" appear in a requirement or SC, or only in the story? [Consistency, US4]
- [ ] CHK010 - Do SC-001's "42 files" and the exempt list agree (can a cmake file be exempt)? [Consistency, Spec §SC-001, §FR-008]
- [ ] CHK011 - Is FR-009 (no new Python) consistent with WP3 adding explicit input files (data, not code)? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK012 - Is SC-003's regex count measured with a named method on a named base? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is the "old side" for WP2-WP4 equivalence defined (before outputs captured on the same inputs)? [Measurability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are byte-pinned files (`corpus.py`, `freeze.py`) and running-lane scripts covered as exempt from header edits? [Coverage, Edge Cases]
- [ ] CHK015 - Are the scripts already at 120 lines (e29, e63) covered so adding a header does not break FR-002? [Edge Case, Spec §FR-002]
- [ ] CHK016 - Are dated records mentioning `smf.py` excluded from WP1 edits? [Coverage, Edge Cases]

## Non-Functional Requirements

- [ ] CHK017 - Is a run-time bound for the check stated? [Gap, Non-Functional]
- [ ] CHK018 - Is the no-regex rule stated for the check (FR-010)? [Completeness, Spec §FR-010]

## Dependencies and Assumptions

- [ ] CHK019 - Are MG-1083, RP-226 and RP-227 named with the commit each fact comes from? [Dependency, Input]
