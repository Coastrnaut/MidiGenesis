# Review Checklist: P2 protocol check and key-5 release facts (RP-205)

**Purpose**: Unit tests for the requirements text (outcome-blindness, release-fact traceability, lane and key rules)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are all CR-25 items (protocol, GO, four facts) covered by requirements? [Completeness, Spec §FR-002..FR-008]
- [x] CHK002 Is the GO basis for P2 stated with its source? [Gap, Spec §FR-004] (fixed: standing GO quoted from the protocol)
- [x] CHK003 Are the four facts given exact wording and a source document? [Completeness, Spec §Context, §FR-007]
- [x] CHK004 Are lane rules to cite listed, including the never-pool label? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "reconciled" defined? [Ambiguity, Spec §Key Entities] (fixed)
- [x] CHK006 Is "passing" defined for the no-send test log? [Clarity, Spec §FR-005]
- [x] CHK007 Is the order of fence lift, record and first frozen key-5 send stated? [Clarity, Spec §FR-008, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the alloc row values and the protocol values have a stated precedence? [Consistency, Spec §FR-003, Clarifications]
- [x] CHK009 Is "released only with 4 of 4" consistent between FR-007, FR-008 and SC-002? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 countable from the record alone? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 Are early end, spend refusal and piecewise reporting addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the exception flow for a key-5 frozen send before the record defined? [Gap, Exception Flow] (fixed: "violation" edge case)
- [x] CHK013 Is a time inconsistency inside the protocol's quoted owner words addressed? [Edge Case, Spec §Edge Cases]

## Outcome-blindness and Safety

- [x] CHK014 Are forbidden reads (run folders, index, cells, run-log result fields, rulings file, holdout) named? [Coverage, Spec §FR-009]
- [x] CHK015 Is it stated that research takes no key, ledger, build, binary or send action? [Completeness, Spec §FR-009]

## Notes

- 15/15 ticked after three spec fixes.
