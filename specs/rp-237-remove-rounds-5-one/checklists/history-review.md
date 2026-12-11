# Review Checklist: history area (RP-237)

**Purpose**: Unit tests for the requirements text (record scope, unmovable rules, byte identity, readers, ownership)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run) right after generation; fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the record set defined by class and folder so it can be recounted? [Completeness, Spec §Terms]
- [x] CHK002 Is every unmovable reason listed, including registration, hash pin, manifest, code, spec, ledger and parked? [Completeness, Spec §Terms]
- [x] CHK003 Is a byte-identity check required for every moved file? [Completeness, Spec §FR-004]
- [x] CHK004 Is updating RP-233's allow-list after the move required? [Gap, Spec §FR-007] (fixed)

## Requirement Clarity

- [x] CHK005 Is "reader" defined, with listings excluded? [Clarity, Spec §Terms]
- [x] CHK006 Is the destination naming rule exact? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Does keeping ledger-cited records agree with O-18:15 "frozen kept"? [Consistency, Spec §Clarifications]
- [x] CHK008 Is the engineering-reader case routed to engineering (B26/B27), matching research's no-implementation rule? [Consistency, Spec §Clarifications, §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 countable from the table? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [x] CHK010 Are new files after the walk, co-moving readers, relative links and this feature's own folder covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK011 Are RP-234, B26, B27 and the no-move rule named as blockers? [Dependency, Spec §FR-005]
- [x] CHK012 Is the owner basis quoted verbatim with times? [Traceability, Spec §Owner basis]
