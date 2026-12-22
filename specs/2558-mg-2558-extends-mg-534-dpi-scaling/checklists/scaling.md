# Scaling Requirements Quality Checklist: MG-2558 Extends MG-534 DPI scaling

**Purpose**: Unit tests for the requirements of the scale runs, dense layout, names at scale and the tie rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are the scales and font sizes of every check listed? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 - Is the dense song defined by counts (tracks, notes, name length, adjacent runs)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Is the elided-name rule defined in addition to MG-529's rules? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is every AC mapped to a named test and a planted variant? [Traceability, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is the tie rule stated precisely for both piano rolls, including the floor step of the layered roll? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "fractional scale" pinned to a value (125 %)? [Clarity, Spec §User Story 3]
- [ ] CHK007 - Is "without clipping" defined by an existing rule rather than by eye? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do the registration rules (which test at which scale) agree with the success criteria counts? [Consistency, Spec §SC-001..SC-003]
- [ ] CHK009 - Is the tie rule the same in the spec and in the documentation requirement? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria counts computable by a test (0 clipped, 0 defects, 12 of 12 clicks)? [Measurability, Spec §SC]
- [ ] CHK011 - Does each planted variant say what must be caught and what the passed check must miss? [Measurability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are boundaries inside a device pixel and notes under one pixel addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the interaction between the tie rule and resize handles addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the failure when a scale is not applied addressed? [Exception Flow, Spec §FR-007]

## Non-Functional and Scope

- [ ] CHK015 - Are the offscreen, timeout, no-process and no-network constraints stated? [Non-Functional, Spec §FR-006, §FR-007]
- [ ] CHK016 - Is it stated that songs and stored projects are not changed by the tie-rule fix? [Scope, Spec §FR-003, §Assumptions]
- [ ] CHK017 - Is the stand-in of toolkit scaling for real monitors stated as an assumption, without a claim about monitors? [Assumption, Spec §Assumptions]
