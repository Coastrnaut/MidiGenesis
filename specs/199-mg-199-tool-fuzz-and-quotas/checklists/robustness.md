# Robustness and Abuse-Resistance Requirements Checklist: MG-199 Tool fuzz and quotas

**Purpose**: Reviewer-owned unit tests for the robustness, bounds and quota requirements
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is
complete. Generated items are left unchecked. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [ ] CHK001 - Is every bound named in the scope (request size, event counts, candidate count, concurrency, time, outputs) given a numeric value and an owner test? [Completeness, Spec §FR-007]
- [ ] CHK002 - Are all registry-level error classes enumerated with their codes? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the fuzz modes (valid, boundary, invalid, adversarial) and per-tool counts specified? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is the content of the adversarial fixture (classes of hostile input) listed? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 - Is "typed error" defined by an exact text pattern? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is "bounded output" quantified (result bound plus envelope)? [Clarity, Spec §SC-001]
- [ ] CHK007 - Is "within the time budget plus a margin" quantified? [Ambiguity, Spec §FR-002]
- [ ] CHK008 - Are the retry hint units and rounding specified? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK009 - Is the order of permission, quota and validation checks stated once and used consistently? [Consistency, Spec §FR-005]
- [ ] CHK010 - Do the default quota numbers in Assumptions match the data model and contract? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "refuses exactly at the burst and totals" be verified deterministically (controllable clock)? [Measurability, Spec §SC-003]
- [ ] CHK012 - Is the threat-register outcome stated as a checkable condition? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are calls without a session and with unknown sessions addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the reset of protection by closing and reopening sessions addressed? [Coverage, Spec §US2]
- [ ] CHK015 - Is quota bookkeeping memory bounded? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the interaction between denied (permission) calls and quota consumption specified? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK017 - Is the fuzz run's own time bound (test duration) specified? [Non-Functional, Gap]
- [ ] CHK018 - Is the concurrency-1 assumption tied to a test or a construction argument? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Are golden-fixture changes caused by typed codes called out with a review step? [Dependency, Spec §Clarifications]

## Notes

- Reviewer-owned; items intentionally unchecked.
