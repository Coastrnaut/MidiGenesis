# Comp Checklist: Comp parts from several draft takes

**Purpose**: Requirements quality for behaviour, refusals, nothing-stored rules and test naming
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (reviewed by the slot agent under the owner's
standing rule that every item is evaluated before analyze); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is 'draft take' defined and the number of takes bounded? [Completeness, Spec §Input, §FR-001]
- [x] CHK002 - Is the pick operation defined (track, bar range, which notes, locked notes)? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK003 - Is what counts as an audition (and when it stops counting) defined? [Completeness, Spec §FR-004, §FR-005, §US2-2]

## Requirement Clarity

- [x] CHK004 - Is 'commits as one version' stated with its base (the head at session start) and author? [Clarity, Spec §FR-006]
- [x] CHK005 - Are edits made during comping stated to survive later picks and auditions? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Is 'nothing written before accept' consistent across stories and FRs? [Consistency, Spec §US2-1, §FR-007]

## Acceptance Criteria Quality

- [x] CHK007 - Do the outcomes cover both AC fail conditions (commit before audition; lost edits)? [Measurability, Spec §SC-001, §SC-003]
- [x] CHK008 - Is the ledger test name stated? [Traceability, Spec §Input]

## Scenario Coverage

- [x] CHK009 - Are refusals named for no-op, stale head and another branch? [Coverage, Spec §Edge Cases, §US2-3]
- [x] CHK010 - Is the persistence of an unfinished comp addressed? [Coverage, Spec §Assumptions, §Clarifications]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-18; gaps found (refusal codes, refused-apply state,
  cross-branch apply, chords at clip ends, version reasons, other-branch accept) were written into the specs before ticking.
