# Intent History Requirements Quality Checklist: MG-2449

**Purpose**: Unit tests for the requirements of allowance reasons, recovered vs retry answers, the per-attempt facts,
history order, the old route, privacy and no-send rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all reason values of the allowance (none, session, journal_limit, no_role_budget) defined with the condition that selects each? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the tie rule defined when two remainders are equal? [Gap, Spec §FR-001]
- [x] CHK003 - Are the refusal paths that must carry the reason (journal budget, retry budget, linked ledger) all named? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the states from which the recovered-receipt route is refused listed? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK005 - Are all values of the edit fact defined? [Completeness, Spec §FR-005, FR-010]
- [x] CHK006 - Is the charge of a recovered answer, including a linked ledger attempt, specified? [Gap, Spec User Story 2]

## Requirement Clarity

- [x] CHK007 - Is "crossed a restart" defined by a stored, testable condition rather than wall time? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the history order defined precisely enough for a byte-comparable expected list (chain order, tie-break)? [Clarity, Spec §FR-006]
- [x] CHK009 - Is the headline reason defined when several dimensions clamp? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK010 - Is the recovered route consistent with MG-341 (the person still decides; an abandoned attempt never gets a late answer)? [Consistency, Spec §Edge Cases]
- [x] CHK011 - Do the retry and recovered marks combine consistently (both on a recovered retry) across stories and FRs? [Consistency, Spec User Story 2 §3, FR-004]
- [x] CHK012 - Are refusal codes kept identical to MG-340/485 while only messages gain the reason? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK013 - Does each AC of the ledger entry trace to a story, FR and SC? [Traceability, Spec §Traceability]
- [x] CHK014 - Are the planted reversions that must fail ac01 and ac02 stated? [Measurability, Spec User Stories 1-2]
- [x] CHK015 - Are SC-001..SC-005 countable (0 mislabels, 100% rows, 0 added requests)? [Measurability, Spec §Success Criteria]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are empty history, unlimited budgets, unknown costs and read-only workspaces covered? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the crash-test coverage defined for every existing kill point? [Coverage, Spec §FR-008, User Story 4]
- [x] CHK018 - Are mock and replay attempts covered so they never count as a real model's answer? [Coverage, Spec §Edge Cases]

## Old Route, Privacy and No-Send

- [x] CHK019 - Is the reading of records without the new field defined, and is claiming `recovered` for them excluded? [Completeness, Spec §FR-009]
- [x] CHK020 - Are prompts, responses, credentials, e-mail and paths excluded from every new field and output? [Coverage, Spec §FR-010]
- [x] CHK021 - Is it stated that reads and the recovered route never send, fetch, retry or resend, and that tests make zero outbound connections? [Coverage, Spec §FR-007, FR-004, FR-010]
- [x] CHK022 - Are the studio window parts named as a split rather than planned? [Scope, Spec §Assumptions, Plan §Splits]
