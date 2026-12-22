# Requirements Quality Checklist: MG-2706 counterfactual checks report

**Purpose**: Unit tests for the requirements writing of MG-2706 (determinism, offline, frozen MG-748, planted faults, no metric registry change)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every mapped metric of every class required to have an expectation row, and is a missing or extra row's handling specified? [Completeness, Spec §FR-002, Contract]
- [ ] CHK002 - Are the fields of each magnitude, control, mutation, matrix, preservation and audibility row named? [Completeness, Spec §Key Entities, data-model.md]
- [ ] CHK003 - Is the behaviour for a skipped planting (too_short, no_bass ...) specified for every part of the report? [Completeness, Spec §Edge Cases]
- [ ] CHK004 - Is the behaviour defined when the song does not meet the brief before mutation? [Gap, Plan D5]

## Requirement Clarity

- [ ] CHK005 - Are "minimum change", "tolerance" and "gap" given exact numbers and the scale they apply to? [Clarity, Spec §FR-002, §FR-008, §FR-009]
- [ ] CHK006 - Is "same timbre" defined precisely (same program, drums excluded)? [Clarity, Spec §FR-009]
- [ ] CHK007 - Is "unrelated facet" defined so the preservation set can be computed without judgement? [Clarity, Spec §FR-008]
- [ ] CHK008 - Is each single-property mutation stated with its exact size (BPM, semitones, metre)? [Clarity, Spec §FR-006]
- [ ] CHK009 - Is "ambiguous" defined by a rule over shared metrics rather than by wording? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK010 - Do the direction values allowed in User Story 1, FR-002, FR-003 and the data model agree (+1, -1, 0)? [Consistency]
- [ ] CHK011 - Do the sizes used by magnitude rows and by the matrix agree between the Clarifications, FR-007 and plan D6? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 - Does each ac test name a planted fault that must make it fail? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is "MG-748 unchanged" stated as a checkable outcome (tests, table hash, report bytes)? [Measurability, Spec §SC-002]

## Non-Functional Requirements

- [ ] CHK014 - Are offline, 0 USD, no provider and deterministic output stated as requirements? [Completeness, Spec §FR-010, §SC-004]
- [ ] CHK015 - Is the absence of any metric registry row, CHART metric change and generated-note change stated? [Completeness, Spec §FR-010, §SC-002]
- [ ] CHK016 - Is the Qt-free placement of the new unit stated? [Constitution, Plan §Technical Context]

## Dependencies & Assumptions

- [ ] CHK017 - Are the reused MG-748 parts (planting, mapping, arms) named as dependencies that are not edited? [Dependency, Plan §Summary]
- [ ] CHK018 - Is the assumption that the checker under test is the MG-084 prompt adherence check recorded? [Assumption, Spec §Assumptions]
