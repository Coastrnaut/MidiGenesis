# Refusal Requirements Checklist: studio factory effort refusal (MG-3926)

**Purpose**: Requirement quality for the refusal cases, shared wording, no send and unchanged paths
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [ ] CHK001 Are all three refusal conditions (help unread, no --effort, level not listed) stated? [Completeness, Spec §FR-001]
- [ ] CHK002 Are both studio views named as subject to the rule? [Completeness, Spec §FR-001, §Input]
- [ ] CHK003 Is the refusal code stated? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 Is "the same wording" made exact (the message text per condition)? [Clarity, data-model.md, contracts/effort-refusal.md]
- [ ] CHK005 Is "before any send" made observable (no attempt written)? [Clarity, Spec §FR-005, §SC-001]

## Requirement Consistency

- [ ] CHK006 Do the studio's rules match the factory host's MG-3915 rules, including the no-effort case? [Consistency, Spec §Clarifications, §FR-004]
- [ ] CHK007 Is "one shared rule, no copy" stated as a requirement, not only a plan choice? [Consistency, Spec §FR-003]

## Scenario and Edge Coverage

- [ ] CHK008 Are the pass cases (no effort; listed level) covered as acceptance scenarios? [Coverage, Spec §User Story 1 scenarios 4-5]
- [ ] CHK009 Are other routes (API, offline) declared unaffected? [Edge Case, Spec §Edge Cases]

## Safety

- [ ] CHK010 Are no automatic resend and no switch to another route required after a refusal? [Spec §FR-005]
- [ ] CHK011 Is it stated that tests use only the fake Claude Code with no spend? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
