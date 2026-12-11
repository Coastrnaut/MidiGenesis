# Review Checklist: Reproduction tracks (RP-222)

**Purpose**: Unit tests for the requirements text (label contract, patched-build rule, independence, receipts,
outcome blindness)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are all seven legs named, each at one commit? [Completeness, Spec §FR-002]
- [x] CHK002 Does every receipt require SHA, label and log? [Completeness, Spec §FR-003]
- [x] CHK003 Are the step order and review gates between W, Linux and macOS stated? [Gap, Spec §FR-010] (fixed)
- [x] CHK004 Is the source of tolerances and verdict names named without edit? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "SHA" defined (commit plus binary manifest sha256)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "independent (verified)" defined by evidence (build log and host record)? [Clarity, Spec §Clarifications]
- [x] CHK007 Are the three outcome labels defined against the §4 verdicts? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do origin labels match MG-1162's contract (same-host, WSL, independent only if verified, patched, not_run)? [Consistency, Spec §FR-004]
- [x] CHK009 Is the patched rule consistent across stories, FR-004 and SC-003? [Consistency]
- [x] CHK010 Is W's label consistent with REV-13 (same-host, never independent)? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 Is a leg with a failed entry covered (label conflict)? [Edge Case, Spec §FR-009]
- [x] CHK012 Is a leg that did not run covered (`unavailable` with reason)? [Coverage, US2 scenario 2]
- [x] CHK013 Are holdout entries and pooling covered? [Coverage, Spec §Edge Cases]

## Dependencies, Blindness and Claims

- [x] CHK014 Are X06 and MG-1162 named as dependencies? [Dependency, Spec §Input, §Assumptions]
- [x] CHK015 Is outcome blindness and holdout pruning stated? [Clarity, Spec §FR-008, §SC-004]
- [x] CHK016 Is research barred from editing emitted labels? [Clarity, Spec §FR-009, US2 scenario 1]

## Notes

- Fix: CHK003 added FR-010 (REV-13 step order). 16/16 ticked on 2026-12-10.
