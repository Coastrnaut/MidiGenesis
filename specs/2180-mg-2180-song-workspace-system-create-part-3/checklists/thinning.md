# Thinning Safety Checklist: Tiered thinning of scheduled song backups

**Purpose**: Unit tests for the requirements of MG-2180 (retention correctness, unique-history guard, determinism,
backward compatibility, test naming)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the tier a backup belongs to defined for every age, including ages beyond the last window? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is which backup stays inside one spacing interval defined (newest), including ties on creation time? [Completeness, Spec §FR-003, Edge Cases]
- [ ] CHK003 - Are the limits of a valid tier list (count, window range, spacing range, ordering) all stated? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is the interaction between tier thinning and the space limit specified? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "age" defined against a named reference time rather than "now" in general? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK006 - Are "day" and "week" defined without depending on a machine's time zone? [Clarity, Assumptions]
- [ ] CHK007 - Is "the only backup holding a version id" defined, including versions in the live song? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Is the statement that tiers replace the keep count consistent between the spec, plan and contract? [Consistency, Spec §FR-006]
- [ ] CHK009 - Is the error code for invalid tiers the same one the existing policy checks use? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the expected kept set of the multi-week fixture stated exactly enough to compare backup by backup? [Measurability, Spec §SC-001]
- [ ] CHK011 - Does a success criterion require that the test fails when the uniqueness guard is removed? [Measurability, Spec §SC-004]
- [ ] CHK012 - Is the CTest name of the acceptance test given verbatim from the ledger? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are manual, named and unreadable backups explicitly excluded from thinning? [Coverage, Spec §FR-005]
- [ ] CHK014 - Is the newest scheduled backup protected whatever the tiers? [Coverage, Spec §FR-005]
- [ ] CHK015 - Is a backup dated in the future (clock moved back) addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK016 - Is the case of two unique holders in one bucket addressed? [Edge Case, Spec §US2]

## Non-Functional, Determinism and Compatibility

- [ ] CHK017 - Is determinism (same input, same plan, removal order) stated as a requirement? [Non-Functional, Spec §FR-007]
- [ ] CHK018 - Is the no-tier behaviour required to be identical to the existing plan, with existing checks unchanged? [Compatibility, Spec §FR-006, §SC-003]
- [ ] CHK019 - Is it stated that nothing new is stored and no studio or command-line setting changes? [Scope, Clarifications]
- [ ] CHK020 - Is the Qt-free, offline nature of the planner stated? [Constraint, Assumptions]

## Notes

- `/speckit-implement` reads this state but does not change markers.
