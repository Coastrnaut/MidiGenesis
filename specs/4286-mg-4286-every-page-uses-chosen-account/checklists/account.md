# Billed Account Requirements Checklist: Every page uses the Claude account the person chose

**Purpose**: judge whether the requirements on the billed account and its messages are complete, clear and testable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader who did not write the spec judges these boxes. `[x]` means the requirement is well written, not that the
work is done.

## Requirement Completeness

- [x] CHK001 Are all pages that must follow the choice listed, and are those left out named with a reason? [Completeness, Spec FR-001, FR-005, Edge Cases, Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md re-check of reader G at a1920f44bd: "4286 CHK001 right"; spec unchanged since)
- [x] CHK002 Is every reason why the chosen account cannot be used listed? [Completeness, Spec FR-002] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK003 Is it stated for each page where the person reads the refusal? [Completeness, Spec FR-003, User Story 1] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK004 Is the choice after Replace key specified for success and for failure? [Completeness, Spec FR-006] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))

## Requirement Clarity

- [x] CHK006 Is it clear which account Retry checks when the choice changed after the failed request? [Clarity, Spec FR-005, Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK007 Is the announced move of Compose to the next account clearly told apart from a hidden change of key? [Clarity, Spec Clarifications, Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK008 Is the wording for a missing Credential Manager key clear both with and without a loaded key file? [Clarity, Spec FR-003, Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))

## Requirement Consistency

- [x] CHK009 Do the refusal rules agree with those of MG-4281? [Consistency, Spec FR-002, FR-003, Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK010 Does FR-007 agree with FR-006, which changes the choice from the same page? [Consistency, Spec FR-006, FR-007] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK011 Do the rules for the pages agree with what the panels show as the active key? [Consistency, Spec FR-008] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))

## Acceptance Criteria Quality

- [x] CHK012 Can every success criterion be decided by a count? [Measurability, Spec SC-001 to SC-005] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK013 Does every requirement have an acceptance scenario or an edge case? [Coverage, Spec FR-001 to FR-010] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md re-check of reader G at a1920f44bd: "CHK013 right (US scenario 8 for FR-008)"; spec unchanged since)

## Edge Case Coverage

- [x] CHK014 Is it defined what happens to an open batch when its account is gone, and how the person gets its results later? [Edge Case, Spec FR-004, Clarifications] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK015 Is it defined what happens when the key file disappears while the studio is open? [Edge Case, Spec Edge Cases] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))

## Privacy

- [x] CHK016 Is it stated what of the account and the file may be shown and what never? [Completeness, Spec FR-009, Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))
- [x] CHK017 Do the test rules exclude real keys and real providers? [Clarity, Spec FR-010] (right, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md item 13 (reader EE at 4af90482cd))

## Notes

- `/speckit-implement` reads these boxes and does not change them. Ready for a reader.
