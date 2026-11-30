# CI Requirements Quality Checklist: MG-142 CI and XSD closure

**Purpose**: Unit-test the requirements for CI evidence integrity, refusal cases, honesty about runner-only failures and the XSD blocker
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Evidence integrity

- [x] CHK001 Are all fields of a recorded CI run enumerated (identifier, commit, conclusion, steps, link)? [Completeness, Spec §FR-004, Key Entities]
- [x] CHK002 Is the rule linking a run to the gated commit stated precisely, including descendant commits that only add evidence? [Clarity, Spec §Clarifications]
- [x] CHK003 Is tamper evidence for the recorded run data (hash of the raw record) required? [Gap]

## Refusal cases

- [x] CHK004 Are in-progress, cancelled, failed and commit-mismatched runs each named as refusals? [Coverage, Spec §FR-004, Edge Cases]
- [x] CHK005 Is the behaviour defined when the hosting service is unreachable? [Edge Case, Spec §Edge Cases]

## Runner-only failure honesty

- [x] CHK006 Does the spec forbid skipping or weakening assertions to make the runner pass? [Clarity, Spec §FR-003]
- [x] CHK007 Is keeping the older Qt release on the runner justified as a compatibility floor rather than left implicit? [Assumption, Spec §Clarifications]
- [x] CHK008 Are diagnostic outputs required to be visible in the run log for future failures? [Completeness, Spec §FR-002]

## XSD blocker

- [x] CHK009 Are the license, the exact files and the owner action for schema validation stated? [Completeness, Spec §FR-005, Clarifications]
- [x] CHK010 Does the spec forbid any claim of schema validity until validation actually runs? [Clarity, Spec §US3, SC-003]

## History

- [x] CHK011 Is preservation of the historical MG-008 and MG-102 records measurable? [Measurability, Spec §FR-006, SC-004]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK003 was a gap; FR-004 now requires a SHA-256 of the raw run data. All 11 items satisfied.
