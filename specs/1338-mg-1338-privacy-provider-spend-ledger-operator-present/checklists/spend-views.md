# Spend Views Requirements Checklist: What the operator sees of spend (MG-1338)

**Purpose**: Unit tests for the requirements of the operator spend views (built-AC aliasing, duplicate rule, held
reservation fields and resolution, ring attribution, per-song denominators and latency, privacy and offline, old route,
read-only)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Completeness

- [x] CHK001 Does the spec name the existing file and checks that already meet AC-1 and AC-5, and state that they are not changed? [Completeness, Spec §Already built, §FR-001] — met: "Already built" names include/midigenesis/ai/audit_cost.h, src/ai/consent/audit_cost.cpp, src/cli/studio/studio_audit.cpp and the two backlog.rr19_0014 checks; FR-001 says unchanged
- [x] CHK002 Are all fields of a held reservation listed (id, date, amount, role, provider, resolution) with what each holds when missing? [Completeness, Spec §FR-004] — met after fix: FR-004 now says what date and role hold when the dispatch line lacks them; data-model HeldReservation
- [x] CHK003 Is every resolution state defined with the operator step it points to? [Completeness, Spec §FR-005] — met: FR-005 defines awaiting_result, journal_settled, journal_missing and says each names the existing operator step; contract lists the step text
- [x] CHK004 Are the per-song figures (per attempted, per accepted, latency of attempts and of songs) all defined with their denominators? [Completeness, Spec §FR-007] — met: FR-007 (per attempted over songs with an attempt, per accepted over accepted songs, each with its denominator; latency count/min/median/p90/max in whole seconds for attempts and accepted songs)

## Requirement Clarity

- [x] CHK005 Is the duplicate rule precise about what folds (letter case, outer spaces) and what does not (inner differences)? [Clarity, Spec §FR-002, Edge Cases] — met: FR-002 (ASCII letter case and leading/trailing spaces fold) and Edge Cases (inner differences such as space vs underscore do not)
- [x] CHK006 Is "local compute" defined so a reader can tell which attempts it covers? [Clarity, Spec §Assumptions, §FR-008] — met after fix: Assumptions define local compute by route (`cli`, `mock` run on this machine, vs `api`), FR-008 keeps every route with a per-route row; US4 and research R5 aligned
- [x] CHK007 Is the percentile rule stated so two readers compute the same median and 90th percentile? [Clarity, Spec §Clarifications, §FR-013] — met: Clarifications Q2 and FR-013 (nearest rank, position ceil(p/100 x n) of the sorted whole-second list; empty with count 0)
- [x] CHK008 Is the rule that attributes held share requests to the key ring stated, with what happens to the remainder in both directions? [Clarity, Spec §FR-006, §FR-013] — met: Clarifications Q4, FR-006 and FR-013 (cloud-provider dispatches on the ring route are the ring's; remainder unattributed when positive, overattributed when negative, never hidden)

## Requirement Consistency

- [x] CHK009 Is the reading of AC-5's "unknown costs marked upper bounds" consistent with MG-3080's passed rule (upper bound only with a ceiling)? [Consistency, Spec §US1, §Already built] — met: US1 scenario 2 (unknown cost only as upper bound or unbounded) matches "Already built" and research R1 (MG-3080's ceiling rule kept)
- [x] CHK010 Are amount units consistent across the views (micro-USD for held amounts, MG-1376's figures for songs) with no second pricing? [Consistency, Spec §FR-009] — met after fix (plan step): FR-009 now gives micro-USD for held amounts (the driver's existing round-up) and MG-1376's figures unchanged for songs; data-model SongCostView says the same
- [x] CHK011 Does the "accepted" definition match MG-1376's, so the two views never disagree on a count? [Consistency, Spec §Assumptions] — met: Assumptions take MG-1376's accepted rule (delivered cell, or a picked one with --picks) and the view reads MG-1376's report, so counts cannot differ

## Scenario and Edge Case Coverage

- [x] CHK012 Are the zero-accepted, missing end time and unknown cost cases defined with a result other than 0? [Edge Case, Spec §Edge Cases] — met: Edge Cases (no accepted song → undefined with reason; no end time → latency missing, cost by the run's spend rule; unknown cost → "at least")
- [x] CHK013 Is an unreadable spend file line covered (counted and named, not skipped)? [Edge Case, Spec §Edge Cases] — met: Edge Cases (an unreadable spend file line is counted and named by line number); data-model `unreadable_lines`
- [x] CHK014 Is a missing or unreadable key-ring ledger covered without losing the share lists? [Edge Case, Spec §Edge Cases] — met: Edge Cases (no key-ring ledger: the ring part says unreadable as today, the share lists still print); contract keeps exit 3 for an unreadable ledger
- [x] CHK015 Is a held request whose journal already holds the result distinguished from a plainly held one? [Coverage, Spec §FR-005, Edge Cases] — met: FR-005 (journal_settled vs awaiting_result) and Edge Cases (a held request with a settle line is listed as resolvable by the existing reconcile step)

## Non-Functional, Privacy and Safety

- [x] CHK016 Is it explicit that the views never change, merge or remove a budget, a spend file, a journal or the ring ledger? [Safety, Spec §FR-003, §FR-011] — met after fix: FR-003 (budgets) plus FR-011 now names the song store, spend files, journals, the ring ledger and run folders as never written
- [x] CHK017 Is it explicit that no view contacts a provider, reserves, sends, resends or switches a provider or key? [Safety, Spec §FR-011] — met: FR-011 (no provider contact, reservation, send, resend or provider/key switch; reservation before send untouched)
- [x] CHK018 Is the list of what the views must never print (prompt, answer, key, credential, e-mail, path) explicit? [Privacy, Spec §FR-010] — met: FR-010 lists prompt, answer, key, credential, e-mail and path; contract next steps carry no path
- [x] CHK019 Is the old route defined for files written before this feature (no dates, no end times)? [Compatibility, Spec §FR-012] — met: FR-012 (older spend files without dates and run folders without end times: field shown as missing, existing totals unchanged); Clarifications Q5
- [x] CHK020 Is the exit status of the changed views stated so existing callers are not broken? [Compatibility, Spec §FR-013, Gap] — met after fix: FR-013 now keeps the exit statuses of both changed views; contract lists them unchanged

## Acceptance Criteria Quality

- [x] CHK021 Does each of the five ledger acceptance items map to a story, a requirement and a planted failure? [Traceability, Spec §Traceability, §SC-002] — met: Traceability maps AC-1..AC-5 to stories and FRs; the input block and SC-002 name the five planted failures
- [x] CHK022 Is the operator-run part separated from the agent-doable part, with no live call planned? [Scope, Spec §Who does what] — met: "Who does what" (reading real data and resolving holds are the operator's; agents use planted data and mocks) and SC-004 (no provider, 0 USD)
- [x] CHK023 Is the dependency of AC-2 on MG-1376 (and of AC-4 on MG-1336's journal reader) stated with what happens before they land? [Dependency, Gap] — met after fix: Assumptions now say AC-4 is built after MG-1336 and the AC-2 split after MG-1376, with no stand-in; plan Shared with aligned

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
