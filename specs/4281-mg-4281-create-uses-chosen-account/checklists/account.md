# Billed Account Requirements Checklist: The Create page uses the Claude account the person chose

**Purpose**: judge whether the requirements on the billed account and the key are complete, clear and testable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader who did not write the spec judges these boxes. `[x]` means the requirement is well written, not that the
work is done.

## Requirement Completeness

- [x] CHK001 Are all requests that must use the chosen account listed? [Completeness, Spec FR-001] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK002 Is every reason why a chosen account cannot be used listed? [Completeness, Spec FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK003 Is the content of the refusal message fully specified? [Completeness, Spec FR-003] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK004 Is the choice after connecting with a pasted key specified, with its undo? [Completeness, Spec FR-006] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))

## Requirement Clarity

- [x] CHK005 Is "the chosen account" defined for the case that the person never picked one? [Clarity, Spec FR-001, Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK006 Is "fall back to another key" unambiguous for a key file with several accounts? [Clarity, Spec FR-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK007 Is the moment from which a new choice holds stated? [Clarity, Spec FR-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))

## Requirement Consistency

- [x] CHK008 Do the refusal rules agree with the edge case of a file that disappears while the studio is open? [Consistency, Spec FR-002, Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK009 Is the rule of FR-004 consistent with the edge case of an account change announced by Compose? [Consistency, Spec FR-004, Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK010 Is it said which feature makes Compose, the composer session and the Provider studio follow the rule, and that they are out of scope here? [Consistency, Spec Assumptions] (wrong as worded, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11: the old difference to Compose is gone (MG-4286); the item is reworded as the reader wrote; open until a reader has seen it) -> right on second look, reader GG A3 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: Assumptions, third bullet

## Acceptance Criteria Quality

- [x] CHK011 Can every success criterion be checked by a count? [Measurability, Spec SC-001 to SC-004] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK012 Does every refusal reason have an acceptance scenario or an edge case? [Coverage, Spec FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))

## Edge Case Coverage

- [x] CHK013 Is the behaviour defined when the chosen Credential Manager key is no longer stored? [Edge Case, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK014 Is the behaviour defined when all accounts were rejected? [Edge Case, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))

## Privacy

- [x] CHK015 Is it stated what of the account and the file may be shown and what never? [Completeness, Spec FR-007, Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))
- [x] CHK016 Do the test rules exclude real keys and real providers? [Clarity, Spec FR-008] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 11 (reader EE at 4af90482cd))

## Notes

- `/speckit-implement` reads these boxes and does not change them.
