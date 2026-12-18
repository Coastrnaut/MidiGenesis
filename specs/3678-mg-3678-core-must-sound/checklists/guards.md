# Guards Requirements Checklist: MG-3678 must-sound guards

**Purpose**: Unit tests for the requirements of the must-sound guards (parity, keymap, pending, accept, factory, core)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met (reviewed by the feature agent, autonomous run).

## Requirement Completeness

- [x] CHK001 Are the parity fields that product and oracle must agree on listed exhaustively? [Completeness, Spec Clarifications]
- [x] CHK002 Are the keymap validation rules (schema, fields, shift, key and range bounds, probed) specified? [Completeness, Spec §FR-001]
- [x] CHK003 Is the keymap hash's byte form defined precisely enough to match the oracle's fingerprint? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK004 Is every status outcome (pass, fail, pending) defined with the codes that lead to it? [Completeness, Spec §FR-006]
- [x] CHK005 Are the command's exit codes defined for usage, input, refusal and report cases? [Completeness, Spec §FR-006]
- [x] CHK006 Are the factory record's sound fields and the held codes named? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 Is "analyze reports, accept enforces" translated into concrete command behaviour (report by default, --enforce)? [Clarity, Spec Clarifications]
- [x] CHK008 Is the absolute mode (no parent) defined, including lanes the keymap does not list? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK009 Is the effect of --report-only on counts and status stated? [Clarity, Spec §FR-006]
- [x] CHK010 Is the source of proven receipt cells and their identity defined? [Clarity, Spec Edge Cases, Key Entities]

## Requirement Consistency

- [x] CHK011 Is "a missing keymap is never a pass" stated consistently in the command, accept and factory requirements? [Consistency, Spec §FR-006, §FR-008, §FR-009, SC-004]
- [x] CHK012 Are accept.py's verdicts on agreeing inputs required to equal today's, consistent with SC-003? [Consistency, Spec §FR-008]
- [x] CHK013 Do the factory defaults (recorded, held only with --require-sound) agree between Clarifications and FR-009? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 Can parity be measured objectively (field equality, 100% on planted fixtures)? [Measurability, Spec SC-001]
- [x] CHK015 Is the credited-steps parity outcome recordable without committing private files? [Measurability, Spec SC-002, FR-011]

## Scenario and Edge Case Coverage

- [x] CHK016 Are the mismatch and missing-program cases of accept.py covered? [Coverage, Spec US2 scenario 2, §FR-008]
- [x] CHK017 Are triggers outside 0..127, unlisted lanes, unresolved notes, group moves and lanes absent from O covered? [Edge Case, Spec Edge Cases]
- [x] CHK018 Is unreadable or non-MIDI input defined as an error, never a pass? [Edge Case, Spec Edge Cases]

## Non-Functional and Constraints

- [x] CHK019 Is the Qt-free, network-free core constraint stated? [Constraint, Spec §FR-010]
- [x] CHK020 Is deterministic output (same inputs, same bytes) required? [Non-Functional, Spec §FR-006]
- [x] CHK021 Is the no-write, no-provider behaviour of the command stated? [Privacy, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK022 Are the MG-3608 receipt and MG-3657 post-step dependencies and their boundaries stated? [Dependency, Spec Assumptions]
- [x] CHK023 Is it stated that the Python guards are kept (not removed) in this feature? [Assumption, Spec Assumptions]
- [x] CHK024 Are the planted test cases named for every user story? [Coverage, Spec §FR-011]

## Notes

- One fix during review: FR-006 gained the status mapping, --report-only effect, determinism and exit codes (CHK004,
  CHK005, CHK009, CHK020 failed before it).
