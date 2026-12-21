# Voice Details Checklist: polyphonic parts, intended parallels, part distance

**Purpose**: Are the requirements for the details view complete, clear and testable?
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was reviewed against the spec, plan and contract; it says nothing about code.

## Requirement Completeness

- [x] CHK001 Is the separation rule for a polyphonic part named, without a new one? [Completeness, Assumptions, FR-002]
- [x] CHK002 Is every value of a part pair defined, with its unit? [Completeness, FR-004]
- [x] CHK003 Are all wrong uses of the options named with their exit code? [Completeness, Edge Cases, Contract]

## Requirement Clarity

- [x] CHK004 Is a power chord defined exactly, and at which moments? [Clarity, FR-003, Clarifications]
- [x] CHK005 Is each mode placed on one side of the leading-tone rule, minor names included? [Clarity, US4, Assumptions]
- [x] CHK006 Is the order of a pair defined, and what a pair without an order shows? [Clarity, Clarifications, FR-004]

## Requirement Consistency

- [x] CHK007 Do the pair totals have one definition that matches the existing metric? [Consistency, FR-004]
- [x] CHK008 Is the promise of unchanged output and metrics the same in stories, requirements and criteria? [Consistency, FR-001, FR-010, SC-003]

## Coverage and Measurability

- [x] CHK009 Are values that cannot be computed covered? [Edge Case, FR-006]
- [x] CHK010 Is a key change inside the song covered? [Coverage, US4-3, FR-005]
- [x] CHK011 Are the joined no-change check, the chord names and the per-command check each a testable requirement? [Measurability, FR-007 to FR-009]
- [x] CHK012 Is each planted fault tied to a requirement? [Measurability, SC-004]
