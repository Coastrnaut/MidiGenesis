# Requirements Review Checklist: MG-2464 Extends MG-361 Role context

**Purpose**: Unit tests for the requirements of proposal lineage, the missing-operation report and two-song isolation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are the fields of a proposal's lineage (call index, tool, edited tracks, change kind, no-op) all specified? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Are all reasons for a missing operation named and defined? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the song-mismatch refusal defined with its diagnostic code and its effect on staging? [Completeness, Spec §FR-006]
- [ ] CHK004 Are both bindings (workspace and session) covered by the lineage and report requirements? [Completeness, Spec §FR-004a]

## Requirement Clarity

- [ ] CHK005 Is "edited track" defined precisely enough to include note-only changes, added and removed tracks? [Clarity, Spec §FR-001]
- [ ] CHK006 Is "the bound song" defined by an identity the model cannot choose? [Clarity, Spec §Clarifications, §FR-006]
- [ ] CHK007 Are the clip and escape rules for refused names quantified? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Is the per-role tool cap stated consistently with MG-361 (at most 20) and never widened by the report? [Consistency, Spec §FR-005]
- [ ] CHK009 Do the edge cases (locked track, statistics-only scope) agree with the functional requirements? [Consistency, Spec §Edge Cases, §FR-011]

## Acceptance Criteria Quality

- [ ] CHK010 Does each success criterion name a measurable outcome and a planted fault that makes it fail? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 Is the two-song outcome measurable as byte identity of head, token and candidate queue? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [ ] CHK012 Is replay of stored runs written before this feature specified (old route for a missing field)? [Coverage, Spec §FR-009, §SC-005]
- [ ] CHK013 Is the behaviour when song B closes during an A run specified? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Safety

- [ ] CHK014 Are tests required to use scripted mocks only, with no provider call or spend, and mocks never counted as real models? [Safety, Spec §FR-010]
- [ ] CHK015 Is it stated that the report is never fed back to the model automatically (no auto-resend)? [Safety, Spec §Assumptions]
- [ ] CHK016 Is it stated that no metric registry row or CHART change is needed? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
