# Money and records Checklist: Compose with Claude keeps a call record when the song has no song folder

**Purpose**: Judge whether the requirements about money, records and notices are complete, clear and consistent before the build
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside reader judges these items. `[x]` means that the reader found the requirement well written; it doesn't mean that anything
is built. The author ticks a box only from the reader's report (S1).

## Entered before the send

- [x] CHK001 (S1) Is it stated for each kind of request (plan, repair) that it is entered before it leaves? [Completeness, Spec §FR-001]
- [x] CHK002 (S1) Is the longest wait for the record given as a number, and what happens after it? [Clarity, Spec §FR-002]
- [x] CHK003 (S1) Is it stated that the check and the entry are one step for all studios? [Clarity, Spec §FR-003]
- [x] CHK004 (S1) Is it stated which ways of Compose are entered and which are not, with the reason? [Coverage, Spec §FR-014, Clarifications]

## A record that can't be used

- [x] CHK005 (S1) Are missing, damaged, not writable, busy and written by a newer version each covered by a requirement or an edge case? [Coverage, Spec §FR-009, Edge Cases]
- [x] CHK006 (S1) Is the difference between "never used before" and "was there and is gone" defined, so that it can be tested? [Clarity, Spec §FR-009, Key Entities]
- [x] CHK007 (S1) Does every refusal have a way on that works in that case, and is it named? [Completeness, Spec §FR-009, §FR-010]
- [x] CHK008 (S1) Is it stated that a damaged file is kept and who may replace the record? [Completeness, Spec §FR-010]
- [x] CHK009 (S1) Is the known limit of a deleted data folder named? [Assumption, Spec Edge Cases]

## Limits across restarts

- [x] CHK010 (S1) Are requests, tokens and cost each named as limits that hold after a restart? [Completeness, Spec §FR-004, SC-002]
- [x] CHK011 (S1) Is it stated how a request without a known end counts? [Clarity, Spec §FR-005]
- [x] CHK012 (S1) Is the shared count of all songs without a song folder stated together with its drawback and the open owner question? [Clarity, Clarifications]
- [x] CHK013 (S1) Is the border to songs with a song folder free of contradictions between the user stories and the requirements? [Consistency, Spec §FR-004, §FR-012, §FR-016]

## The notice

- [x] CHK014 (S1) Is it stated what the notice names and which requests it leaves out? [Completeness, Spec §FR-006]
- [x] CHK015 (S1) Is "once" defined, also for a stop while the notice is shown and for two studios that start together? [Clarity, Spec §FR-007, Edge Cases]
- [x] CHK016 (S1) Does the spec avoid claiming that a request was billed? [Consistency, Spec §FR-006]
- [x] CHK017 (S1) Is it stated what a window does that asks no questions? [Coverage, Spec Edge Cases]

## Two studios

- [x] CHK018 (S1) Is it stated how a running studio is told from one that has ended, and what must not be used for it? [Clarity, Spec §FR-008]
- [x] CHK019 (S1) Is the case covered that a window closes while its request still waits? [Coverage, Spec Edge Cases]
- [x] CHK020 (S1) Can "exactly one request" be measured, with a number of tries? [Measurability, Spec §SC-004]

## Start a new count

- [x] CHK021 (S1) Is it stated what the new count covers with a song folder and without one? [Clarity, Spec §FR-010, US5]
- [x] CHK022 (S1) Is it stated that only the person can start it, and that it sends nothing? [Completeness, Spec §FR-010, §FR-013]

## Privacy and sending

- [x] CHK023 (S1) Is it listed what the record holds and what it must never hold? [Completeness, Spec §FR-011]
- [x] CHK024 (S1) Is it stated that nothing is sent again and that the provider isn't changed without a word? [Completeness, Spec §FR-013]
- [x] CHK025 (S1) Is it stated how long the rows stay and who can delete them? [Completeness, Clarifications, Spec §FR-011]

## Evidence

- [x] CHK026 (S1) Does every requirement name a scenario, a test or a reading that shows it? [Traceability, Plan, requirements table]
- [x] CHK027 (S1) Is there a planted fault for each protection? [Traceability, Spec §SC-007, Plan]
- [x] CHK028 (S1) Are the words that wait for the owner's yes named, with their file? [Dependency, Spec Assumptions]

## Notes

- An item that isn't met is answered in the spec or the plan first and judged again.
- Source S1 of the ticks, set by hand: the outside reader's report of 2026-12-28 on 2cbffcdf18, closeout/converge-5309-code.md, question 4.
