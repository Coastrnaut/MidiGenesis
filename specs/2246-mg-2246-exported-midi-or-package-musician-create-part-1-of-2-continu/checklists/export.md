# Export Requirements Checklist: Chord symbols, no sound changes, and production MIDI from the studio command

**Purpose**: Review whether the export requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are root, kind, bass and beat each required to match? [Completeness, Spec §FR-001, §FR-002]
- [X] CHK002 Are unknown kinds, late chords and drum-only songs addressed? [Edge Case, Spec §Edge Cases]
- [X] CHK003 Is it defined where a left-out chord is reported for each command? [Completeness, Spec §FR-003]
- [X] CHK004 Is the default stated for each of the options? [Clarity, Spec §FR-005, §FR-008, §FR-011]
- [X] CHK005 Is it explained why bank selects go with the program changes? [Clarity, Spec §Clarifications]
- [X] CHK006 Do the rules for `--overwrite` and for existing folders agree? [Consistency, Spec §FR-010]
- [X] CHK007 Does each acceptance text of the ledger (AC-1, AC-3, AC-4) map to requirements? [Traceability, Spec §FR-001, §FR-006, §FR-009]
- [X] CHK008 Can the success criteria be counted in the files? [Measurability, Spec §SC-001..003]

## Notes

- CHK003 was not met at first: one command has no export report. FR-003 now names the place for both commands.
