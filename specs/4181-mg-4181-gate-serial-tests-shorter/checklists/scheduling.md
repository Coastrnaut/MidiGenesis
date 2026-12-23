# Test Scheduling Checklist: The gate's one-at-a-time tests take less time, with every check kept

**Purpose**: Check that the requirements on reasons, kept checks, proof runs, fallback and measured saving are complete, clear and consistent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is a reason and a decision required for every serial test of a named gate? [Completeness, Spec FR-001]
- [x] CHK002 Are the tests that change named one by one? [Completeness, Spec Stories 1 and 2]
- [x] CHK003 Are the tests that must stay serial named with their reason? [Completeness, Spec FR-004 to FR-006]
- [x] CHK004 Is it stated what happens to the lock of the experiment family? [Completeness, Spec FR-002]

## Requirement Clarity

- [x] CHK005 Are "busy machine", "neighbours" and "failure" defined? [Clarity, Spec Clarifications]
- [x] CHK006 Is "no weaker" tied to something that can be compared? [Clarity, Spec FR-007, SC-002]
- [x] CHK007 Are "serial", "parallel" and "serial part" defined before use? [Clarity, Spec User Scenarios]

## Requirement Consistency

- [x] CHK008 Do the stories, FR-002 and FR-003 name the same tests and counts? [Consistency]
- [x] CHK009 Is the change to the earlier rule of MG-1198 stated, so the two specs do not contradict each other? [Consistency, Spec FR-010]

## Acceptance Criteria Quality

- [x] CHK010 Can the saving be measured although gate times vary with load? [Measurability, Spec SC-004]
- [x] CHK011 Is the number of passes and of gates stated? [Measurability, Spec FR-008, SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the way back to serial defined, in the proof runs and later in a gate? [Recovery, Spec FR-008, Clarifications]
- [x] CHK013 Is it defined what happens to the saving target when a test goes back to serial? [Edge Case, Gap]
- [x] CHK014 Is it defined how a failure of an unchanged neighbour is treated? [Edge Case, Gap]
- [x] CHK015 Is the effect on Linux and macOS CI stated? [Coverage, Gap]
- [x] CHK016 Is the length of the locked chain addressed? [Edge Case, Spec Edge Cases]

## Dependencies and Assumptions

- [x] CHK017 Is it stated who runs the proof and where, and is the evidence log named? [Dependency, Spec Assumptions]
- [x] CHK018 Is it stated that privacy, network and provider behaviour do not change? [Assumption, Spec Assumptions]

## Notes

- Reviewed 2026-12-22 item by item by the author. A second reader who did not write the spec is still to come (lead, 2026-12-22). CHK013 to CHK015 and CHK017 were not met at first; the edge cases and the assumption on evidence/proof.md were added to the spec.
