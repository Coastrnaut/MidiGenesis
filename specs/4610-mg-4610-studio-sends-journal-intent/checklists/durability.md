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
- [ ] CHK008 - Does the verb-send guide sentence agree with what the code keeps? [Consistency, Spec §FR-006] (reader T1R, 2026-12-24: right, after the fix: the one sentence did not hold for the Claude Code route, which keeps a calls.jsonl line and no ledger reservation; FR-006 and T010 now name each route)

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
- [ ] CHK016 Is every field of the intent line named, and is request text ruled out? [Clarity, Spec §FR-010]
- [ ] CHK017 Is "closed" defined for finished, failed and stopped sends? [Completeness, Spec §FR-012]
- [ ] CHK018 Is the case without a song or folder decided for writing and for showing? [Edge Case, Spec §FR-016, US3-6]
- [x] CHK019 Is a call of a second window told apart from a dead one? [Coverage, Spec §FR-014] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met, the order in the reader (lock first, then records) is in the plan now; ticked on the lead's order)
- [x] CHK020 Do spec and MG-4716 describe one notice, not two? [Consistency, Spec §Who owns what] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met, and "Mark as seen" acts on the Claude Code group only, FR-017; ticked on the lead's order)
- [x] CHK021 Is the reason why the request journal isn't used for verb sends stated and right? [Assumption, Spec §Clarifications] (reader a342638b0166c6120, 2026-12-25, report on User Story 3 at 4cb6e1dc69: met; ticked on the lead's order)
- [ ] CHK022 Does the wording agree with MG-4725's sentence for the same state? [Consistency, Spec §Visible wording]

CHK008 is open again: FR-006 changed on 2026-12-25.

## Rework of 2026-12-25 (open for the outside judge)

CHK001 to CHK007 and CHK009 to CHK014 judged the task sends, which moved to MG-4789; they say nothing about the reworked text.

- [ ] CHK023 - Are place, song id and showing of an unsaved song's intent line specified? [Completeness, Spec §FR-018, FR-014]
- [ ] CHK024 - Is "text not saved" clearly separated from "possibly charged" and from a text withheld on purpose? [Clarity, Spec §FR-012, FR-019]
- [ ] CHK025 - Do `reply_saved` and the existing `reply_kept` keep separate meanings everywhere? [Consistency, Spec §Facts, FR-019]
- [ ] CHK026 - Are two programs that write to one file covered with a measurable outcome? [Measurability, Spec §FR-020, SC-004]
- [ ] CHK027 - Is every default sentence true in each case in which it is shown? [Consistency, Spec §Visible wording]
- [ ] CHK028 - Is it specified how often a call is named, at the start and at song opening? [Clarity, Spec §FR-014, Clarifications]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
