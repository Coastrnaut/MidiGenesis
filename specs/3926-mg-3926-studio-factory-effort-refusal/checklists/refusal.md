# Refusal Requirements Checklist: studio factory effort refusal (MG-3926)

**Purpose**: Requirement quality for the refusal cases, shared wording, no send and unchanged paths
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [x] CHK001 Are all three refusal conditions (help unread, no --effort, level not listed) stated? [Completeness, Spec §FR-001] Met: FR-001 lists the three conditions; Story 1 scenarios 1-3. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))
- [x] CHK002 Are both studio views named as subject to the rule? [Completeness, Spec §FR-001, §Input] Met: Input and Background name the factory ask view and the studio window's factory panel; FR-001 says both. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))
- [x] CHK003 Is the refusal code stated? [Completeness, Spec §FR-002] Met: FR-002 (factory.cli_effort_unavailable). (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))

## Requirement Clarity

- [x] CHK004 Is "the same wording" made exact (the message text per condition)? [Clarity, data-model.md, contracts/effort-refusal.md] Met: data-model.md gives the message and the three <why> texts; contracts/effort-refusal.md per row. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))
- [x] CHK005 Is "before any send" made observable (no attempt written)? [Clarity, Spec §FR-005, §SC-001] Met: FR-005 and SC-001 (0 attempts written). (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))

## Requirement Consistency

- [x] CHK006 Do the studio's rules match the factory host's MG-3915 rules, including the no-effort case? [Consistency, Spec §Clarifications, §FR-004] Met: Clarifications Q1 (no-effort case as MG-3915) and FR-002/FR-004. (wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25: Clarification 1 was untrue since MG-4116 (no effort and an unread help gives cli.flags_missing); repaired as the reader wrote; open until a reader has seen it) -> right on second look, reader GG A8 at 1bc7544aff, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md
- [x] CHK007 Is "one shared rule, no copy" stated as a requirement, not only a plan choice? [Consistency, Spec §FR-003] Met: FR-003 (one shared rule, no copy). (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))

## Scenario and Edge Coverage

- [x] CHK008 Are the pass cases (no effort; listed level) covered as acceptance scenarios? [Coverage, Spec §User Story 1 scenarios 4-5] Met: User Story 1 scenarios 4 and 5, SC-002. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))
- [x] CHK009 Are other routes (API, offline) declared unaffected? [Edge Case, Spec §Edge Cases] Met: Edge Cases second bullet. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))

## Safety

- [x] CHK010 Are no automatic resend and no switch to another route required after a refusal? [Spec §FR-005] Met: FR-005 (no automatic resend, no switch). (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))
- [x] CHK011 Is it stated that tests use only the fake Claude Code with no spend? [Assumption, Spec §Assumptions] Met: Assumptions first bullet. (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 25 (reader EE at c0b9324108))

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
