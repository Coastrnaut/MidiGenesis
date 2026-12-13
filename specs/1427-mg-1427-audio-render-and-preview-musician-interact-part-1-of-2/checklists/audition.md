# Audition Requirements Checklist: Loop a passage with one lead-in, and try it in another key

**Purpose**: Review whether pass order, transposition and limits are specified well enough
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature
builder on 2026-12-12 before `/speckit-analyze`, as the repository rule asks.

## Requirement Completeness

- [X] CHK001 Are start and end defined for the first and for later passes? [Completeness, Spec §FR-001]
- [X] CHK002 Is it defined which notes the shift applies to? [Completeness, Spec §FR-003]
- [X] CHK003 Are the limits for shift, passes and length given as numbers? [Completeness, Spec §FR-002, §Edge Cases]

## Requirement Clarity

- [X] CHK004 Is the treatment of the lead-out on later passes stated? [Clarity, Spec §Clarifications]
- [X] CHK005 Is percussion defined? [Clarity, Spec §Assumptions]
- [X] CHK006 Is it clear how passes are joined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [X] CHK007 Is the rule for held notes the same in edge cases and clarifications? [Consistency, Spec §Edge Cases]
- [X] CHK008 Are the existing loop plan and plain render protected from change? [Consistency, Spec §FR-007]

## Scenario Coverage

- [X] CHK009 Is a note that would leave the MIDI range covered? [Edge Case, Spec §FR-005]
- [X] CHK010 Is a lead-in longer than the bars before the region covered? [Edge Case, Spec §Edge Cases]
- [X] CHK011 Can "unchanged" be checked against stored notes and the file? [Measurability, Spec §SC-002]
- [X] CHK012 Is the boundary to the studio's loop buttons stated? [Assumption, Spec §Assumptions]

## Notes

- CHK007 failed at first: the edge case said that a note held from before is heard in the first pass, the clarification said that
  every pass starts silent. The edge case now names both situations. All other items were met as written.
