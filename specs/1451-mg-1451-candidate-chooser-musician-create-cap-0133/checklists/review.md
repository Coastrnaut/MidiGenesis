# Requirements Review Checklist: MG-1451 Candidate chooser, musician: create

**Purpose**: Unit tests for the requirements of scoped alternatives and restyle
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are all three scope kinds defined with their inputs (track and engine, region bars and tracks, phrase)? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 Is the bound N quantified with both limits and the refusal outcome? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the content of a candidate's metric-change list specified (which metrics, before/after, unknown values)? [Completeness, Spec §FR-005, §Clarifications]
- [ ] CHK004 Is the reject outcome specified for both the song and the candidate's status? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "melody track" defined, including the several-lead case and the no-lead case? [Clarity, Spec §Assumptions, §FR-008]
- [ ] CHK006 Is "accompaniment" (feel, genre or texture tracks) defined as an explicit set? [Clarity, Spec §FR-007, §Assumptions]
- [ ] CHK007 Is "byte-identical outside the scope" defined against a named base version? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Is lock handling consistent between scoped alternatives (refuse) and restyle (skip and list)? [Consistency, Spec §FR-009, §US2 scenario 3]
- [ ] CHK009 Do the phrase rules in Clarifications and Edge Cases agree? [Consistency, Spec §Clarifications, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 Do the success criteria name measurable outcomes and the planted faults for both tests? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Coverage

- [ ] CHK011 Are duplicate alternatives, an unavailable engine and a locked scope covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is the reproducibility of a request (recorded seeds) specified? [Coverage, Spec §FR-003, §Clarifications]

## Non-Functional, Scope and Safety

- [ ] CHK013 Is it stated that only offline engines run and tests make no provider call or spend? [Safety, Spec §FR-010]
- [ ] CHK014 Is it stated that no new metric or CHART input is added? [Dependency, Spec §FR-005]
- [ ] CHK015 Is stored-song replay unchanged, with a missing stored field taking the old route? [Replay, Spec §FR-011]
- [ ] CHK016 Are the size estimate and the proposed splits (restyle part B, studio panel) recorded? [Scope, Spec §Notes]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
