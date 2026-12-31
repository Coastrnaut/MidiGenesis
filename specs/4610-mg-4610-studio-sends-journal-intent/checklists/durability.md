# Durability Requirements Checklist: Studio sends journal their intent

**Purpose**: Unit tests for the requirements of MG-4610
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Are the contents of a request intent (task, digest, linked attempt) stated? [Completeness, Spec §Words] (reader T1R, 2026-12-24: right, after the fix: "the exact request bytes" now names the field, request_journal.h:91, and which hash fills it)
- [x] CHK002 - Is the order (save, dispatch mark, send) stated with "one save" for intent and reservation? [Completeness, Spec §FR-001, §FR-003] (reader T1R, 2026-12-24: right; recordLinkedIntent, provider_budget.cpp:922-935, and beginDispatch, request_journal.h:206)
- [x] CHK003 - Are all closing outcomes (receipt, failure, left dispatched) covered? [Coverage, Spec §FR-004, §FR-005] (reader T1R, 2026-12-24: right)

## Requirement Clarity

- [x] CHK004 - Are "task send" and "verb send" defined so a reader can sort every studio path? [Clarity, Spec §Words, §Clarifications] (reader T1R, 2026-12-24: right; FR-008 now makes the binding required on every task path T001 lists, the variant panel included)
- [x] CHK005 - Is "uncertain" defined with what the person sees and what is charged? [Clarity, Spec §Words] (reader T1R, 2026-12-24: right)

## Requirement Consistency

- [x] CHK006 - Do the requirements agree with MG-341 (no automatic resend) and MG-833 (studio recovery)? [Consistency, Spec §Facts] (reader T1R, 2026-12-24: right; document.cpp:1617-1634, and T005 now runs that reopen)
- [x] CHK007 - Is the failure record consistent with "no answer text" (MG-340)? [Consistency, Spec §FR-004] (reader T1R, 2026-12-24: right; recordFailure stores the code only, request_journal.h:190-192)
- CHK008 moved to MG-5228 (T011): the guides name `started.jsonl`. FR-006 is no requirement of this feature any more.

## Scenario Coverage

- [x] CHK009 - Is the failed intent save covered with its pause code and reservation release? [Exception Flow, Spec §FR-002] (reader T1R, 2026-12-24: right; the release is in recordLinkedIntent, provider_budget.cpp:930-933)
- [x] CHK010 - Are adopted reservations (MG-494), read-only songs and repeated sends of one task covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right; T006 covers all three)

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 and SC-002 be measured with the stand-in provider alone? [Measurability] (reader T1R, 2026-12-24: right)
- [x] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: SC-003 now names, per plant, the test that turns red and the logs; plants added for the panel binding and FR-002/004/005, tasks T011)

## Scope

- [x] CHK013 - Is the owner's other choice (fix the guide only) named? [Scope, Spec §Clarifications] (reader T1R, 2026-12-24: right)
- [x] CHK014 - Is the split rule for an oversized change stated? [Assumption, Spec §Assumptions] (reader T1R, 2026-12-24: right)

## Claude Code route (added 2026-12-25; open for the outside judge)

- [x] CHK015 Is the place of the intent line in the order of steps fixed, with the outcome of each failed step? [Completeness, Spec §FR-010, FR-011] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met; ticked on the lead's order)
- CHK016 moved to MG-5228 (FR-005): the fields of the record before the start, without request text.
- CHK017 moved to MG-5228 (FR-006): how a record of a finished, failed or stopped send is closed.
- CHK018 moved to the studio's transport, which always gives a folder (`projects/<song id>` or `projects/studio-song`), and to MG-5228 (FR-007) for the showing.
- [x] CHK019 Is a call of a second window told apart from a dead one? [Coverage, Spec §FR-014] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met, the order in the reader (lock first, then records) is in the plan now; ticked on the lead's order)
- [x] CHK020 Do spec and MG-4716 describe one notice, not two? [Consistency, Spec §Who owns what] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met, and "Mark as seen" acts on the Claude Code group only, FR-017; ticked on the lead's order)
- [x] CHK021 Is the reason why the request journal isn't used for verb sends stated and right? [Assumption, Spec §Clarifications] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met; ticked on the lead's order)
- CHK022 no longer applies: the panel uses the owner's text 3 of MG-5231, not a sentence of MG-4725.

The lines without a box are not judged here: their requirement moved to the named feature (outside reader, reads-groups-1-2, 2026-12-31).

## Rework of 2026-12-25 (open for the outside judge)

CHK001 to CHK007 and CHK009 to CHK014 judged the task sends, which moved to MG-4789; they say nothing about the reworked text.

- CHK023 moved to MG-5228 (ruling 450): a call of the New song window is named at the next opening of any song.
- [ ] CHK024 - Is "text not saved" clearly separated from "possibly charged" and from a text withheld on purpose? [Clarity, Spec §FR-012, FR-019]
- [ ] CHK025 - Do `reply_saved` and the existing `reply_kept` keep separate meanings everywhere? [Consistency, Spec §Facts, FR-019]
- CHK026 moved to MG-4774: the shared append of two programs.
- [ ] CHK027 - Is every default sentence true in each case in which it is shown? [Consistency, Spec §Visible wording]
- CHK028 moved to MG-5228 (ruling 450): named once, at the next opening of a song, not at the start of the studio.

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
