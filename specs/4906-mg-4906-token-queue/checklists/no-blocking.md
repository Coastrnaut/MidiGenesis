# No-blocking and fairness Checklist: The caller that has waited longest gets the next build token (MG-4906)

**Purpose**: Are the requirements about blocking, kept places, older copies and proof written well enough to judge the code by?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: Reviewer-owned. `[x]` means that a reviewer finds the requirement well written; it doesn't mean that the code is done.

## Never holding work up

- [x] CHK001 Is it stated in numbers when a killed caller stops counting, and how long it can hold the line at most? [Clarity, Spec §FR-004, §SC-002]
- [x] CHK002 Is the behavior defined for each way the line can be unusable: no place to write, an entry that can't be renamed, an entry with an unknown name? [Coverage, Spec §FR-008]
- [x] CHK003 Is it unambiguous that the time limit holds with and without the line? [Clarity, Spec §FR-009]
- [x] CHK004 Is it stated who removes an unknown entry, and what happens until then? [Completeness, Spec §Edge Cases, §Clarifications]
- [x] CHK005 Is the cost of the rule named: a free token that stays unused for some seconds? [Completeness, Spec §Edge Cases]
- [x] CHK006 Does the spec say what happens when the clock is set? [Edge Case, Spec §Edge Cases]

## Order and kept places

- [x] CHK007 Is "earlier caller" defined by one moment, the first time it asked? [Clarity, Spec §Key Entities]
- [x] CHK008 Is it clear among which callers the order holds, and that others are not ordered? [Clarity, Spec §FR-002, §Clarifications]
- [x] CHK009 Is the start of the 10 minutes defined, for giving up and for a kill? [Clarity, Spec §FR-005, §Clarifications]
- CHK010 Are FR-004 and FR-005 consistent about a new call within 120 seconds of a kill, which gets no old place? [Consistency, Spec §FR-004, §FR-005] (replaced by CHK022, see judge-uncertain/4906.md)
- [x] CHK011 Is it said that the place belongs to the folder and not to the command, with the result for two commands at once? [Coverage, Spec §Edge Cases]
- [x] CHK012 Are the requirements for the reserved token consistent with the order of the shared ones? [Consistency, Spec §FR-007]

## Older copies

- [x] CHK013 Is it stated what a folder with an older copy can and can't do to the others? [Completeness, Spec §FR-010, §Edge Cases]
- [x] CHK014 Does the spec name the condition for full fairness, and limit SC-004 to it? [Consistency, Spec §Edge Cases, §SC-004]

## Proof

- [x] CHK015 Does every requirement have a test case, or is it named as not covered with the reason? [Traceability, Spec §FR-001 to §FR-011, tasks.md]
- CHK016 Is it said plainly that FR-010 was tried once by hand and has no case? [Traceability, Spec §FR-010, tasks.md] (replaced by CHK025, see judge-uncertain/4906.md)
- CHK017 Is it said plainly that the kept place after a kill has no case? [Traceability, Spec §FR-005, tasks.md] (replaced by CHK025, see judge-uncertain/4906.md)
- [x] CHK018 Can SC-001, SC-002, SC-003 and SC-005 be judged from a test, and is SC-004 marked as measured later? [Measurability, Spec §Success Criteria]
- [x] CHK019 Are the limits of the measured numbers stated, so that nothing is claimed beyond them? [Assumption, Spec §Background, §Assumptions]
- [x] CHK020 Is it said which test runs are still missing? [Completeness, quickstart.md]

## After the repair at 206f9ed506

- [x] CHK021 Is it stated which of the three faults (unknown name, failed renewal, no entry can be written) ends the line for a caller, and what happens in the other two? [Clarity, Spec §FR-008, §Edge Cases]
- [x] CHK022 Are FR-004 and FR-005 consistent about a killed caller: 120 seconds for other folders, its place back at once for its own folder? [Consistency, Spec §FR-004, §FR-005, §Clarifications]
- [x] CHK023 Is it defined what a second call gets while the first call of the same folder still runs? [Coverage, Spec §FR-005, §User Story 2]
- [x] CHK024 Does the spec say what a clock jump of more than 10 minutes does to waiting callers and to kept places? [Edge Case, Spec §Edge Cases]
- [x] CHK025 Do FR-010 and the kept place after a kill each have a named case, and is every behavior without a case named with the reason? [Traceability, tasks.md]

## Notes

- CHK021 to CHK025 were added for the repaired behavior. They take the place of CHK004 (nobody has to remove an unknown entry any
  more), CHK010 (its last half describes the first version), CHK016 and CHK017 (both now have cases); those four stay for the record.

- `/speckit-implement` reads these boxes and doesn't change them.
- An outside judge ticks them (lead, 2026-12-25).
