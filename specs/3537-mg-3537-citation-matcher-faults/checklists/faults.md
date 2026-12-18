# Fault-List Requirements Quality Checklist: MG-3537

**Purpose**: Check that every fault on research's list has a stated disposition and a before/after case written clearly enough to judge
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Does every RP-735 finding have a disposition (fixed with a case, or left with research)? [Completeness, data-model.md, Spec §FR-008]
- [x] CHK002 Does every fixed fault have a stated before/after outcome in a measurable criterion, including the report-only arXiv-copy and shared-author checks? [Completeness, Spec §SC-001..SC-003]
- [x] CHK003 Are the unchanged-behaviour cases (good reply, call after the wait, own entry, citation) required to pass on both old and new? [Completeness, Spec §US3/AC5, §SC-001]
- [x] CHK004 Is AC-2's "counted links" tied to named outputs and to all 20 claims for the plain matcher? [Completeness, Spec §FR-003, §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "fails before" defined for faults where the old tool had no matching mode or check? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "the citation matcher" identified as a specific tool, and the status of citations.py stated? [Clarity, Spec §FR-005, research.md R1]

## Consistency

- [x] CHK007 Do the case counts in SC-001 and SC-002 match the user-story scenarios (4 matcher faults, 5 client faults, 2 unchanged client cases)? [Consistency]
- [x] CHK008 Is the scope decision (four items left with research) consistent between FR-008, the assumptions and the data model? [Consistency]

## Non-Functional

- [x] CHK009 Are the no-network, no-spend, no-real-key and key-never-logged conditions stated? [Security, Spec §FR-006, §Edge Cases]

## Dependencies and Assumptions

- [x] CHK010 Are the three delivering commits, the verification revision and the recording dependency named? [Dependency, Spec §FR-007, §Assumptions]

## Notes

- Review 2026-12-18: CHK002 failed at first (SC-003 covered only the music-domain refusal; the arXiv-copy and
  shared-author checks had no before/after outcome). SC-003 now states both. All 10 met.
