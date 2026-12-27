# Money and Locks Checklist: Locks are checked before an AI request for a song change is sent

**Purpose**: Requirements quality of the refusal before a paid send, for a reviewer who did not write the spec
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Are all requests that must be checked listed by name? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated what must not exist after a refusal (request, sent record, reservation)? [Completeness, Spec §FR-003]
- [ ] CHK003 Is every sending route that the feature leaves out named with the feature that covers it? [Completeness, Spec §FR-010, Contract "Sending routes"]
- [ ] CHK004 Is the content of the refusal specified for each kind of lock (track, section, region, chord, note)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is "reach" defined for each kind of request? [Clarity, Spec §Key Entities, Data model "Reach of each request"]
- [ ] CHK006 Is "at the moment of sending" tied to a point that can be observed, before the sent record? [Clarity, Spec §FR-006]
- [ ] CHK007 Is a partly locked selection decided without room for interpretation? [Clarity, Spec §Clarifications, US3.2]
- [ ] CHK008 Is the new wording for the person given word for word and marked for the owner? [Clarity, Contract "Wording"]

## Requirement Consistency

- [ ] CHK009 Do the condition for the brief and the condition for Write agree? [Consistency, Spec §FR-005]
- [ ] CHK010 Do the requirements for a lock outside the reach after the preview agree between US2, US3 and the clarifications? [Consistency, Spec §Clarifications]
- [ ] CHK011 Is the demand for one single lock rule kept through the plan and the research? [Consistency, Spec §FR-002, Research R1]
- [ ] CHK012 Does the rule for the repair of a plan fit the words of MG-4043 and MG-1316, without a second version of their check? [Consistency, Spec §US1.7, Research R4]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be counted or measured? [Measurability, Spec §SC-001 to §SC-006]
- [ ] CHK014 Is "the same bytes as before" a criterion that a test can decide? [Measurability, Spec §FR-007, §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are requirements given for a lock set between two requests of one action? [Coverage, Spec §US2.6]
- [ ] CHK016 Are requirements given for a lock set while a request is under way? [Coverage, Spec §Edge Cases, §FR-009]
- [ ] CHK017 Is the way back after a refusal (unlock, ask again) specified, also for the working copy of a run? [Recovery, Spec §US1.4, §Edge Cases]
- [ ] CHK018 Is the behaviour defined for region locks that cannot be read and for a song that cannot be read? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Is it stated that a reply already paid for is kept in each case? [Coverage, Spec §FR-009, §US1.5, §US1.7, §US2.6]

## Non-Functional Requirements and Assumptions

- [ ] CHK020 Is the time limit of the check bound to a song size and a worst case? [Clarity, Spec §SC-006]
- [ ] CHK021 Is it stated that the person's private reason of a region lock is not shown? [Privacy, Spec §FR-004]
- [ ] CHK022 Is the behaviour of the offline engines stated as unchanged, with a reason? [Assumption, Spec §Clarifications]

## Notes

- Boxes are for an outside judge. `/speckit-implement` reads them and does not change them.
