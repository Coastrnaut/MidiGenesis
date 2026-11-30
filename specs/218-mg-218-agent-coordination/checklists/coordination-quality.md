# Agent Coordination Requirements Quality Checklist: MG-218

**Purpose**: Reviewer-owned unit tests for the MG-218 requirements (role contracts, deterministic merge rules, conflicting proposals, budgets, user approval, run log, offline default)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Are all contract fields of a role profile (stage, responsibilities, inputs, outputs, limits, flags) enumerated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the backing capability of each new profile (harmonic analyst, rhythmic analyst, mix/texture reviewer, reviewer, coordinator) named? [Completeness, Clarifications, Assumptions]
- [ ] CHK003 - Are all merge decisions (kept, conflict, invalid, over budget) and their reasons specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are all budget dimensions listed with defaults and ranges? [Completeness, Spec §FR-006, Clarifications]
- [ ] CHK005 - Are the error codes for bad configurations and refused staging specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK006 - Is "footprint" defined precisely enough to decide overlap for notes, track properties, chords and plan paths? [Clarity, Clarifications]
- [ ] CHK007 - Is the ordering used by "first wins" (stage, role order, submission order) unambiguous? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "stale" and the re-staging rule after an approval defined, including plan revisions? [Clarity, Spec §FR-005]
- [ ] CHK009 - Is "bounded" for the run log quantified (entries, bytes per entry, truncation marker)? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK010 - Is "the coordinator never approves" consistent with re-staging, which rejects superseded pending changes? [Consistency, Spec §FR-003, §FR-005]
- [ ] CHK011 - Is the brief flow (plan staged, wait for decision) consistent with the stage order of FR-002? [Consistency, Spec §FR-010]
- [ ] CHK012 - Are the parallel-analysis rules consistent with provider budgets (parallel steps offline)? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-002 (exactly one of two overlapping proposals staged) be verified with crafted proposals independent of role behaviour? [Measurability, Spec §SC-002]
- [ ] CHK014 - Can SC-004 (byte-identical logs, sequential equals parallel) be checked objectively? [Measurability, Spec §SC-004]
- [ ] CHK015 - Can SC-005 be verified by counting provider requests? [Measurability, Spec §SC-005]

## Scenario Coverage

- [ ] CHK016 - Are cancellation, budget exhaustion and role errors covered as session outcomes? [Coverage, Spec §US4, §Edge Cases]
- [ ] CHK017 - Are rejected plan revisions (user rejects the lead plan) covered? [Coverage, Spec §US2]
- [ ] CHK018 - Is the state's pending limit addressed as an exception flow? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK019 - Are offline default and optional, budgeted provider use stated for every role step? [Non-functional, Spec §FR-006, Assumptions]
- [ ] CHK020 - Are redaction rules for secret-like and path-like text specified for the run log? [Security, Clarifications]
- [ ] CHK021 - Is thread safety of cancellation stated? [Non-functional, Spec §FR-007]

## Dependencies & Assumptions

- [ ] CHK022 - Are the dependencies on MG-202 staging/approval semantics and MG-203..MG-217 roles documented? [Dependency, Plan]
- [ ] CHK023 - Is the source basis (S069) recorded and are other choices marked internal policy? [Traceability, Research]

## Notes

- `/speckit-implement` reads this checklist but never toggles its markers.
