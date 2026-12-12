# Licence and Release-Integrity Checklist: Release check requires a licence class per manifest entry

**Purpose**: Unit tests for the requirements of MG-1247
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all three classes named with their governing terms? [Completeness, Spec §FR-004, contracts/licence-classes.md]
- [x] CHK002 Is the assembly classification rule specified for every file (no file left unclassified)? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are all licence defect codes and their triggers listed? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "manifest entry" defined (released file in `outputs`, not registered experiment rows)? [Clarity, Spec §Assumptions]
- [x] CHK005 Is "refused" defined against the existing exit contract (outcome `defects`, not verified)? [Clarity, Spec §US2, §Assumptions]
- [x] CHK006 Is the README rule (heading and one line per class in backticks) precise? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Are the declared differences from the pinned Python oracle consistent between spec FR-005, clarifications and plan? [Consistency]
- [x] CHK008 Are README.md and release-manifest.json treated consistently as unclassified (not in `outputs`)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 Does each planted case name exactly one expected defect? [Measurability, Spec §SC-002]
- [x] CHK010 Is the three-kind development release described with one file of each kind? [Measurability, Spec §US1, §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 Are the stale-entry (class without file) and unknown-class cases covered? [Edge Case, Spec §FR-003]
- [x] CHK012 Is the missing-map case covered? [Edge Case, Spec §US1 scenario 3]
- [x] CHK013 Is the effect on existing check defects stated (unchanged)? [Coverage, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
