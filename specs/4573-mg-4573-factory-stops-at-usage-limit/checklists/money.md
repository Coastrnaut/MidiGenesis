# Money and stop rules checklist: the factory's usage headroom (MG-4573)

**Purpose**: unit tests for the requirements of the headroom refusal (money, stop, wording, user paths)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the limit for each window (five-hour, weekly) named with its source (arm field, owner decision)? [Completeness, Spec §FR-001, Assumptions] (re-read 2026-12-25 after rulings 327 and 356: right; five-hour: the arm's pause limit; weekly: only the 100% stop, decisions 338 and 341)
- [x] CHK002 - Is the estimate defined for each window separately, with what counts as one song's use? [Completeness, Spec §FR-002] (re-read 2026-12-25: right; one window now, the five-hour one; one song's use is its rise divided by the songs going, with the reading times, the recovery end and the full report after a reply without a five-hour figure)
- [x] CHK003 - Is the behaviour before any settled song defined, with and without the arm's planned figure? [Completeness, Spec §FR-002, US2-2] (reader a718, 2026-12-24: right)
- [x] CHK004 - Are the halt codes, run states and exit codes all named? [Completeness, Spec §FR-003, contracts] (reader a718, 2026-12-24: right)
- [x] CHK005 - Are all three places where the person reads the reason named? [Completeness, Spec §FR-004, SC-003] (reader a718, 2026-12-24: right)

## Requirement Clarity

- [x] CHK006 - Is "reaches the limit" exact (at or above) and the same for both windows? [Clarity, Spec §FR-001] (re-read 2026-12-25: right; "would reach or pass" = at or above; only the five-hour window has the check)
- [x] CHK007 - Is "started, unsettled sends" defined so a reviewer can count them with 2+ jobs? [Clarity, Spec §FR-001, Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK008 - Is the message text given word for word, with each figure's place? [Clarity, Spec §US2-1, contracts] (re-read 2026-12-25: right after the second session: refusal, whole-limit and wait texts in FR-003/FR-004 and US2-1)

## Requirement Consistency

- [x] CHK009 - Do the pause/stop choices agree with today's five-hour pause and weekly stop (MG-3910, decision 341)? [Consistency, Spec §FR-003] (re-read 2026-12-25: right; one pause code, the weekly stop at 100% unchanged, the whole-limit pause before the reset wait)
- [x] CHK010 - Does the no-override rule agree with the consent rules (a new plan, a new consent)? [Consistency, Spec §FR-008, Clarifications] (reader a718, 2026-12-24: right)
- [x] CHK011 - Does the new arm field's place in the plan hash agree with the consent staleness rule? [Consistency, Plan §Constitution Check] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK012 - Are unsettled, zero and negative uses (a reset between before and after) covered? [Edge Case, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK013 - Are rerun, interleave and typed-in readings covered by the same rule? [Coverage, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK014 - Is the kill-and-rerun case written so nothing refused is sent by itself? [Recovery, Spec §FR-005, User paths] (reader a718, 2026-12-24: right)
- [x] CHK015 - Is "unchanged below the limit" measurable (records, events, sends)? [Measurability, Spec §FR-006, SC-002] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK016 - Does each user path name a real entry point (the binary, or the Run page offscreen), not an inner function? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK017 - Does each path give INPUT that would show the fault, and a NOT control? [Coverage, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK018 - Does each FR and SC name its test and where it runs (gate, CI docs)? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)
- [x] CHK019 - Is the window path's dependency on the offscreen runner (MG-4572) stated? [Dependency, Spec §User paths] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK020 - Are the neighbouring ids of part F named, with what this feature leaves to them? [Dependency, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK021 - Is each promise text listed for converge with its test? [Traceability, Spec §Assumptions, FR-007] (reader a718, 2026-12-24: right)
- [x] CHK022 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
