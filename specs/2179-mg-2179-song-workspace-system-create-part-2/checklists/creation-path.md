# New-Song Creation Path Requirements Quality Checklist: MG-2179

**Purpose**: Unit tests for the requirements of one new-song creation path (route coverage, initial workspace, bypass detection, refusals, old route, offline)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all in-scope routes named, including both command-line forms? [Completeness, Spec §FR-003, §Assumptions] — met: FR-003 and Assumptions name the wizard, the AI window on Apply, midigenesis_ws create and studio song create --input
- [x] CHK002 Is the content of the first version listed field by field? [Completeness, Spec §FR-002] — met: FR-002 (title, main branch, empty score, no plan, default constraints, no locks, reason)
- [x] CHK003 Is the summary used for comparison defined, including what is excluded? [Completeness, Spec §FR-005, §Clarifications] — met after fix: FR-005 now lists the exclusions (ids, times, drafts, checkpoints, later versions; route not compared)
- [x] CHK004 Is the route-specific follow-up (drafts, chart, plan) required to stay out of the first version? [Completeness, Spec §FR-004] — met: FR-004 and US1 scenario 4

## Requirement Clarity

- [x] CHK005 Is the default title stated exactly, with the rule for blank titles? [Clarity, Spec §FR-002, §Clarifications] — met: FR-002 and Clarifications Q1/Q5 ("Untitled song", trimmed blank titles)
- [x] CHK006 Is the new-song mark defined (what it records, where, its values)? [Clarity, Spec §FR-010] — met: FR-010 and Clarifications Q3 (creation event field, route wizard/ai_window/cli)
- [x] CHK007 Is "studio song create" given one stated reading? [Ambiguity, Spec §Assumptions] — met: Assumptions bullet 1 (two command-line forms; --project creates nothing)

## Requirement Consistency

- [x] CHK008 Do the empty-title rule in FR-002 and the command line's required title agree? [Consistency, Spec §FR-002, §Clarifications] — met: Clarifications Q1 (--title required, blank after trimming gets the default)
- [x] CHK009 Is the changed studio input default title consistent between the clarifications and the success criteria? [Consistency, Spec §SC-006] — met after fix: SC-006 matches Clarifications Q2; SC order corrected

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-006 measurable with counts? [Measurability, Spec §SC] — met: SC-001..SC-006 are counts
- [x] CHK011 Does the ledger fail case (a default track only one route adds) map to a criterion? [Traceability, Spec §SC-002] — met: SC-002 (planted extra default track detected in 3 of 3 routes)

## Scenario and Edge Coverage

- [x] CHK012 Is the bypass case (a route creating a song another way) covered with a detectable outcome? [Coverage, Spec §US2, §SC-004] — met: US2 scenario 2 and SC-004 (missing new-song mark)
- [x] CHK013 Are the AI window's scratch workspace, `--project`, classic .mgproj and other creators explicitly out of scope? [Scope, Spec §Edge Cases] — met: Edge Cases bullets 2-5
- [x] CHK014 Are the song kinds covered stated? [Scope, Spec §Assumptions] — met: Assumptions last bullet

## Exception Flows

- [x] CHK015 Are the existing refusals required to keep their messages and leave nothing created? [Exception, Spec §FR-007] — met: FR-007

## Non-Functional and Safety

- [x] CHK016 Is creation required to stay offline, with the AI route's consent and no resend stated? [Safety, Spec §FR-008] — met: FR-008
- [x] CHK017 Is the old route for existing song folders stated? [Compatibility, Spec §FR-009] — met: FR-009 and Edge Cases last bullet
- [x] CHK018 Is the mark required to leave existing readers of the creation record unaffected? [Compatibility, Spec §FR-010] — met: FR-010 (added field; readers that do not know it are unaffected)

## Notes

- `/speckit-implement` reads these markers; it does not change them.
