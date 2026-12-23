# Retry and Resend Safety Checklist: Retry only the rate-limited plan request (MG-1316)

**Purpose**: Unit tests for the requirements on when the retry may send, what it sends and what it must leave alone
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 - Is "no send until retry" stated for every trigger that could send (timer, refresh, reopen, panel shown)? [Completeness, Spec §FR-001, Edge Cases] — FR-001 (no timer, reopen or refresh), scenario 1 (wait, refresh, panel shown), Edge Case reopen.
- [x] CHK002 - Is "exactly one request" per press stated, including a second rate-limit answer? [Completeness, Spec §FR-003, Story 1 scenario 6] — FR-003 (one press, one request), scenario 6 (2 sends after one press, never 3).
- [x] CHK003 - Is "the same request" defined by checkable properties (brief hash, base plan, request digest)? [Completeness, Spec §Terms, FR-004] — Terms "The failed request", FR-004 (same digest), research R2 (digest is the record of what was sent).
- [x] CHK004 - Is "brief unchanged" defined (no new brief save, no Brief tab read)? [Completeness, Spec §FR-005] — FR-005, scenario 3 (same brief records), SC-003 (count and content), research R3.
- [x] CHK005 - Is "plan unchanged" defined (stored proposals, adopted plans, the plan in review)? [Completeness, Spec §Terms, FR-005] — Terms "Stored plan", FR-005, scenario 3, contract invariant (plan events other than the new attempt unchanged).
- [x] CHK006 - Is the record written before the retry is sent specified, with its link to the failed attempt? [Completeness, Spec §FR-003, Clarifications] — FR-003 (write-ahead, `retryOf`, person's retry), Clarification 1, data-model request event fields.

## Requirement Clarity

- [x] CHK007 - Is "rate limited" defined by a stored failure kind rather than message wording? [Clarity, Spec §Terms] — Terms "Rate limited" (failure kind `rate_limited` stored with the attempt), research R4.
- [x] CHK008 - Is it clear which request is repeated when the rate limit hit a repair or continuation turn? [Clarity, Spec §Clarifications, FR-004] — Clarification 2 and FR-004 (the attempt's first request, also when a later turn was limited).
- [x] CHK009 - Is "stage" in the ledger text mapped to a concrete step, with the other step named as out of scope? [Ambiguity, Spec §Reading, Assumptions] — Reading "Scope" (AI plan step; Generate out), Assumptions bullet 1.
- [x] CHK010 - Is the wording the musician sees after the failure specified (rate limited, nothing automatic, what Retry does)? [Clarity, Spec §FR-008] — FR-008; exact text in contracts/plan-retry.md "Rate-limited status text".

## Requirement Consistency

- [x] CHK011 - Is the retry consistent with the rule that provider failures are never resent automatically? [Consistency, Spec §Clarifications] — Clarification 5 (recorded as the person's action), FR-001, Assumptions (provider-level retries stay off).
- [x] CHK012 - Is the retry consistent with the rule that every request is recorded before it is sent? [Consistency, Spec §FR-003] — FR-003 (same write-ahead rule), plan Constitution Check "Save before request".
- [x] CHK013 - Do the "Retry this step" and "Ask for a new plan" actions have distinct, non-overlapping meanings? [Consistency, Spec §Story 1 scenario 4] — Reading (new plan saves the brief again from the Brief tab; Retry repeats the failed request), scenario 4, Edge Cases (other provider, changed brief point to "Ask for a new plan").

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failures other than rate limited excluded from Retry? [Coverage, Spec §Story 1 scenario 7, FR-002] — scenario 7 (refused, unreachable, too large, truncated), FR-002, contract error `orch.llmplan.not_rate_limited`.
- [x] CHK015 - Is the reopen case (song closed and opened after the failure) addressed, with no contact on reopen? [Coverage, Spec §Edge Cases] — Edge Case 1 (Retry offered again from the records, no automatic contact), Assumptions "Persist".
- [x] CHK016 - Is a changed connection (other provider or model, or none) addressed with no silent switch? [Coverage, Spec §FR-006, Edge Cases] — FR-006 (both labels named, nothing sent), Edge Cases 2 and 3.
- [x] CHK017 - Are double press, read-only song and cancel during retry addressed? [Edge Case, Spec §Edge Cases] — Edge Cases (busy rule ignores the second press; read-only records and sends nothing; cancel as for any plan request).
- [x] CHK018 - Is a Brief tab edit made after the failure addressed (not sent, not saved)? [Edge Case, Spec §Story 1 scenario 4] — scenario 4, FR-005 (no Brief tab read).
- [x] CHK019 - Is the case where the stored brief no longer matches the failed request after a reopen addressed? [Edge Case, Gap] — fixed at review: new Edge Case "After a reopen, the brief stored in the song no longer gives the same request" (nothing sent, "Ask for a new plan" named); plan step 2 and contract `orch.llmplan.retry_changed` already guarded it.

## Non-Functional, Privacy and Spend

- [x] CHK020 - Is it stated that the retry passes through the same consent, budget and privacy chain, and that a refusal there sends nothing? [Non-Functional, Spec §FR-007] — FR-007, Clarification 4 (no extra dialog; the chain asks by its own rules).
- [x] CHK021 - Is it stated that a retry never switches to another provider or key? [Non-Functional, Spec §FR-006] — FR-006 ("no silent switch to another provider or key").
- [x] CHK022 - Is it stated that tests use mock providers only and that mocks never count as real models? [Non-Functional, Spec §FR-009] — FR-009, quickstart (scripted provider labelled as a mock, no network).
- [x] CHK023 - Is the accessibility of the new action specified (accessible name)? [Accessibility, Spec §Clarifications] — Clarification 3 (accessible name "Retry the rate-limited plan request"), contract button entry.

## Acceptance Criteria and Planted Fault

- [x] CHK024 - Are send counts stated as numbers at each point (after failure, after wait, after one press)? [Measurability, Spec §SC-001, SC-002] — SC-001 (1 until the press), SC-002 (exactly 2), scenarios 1, 2, 6.
- [x] CHK025 - Is the planted skip-the-step fault described concretely enough to fail the same assertions? [Acceptance Criteria, Spec §Story 1 scenario 8, SC-004] — scenario 8 (resave and Brief tab, send before press, send twice), research R5 (three planted flows, same assertions).
- [x] CHK026 - Is the proposed split (role-stage retry) named with its reason? [Dependency, Spec §Assumptions] — Assumptions bullet 1 (roles fall back offline role by role), plan "Splits".

## Notes

- Items reviewed one at a time; each tick carries a note naming the section that meets it.
