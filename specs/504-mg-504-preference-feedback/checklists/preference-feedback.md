# Preference Feedback Requirements Quality Checklist: MG-504

**Purpose**: Reviewer audit of the MG-504 requirements (pairwise choices with reasons, local only, reset without deleting music, honest summary, durability, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are the three choice values and the reason limits fully specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the meaning of "active choices" relative to resets defined? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK003 - Are the summary's contents (tallies, estimate, sufficiency, label, disclaimer) enumerated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "reset without deleting music" defined as a measurable list of untouched records? [Clarity, Spec §FR-005, §SC-003]
- [ ] CHK005 - Is "no external transfer" stated as measurable checks (no attempts, not in role context)? [Clarity, Spec §FR-007, §SC-004]
- [ ] CHK006 - Is the sufficiency rule for the estimate stated rather than implied? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is the "local only" rule consistent with the explicit inclusion of reasons in MG-505? [Consistency, Spec §FR-007]
- [ ] CHK008 - Is the per-task reset scope consistent with the summary and ranking use? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 - Is the summary oracle (independent fit) defined independently of the code under test? [Measurability, Spec §SC-002]
- [ ] CHK010 - Is restart survival required for both choices and resets? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are the refusal cases (same candidate, different tasks, agent, reason rules, unknown candidate) all listed? [Coverage, Spec §Edge Cases, §FR-001]
- [ ] CHK012 - Is reset with nothing active specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are repeated comparisons of the same pair addressed? [Edge Case, Spec §Clarifications]
- [ ] CHK014 - Is handling of damaged stored choices specified? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Are no-network and no-credential requirements stated? [Security, Spec §NFR-001, §NFR-002]
- [ ] CHK016 - Are keyboard access, spoken names and a reset confirmation required? [Accessibility, Spec §FR-008]
- [ ] CHK017 - Is the honest history notice for reset required? [Privacy, Spec §FR-006]

## Dependencies, Regression and Evidence

- [ ] CHK018 - Is the reused preference model named as unchanged with its tests as regression proof? [Regression, Spec §Assumptions]

## Notes

- Agent review pass 2026-12-01: no gaps requiring spec changes. Items left unchecked for the lead.
