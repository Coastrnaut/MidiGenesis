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
- [x] CHK008 - Does the verb-send guide sentence agree with what the code keeps? [Consistency, Spec §FR-006] (reader T1R, 2026-12-24: right, after the fix: the one sentence did not hold for the Claude Code route, which keeps a calls.jsonl line and no ledger reservation; FR-006 and T010 now name each route)

## Scenario Coverage

- [x] CHK009 - Is the failed intent save covered with its pause code and reservation release? [Exception Flow, Spec §FR-002] (reader T1R, 2026-12-24: right; the release is in recordLinkedIntent, provider_budget.cpp:930-933)
- [x] CHK010 - Are adopted reservations (MG-494), read-only songs and repeated sends of one task covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right; T006 covers all three)

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 and SC-002 be measured with the stand-in provider alone? [Measurability] (reader T1R, 2026-12-24: right)
- [x] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: SC-003 now names, per plant, the test that turns red and the logs; plants added for the panel binding and FR-002/004/005, tasks T011)

## Scope

- [x] CHK013 - Is the owner's other choice (fix the guide only) named? [Scope, Spec §Clarifications] (reader T1R, 2026-12-24: right)
- [x] CHK014 - Is the split rule for an oversized change stated? [Assumption, Spec §Assumptions] (reader T1R, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
