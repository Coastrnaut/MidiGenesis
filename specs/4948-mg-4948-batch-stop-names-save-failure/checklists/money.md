# Money and Records Checklist: A batch record that wasn't saved is named and saved later

**Purpose**: Judge whether the requirements on unsaved batch records are complete, clear and consistent
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the outside reviewer. `[x]` means that the reviewer finds the requirement well written; it doesn't mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are the parts of the message (what happened, which file, what happens next) named for a stopped batch? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the same defined for a batch whose results were read? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all moments listed at which a record is tried again? [Completeness, Spec §FR-003]
- [ ] CHK004 Is it defined which record states are kept, and which one is left out, with a reason? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "the next save" defined so that two readers understand the same moments? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "unsaved record" defined, also for a file that is gone? [Clarity, Spec §Words]
- [ ] CHK007 Is it clear that a refused new batch sends nothing and says why? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do the rule against new batches and the rule for Stop fit together, so that a running batch can still be stopped? [Consistency, Spec §FR-004, §FR-006]
- [ ] CHK009 Does the restart scenario agree with what the record's file can hold? [Consistency, Spec §US2-2]
- [ ] CHK010 Do the texts in the contract say the same as the requirements? [Consistency, Spec §FR-001, §FR-009]

## Acceptance Criteria Quality

- [ ] CHK011 Can "booked exactly once" and "0 batches sent again" be counted? [Measurability, Spec §SC-003, §SC-004]
- [ ] CHK012 Does each planted fault in the plan name a test and a requirement that it breaks? [Traceability, Plan §Planted faults]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are requirements given for another open song, a read-only song and a missing song folder? [Coverage, Spec §Edge Cases, §FR-007]
- [ ] CHK014 Is it defined what happens to a record file that the person deleted, and is the choice explained? [Coverage, Spec §Clarifications]
- [ ] CHK015 Is it stated what the person sees after a restart when the record was never saved? [Recovery, Spec §US2-2]
- [ ] CHK016 Is a block that can't end (a folder that never comes back) described, with what the person can do? [Edge Case, Gap]

## Dependencies & Assumptions

- [ ] CHK017 Are the limits of the feature named (command line, two windows, the answer's text)? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
