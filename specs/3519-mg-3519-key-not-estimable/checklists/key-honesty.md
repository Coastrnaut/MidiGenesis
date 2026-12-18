# Requirements Quality Checklist: key honesty (MG-3519)

**Purpose**: Review the requirement quality of the undefined-key wording, the did-not-run verdict, byte identity and the guard
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [x] CHK001 Does the survey name every surface that reports a key, with its state today? [Completeness, Spec §Survey]
- [x] CHK002 Are the two causes of an undefined estimate (no pitched note, flat distribution) both covered by wording? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK003 Is the declared-key case (key declared, no pitched notes) specified for both reports? [Completeness, Spec §Edge Cases, FR-001]

## Requirement Clarity

- [x] CHK004 Is the exact wording fixed, so a test can compare it? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "did not run" defined for each report (null pass in one, not satisfied with text in the other)? [Clarity, Spec §FR-002, FR-004]
- [x] CHK006 Is "undefined" defined by one rule shared with the surfaces that already say unknown? [Clarity, Spec §Key Entities, research]

## Requirement Consistency

- [x] CHK007 Do the plan's texts contain the clarified wording for both causes? [Consistency, plan §Design]
- [x] CHK008 Is the unchanged JSON shape consistent with FR-002 and FR-003 (strings to wording, numbers to null)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 countable on named fixtures and named tests? [Measurability, Spec §SC]
- [x] CHK010 Does each ledger acceptance item (AC-1, AC-2) map to an FR and an SC? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the mixed song (drums-only sections, pitched elsewhere) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are songs with pitched notes required to stay byte-identical, with the evidence named? [Coverage, Spec §FR-005, SC-003]

## Dependencies, Assumptions and Guard

- [x] CHK013 Is the guard on Music's numbers stated with the readers checked (review scripts, suggest, chart scores)? [Assumption, Spec §Guard, research]
- [x] CHK014 Are the out-of-scope commands (fit) and frozen experiment results named? [Scope, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before analyze; `/speckit-implement` reads checklist state but does not change markers.
