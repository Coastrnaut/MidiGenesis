# Headroom Checklist: MG-2380 part 1

**Purpose**: Requirements quality for the output headroom statement and the schema assertion
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 - Are the exact preview lines given for fit, shortfall, no output limit and unknown window? [Clarity, Spec §Clarifications, §US1]
- [x] CHK002 - Is "not stated" defined for the window (absent, zero, negative)? [Clarity, Spec §Edge Cases]
- [x] CHK003 - Is the clamp of "left" at 0 and the rounding rule stated? [Clarity, Spec §Clarifications, §US1 scenario 3]

## Requirement Completeness

- [x] CHK004 - Is it required that an unknown window never shows a guessed number? [Completeness, Spec §FR-002]
- [x] CHK005 - Is the input labelled as an estimate in every line? [Completeness, Spec §FR-003]
- [x] CHK006 - Is it stated that nothing is dropped from the context to make room? [Completeness, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK007 - Is the schema name and version assertion stated with exact values? [Measurability, Spec §FR-005, §SC-002]
- [x] CHK008 - Is the planted MG-220 behaviour described concretely enough to be refused by the same assertions? [Measurability, Spec §Clarifications, §SC-003]

## Scope

- [x] CHK009 - Is the preview-window wiring named as a split part with no GUI change here? [Scope, Spec §Assumptions]
- [x] CHK010 - Is zero network for the tests stated? [Privacy, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
