# Money and records checklist: no paid request from records that can be read only in part

**Purpose**: Are the requirements complete and clear about who decides, what is refused, what stays as it is, and what isn't covered?
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to the reviewer. `[x]` means that the reviewer found the requirement well written, not that it is built. Only an outside
reader ticks them.

## Requirement Completeness

- [ ] CHK001 Is every reader of the event list named, with the reason why it decides or doesn't? [Completeness, Spec §FR-004, research §5]
- [ ] CHK002 Are the other lists that the same decisions read (sessions, tasks, requests) covered by the requirement? [Completeness, Spec §Edge Cases, §FR-001]
- [ ] CHK003 Is it said for each kind of paid work (run, role, plan, campaign, variant) whether the rule holds? [Completeness, Spec §FR-002]
- [ ] CHK004 Are pause, cancel, limit and permission each named? [Completeness, Spec §FR-003]
- [ ] CHK005 Is the approval of a plan covered as well as the start of its generation? [Completeness, research §5 row 4]

## Requirement Clarity

- [ ] CHK006 Is "not whole" defined so that two readers would sort the same case alike? [Clarity, Spec §Key Entities]
- [ ] CHK007 Is it clear what a person is told, and which sentences are new? [Clarity, Spec §FR-005, contract]
- [ ] CHK008 Is it clear what "the run ends and is kept" means for a new run and for a resumed one? [Clarity, Spec §US1-2, plan]

## Requirement Consistency

- [ ] CHK009 Do the rules for a model that doesn't charge agree with the rule that offline work goes on? [Consistency, Spec §Clarifications, §FR-009]
- [ ] CHK010 Do FR-002 (nothing is sent) and FR-013 (an answer that has arrived is kept) agree for a request that is already on its way? [Consistency]
- [ ] CHK011 Does the rule agree with what MG-5309 decided about budgets and booked requests? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are a lasting damage, a failure of a moment and a file that another program holds each covered? [Coverage, Spec §Edge Cases, research §2]
- [ ] CHK013 Is the way back described, when the records can be read again? [Coverage, Spec §US1-3, §FR-006]
- [ ] CHK014 Are opening, Undo, editing, saving, export and views each named as unchanged? [Coverage, Spec §FR-008]
- [ ] CHK015 Is the case covered that the list breaks off between a paid answer and the next request? [Coverage, Spec §FR-013]

## Acceptance Criteria Quality

- [ ] CHK016 Can each success criterion be measured with made-up songs and a stand-in provider? [Measurability, Spec §SC-001 to §SC-007]
- [ ] CHK017 Is it said which tests can't fail on the old code, and why? [Measurability, Spec §SC-006, plan]

## Privacy

- [ ] CHK018 Is it said what a message or log of the refusal may hold? [Completeness, Spec §FR-011]

## Limits, Dependencies and Assumptions

- [ ] CHK019 Is it said plainly that an older copy of the song isn't noticed, and what follows for the money? [Clarity, Spec §Known limits, research §3]
- [ ] CHK020 Are the claims about SQLite and the system backed by a named document, and conclusions marked as such? [Assumption, research §2]
- [ ] CHK021 Is the order after MG-5309 named, with what happens when both touch the same place? [Dependency, Spec §Assumptions, plan]
- [ ] CHK022 Is it said which deciding places no person can reach today? [Assumption, research §5 rows 6, 7, 9 and 11]
