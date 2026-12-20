# Licence Provenance Requirements Checklist: MG-1738

**Purpose**: Requirements-quality review of licence-source provenance before analyze
**Created**: 2026-12-20

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met.

## Requirement Completeness

- [ ] CHK001 Are the in-scope claims identified exactly (by dependency name), so no FluidSynth or SoundFont claim escapes the rule? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK002 Are all four fields of a licence source named with their validity rules? [Completeness, Spec §FR-001, data-model]
- [ ] CHK003 Are the exact primary sources (origin, file, SHA-256) for both components stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "primary licence source" defined by an explicit list of kinds rather than judgement? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the role of the Debian copyright file (secondary context, never the licence source) stated unambiguously? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK006 Do the machine-checked claims and the human-readable register rows name the same sources? [Consistency, Spec §FR-004, §FR-006]
- [ ] CHK007 Does the feature leave shipping, packaging and the backlog row 33 hold untouched? [Consistency, Spec §FR-008, §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are failure texts defined for each defect class (summary, none, unknown kind, malformed field)? [Coverage, Spec §User Story 1, contracts]
- [ ] CHK009 Is the multiple-sources case defined (at least one primary, no summary)? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is it stated that the check verifies recorded fields, not the files (absent on CI)? [Assumption, Spec §Edge Cases, §Assumptions]

## Acceptance

- [ ] CHK011 Is the acceptance test named and its pass condition stated? [Measurability, Spec §FR-007]
- [ ] CHK012 Is the limitation that FluidR3_GM's COPYING is not on record documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
