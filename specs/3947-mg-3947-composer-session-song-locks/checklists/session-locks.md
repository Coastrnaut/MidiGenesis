# Session Locks Checklist: Composer session starts with the locks of the open song

**Purpose**: Requirements quality of the start refusal, the lock text in requests and the approval with an added lock
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer finds the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Are all ways to start a session (brief, plan, resume) covered by the rule on the starting score? [Completeness, Spec §FR-001]
  - FR-001 names brief, plan and resumed.
- [x] CHK002 Are all kinds of lock named for which the starting score and the lock text hold? [Completeness, Spec §FR-001, §FR-005]
  - FR-001 and FR-005 list track, section, region, chord and note.
- [x] CHK003 Is it stated what stays unchanged after a refused start? [Completeness, Spec §FR-004]
  - FR-004: song, listed session, stored record, interrupted run.
- [x] CHK004 Is it defined which locks are named first when the lock text reaches its greatest length? [Gap, Spec §FR-005]
  - Was missing; FR-005 now gives the order and the ending.

## Requirement Clarity

- [x] CHK005 Is "a lock is in the way" told apart from a plan with an error of its own? [Clarity, Spec §Clarifications, §Edge Cases]
  - Clarification 3 and the edge case on a plan's own error.
- [x] CHK006 Is "added lock" defined, with the version it is measured against? [Clarity, Spec §Key Entities]
  - Key Entities: against the start or the last approval.
- [x] CHK007 Are both ways on that the message must name written out? [Clarity, Spec §FR-003]
  - FR-003: unlock it, or start from a plan of the open song.

## Requirement Consistency

- [x] CHK008 Do the approval rules agree with MG-3932 on a change that is refused and on a song that was unlocked? [Consistency, Spec §FR-008, §FR-009]
  - FR-008 keeps the change waiting; FR-009 leaves a session usable after an unlock (MG-4044), and amendment 003 of MG-3932 says the same.
- [x] CHK009 Does the success criterion on added locks promise no more than FR-008? [Consistency, Spec §SC-004]
  - Promised that every change is taken; SC-004 now counts only those that alter the lock and one that does not.
- [x] CHK010 Is the rule on a resumed run in agreement with the rule that a run is resumed only on its own version? [Consistency, Spec §Clarifications]
  - Clarification 4 was corrected in the plan step; the edge case agrees.

## Acceptance Criteria Quality

- [x] CHK011 Can "no request before the refusal" be measured? [Measurability, Spec §SC-002]
  - SC-002: the number of requests is 0.
- [x] CHK012 Can "the same request bytes" be measured? [Measurability, Spec §SC-003]
  - SC-003: 100% of the bytes.
- [x] CHK013 Is a planted fault named for the main clause? [Measurability, Spec §SC-005]
  - SC-005; the four faults are in quickstart.md.

## Scenario and Edge Case Coverage

- [x] CHK014 Are a classic song and a song folder both required for each story? [Coverage, Spec §FR-010]
  - FR-010 and SC-001 (6 cases).
- [x] CHK015 Are several broken locks, a timeline that does not fit and unreadable region locks addressed? [Coverage, Spec §Edge Cases]
  - Edge Cases 1, 2 and 4.
- [x] CHK016 Is it stated what later roles of a running session know of a lock that was added meanwhile? [Coverage, Spec §Assumptions]
  - Assumptions: told the locks of the start.

## Privacy, Spending and Assumptions

- [x] CHK017 Is it required that the lock text passes the privacy step, and that the person's reason is not sent? [Privacy, Spec §FR-005, §FR-006]
  - FR-005 last part and FR-006.
- [x] CHK018 Is the consent question ruled out for a session that does not start? [Privacy, Spec §FR-002]
  - FR-002: must not ask for consent.
- [x] CHK019 Are the places that can still spend money over a locked song named as out of scope? [Assumption, Spec §Out of Scope]
  - Out of Scope 1; it now says that the request is still paid for.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Judged item by item on 2026-12-22. CHK004, CHK009 and CHK019 led to changes in the spec.
