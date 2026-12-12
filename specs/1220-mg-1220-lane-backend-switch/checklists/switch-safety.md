# Switch Safety Checklist: Announced lane backend switch (MG-1220)

**Purpose**: Unit tests for the requirements of the lane switch to the CLI backend
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Owner rulings

- [x] CHK001 - Is Q4 "named in advance" turned into a checkable condition (protocol line plus logged hash before the refusal)? [Clarity, Spec §FR-002, FR-003]
- [x] CHK002 - Is Q3's weekly stop given exact boundaries (5 points or more, 85 or more) and is it required before every CLI cell? [Clarity, Spec §FR-008, Clarifications]
- [x] CHK003 - Is Q2 (CLI only for explicit CLI lanes or an announced switch; never the in-app path) reflected in the guard rule? [Coverage, Spec §FR-008]

## No silent switch

- [x] CHK004 - Is the announcement (lane log line, marker) required to be written by the same step that makes the switch, before any CLI cell? [Completeness, Spec §FR-007]
- [x] CHK005 - Is the 429 exclusion stated, and is a rate limit after a spend refusal defined? [Edge Case, Spec §FR-004, Clarifications]
- [x] CHK006 - Is it stated that a refusal writes nothing at all? [Completeness, Spec §FR-009]

## Refusals

- [x] CHK007 - Is every unsafe case given its own code, including a malformed cell file? [Completeness, Spec §FR-005, SC-002]
- [x] CHK008 - Is the order of checks defined so one input gives one code? [Clarity, contracts/lane-switch.md]

## Rerun identity

- [x] CHK009 - Are the identity fields that must match between attempt 1 and attempt 2 named exactly? [Clarity, Spec §FR-007, SC-001]
- [x] CHK010 - Is it stated that the attempt-1 log is kept unchanged and its hash recorded? [Completeness, Spec §FR-007]

## Dependency

- [x] CHK011 - Is the MG-1215 seam (`rerun_args`) and the fact that the step never launches a run documented? [Dependency, Spec Dependency note, Clarifications]
- [x] CHK012 - Are the log line forms the drivers must write listed as an assumption, with their owner? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
