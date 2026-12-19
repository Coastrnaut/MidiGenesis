# Link Requirements Quality Checklist: MG-1879

**Purpose**: Review the hook-link requirements before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (this agent, autonomous run) judged the item met against spec.md, plan.md and the contract.

## Requirement Completeness

- [x] CHK001 Is "non-bible motif" defined (where hooks come from, how bible figures are held out)? [Completeness, Clarifications, Spec §FR-001]
- [x] CHK002 Is the detector named and its forms listed? [Completeness, Spec §FR-002]
- [x] CHK003 Is "above its chance baseline" defined with the threshold? [Completeness, Clarifications]
- [x] CHK004 Are the listed fields of a link (both tracks, bars, form) defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the hook count cap and ordering stated? [Clarity, Spec §FR-001]
- [x] CHK006 Is "whole use" defined (not a fragment)? [Clarity, Clarifications]
- [x] CHK007 Are bars stated as 1-based ranges? [Clarity, Clarifications]
- [x] CHK008 Is which statement is listed (first, album order) defined for source and target? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 Does the hold-out rule agree with the existing album link reading (exact figure)? [Consistency, research.md]
- [x] CHK010 Is the no-quality, no-copying statement consistent across spec and contract? [Consistency, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK011 Are the planted-link and no-link albums both specified? [Coverage, Spec §US1]
- [x] CHK012 Is a non-prime form case specified? [Coverage, Spec §US1 scenario 4]
- [x] CHK013 Are missing songs, songs without hooks and self-links addressed? [Edge Case, Spec §Edge Cases]

## Acceptance and Non-Functional

- [x] CHK014 Are the success criteria countable (links, held out, identical JSON)? [Measurability, Spec §SC-001..003]
- [x] CHK015 Is the Qt-free, offline, seeded constraint stated? [Non-Functional, Spec §FR-005]
- [x] CHK016 Is the carried row outside scope named? [Assumption, Spec §Assumptions]

## Added by the Skill run (2026-12-19)

- [x] CHK017 Is it stated that one hook can link to several target songs (one link per target)? [Completeness, contracts §4]
- [x] CHK018 Is the order of the links in the report fixed (source album order, hook order, target album order)? [Clarity, Spec §FR-005, contracts §5]

## Notes

- All items reviewed 2026-12-18; none unmet.
