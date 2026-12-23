# Requirements Review Checklist: MG-2013 Waiting candidates survive unrelated edits; CLI and studio decide alike

**Purpose**: Unit tests for the requirements of the system rebase and the CLI selection parity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is "unrelated edit" defined by one objective rule listing every kind of relation? [Completeness, Spec §FR-001]
- [x] CHK002 Are the related cases (bars, notes, chords, locks, whole-track change) each given an outcome? [Completeness, Spec §US1 scenario 2, §Edge Cases]
- [x] CHK003 Are the CLI selection options and their preview/apply rules specified? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK004 Is "the same event" defined by named fields, with excluded fields listed? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the CLI's behaviour without selection options stated as unchanged? [Clarity, Spec §US2 scenario 2]

## Requirement Consistency

- [x] CHK006 Is the rebase's actor and authority consistent with person-only approval? [Consistency, Spec §FR-003]
- [x] CHK007 Are the success criteria counts consistent with the acceptance scenarios (1 carried, 0 related; 3 selections)? [Consistency, Spec §SC-001, §SC-002]

## Scenario and Edge Coverage

- [x] CHK008 Are read-only, repeat runs, mock candidates and unsafe or malformed selections covered? [Coverage, Spec §Edge Cases, §US2 scenario 3]
- [x] CHK009 Are both planted faults tied to observable failures? [Acceptance, Spec §US1 scenario 3, §US2 scenario 4]

## Scope, Dependencies and Safety

- [x] CHK010 Are the dependency on MG-2010's helper, the split proposal (AC-2, MCP, studio) and the time estimate stated? [Dependency, Spec §Assumptions, §Clarifications]
- [x] CHK011 Are no-provider, no-metric and old-project replay rules stated? [Safety, Spec §FR-003, §Edge Cases, §Assumptions]

## Notes

- Reviewed against spec, plan and the real code: all items met. The whole-track edge case matches `overlapCells` (src/orchestration/coordinator.cpp: a whole-track change overlaps every cell of the track), and the unrelated-bar case has no shared cell or id in `conflictsBetween`.
- Analyze fix: the "whole" parity case uses `--part` (part acceptance of the whole candidate, as the A/B panel), so it compares the same step; plain promote is unchanged.
- `/speckit-implement` reads checklist state but does not modify markers.
