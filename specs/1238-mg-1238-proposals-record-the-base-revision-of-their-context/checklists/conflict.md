# Concurrency and Conflict Requirements Checklist: Proposals record the base revision of their context

**Purpose**: Unit tests for the requirements on context-stale proposals (what is recorded, what counts as a change, how it is reported)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is every part of the recorded context (base revision id and token, scope, read set) listed? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is each finding kind defined with the change that produces it, including where tempo changes belong? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the bar reported for whole-song changes (key, meter, tempo, form) defined? [Gap, Spec §FR-003]
- [ ] CHK004 - Is the refusal's diagnostic code and message content specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "inside the proposal's bars" defined by a tick rule? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "chord changed" defined by the compared chord fields? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are bar numbers stated as 1-based and ascending? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 - Do the edge cases (rename, section label, out-of-range chord) agree with FR-003 and FR-004? [Consistency]
- [ ] CHK009 - Is the refuse-versus-flag choice stated once and used the same way in stories, FRs and assumptions? [Consistency, Spec §Assumptions]

## Scenario and Edge Coverage

- [ ] CHK010 - Is the unmoved-head case covered (no finding)? [Coverage, Spec §FR-006]
- [ ] CHK011 - Is a base revision that is missing or whose token does not match covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is a base revision from another branch addressed? [Gap]
- [ ] CHK013 - Is it stated that a refusal stores nothing? [Coverage, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK014 - Do SC-001 and SC-002 each name the planted failure they catch? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK015 - Is the relation to the existing whole-head refusal and to MG-1239 stated? [Dependency, Spec §Assumptions]
