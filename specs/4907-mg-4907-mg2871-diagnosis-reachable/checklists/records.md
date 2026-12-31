# Checklist: records, privacy and money (MG-4907)

**Purpose**: Quality of the requirements for reading and extending run records
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reviewer found the requirement well written. The writer leaves every item open.

## Completeness

- [ ] CHK001 Is it stated for every kind of missing fact (length, notes, tokens, end of the request) what the person reads instead? [Completeness, Spec §FR-004, Edge Cases]
- [ ] CHK002 Are the two kinds of run folder and the refusal of any other folder defined? [Completeness, Spec §FR-002, FR-009]
- [ ] CHK003 Are the runs that write the diagnosis named one by one? [Completeness, Spec §FR-005]

## Clarity

- [ ] CHK004 Is "a note that can be recovered" defined so that two readers count the same? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is the difference between "reply", "request", "never sent" and "without a known end" defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is it clear which song counts as one without a usable plan and which as not sent yet? [Clarity, Spec §Clarifications]

## Consistency

- [ ] CHK007 Do FR-005 and User Story 3 agree on what the log line can know and what only the result file says? [Consistency]
- [ ] CHK008 Do the statuses and causes match MG-2871's, with `unknown` as the only addition? [Consistency, Spec §FR-001]

## Privacy and money

- [ ] CHK009 Is it stated which data the diagnosis may hold, and is reply text excluded? [Coverage, Spec §FR-008]
- [ ] CHK010 Is it stated that sends, bookings, stops, the spend file and exit codes stay as they are, in a form that can be measured? [Measurability, Spec §FR-007, SC-005]

## Older records and faults

- [ ] CHK011 Are older records, a half-written line, a repeated line and a run that is still going covered? [Coverage, Spec §User Story 2, Edge Cases]
- [ ] CHK012 Is the planted fault of the acceptance named with the place where it must be caught? [Acceptance Criteria, Spec §FR-010]
