# Melody metrics extensions Checklist: MG-2304

**Purpose**: Requirements quality for the plan diff block, the transposed-motif test and the screen restriction
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the set of metrics in the plan diff block defined (which ids, which order)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Are the "before" and "after" sides of the comparison defined, including which seed applies to which side? [Completeness, Clarifications]
- [ ] CHK003 Are all screen refusals named with codes (empty list, duplicate, unknown track, drums only, bad feature, features outside all_voice)? [Completeness, Spec §Edge Cases, US3]
- [ ] CHK004 Is the bundle export's way of setting the restriction specified? [Completeness, Spec §FR-003, US3 scenario 5]

## Requirement Clarity

- [ ] CHK005 Is "instrument" defined (candidate track, matched by exact name)? [Clarity, Spec §Assumptions, Clarifications]
- [ ] CHK006 Is "audition" bounded (measurement only, no audio)? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the transposition in US2 stated exactly (a fourth up, 5 semitones, TRANSPOSE vs SNAP)? [Clarity, Spec §US2]
- [ ] CHK008 Is the delta defined when one side is unknown? [Clarity, Spec §US1 scenario 4]

## Requirement Consistency

- [ ] CHK009 Do the US1 independent test and the clarification on seeds agree (unchanged plan gives deltas 0)? [Consistency]
- [ ] CHK010 Is "references are never restricted" consistent with FR-003 and the contract? [Consistency, Spec §Edge Cases]
- [ ] CHK011 Are the test names consistent between the clarifications and the plan? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Are SC-001..SC-003 objectively checkable with the planted fixtures? [Measurability, Spec §SC]
- [ ] CHK013 Is the "unchanged without the options" rule stated for each of the three surfaces? [Measurability, Spec §FR-004, US1 s3, US3 s4]

## Dependencies, Rulings and Constraints

- [ ] CHK014 Is the case "motif recurrence differs after transposition" routed to research rather than a metric change? [Dependency, Spec §FR-002]
- [ ] CHK015 Are offline, Qt-free core and no-registry-row constraints stated? [Constraint, Spec §FR-004, FR-005]
