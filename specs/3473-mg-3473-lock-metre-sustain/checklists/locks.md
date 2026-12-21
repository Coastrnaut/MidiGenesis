# Lock Comparison Checklist: Locked notes across a metre change

**Purpose**: requirement quality of the lock comparison (reviewed by the feature agent before analyze)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

## Requirement Completeness

- [ ] CHK001 Are all lock kinds a note can be under listed, with a held note for each? [Completeness, Spec §FR-001, SC-003]
- [ ] CHK002 Are the edits that count, and those that do not, listed? [Completeness, Spec §Clarifications, FR-002]
- [ ] CHK003 Is it stated what happens to an edit that would change a protected note? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Are the five compared values named? [Clarity, Spec §FR-002]
- [ ] CHK005 Is "outside the product" defined? [Clarity, Spec §FR-003]
- [ ] CHK006 Is "shortened" defined for the planted fault? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the content of the failure message fixed? [Clarity, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK008 Is a protected note that starts outside the locked range covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Is it defined how equal notes are counted? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is an edit that changes nothing excluded as evidence? [Coverage, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK011 Is it stated what follows when a lock is found broken? [Assumption, Spec §Assumptions]
