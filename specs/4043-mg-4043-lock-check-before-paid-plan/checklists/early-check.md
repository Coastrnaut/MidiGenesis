# Early Check Checklist: A locked song refuses the AI song request before the planning request is sent

**Purpose**: Requirements quality of the two refusals: before the payment and before the approval
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is everything that must not happen after the first refusal listed (request, record, budget, consent)? [Completeness, Spec FR-002] Met: FR-002 names all four.
- [x] CHK002 Is everything that must not be stored after the second refusal listed? [Completeness, Spec FR-004] Met: FR-004: session and approval; scenario 2.2 adds requests and the song.
- [x] CHK003 Is it specified what stays on the page after each refusal? [Completeness, Spec FR-003, FR-005] Met: FR-003 and FR-005; the contract says which step.
- [x] CHK004 Are the texts of both refusals written down? [Completeness, Contract refusals] Met: contracts/refusals.md has both texts in full.

## Requirement Clarity

- [x] CHK005 Is it clear which plan is tried before a plan exists? [Clarity, Spec Clarifications] Met: First clarification: the plan of the built-in planner from the same brief.
- [x] CHK006 Is it clear which locks refuse and which let the request through? [Clarity, Spec Clarifications, FR-001] Met: Second clarification: only a lock that this plan cannot keep refuses.
- [x] CHK007 Is the order of saving the brief, the lock question and the connection defined? [Clarity, Research D4] Met: Research D4, and the last clarification puts the lock before the connection.

## Requirement Consistency

- [x] CHK008 Do FR-001 and FR-004 name one deciding rule, the one of the session start? [Consistency, Spec FR-001, FR-004] Met: FR-001 names the rule of the session start; FR-004 checks "that very plan, with the rule of FR-001"; research D3 has one decider. (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: FR-004 names the rule of FR-001; both checks use the same rule and the same plan, ai_song_flow.cpp, as the session start, composer_session.cpp:283 and :349.)
- [x] CHK009 Does the repair question fit the statement that a refused song is not paid for? [Consistency, Spec Clarifications] Met: Third clarification: the repair belongs to the request already paid.

## Acceptance Criteria Quality

- [x] CHK010 Can "no request, no budget" be counted? [Measurability, Spec SC-001] Met: SC-001 counts requests, records and reservations.
- [x] CHK011 Is there a planted failure for each ledger criterion? [Acceptance Criteria, Spec SC-004, SC-005] Met: SC-004 for AC-1. AC-2 had none; SC-005 was added for it.

## Scenario and Edge Case Coverage

- [x] CHK012 Are a lock during the request and a lock during the review both covered? [Coverage, Spec Story 2] Met: Scenarios 2.1 and 2.2; a lock during the review meets the same check (Story 2, first sentence).
- [x] CHK013 Is the case that the page cannot foresee stated openly? [Edge Case, Spec Edge Cases] Met: Fourth edge case says that the request is paid and the approval refuses.
- [x] CHK014 Are unreadable locks, a missing connection and a classic song covered? [Edge Case, Spec Edge Cases] Met: Edge cases 2, 6 and 7.
- [x] CHK015 Is the way back after each refusal specified? [Recovery, Spec 1.3, 2.3] Met: Scenarios 1.3 and 2.3.

## Non-Functional Requirements

- [x] CHK016 Is it required that songs without locks send the same bytes? [Coverage, Spec FR-006] Met: FR-006, SC-003.
- [x] CHK017 Is it required that the check itself never contacts an AI? [Privacy, Spec FR-007] Met: FR-007.

## Dependencies and Assumptions

- [x] CHK018 Is the dependency on MG-3947 stated? [Dependency, Spec Assumptions] Met: First assumption.

## Notes

- Custom checklist; `/speckit-implement` reads its state and does not change it.
