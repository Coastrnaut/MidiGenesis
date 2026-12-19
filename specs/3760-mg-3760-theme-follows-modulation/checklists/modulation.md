# Modulation Requirements Quality Checklist: THEME follows a modulation

**Purpose**: Unit tests for the requirements of MG-3760 (grammar compatibility, safety, determinism, evidence)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Grammar Compatibility

- [ ] CHK001 - Is the keep flag's word, values, default and JSON form specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the impact on existing fixtures assessed and stated? [Assumption, Spec §Clarifications]
- [ ] CHK003 - Is byte-identity for plans without a foreign key under authored cells a requirement? [Consistency, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is the transposition interval defined exactly, including the tritone and range folding? [Clarity, Spec §Clarifications, §Edge Cases]
- [ ] CHK005 - Is the order relative to FOLLOW HARMONY defined? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the lint rule's trigger, severity and message content defined? [Clarity, Spec §FR-004]

## Scenario Coverage

- [ ] CHK007 - Are plans without KEY, returns to the plan key, mode changes and PHRASE cells addressed? [Coverage, Spec §Edge Cases, §Clarifications]
- [ ] CHK008 - Is it stated that lint and compiler realise themes the same way? [Consistency, Spec §FR-004]

## Evidence

- [ ] CHK009 - Are the tests that carry the evidence named? [Traceability, Plan §Evidence]

## Notes

- `/speckit-implement` reads these markers but does not change them.
