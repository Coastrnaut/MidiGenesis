# Delete and undo

**Purpose**: Are the rules for what goes, what stays and what undo restores complete and clear?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [x] CHK001 Is it defined what happens to each kind of material that starts inside the deleted bars? [Completeness, Spec §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK002 Is material that crosses either edge of the deleted bars covered? [Edge Case, Spec §Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK003 Is "settings" defined by a closed list? [Clarity, Spec §FR-011] (reader ae11, 2026-12-23: right)
- [x] CHK004 Is "restores exactly" measurable? [Measurability, Spec §FR-004, §FR-009] (reader ae11, 2026-12-23: right)
- [x] CHK005 Are all lock kinds named for delete? [Coverage, Spec §FR-005] (reader ae11, 2026-12-23: right)
- [x] CHK006 Is the only-section case defined? [Edge Case, Spec §FR-006] (reader ae11, 2026-12-23: right)
- [x] CHK007 Is the changed-since-preview case defined? [Exception, Spec §FR-001] (reader ae11, 2026-12-23: right)
- [x] CHK008 Do the scope statements agree on where delete is offered? [Consistency, Spec §FR-007, §Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK009 Is the metre limit of move and duplicate stated with its message? [Clarity, Spec §FR-012] (reader ae11, 2026-12-23: right)
- [x] CHK010 Are lyrics and markers answered? [Completeness, Spec §Clarifications] (reader ae11, 2026-12-23: right)

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: notes, controller events and chords go; settings follow FR-011.
- CHK002: Met: shortened when it starts before, removed with a count when it starts inside.
- CHK003: Met: tempo, metre, key, instrument, controller, pitch bend, channel pressure; exclusions in Assumptions.
- CHK004: Met: equal content hash of the song snapshot.
- CHK005: Met: section, track, note, chord, range.
- CHK006: Met: section.last_section.
- CHK007: Met: the MG-437 stale refusal applies.
- CHK008: Met: the window's panel only.
- CHK009: Met: names the bar.
- CHK010: Met: markers are sections; songs hold no lyrics.

## Second review 2026-12-13

All items unticked in thought and read again against the spec, then the code and the tests, with amendment 001.

- CHK001 to CHK004, CHK006 to CHK010: Met as before; no song field added since holds bar positions that a delete would miss.
- CHK005: Met: each of the five lock kinds and a locked controller lane has a refusal case.
- FR-014 (pickup notices) came after the first review: "pickup" is defined there by beat, bar and track kind. Met.
