# Account Checklist: CLI config folder pass-through (MG-3911)

**Purpose**: check that the requirements for passing, recording and protecting the login folder are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the code is done.

## Pass-through

- [x] CHK001 Is it stated that sends and usage reads receive the same value? [Completeness, Spec §FR-001] — FR-001: for sends and for usage reads alike
- [x] CHK002 Is the empty value defined? [Edge Case, Spec §FR-001] — FR-001 and the first edge case: not passed, treated as not set
- [x] CHK003 Is it stated that no other dropped variable is let through? [Clarity, Spec §FR-001] — FR-001: every other variable that was dropped is still dropped

## Recording and refusing

- [x] CHK004 Is it stated where the folder is recorded and when? [Completeness, Spec §FR-002] — FR-002: consent.json at consent, and every attempt record
- [x] CHK005 Are both directions of set against not set defined? [Coverage, Spec §FR-003] — FR-003 and Story 2, scenarios 1 and 2
- [x] CHK006 Are all moments listed at which the folder is compared? [Completeness, Spec §FR-003] — FR-003: start, background runner, interleave, each send, after a wait; FR-010 for the hold of a session limit
- [x] CHK007 Is the comparison rule exact (slashes, dots, upper and lower case)? [Clarity, Spec §Edge Cases, Clarifications] — Edge Cases (slash, dots, case) and two clarifications
- [x] CHK008 Does each refusal have one code and exit code? [Clarity, Spec §FR-003, §FR-004] — FR-003 and FR-004 exit 2; the pause's exit 4 is in the contract
- [x] CHK009 Is it stated how a person changes the login on purpose? [Coverage, Spec §User Story 2] — Story 2, scenario 3 and the last clarification
- [x] CHK010 Is it stated which login a typed-in usage reading belongs to? [Gap, Spec §Assumptions] — last assumption (added in the first review)

## Privacy

- [x] CHK011 Are all forbidden actions on the folder listed, the check that it exists included? [Completeness, Spec §FR-005] — FR-005: open, list, copy, create, log, check that it exists
- [x] CHK012 Is the personal content of the path itself addressed? [Assumption, Spec §Assumptions] — second assumption: may hold the user name
- [x] CHK013 Is the API-key refusal stated for both cases? [Consistency, Spec §FR-006] — FR-006: with the folder set or not

## Unchanged behaviour

- [x] CHK014 Can "as before" be checked objectively, earlier consents included? [Measurability, Spec §FR-007, §SC-004] — FR-007 names environment, fields, output and an earlier consent.json
- [x] CHK015 Is the effect on other users of the same environment list stated? [Dependency, Spec §Assumptions] — third assumption: the studio's sends

## Notes

- `/speckit-implement` reads the marks and does not change them.
- First ticked in one step on 2026-12-22; cleared and judged again item by item the same day (the note after each item).
  CHK010 had been a gap; an assumption was added to the spec.
