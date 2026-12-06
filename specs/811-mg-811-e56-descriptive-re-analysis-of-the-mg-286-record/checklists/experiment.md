# Experiment Requirements Quality Checklist: E56 descriptive re-analysis of the MG-286 recorded arms

**Purpose**: Unit tests for the E56 requirements (merge gate depth) before analyze and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are all five recorded arms and their recorded seeds named as units? [Completeness, Spec §FR-002]
- [ ] CHK002 Is "accepted plan" defined without the cells' `accepted` field? [Clarity, Spec §FR-002]
- [ ] CHK003 Are the evidence files and their row contents named? [Completeness, Spec §FR-008]
- [ ] CHK004 Is every X8 count stated before the run listed with its value? [Completeness, Spec §FR-006]
- [ ] CHK005 Is the A4 re-derivation (command, seeds, rows) specified, with the by-construction plan-level statement? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 Is a cell's pass defined field by field, including where each verdict is read and which key evidence decides? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the prompt-level unit defined for prompts with cells at several seeds? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK008 Are ITT and per-protocol defined, including refused realisations and prompts without accepted plans? [Clarity, Spec §FR-004, Edge Cases]
- [ ] CHK009 Are the bootstrap parameters (resamples, seed, resampled unit) stated? [Clarity, Spec §FR-004]
- [ ] CHK010 Is the mode comparison for church modes (mixolydian) defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK011 Does the outcome rule use only the X8 agreement and never an interval, consistent with weight reanalysis and "support predicate: none"? [Consistency, Spec §FR-007]
- [ ] CHK012 Are hint-stated attributes treated the same in FR-003, Clarifications and Assumptions? [Consistency]
- [ ] CHK013 Do User Story 1 scenario 1 and FR-006 state the same X8 counts? [Consistency]
- [ ] CHK014 Is the "never pooled or compared across providers" rule stated wherever Claude and local results appear? [Consistency, Spec §FR-005, US2]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are crash/timeout, refused realisation, sha256 mismatch, absent sources and missing A4 plans each given a defined handling? [Coverage, Edge Cases]
- [ ] CHK016 Is the behaviour defined when a prompt lacks a cell in one arm of a pairing? [Edge Case]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 Are offline, zero provider calls, 0 USD and no credential/home path in evidence stated? [Non-Functional, Spec §FR-009, SC-003]
- [ ] CHK018 Are the deviations from the entry's wording (loader path, reproduce vs snapshot, A4 mode name) recorded as method notes? [Assumption]
- [ ] CHK019 Is the dependency on MG-769 and MG-721 and the dry-run-only status before MG-769 stated? [Dependency, Divergence note]
- [ ] CHK020 Are the success criteria measurable and tied to a named test? [Measurability, Spec §SC-001..004]
