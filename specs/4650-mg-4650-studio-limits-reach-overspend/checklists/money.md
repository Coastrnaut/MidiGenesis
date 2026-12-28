# Money Safety Checklist: The person's spending limits reach the song's stored spending

**Purpose**: Requirements quality for money safety (unit tests for the English of spec.md, plan.md and the contract)
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the requirement met, in writing, naming the source and sha
(tick rule, owner 12-26). The builder ticks no box. `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [x] CHK001 Is it stated, for each of the three limits (requests, tokens, cost), that a restart, a new window or a provider switch never starts the count again? [Completeness, Spec §FR-001, §FR-006]
- [x] CHK002 Does the spec say exactly which stored periods count (label forms, ways in that are excluded) and why the excluded ones don't make room for money? [Completeness, Spec §Clarifications Q1]
- [x] CHK003 Is the start of the count defined both with a stored renewal and without one? [Completeness, Spec §Clarifications Q2, §FR-001]
- [ ] CHK004 Are reservations still open (sent, no answer) and uncertain rows required to count, whatever their time? [Completeness, Spec §Edge Cases, §FR-001]
- [x] CHK005 Is it required that an attempt with an unknown cost never counts as zero, and what happens to a cost limit then? [Completeness, Spec §Edge Cases]
- [x] CHK006 Is an unreadable ledger defined in full (a store error, a damaged row, a period that can't be summed) with "nothing paid is sent" and the reason told? [Completeness, Spec §FR-004]
- [x] CHK007 Is the person's way out stated when the song's total reaches a limit (raise the limit at the named page), and is the missing renewal action named as a known limit? [Completeness, Spec §Clarifications Q3, Plan research R7]
- [x] CHK008 Is the way (Claude or a local model) part of the requirements, so free local requests never count against a paid limit and old and new rows both count? [Gap, Plan research R3]
- [x] CHK009 Are all known limits named where a person can read them (songs without a workspace, Provider studio test batches, no renewal action)? [Completeness, Plan research R7]

## Requirement Clarity

- [x] CHK010 Is "the song's total since renewal" defined with the counting rule (which charge each row state carries) rather than left to the reader? [Clarity, Spec §Key Entities]
- [x] CHK011 Are the refusal words specified so they name the limit, what the song used, this request's worst case and the page where the limit is set? [Clarity, Spec §FR-002, Contract §Words]
- [x] CHK012 Is it clear which requests count as "can cost money" for FR-004 and which go as today? [Clarity, Spec §FR-004, §US2 AS2]
- [x] CHK013 Is the profile text of a row specified exactly (form, length, fallback when it can't be derived)? [Clarity, Spec §FR-007, Plan research R3]

## Requirement Consistency

- [x] CHK014 Do FR-003 (one period per window) and FR-001 (the check spans periods) agree, with no row written into another window's period? [Consistency, Spec §FR-001, §FR-003]
- [x] CHK015 Is the change to MG-4735's restart test (resumeInNewWindow) named and consistent with FR-006? [Consistency, Plan research R6]
- [x] CHK016 Do the existing words that advise "open the studio again to start a new count" agree with FR-006 after this feature? [Conflict, Plan §Owner texts item 3]
- [ ] CHK017 Do the guide's sentences about restarts and renewals agree with the requirements and the known limits? [Consistency, Plan §Owner texts item 4]

## Acceptance Criteria Quality

- [x] CHK018 Is each success criterion a count that a test can read (requests sent, rows over the limit, rows naming the id)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK019 Does SC-005 require a plant per requirement, with the plant for "record-only limits" named? [Acceptance Criteria, Spec §SC-005]
- [x] CHK020 Does SC-003 define the two-window race well enough (how many runs, what "over the limit" means) to be repeated? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK021 Are the primary (fits), refused (would cross), renewal and two-window scenarios each given Given/When/Then? [Coverage, Spec §US1]
- [x] CHK022 Is the scenario of a ledger that becomes unreadable between two sends of one window covered? [Coverage, Exception Flow, Spec §US2]
- [x] CHK023 Is it covered that a refusal reserves nothing, so no row and no later charge remain from it? [Coverage, Spec §US1 AS2]
- [x] CHK024 Are adopted reservations (made before an explicit send, MG-494) required to meet the same check? [Gap, Contract §Decorator]

## Edge Case Coverage

- [x] CHK025 Are periods in the old label forms and rows written before this feature covered? [Edge Case, Spec §Edge Cases]
- [x] CHK026 Is a limit lowered below what the song already used covered (the next request refused, nothing changed in the record)? [Edge Case, Spec §Edge Cases]
- [ ] CHK027 Is a read-only window covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK028 Is a bound given for the time one reservation may take with many earlier windows? [Non-Functional, Plan §Technical Context]
- [x] CHK029 Is it stated that nothing in this feature sends, resends or settles a request by itself? [Non-Functional, Spec §FR-008]
- [x] CHK030 Is the profile id stated to be nonsecret (no key, address path or e-mail)? [Security, Plan §Constitution Check VII]

## Dependencies & Assumptions

- [x] CHK031 Is the dependency on feat/mg-5239-paid-client named, with what it changes and what it doesn't? [Dependency, Plan §Base, Spec §Assumptions]
- [x] CHK032 Is the assumption that the ledger's admission rule counts open and unknown-cost rows safely backed by a reference? [Assumption, Spec §Assumptions]
- [x] CHK033 Is the rule that new words go to words-ad7e-g12.md, and that none of them is a privacy or consent text, stated? [Traceability, Spec §FR-009, Plan §Owner texts]

## Notes

- All boxes stay open until an outside reader's written report; the builder's own reading is not a source for a tick.
