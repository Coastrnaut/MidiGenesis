# Key Evidence Checklist: phrases, ties and the mode contract

**Purpose**: Are the requirements for the phrase reading complete, clear and testable?
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was reviewed against the spec, plan and contract; it says nothing about code.

## Requirement Completeness

- [x] CHK001 Is every part of the phrase answer named? [Completeness, FR-002]
- [x] CHK002 Are all refused inputs named with exit code and text? [Completeness, FR-006, Contract]
- [x] CHK003 Is it said which chords belong to a section and when they get a name? [Completeness, FR-005, Clarifications]

## Requirement Clarity

- [x] CHK004 Is "unresolved" defined without a free threshold? [Clarity, Clarifications]
- [x] CHK005 Is a tie defined and kept apart from a near tie? [Clarity, Assumptions]
- [x] CHK006 Is the statement about accuracy fixed, without a made-up figure? [Clarity, FR-004]

## Requirement Consistency

- [x] CHK007 Do the card and the answer follow the same tie rule? [Consistency, FR-003]
- [x] CHK008 Is the promise of an unchanged estimate the same in stories, requirements and criteria? [Consistency, FR-001, FR-009, SC-003]

## Coverage and Measurability

- [x] CHK009 Are empty bars, flat notes and songs without sections covered? [Edge Case]
- [x] CHK010 Is each invariance stated with its expected effect? [Measurability, FR-008, Contract]
- [x] CHK011 Are the refused profile and the pending experiment placed outside the scope? [Coverage, FR-009, Assumptions]
- [x] CHK012 Is each planted fault tied to a requirement? [Measurability, SC-004]
