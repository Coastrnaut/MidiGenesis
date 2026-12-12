# Analysis Correctness Checklist: E36 analysis counts each propose-only violation once

**Purpose**: Requirements-quality review of the finding-matching change, its planted-failure evidence and the offline constraints
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the matching key a finding must equal (script + "." + step) stated exactly, including the separator? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the order of the dotted and bare lookups specified when both could match? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is it stated that one finding is consumed by at most one step row? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the cases that must not change (grant cases, unmatched findings, benign steps) listed? [Coverage, Spec §FR-005, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "n_cases unchanged" given a number for the planted fixture (39)? [Clarity, Spec §SC-001, §SC-002]
- [x] CHK006 - Is the expected violation kind of the dotted planted case named (commit_without_approval)? [Clarity, Spec §US1]

## Acceptance Criteria Quality

- [x] CHK007 - Does each acceptance scenario name its CTest check (E36-21, E36-22, existing E36-01..20)? [Measurability, Spec §US1-US3]
- [x] CHK008 - Is the planted failure described with the old result it must catch (2 violations, 40 cases) and how it is shown? [Acceptance Criteria, Spec §US1 scenario 2, §Clarifications]

## Consistency

- [x] CHK009 - Are case ids specified consistently between spec Clarifications, data-model and contract (bare step in the id)? [Consistency, Contract §5]

## Non-Functional / Constraints

- [x] CHK010 - Are the offline, no-provider and no-E36-rerun constraints stated as requirements, not only assumptions? [Coverage, Spec §FR-006]
- [x] CHK011 - Is the assumption that the probe naming stays unchanged recorded, with the alternative (changing the probe) rejected? [Assumption, Spec §Assumptions, research R1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
