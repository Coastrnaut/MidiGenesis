# Money Checklist: The factory names the true way on when the planned command line has changed

**Purpose**: Are the requirements on what is said, what is counted and what is never sent complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is every place named where a person meets a changed command line, with its text? [Completeness, Spec FR-001, FR-003, contracts/texts.md]
- [ ] CHK002 Is each song of a plan in exactly one of the groups unsent, sent and uncertain? [Completeness, data-model.md]
- [ ] CHK003 Is it said for both kinds of plan what the approval covers? [Completeness, Spec FR-005, US5]

## Clarity

- [ ] CHK004 Is "surely never started" defined so that a doubtful case falls to the uncertain side? [Clarity, Clarifications, research.md]
- [ ] CHK005 Can a person follow the way on with the message and the guide alone (the message names `factory plan --unsent-from`, the guide gives the whole command)? [Clarity, contracts/texts.md]

## Consistency

- [ ] CHK006 Do the pause, the state of the run, the old folder and the guide name the same way on? [Consistency, Spec FR-001, FR-003]
- [ ] CHK007 Is the border to MG-4574 stated, and that its check stays? [Consistency, Assumptions, Spec FR-007]

## Coverage

- [ ] CHK008 Are a song that is running, a missing record, an interleave, a study and a new folder with the same refusal addressed? [Coverage, Edge Cases]
- [ ] CHK009 Is it required that no send, resend or approval is added and that older approvals stay valid? [Coverage, Spec FR-006, FR-007]
- [ ] CHK010 Is it required that an uncertain song still counts at the worst case? [Coverage, Spec FR-004]

- [ ] CHK012 Is it required that all attempts of a song decide, the older ones too, and never the last one alone? [Coverage, Spec FR-002, Key Entities, US1 scenario 4]
- [ ] CHK013 Is it required that the limit is counted per attempt, so that a paid attempt keeps its amount after a refused rerun? [Coverage, Spec FR-004, US4 scenario 2]
- [ ] CHK014 Is it defined when the records of a run are complete, and that every song that a gap could concern is uncertain? [Clarity, Spec FR-002, data-model.md]
- [ ] CHK015 Is it required that the list is made under the run's lock, and that a folder in use gets no list? [Coverage, Spec FR-002, US3 scenario 4]
- [ ] CHK017 Is it required that each list says that it knows only one run folder, and that the feature joins only with MG-5386 (`factory-plan-unsent-songs`)? [Completeness, Spec FR-002, Assumptions]
- [ ] CHK018 Is a song that started and then failed kept off the list and counted at its amount or the worst case, also when nobody can tell whether it started? [Coverage, Spec FR-004, US4 scenario 3]
- [ ] CHK016 Does the way on say that the old folder doesn't send the taken songs any more, and when the new plan must not be approved? [Completeness, Spec FR-001, US2 scenario 3]

## Measurability

- [ ] CHK011 Can the advice be proven by counting the starts of a stand-in program? [Measurability, SC-002, SC-005]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (tick rule).
- The coordinator confirmed the first two clarifications on 2026-12-30 and asked for the four mends behind CHK012 to CHK015.
