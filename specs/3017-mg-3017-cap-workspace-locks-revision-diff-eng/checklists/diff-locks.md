# Diff Lock Requirements Checklist: Locked material and requested changes (MG-3017)

**Purpose**: Unit tests for the requirements of the lock and request sections of the version diff
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Lock identity rules

- [x] CHK001 - Is "identical" defined for notes and for controller events, including how events without an id are compared? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK002 - Is it defined from which version the lock state is read? [Completeness, Spec §Assumptions]
- [x] CHK003 - Are all lock kinds in scope named, and are the excluded ones named? [Scope, Spec §FR-003, Clarifications]
- [x] CHK004 - Is the order of the lock section entries defined so the report is deterministic? [Completeness, Spec §FR-007]
- [x] CHK005 - Is the removed-track case and the unlocked-in-newer case specified? [Edge Case, Spec §Edge Cases, US1 scenario 4]

## Request semantics

- [x] CHK006 - Is it defined what a request with only tracks, or only bars, covers? [Completeness, Spec §FR-004]
- [x] CHK007 - Is the rule for a moved note crossing the request border stated? [Clarity, Spec §FR-004]
- [x] CHK008 - Is it defined which version's bar grid turns the bar range into positions when the metre changed? [Clarity, Spec §Assumptions]
- [x] CHK009 - Are invalid request values and their outcome specified (code, nothing compared)? [Exception Flow, Spec §Edge Cases]
- [x] CHK010 - Is "took effect" defined measurably? [Measurability, Spec §FR-004]

## Workspace rules and compatibility

- [x] CHK011 - Is the read-only rule stated, with no stored field, so old songs read as before? [Completeness, Spec §FR-006]
- [x] CHK012 - Is it stated that existing report fields and exit codes stay unchanged, and that a changed lock does not change the exit code? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK013 - Is it stated that the commit path's lock refusals are not changed by this report? [Scope, Clarifications]

## Acceptance criteria

- [x] CHK014 (taken back 2026-12-31: section 28, three planted cases were missing; written since, not run) - Does each half of the acceptance sentence have a planted case that the oracle must reject? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK015 - Are the test names given for each success criterion? [Traceability, Spec §SC-001..SC-003]
