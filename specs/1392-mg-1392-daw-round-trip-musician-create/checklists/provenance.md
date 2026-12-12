# Provenance Requirements Checklist: From MidiGenesis to a DAW and back as a new version

**Purpose**: Review whether history, locks and the limits of the DAW check are specified well enough
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature
builder on 2026-12-12 before `/speckit-analyze`, as the repository rule asks.

## Requirement Completeness

- [X] CHK001 Are author, file name and fingerprint all required for an imported version? [Completeness, Spec §FR-002]
- [X] CHK002 Is it stated what happens to title, constraints and an attached plan? [Completeness, Spec §FR-005]
- [X] CHK003 Are the contents of the prepared run folder listed? [Completeness, Spec §FR-008]
- [X] CHK004 Is the loss of data that MIDI cannot hold stated? [Completeness, Spec §FR-006, §Assumptions]

## Requirement Clarity

- [X] CHK005 Is "no change" defined against the current version's own export and not against the stored song? [Clarity, Spec §FR-004]
- [X] CHK006 Is it clear that the recorded name has no folder part? [Clarity, Spec §FR-002]
- [X] CHK007 Is it clear which part of the acceptance text stays open without a REAPER run? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [X] CHK008 Is the refusal for locked songs consistent with the rule that locked material never changes? [Consistency, Spec §FR-004]
- [X] CHK009 Is the existing import protected from change? [Consistency, Spec §FR-007]

## Scenario Coverage

- [X] CHK010 Are an open song, an unreadable file and an unchanged file covered? [Coverage, Spec §Edge Cases]
- [X] CHK011 Is the way back to the earlier version specified? [Recovery, Spec §FR-003]
- [X] CHK012 Are the planted differences named (merged tracks, name, metre)? [Measurability, Spec §FR-010, §SC-003]
- [X] CHK013 Is the case without REAPER specified with an honest result? [Exception Flow, Spec §FR-009]

## Notes

- All items were met by the spec as written after `/speckit-clarify`; no spec change was needed.
