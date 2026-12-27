# MGL Cue Requirements Checklist: MG-2339

**Purpose**: Unit tests for the requirements of the CUE statement and its fit
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are the text, JSON and formatted forms of the statement all specified? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the valid range and precision of the cue stated with the refusal code? [Completeness, Edge Cases]
- [x] CHK003 - Is the fit rule specified for a last section with and without an inner tempo change? [Completeness, Edge Cases, Plan §Fit rule]
- [x] CHK004 - Are both suggestions of the unreachable refusal (tempo and bar count) defined? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the inspect output shape (fields, decimals, when present) specified? [Completeness, Spec §FR-004]

## Clarity and Consistency

- [x] CHK006 - Is "exact" quantified (1 ms) and justified? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK007 - Is "end of the song" defined unambiguously against MG-3759 endings? [Clarity, Edge Cases]
- [x] CHK008 - Is the 15% bound measured against a single named reference tempo? [Clarity, Spec §FR-003]
- [x] CHK009 - Do FR-004 and the inspect clarification agree that section seconds appear only for cue plans? [Consistency]
- [x] CHK010 - Is the position of the statement (once, before the first SECTION) consistent between spec and contract? [Consistency]

## Coverage and Acceptance

- [x] CHK011 - Is the old route byte-identical for parse, format, JSON, compile and inspect? [Coverage, Spec §FR-005]
- [x] CHK012 - Is a cue before the last section's start covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Does SC-001 name a planted fault that makes the test fail? [Measurability, Spec §SC-001]
- [x] CHK014 - Is it stated whether the plan text is rewritten by the fit? [Clarity, Clarifications]

## Rules and Dependencies

- [x] CHK015 - Are grammar, schema and diagnostic-registry updates required? [Dependency, Spec §FR-006]
- [x] CHK016 - Are the registry/CHART/no-provider rules stated? [Dependency, Spec §FR-007]
