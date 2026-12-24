# Hold timing checklist: the usage hold before each song (MG-4462)

**Purpose**: unit tests for the requirements of when and where the hold is asked
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is "the usage hold" defined with all its sources (extra usage, a lane's note, an unreadable state)? [Completeness, Spec §The usage hold, Key Entities] (reader a718, 2026-12-24: right)
- [x] CHK002 - Is the place of the last look named relative to the program check and the start? [Completeness, Spec §FR-001, contracts] (reader a718, 2026-12-24: right)
- [x] CHK003 - Are both entry points (command line, studio) required to ask the same hold? [Completeness, Spec §FR-004] (reader a718, 2026-12-24: right)
- [x] CHK004 - Are the refused song's record and the run's state defined? [Completeness, Spec §FR-007, data-model] (reader a718, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 - Is "right before its start" exact enough to place it after the program check? [Clarity, Spec §US1-2, FR-001] (reader a718, 2026-12-24: right)
- [x] CHK006 - Is the message given with the hold's end time? [Clarity, Spec §US1-1] (reader a718, 2026-12-24: right)

## Requirement Consistency

- [x] CHK007 - Does "unknown is a hold" agree with MG-4198 FR-005? [Consistency, Spec §Edge Cases, FR-002] (reader a718, 2026-12-24: right)
- [x] CHK008 - Does the stop agree with today's handling of `cli.usage.extra_usage` and with `--wait-for-reset`? [Consistency, Spec §Clarifications, Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK009 - Is the relation to MG-4321's AC-3 stated without editing that feature? [Dependency, Spec §Assumptions] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK010 - Are two jobs, a hold that ends, typed figures and the mock route covered? [Coverage, Spec §Edge Cases, FR-003] (reader a718, 2026-12-24: right)
- [x] CHK011 - Is the kill-and-rerun case covered, with no start? [Recovery, Spec §User paths] (reader a718, 2026-12-24: right)

## Non-functional

- [x] CHK012 - Is it stated that the hold check reads no credential? [Security, Spec §FR-007, Clarifications] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK013 - Do the user paths run the real binary and the Run page offscreen? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK014 - Does each path's INPUT show the fault, with a NOT control? [Coverage, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK015 - Does each FR and SC name its test and where it runs? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK016 - Are promise texts listed for converge with their test? [Traceability, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
