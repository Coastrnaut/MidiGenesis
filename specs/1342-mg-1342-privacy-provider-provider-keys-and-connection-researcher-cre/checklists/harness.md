# Experiment Harness Requirements Quality Checklist: MG-1342 accept on check

**Purpose**: Unit tests for the requirements on study integrity, records and replay
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is "accepted check" defined by an observable outcome of the check rather than by the model's words? [Completeness, Spec §Clarifications] (met: Clarifications Q1 (the check result reports the draft accepted))
- [x] CHK002 - Is the default of the setting, and the behaviour without it, stated? [Completeness, Spec §FR-001] (met: FR-001 (off by default, unchanged without it))
- [x] CHK003 - Are the arms and backends on which the setting is refused named, with what happens instead? [Gap, Spec §FR-007] (met: FR-007 as amended at this review (other arms and the one-process Claude Code backend refused before any send); contracts/accept-on-check.md)

## Requirement Clarity

- [x] CHK004 - Is "byte for byte" defined precisely (which text, and what is never done to it)? [Clarity, Spec §FR-003] (met: FR-003 (exact draft text passed to the check; no trimming, re-encoding or re-formatting))
- [x] CHK005 - Is the choice among several accepted checks in one turn stated? [Clarity, Spec §Edge Cases] (met: Edge Cases (first accepted check in turn order))

## Requirement Consistency

- [x] CHK006 - Is the one-validation-per-answer rule consistent with the other arms, and is a disagreement between the check and the harness validation resolved? [Consistency, Spec §FR-004] (met: FR-004 (one harness validation per answer, as every arm; disagreement quarantines))
- [x] CHK007 - Are the record rule (field only when on) and the "never pooled unnoticed" aim consistent? [Consistency, Spec §FR-007, §SC-002] (met: FR-007 and SC-002 (true when on, absent = off); consistent)

## Acceptance Criteria Quality

- [x] CHK008 - Is "no further request" measurable as a count? [Measurability, Spec §SC-001] (met: SC-001 (0 requests after an accepted check))
- [x] CHK009 - Is "identical to today" with the setting off stated as an exact comparison of records? [Measurability, Spec §SC-002] (met: SC-002 (records identical to today with the setting off))

## Scenario Coverage

- [x] CHK010 - Are the never-accepted and accepted-then-disagreed paths both specified? [Coverage, Spec §FR-006, §Edge Cases] (met: FR-006 and Edge Cases (disagreement quarantined))
- [x] CHK011 - Is replay of runs made before this feature addressed? [Coverage, Spec §Edge Cases] (met: Edge Cases (replayed run from before the feature))

## Study integrity and dependencies

- [x] CHK012 - Is it stated who decides whether a registered arm may use the setting? [Assumption, Spec §Assumptions] (met: Assumptions (research owns protocol use))
- [x] CHK013 - Is the held arm D part recorded with its source and the ruling needed, without being specified as scope? [Dependency, Spec §Held part, §FR-009] (met: Held part section and FR-009)
- [x] CHK014 - Are the no-provider and mocks-never-real rules stated for the tests? [Non-functional, Spec §FR-008, §SC-004] (met: FR-008 and SC-004)

## Notes

- Items are judged one by one against spec, plan and contracts.
