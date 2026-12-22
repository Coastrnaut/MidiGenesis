# Session Locks Checklist: Composer session starts with the locks of the open song

**Purpose**: Requirements quality of the start refusal, the lock text in requests and the approval with an added lock
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer finds the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all ways to start a session (brief, plan, resume) covered by the rule on the starting score? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all kinds of lock named for which the starting score and the lock text hold? [Completeness, Spec §FR-001, §FR-005]
- [ ] CHK003 Is it stated what stays unchanged after a refused start? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it defined which locks are named first when the lock text reaches its greatest length? [Gap, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "a lock is in the way" told apart from a plan with an error of its own? [Clarity, Spec §Clarifications, §Edge Cases]
- [ ] CHK006 Is "added lock" defined, with the version it is measured against? [Clarity, Spec §Key Entities]
- [ ] CHK007 Are both ways on that the message must name written out? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do the approval rules agree with MG-3932 on a change that is refused and on a song that was unlocked? [Consistency, Spec §FR-008, §FR-009]
- [ ] CHK009 Does the success criterion on added locks promise no more than FR-008? [Consistency, Spec §SC-004]
- [ ] CHK010 Is the rule on a resumed run in agreement with the rule that a run is resumed only on its own version? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Can "no request before the refusal" be measured? [Measurability, Spec §SC-002]
- [ ] CHK012 Can "the same request bytes" be measured? [Measurability, Spec §SC-003]
- [ ] CHK013 Is a planted fault named for the main clause? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a classic song and a song folder both required for each story? [Coverage, Spec §FR-010]
- [ ] CHK015 Are several broken locks, a timeline that does not fit and unreadable region locks addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it stated what later roles of a running session know of a lock that was added meanwhile? [Coverage, Spec §Assumptions]

## Privacy, Spending and Assumptions

- [ ] CHK017 Is it required that the lock text passes the privacy step, and that the person's reason is not sent? [Privacy, Spec §FR-005, §FR-006]
- [ ] CHK018 Is the consent question ruled out for a session that does not start? [Privacy, Spec §FR-002]
- [ ] CHK019 Are the places that can still spend money over a locked song named as out of scope? [Assumption, Spec §Out of Scope]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
